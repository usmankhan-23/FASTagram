#include "ui/widgets/VideoPlayer.h"

#include "core/Theme.h"
#include "core/VideoClip.h"
#include "services/VideoReader.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

static const float CONTROLS_HEIGHT = 40.0f;      // the strip with the bar and the time
static const float PROGRESS_HEIGHT = 4.0f;
static const float LARGEST_FRAME_STEP = 0.1f;    // a slow frame never jumps the clock further
static const int MAX_FRAMES_PER_UPDATE = 8;      // catching up after a slow frame
static const int MAX_FRAMES_PER_SEEK = 900;      // 30 seconds at 30 frames per second

VideoPlayer::VideoPlayer()
    : reader(nullptr),
      texture(),
      hasTexture(false),
      playTime(0.0),
      pendingTime(0.0),
      hasPending(false),
      endOfVideo(false),
      playing(false),
      looping(false),
      finished(false),
      showControls(true),
      draggingProgress(false),
      pictureClicked(false)
{
}

VideoPlayer::~VideoPlayer()
{
    unload();
}

bool VideoPlayer::load(const std::string& filePath)
{
    unload();
    loadedPath = filePath;
    reader = new VideoReader();
    if (!reader->open(filePath))
    {
        delete reader;
        reader = nullptr;
        return false;
    }
    startFromBeginning();
    return true;
}

void VideoPlayer::unload()
{
    delete reader;   // the reader closes its file and frees its frame
    reader = nullptr;
    if (hasTexture)
    {
        UnloadTexture(texture);
        hasTexture = false;
    }
    loadedPath = "";
    playTime = 0.0;
    hasPending = false;
    endOfVideo = false;
    playing = false;
    finished = false;
    draggingProgress = false;
}

bool VideoPlayer::isLoaded() const
{
    return reader != nullptr;
}

std::string VideoPlayer::getLoadedPath() const
{
    return loadedPath;
}

void VideoPlayer::play()
{
    if (reader == nullptr)
    {
        return;
    }
    if (finished)
    {
        startFromBeginning();   // "play" after the end starts again
    }
    playing = true;
}

void VideoPlayer::pause()
{
    playing = false;
}

void VideoPlayer::togglePlay()
{
    if (playing)
    {
        pause();
    }
    else
    {
        play();
    }
}

bool VideoPlayer::isPlaying() const
{
    return playing;
}

void VideoPlayer::setLooping(bool loop)
{
    looping = loop;
}

void VideoPlayer::setShowControls(bool show)
{
    showControls = show;
}

bool VideoPlayer::hasFinished() const
{
    return finished;
}

double VideoPlayer::getPosition() const
{
    return playTime;
}

double VideoPlayer::getDuration() const
{
    return reader == nullptr ? 0.0 : reader->getDurationSeconds();
}

float VideoPlayer::getProgress() const
{
    double duration = getDuration();
    if (duration <= 0.0)
    {
        return 0.0f;
    }
    double progress = playTime / duration;
    return static_cast<float>(progress < 0.0 ? 0.0 : (progress > 1.0 ? 1.0 : progress));
}

bool VideoPlayer::wasPictureClicked() const
{
    return pictureClicked;
}

// Back to 0:00 with the first frame shown.
void VideoPlayer::startFromBeginning()
{
    if (reader == nullptr)
    {
        return;
    }
    reader->seekTo(0.0);
    playTime = 0.0;
    hasPending = false;
    endOfVideo = false;
    finished = false;
    decodeUntil(0.0, false);
}

void VideoPlayer::seekTo(double seconds)
{
    if (reader == nullptr)
    {
        return;
    }
    double duration = getDuration();
    if (seconds < 0.0)
    {
        seconds = 0.0;
    }
    if (duration > 0.0 && seconds > duration)
    {
        seconds = duration;
    }
    // The decoder restarts at the key frame before "seconds" and decodes
    // forward; only the frame finally reached is shown.
    reader->seekTo(seconds);
    playTime = seconds;
    hasPending = false;
    endOfVideo = false;
    finished = false;
    decodeUntil(seconds, false);
}

// Reads frames until the one for "seconds" is shown. With showEveryFrame
// (normal playback) each due frame is copied to the texture; when seeking
// only the last one is.
void VideoPlayer::decodeUntil(double seconds, bool showEveryFrame)
{
    int limit = showEveryFrame ? MAX_FRAMES_PER_UPDATE : MAX_FRAMES_PER_SEEK;
    bool readAny = false;
    for (int step = 0; step < limit; step++)
    {
        if (!hasPending)
        {
            double frameSeconds = 0.0;
            if (!reader->readNextFrame(frameSeconds))
            {
                endOfVideo = true;
                break;
            }
            pendingTime = frameSeconds;
            hasPending = true;
            readAny = true;
        }
        // The first frame is always shown (a paused video is not black).
        if (pendingTime <= seconds + 0.001 || !hasTexture)
        {
            if (showEveryFrame || !hasTexture)
            {
                uploadFrame();
            }
            hasPending = false;   // shown (or skipped): the reader may decode the next one
            continue;
        }
        break;   // the waiting frame belongs to a later time
    }
    if (!showEveryFrame && readAny)
    {
        // Seeking: the frames on the way were skipped; the reader's buffer
        // holds the last one decoded - that is the one to show.
        uploadFrame();
    }
}

void VideoPlayer::uploadFrame()
{
    const unsigned char* bytes = reader->getFrameBytes();
    if (bytes == nullptr)
    {
        return;
    }
    int width = reader->getWidth();
    int height = reader->getHeight();
    if (hasTexture && (texture.width != width || texture.height != height))
    {
        UnloadTexture(texture);   // the size changed: a new texture is needed
        hasTexture = false;
    }
    if (!hasTexture)
    {
        // raylib's Image only BORROWS the reader's bytes to make the texture.
        Image image;
        image.data = const_cast<unsigned char*>(bytes);
        image.width = width;
        image.height = height;
        image.mipmaps = 1;
        image.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
        texture = LoadTextureFromImage(image);
        SetTextureFilter(texture, TEXTURE_FILTER_BILINEAR);
        hasTexture = texture.id != 0;
        return;
    }
    UpdateTexture(texture, bytes);   // same size: only the pixels change
}

Rectangle VideoPlayer::getProgressArea() const
{
    return { bounds.x + 12.0f, bounds.y + bounds.height - CONTROLS_HEIGHT, bounds.width - 24.0f, CONTROLS_HEIGHT };
}

Rectangle VideoPlayer::getVideoArea() const
{
    if (!hasTexture || texture.width == 0 || texture.height == 0)
    {
        return bounds;
    }
    // "Contain": as large as possible without cutting anything off.
    float scaleX = bounds.width / texture.width;
    float scaleY = bounds.height / texture.height;
    float scale = scaleX < scaleY ? scaleX : scaleY;
    float width = texture.width * scale;
    float height = texture.height * scale;
    return { bounds.x + (bounds.width - width) / 2.0f, bounds.y + (bounds.height - height) / 2.0f, width, height };
}

int VideoPlayer::getHoverCursor() const
{
    return reader == nullptr ? MOUSE_CURSOR_DEFAULT : MOUSE_CURSOR_POINTING_HAND;
}

void VideoPlayer::update()
{
    Widget::update();
    pictureClicked = false;
    if (reader == nullptr)
    {
        return;
    }

    // Controls: press on the progress strip to jump, keep holding to drag.
    // Without controls the screen decides everything (no clicks here).
    Vector2 mouse = GetMousePosition();
    Rectangle progressArea = getProgressArea();
    bool onProgress = showControls && hovered && CheckCollisionPointRec(mouse, progressArea);
    if (onProgress && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        draggingProgress = true;
    }
    if (draggingProgress)
    {
        float fraction = (mouse.x - progressArea.x) / progressArea.width;
        fraction = fraction < 0.0f ? 0.0f : (fraction > 1.0f ? 1.0f : fraction);
        double target = fraction * getDuration();
        if (target < playTime - 0.05 || target > playTime + 0.05)
        {
            seekTo(target);
        }
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            draggingProgress = false;
        }
    }
    else if (clicked && !onProgress && showControls)
    {
        pictureClicked = true;
        togglePlay();
    }

    // Playback: the clock moves on, frames follow it.
    if (playing && !draggingProgress)
    {
        float step = GetFrameTime();
        if (step > LARGEST_FRAME_STEP)
        {
            step = LARGEST_FRAME_STEP;
        }
        playTime += step;
        decodeUntil(playTime, true);

        if (endOfVideo && !hasPending)
        {
            if (looping)
            {
                startFromBeginning();
            }
            else
            {
                playing = false;
                finished = true;
                playTime = getDuration();
            }
        }
        else if (hasPending && pendingTime + 0.5 < playTime)
        {
            // The computer cannot decode fast enough: the clock waits for
            // the video instead of the picture falling ever further behind.
            playTime = pendingTime;
        }
    }
}

void VideoPlayer::draw() const
{
    const Theme& theme = Theme::current();
    DrawRectangleRec(bounds, BLACK);

    if (reader == nullptr || !hasTexture)
    {
        Fonts::drawTextCentred("Video unavailable", bounds, Theme::FONT_BODY,
                               toRaylib(theme.getTextMuted()), true);
        return;
    }

    Rectangle area = getVideoArea();
    Rectangle source = { 0.0f, 0.0f, static_cast<float>(texture.width), static_cast<float>(texture.height) };
    DrawTexturePro(texture, source, area, { 0.0f, 0.0f }, 0.0f, WHITE);

    if (!playing)
    {
        UiDraw::playButton({ bounds.x + bounds.width / 2.0f, bounds.y + bounds.height / 2.0f }, 28.0f);
    }

    if (!showControls)
    {
        return;
    }

    // A dark band so the bar and time show on any video.
    Rectangle band = { bounds.x, bounds.y + bounds.height - CONTROLS_HEIGHT, bounds.width, CONTROLS_HEIGHT };
    DrawRectangleGradientV(static_cast<int>(band.x), static_cast<int>(band.y), static_cast<int>(band.width),
                           static_cast<int>(band.height), Color{ 0, 0, 0, 0 }, Color{ 0, 0, 0, 150 });

    Rectangle progressArea = getProgressArea();
    float barY = progressArea.y + 10.0f;
    Rectangle track = { progressArea.x, barY, progressArea.width, PROGRESS_HEIGHT };
    drawRoundedRect(track, PROGRESS_HEIGHT / 2.0f, Color{ 255, 255, 255, 90 });
    float filled = track.width * getProgress();
    if (filled > 0.0f)
    {
        drawRoundedRect({ track.x, track.y, filled, track.height }, PROGRESS_HEIGHT / 2.0f, WHITE);
    }
    if (hovered || draggingProgress)
    {
        DrawCircleV({ track.x + filled, track.y + PROGRESS_HEIGHT / 2.0f }, 6.0f, WHITE);
    }

    std::string timeText = VideoClip::formatSeconds(playTime) + " / " + VideoClip::formatSeconds(getDuration());
    Fonts::drawText(timeText, progressArea.x, barY + 9.0f, Theme::FONT_CAPTION, WHITE, true);
}
