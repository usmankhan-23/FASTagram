#include "services/VideoReader.h"

// IMPORTANT: this is the ONLY file that includes the Media Foundation
// headers (B1). It must never include raylib.h or any header that does.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mferror.h>

#include <cstring>

// Media Foundation's libraries. "#pragma comment(lib, ...)" asks the linker
// to add them, so the project's build settings do not change. All of them
// are part of the Windows SDK that Visual Studio already uses.
#pragma comment(lib, "mfplat.lib")
#pragma comment(lib, "mfreadwrite.lib")
#pragma comment(lib, "mfuuid.lib")
#pragma comment(lib, "ole32.lib")

// Media Foundation measures time in units of 100 nanoseconds.
static const double UNITS_PER_SECOND = 10000000.0;

// How many empty reads in a row are accepted before giving up (a decoder
// may report "no frame yet" a few times, e.g. right after a seek).
static const int MAX_EMPTY_READS = 64;

// The one Source Reader as its real type (stored as void* in the header).
static IMFSourceReader* asReader(void* pointer)
{
    return static_cast<IMFSourceReader*>(pointer);
}

// Media Foundation must be started once before it is used. COM (the system
// Windows objects are built on) is started for this thread too; if it was
// already started in another mode that is fine as well.
static bool startMediaFoundation()
{
    static bool started = false;
    if (started)
    {
        return true;
    }
    HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    if (FAILED(com) && com != RPC_E_CHANGED_MODE)
    {
        return false;
    }
    if (FAILED(MFStartup(MF_VERSION, MFSTARTUP_LITE)))
    {
        return false;
    }
    started = true;
    return true;
}

// UTF-8 text (FASTagram) to UTF-16 (Windows), as a FULL path: Media
// Foundation does not resolve paths relative to the working folder.
static std::wstring toFullWidePath(const std::string& path)
{
    int characters = MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, nullptr, 0);
    if (characters <= 1)
    {
        return L"";
    }
    std::wstring wide(static_cast<std::size_t>(characters), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, &wide[0], characters);

    wchar_t full[1024] = { 0 };
    DWORD length = GetFullPathNameW(wide.c_str(), 1024, full, nullptr);
    if (length == 0 || length >= 1024)
    {
        return L"";
    }
    return std::wstring(full);
}

VideoReader::VideoReader()
    : sourceReader(nullptr),
      frame(nullptr),
      width(0),
      height(0),
      rowStride(0),
      durationSeconds(0.0),
      hasFrame(false)
{
}

VideoReader::~VideoReader()
{
    close();
}

bool VideoReader::open(const std::string& path)
{
    close();
    problem = "";
    if (!startMediaFoundation())
    {
        problem = "Video playback is not available on this computer.";
        return false;
    }
    std::wstring widePath = toFullWidePath(path);
    if (widePath.empty() || GetFileAttributesW(widePath.c_str()) == INVALID_FILE_ATTRIBUTES)
    {
        problem = "The video file could not be found.";
        return false;
    }

    // "Advanced video processing" lets the reader convert the video's own
    // colour format to plain RGB AND scale it, all inside Windows.
    IMFAttributes* settings = nullptr;
    if (FAILED(MFCreateAttributes(&settings, 1)))
    {
        problem = "Video playback is not available on this computer.";
        return false;
    }
    settings->SetUINT32(MF_SOURCE_READER_ENABLE_ADVANCED_VIDEO_PROCESSING, TRUE);

    IMFSourceReader* reader = nullptr;
    HRESULT result = MFCreateSourceReaderFromURL(widePath.c_str(), settings, &reader);
    settings->Release();
    if (FAILED(result))
    {
        problem = "This file is not a video FASTagram can play.";
        return false;
    }
    sourceReader = reader;

    // Only the first video stream is read (no sound, no subtitles).
    reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_ALL_STREAMS), FALSE);
    if (FAILED(reader->SetStreamSelection(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), TRUE)))
    {
        problem = "This file has no video in it.";
        close();
        return false;
    }
    if (!chooseOutputFormat())
    {
        problem = "This video's format cannot be decoded on this computer.";
        close();
        return false;
    }

    // The length of the whole video.
    PROPVARIANT value;
    PropVariantInit(&value);
    if (SUCCEEDED(reader->GetPresentationAttribute(static_cast<DWORD>(MF_SOURCE_READER_MEDIASOURCE),
                                                   MF_PD_DURATION, &value)))
    {
        durationSeconds = static_cast<double>(value.uhVal.QuadPart) / UNITS_PER_SECOND;
    }
    PropVariantClear(&value);

    frame = new unsigned char[static_cast<std::size_t>(width) * height * 4];
    std::memset(frame, 0, static_cast<std::size_t>(width) * height * 4);
    return true;
}

bool VideoReader::chooseOutputFormat()
{
    IMFSourceReader* reader = asReader(sourceReader);
    DWORD stream = static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM);

    // The video's own size.
    IMFMediaType* native = nullptr;
    if (FAILED(reader->GetNativeMediaType(stream, 0, &native)))
    {
        return false;
    }
    UINT32 nativeWidth = 0;
    UINT32 nativeHeight = 0;
    MFGetAttributeSize(native, MF_MT_FRAME_SIZE, &nativeWidth, &nativeHeight);
    native->Release();
    if (nativeWidth == 0 || nativeHeight == 0)
    {
        return false;
    }

    // Scale so the longest side is at most MAX_FRAME_SIDE (even sizes:
    // video formats work in pairs of pixels).
    UINT32 longest = nativeWidth > nativeHeight ? nativeWidth : nativeHeight;
    UINT32 wantedWidth = nativeWidth;
    UINT32 wantedHeight = nativeHeight;
    if (longest > static_cast<UINT32>(MAX_FRAME_SIDE))
    {
        wantedWidth = nativeWidth * MAX_FRAME_SIDE / longest;
        wantedHeight = nativeHeight * MAX_FRAME_SIDE / longest;
    }
    wantedWidth -= wantedWidth % 2;
    wantedHeight -= wantedHeight % 2;
    if (wantedWidth < 2 || wantedHeight < 2)
    {
        return false;
    }

    // RGB32 = 4 bytes per pixel: blue, green, red, unused.
    IMFMediaType* wanted = nullptr;
    if (FAILED(MFCreateMediaType(&wanted)))
    {
        return false;
    }
    wanted->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Video);
    wanted->SetGUID(MF_MT_SUBTYPE, MFVideoFormat_RGB32);
    MFSetAttributeSize(wanted, MF_MT_FRAME_SIZE, wantedWidth, wantedHeight);
    HRESULT result = reader->SetCurrentMediaType(stream, nullptr, wanted);
    if (FAILED(result))
    {
        // Scaling was refused: ask for RGB at the video's own size instead.
        wanted->DeleteItem(MF_MT_FRAME_SIZE);
        result = reader->SetCurrentMediaType(stream, nullptr, wanted);
    }
    wanted->Release();
    if (FAILED(result))
    {
        return false;
    }
    return readCurrentFormat();
}

bool VideoReader::readCurrentFormat()
{
    IMFMediaType* current = nullptr;
    if (FAILED(asReader(sourceReader)->GetCurrentMediaType(
            static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), &current)))
    {
        return false;
    }
    UINT32 frameWidth = 0;
    UINT32 frameHeight = 0;
    MFGetAttributeSize(current, MF_MT_FRAME_SIZE, &frameWidth, &frameHeight);
    // The stride is how many bytes one row takes in the decoder's buffer
    // (it can be more than width * 4, and negative for upside-down rows).
    UINT32 stride = 0;
    if (SUCCEEDED(current->GetUINT32(MF_MT_DEFAULT_STRIDE, &stride)))
    {
        rowStride = static_cast<long>(static_cast<INT32>(stride));
    }
    else
    {
        rowStride = static_cast<long>(frameWidth) * 4;
    }
    current->Release();
    if (frameWidth == 0 || frameHeight == 0)
    {
        return false;
    }

    // A size change after opening (rare) needs a new frame buffer.
    if (frame != nullptr && (static_cast<int>(frameWidth) != width || static_cast<int>(frameHeight) != height))
    {
        delete[] frame;
        frame = new unsigned char[static_cast<std::size_t>(frameWidth) * frameHeight * 4];
        hasFrame = false;
    }
    width = static_cast<int>(frameWidth);
    height = static_cast<int>(frameHeight);
    return true;
}

void VideoReader::close()
{
    if (sourceReader != nullptr)
    {
        asReader(sourceReader)->Release();
        sourceReader = nullptr;
    }
    delete[] frame;
    frame = nullptr;
    width = 0;
    height = 0;
    rowStride = 0;
    durationSeconds = 0.0;
    hasFrame = false;
}

bool VideoReader::isOpen() const
{
    return sourceReader != nullptr;
}

std::string VideoReader::getProblem() const
{
    return problem;
}

int VideoReader::getWidth() const
{
    return width;
}

int VideoReader::getHeight() const
{
    return height;
}

double VideoReader::getDurationSeconds() const
{
    return durationSeconds;
}

bool VideoReader::readNextFrame(double& frameSeconds)
{
    if (sourceReader == nullptr)
    {
        return false;
    }
    IMFSourceReader* reader = asReader(sourceReader);

    for (int attempt = 0; attempt < MAX_EMPTY_READS; attempt++)
    {
        DWORD flags = 0;
        LONGLONG timestamp = 0;
        IMFSample* sample = nullptr;
        HRESULT result = reader->ReadSample(static_cast<DWORD>(MF_SOURCE_READER_FIRST_VIDEO_STREAM), 0,
                                            nullptr, &flags, &timestamp, &sample);
        if (FAILED(result) || (flags & MF_SOURCE_READERF_ERROR) != 0)
        {
            problem = "The video could not be decoded.";
            if (sample != nullptr)
            {
                sample->Release();
            }
            return false;
        }
        if ((flags & MF_SOURCE_READERF_CURRENTMEDIATYPECHANGED) != 0)
        {
            readCurrentFormat();
        }
        if ((flags & MF_SOURCE_READERF_ENDOFSTREAM) != 0)
        {
            if (sample != nullptr)
            {
                sample->Release();
            }
            return false;
        }
        if (sample == nullptr)
        {
            continue;   // "no frame yet" - ask again
        }

        // One buffer with the whole frame.
        IMFMediaBuffer* buffer = nullptr;
        if (FAILED(sample->ConvertToContiguousBuffer(&buffer)))
        {
            sample->Release();
            return false;
        }

        // A "2D buffer" can say exactly where the top row starts and how
        // far apart rows are; a plain buffer uses the stride of the format.
        BYTE* topRow = nullptr;
        LONG pitch = 0;
        IMF2DBuffer* buffer2d = nullptr;
        BYTE* plainData = nullptr;
        bool locked2d = SUCCEEDED(buffer->QueryInterface(IID_PPV_ARGS(&buffer2d))) &&
                        SUCCEEDED(buffer2d->Lock2D(&topRow, &pitch));
        if (!locked2d)
        {
            DWORD length = 0;
            if (FAILED(buffer->Lock(&plainData, nullptr, &length)) ||
                length < static_cast<DWORD>(height) * static_cast<DWORD>(rowStride < 0 ? -rowStride : rowStride))
            {
                if (plainData != nullptr)
                {
                    buffer->Unlock();
                }
                if (buffer2d != nullptr)
                {
                    buffer2d->Release();
                }
                buffer->Release();
                sample->Release();
                return false;
            }
            pitch = rowStride;
            // Upside-down rows: the top row is the LAST one in memory.
            topRow = rowStride < 0 ? plainData + static_cast<long>(height - 1) * -rowStride : plainData;
        }

        // Blue, green, red, unused  ->  red, green, blue, fully opaque.
        for (int y = 0; y < height; y++)
        {
            const BYTE* source = topRow + static_cast<long>(y) * pitch;
            unsigned char* target = frame + static_cast<std::size_t>(y) * width * 4;
            for (int x = 0; x < width; x++)
            {
                target[0] = source[2];
                target[1] = source[1];
                target[2] = source[0];
                target[3] = 255;
                source += 4;
                target += 4;
            }
        }

        if (locked2d)
        {
            buffer2d->Unlock2D();
        }
        else
        {
            buffer->Unlock();
        }
        if (buffer2d != nullptr)
        {
            buffer2d->Release();
        }
        buffer->Release();
        sample->Release();

        frameSeconds = static_cast<double>(timestamp) / UNITS_PER_SECOND;
        hasFrame = true;
        return true;
    }
    problem = "The video could not be decoded.";
    return false;
}

const unsigned char* VideoReader::getFrameBytes() const
{
    return hasFrame ? frame : nullptr;
}

Picture VideoReader::copyFrame() const
{
    if (!hasFrame)
    {
        return Picture();
    }
    return Picture(width, height, frame);
}

bool VideoReader::seekTo(double seconds)
{
    if (sourceReader == nullptr)
    {
        return false;
    }
    if (seconds < 0.0)
    {
        seconds = 0.0;
    }
    PROPVARIANT position;
    PropVariantInit(&position);
    position.vt = VT_I8;
    position.hVal.QuadPart = static_cast<LONGLONG>(seconds * UNITS_PER_SECOND);
    HRESULT result = asReader(sourceReader)->SetCurrentPosition(GUID_NULL, position);
    PropVariantClear(&position);
    return SUCCEEDED(result);
}

bool VideoReader::readThumbnail(const std::string& path, Picture& thumbnail,
                                double& durationSeconds, std::string& problem)
{
    VideoReader reader;
    if (!reader.open(path))
    {
        problem = reader.getProblem();
        return false;
    }
    durationSeconds = reader.getDurationSeconds();

    // Frame at about a third of the way in (at most 1 second in).
    double target = durationSeconds / 3.0;
    if (target > 1.0)
    {
        target = 1.0;
    }
    double frameSeconds = 0.0;
    bool found = false;
    if (target > 0.0 && reader.seekTo(target))
    {
        // After a seek the decoder starts at a key frame BEFORE the target:
        // read on until the target is reached.
        while (reader.readNextFrame(frameSeconds))
        {
            found = true;
            if (frameSeconds + 0.001 >= target)
            {
                break;
            }
        }
    }
    if (!found)
    {
        reader.seekTo(0.0);
        found = reader.readNextFrame(frameSeconds);
    }
    if (!found)
    {
        problem = "The video has no pictures in it.";
        return false;
    }
    thumbnail = reader.copyFrame();
    return true;
}
