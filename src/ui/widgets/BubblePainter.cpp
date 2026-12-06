#include "ui/widgets/BubblePainter.h"

#include "core/DynamicArray.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Post.h"
#include "models/Story.h"
#include "services/AppServices.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float BUBBLE_RADIUS = 18.0f;
static const float LINE_HEIGHT = 20.0f;

BubblePainter::BubblePainter(const AppServices& app, int viewer, float widest, bool isMine)
    : services(app),
      viewerId(viewer),
      maxWidth(widest),
      mine(isMine),
      drawing(false),
      bubble({ 0.0f, 0.0f, 0.0f, 0.0f }),
      width(0.0f),
      height(0.0f)
{
}

void BubblePainter::startDrawing(Rectangle place)
{
    drawing = true;
    bubble = place;
}

float BubblePainter::getWidth() const
{
    return width;
}

float BubblePainter::getHeight() const
{
    return height;
}

// ---------------------------------------------------------------------------
// Plain text
// ---------------------------------------------------------------------------

void BubblePainter::textBubble(const std::string& text, float top)
{
    DynamicArray<std::string> lines = Fonts::wrapText(text, maxWidth - PADDING * 2.0f, MESSAGE_FONT);
    float widest = 0.0f;
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        float lineWidth = Fonts::measureWidth(lines[i], MESSAGE_FONT);
        if (lineWidth > widest)
        {
            widest = lineWidth;
        }
    }
    float bubbleWidth = widest + PADDING * 2.0f;
    float bubbleHeight = lines.size() * LINE_HEIGHT + PADDING * 2.0f - 4.0f;

    if (!drawing)
    {
        if (bubbleWidth > width) width = bubbleWidth;
        height = top + bubbleHeight;   // "top" is relative while measuring
        return;
    }

    // Mine in the link blue with white text on the right; theirs in a soft
    // grey on the left. Round corners (18 px) like a pill for short messages.
    const Theme& theme = Theme::current();
    Color fill = Widget::toRaylib(theme.getPrimarySoft());
    Color textColour = Widget::toRaylib(theme.getTextMain());
    if (mine)
    {
        fill = Widget::toRaylib(theme.getLink());
        textColour = WHITE;
    }
    float x = bubble.x;
    if (mine)
    {
        x = bubble.x + bubble.width - bubbleWidth;   // keep it on the right edge
    }
    Rectangle area = { x, bubble.y + top, bubbleWidth, bubbleHeight };
    Widget::drawRoundedRect(area, BUBBLE_RADIUS, fill);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        Fonts::drawText(lines[i], area.x + PADDING, area.y + PADDING - 2.0f + i * LINE_HEIGHT, MESSAGE_FONT,
                        textColour);
    }
}

void BubblePainter::paintText(const std::string& text)
{
    if (!drawing)
    {
        width = 0.0f;
    }
    textBubble(text, 0.0f);
}

// ---------------------------------------------------------------------------
// Photo
// ---------------------------------------------------------------------------

void BubblePainter::paintPicture(const std::string& imageName)
{
    if (!drawing)
    {
        width = static_cast<float>(PHOTO_SIZE + PADDING);
        height = static_cast<float>(PHOTO_SIZE + PADDING);
        return;
    }
    // A photo: the picture in a soft frame with a hairline edge.
    const Theme& theme = Theme::current();
    Widget::drawRoundedRect(bubble, BUBBLE_RADIUS, Widget::toRaylib(theme.getPrimarySoft()));
    Rectangle picture = { bubble.x + PADDING / 2.0f, bubble.y + PADDING / 2.0f,
                          static_cast<float>(PHOTO_SIZE), static_cast<float>(PHOTO_SIZE) };
    TextureCache::drawPicture(imageName, picture);
    Widget::drawRoundedOutline(bubble, BUBBLE_RADIUS, 1.0f, Widget::toRaylib(theme.getHairline()));
}

// B1: a video - drawn like a photo, with the play mark and its length.
void BubblePainter::paintVideo(const VideoClip& clip)
{
    paintPicture(clip.getThumbnailName());
    if (drawing)
    {
        Rectangle picture = { bubble.x + PADDING / 2.0f, bubble.y + PADDING / 2.0f,
                              static_cast<float>(PHOTO_SIZE), static_cast<float>(PHOTO_SIZE) };
        UiDraw::videoMark(picture, clip.getDurationLabel());
    }
}

// ---------------------------------------------------------------------------
// I4: shared post - a small card. The post is looked up by Id every frame,
// so a deleted, archived or hidden post turns into "Post unavailable".
// ---------------------------------------------------------------------------

void BubblePainter::paintSharedPost(int postId)
{
    const Post* post = services.posts.findPost(postId);
    bool available = post != nullptr && services.visibility.canSeePost(viewerId, *post);

    float cardWidth = static_cast<float>(SHARED_WIDTH);
    if (cardWidth > maxWidth)
    {
        cardWidth = maxWidth;
    }
    std::string picture;
    if (available)
    {
        DynamicArray<std::string> pictures = post->getImageNames();
        if (!pictures.empty())
        {
            picture = pictures[0];
        }
    }
    float pictureHeight = picture.empty() ? 0.0f : cardWidth;
    float cardHeight = available ? 44.0f + pictureHeight + 46.0f : 64.0f;

    if (!drawing)
    {
        width = cardWidth;
        height = cardHeight;
        return;
    }

    const Theme& theme = Theme::current();
    Widget::drawRoundedRect(bubble, 14.0f, Widget::toRaylib(theme.getSurface()));
    Widget::drawRoundedOutline(bubble, 14.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
    Color main = Widget::toRaylib(theme.getTextMain());
    Color muted = Widget::toRaylib(theme.getTextMuted());

    if (!available)
    {
        Icons::draw(Icons::CLOSE, { bubble.x + 24.0f, bubble.y + bubble.height / 2.0f }, 16.0f, muted);
        Fonts::drawText("Post unavailable", bubble.x + 42.0f, bubble.y + 14.0f, Theme::FONT_BODY, main, true);
        Fonts::drawText("It was deleted or is hidden.", bubble.x + 42.0f, bubble.y + 34.0f, Theme::FONT_CAPTION,
                        muted);
        return;
    }

    // Header: the author's name.
    std::string author = post->isAnonymous() ? "Anonymous" : services.users.getDisplayName(post->getAuthorId());
    Fonts::drawText(Fonts::fitText(author, cardWidth - 24.0f, Theme::FONT_BODY, true), bubble.x + 12.0f,
                    bubble.y + 13.0f, Theme::FONT_BODY, main, true);
    float y = bubble.y + 44.0f;
    if (!picture.empty())
    {
        TextureCache::drawPicture(picture, { bubble.x, y, cardWidth, pictureHeight });
        y += pictureHeight;
    }
    std::string line = post->getShortText();
    Fonts::drawText(Fonts::fitText(line, cardWidth - 24.0f, Theme::FONT_CAPTION), bubble.x + 12.0f, y + 8.0f,
                    Theme::FONT_CAPTION, main);
    Fonts::drawText("Tap to open the post", bubble.x + 12.0f, y + 26.0f, Theme::FONT_FINE,
                    Widget::toRaylib(theme.getLink()));
}

// ---------------------------------------------------------------------------
// S4: a story reply - the story's picture (while the story can still be
// seen) with a caption, then the reply as a normal text bubble.
// ---------------------------------------------------------------------------

void BubblePainter::paintStoryReply(int storyId, int storyOwnerId, const std::string& storyImageName,
                                    const std::string& text)
{
    const Story* story = services.stories.findVisibleStory(storyId, viewerId, Time::now());
    bool available = story != nullptr && story->getOwnerId() == storyOwnerId;

    std::string caption = "Replied to their story";
    if (mine && storyOwnerId != viewerId)
    {
        caption = "You replied to their story";
    }
    else if (storyOwnerId == viewerId)
    {
        caption = "Replied to your story";
    }
    float captionWidth = Fonts::measureWidth(caption, Theme::FONT_FINE);
    float thumbHeight = available ? static_cast<float>(STORY_THUMB_HEIGHT) : 30.0f;
    float top = 18.0f + thumbHeight + 6.0f;   // caption, thumbnail, gap

    if (!drawing)
    {
        width = captionWidth;
        if (width < STORY_THUMB_WIDTH) width = static_cast<float>(STORY_THUMB_WIDTH);
        if (width < 130.0f) width = 130.0f;
        textBubble(text, top);
        return;
    }

    const Theme& theme = Theme::current();
    Color muted = Widget::toRaylib(theme.getTextMuted());
    float right = bubble.x + bubble.width;
    float captionX = mine ? right - captionWidth : bubble.x;
    Fonts::drawText(caption, captionX, bubble.y, Theme::FONT_FINE, muted);

    float thumbY = bubble.y + 18.0f;
    if (available)
    {
        float thumbX = mine ? right - STORY_THUMB_WIDTH : bubble.x;
        Rectangle thumb = { thumbX, thumbY, static_cast<float>(STORY_THUMB_WIDTH),
                            static_cast<float>(STORY_THUMB_HEIGHT) };
        TextureCache::drawPicture(storyImageName, thumb);
        Widget::drawRoundedOutline(thumb, 8.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
    }
    else
    {
        std::string gone = "Story unavailable";
        float goneWidth = Fonts::measureWidth(gone, Theme::FONT_CAPTION) + 24.0f;
        float goneX = mine ? right - goneWidth : bubble.x;
        Rectangle pill = { goneX, thumbY, goneWidth, 26.0f };
        Widget::drawRoundedOutline(pill, 13.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
        Fonts::drawText(gone, goneX + 12.0f, thumbY + 5.0f, Theme::FONT_CAPTION, muted);
    }
    textBubble(text, top);
}

// ---------------------------------------------------------------------------
// M4: an unsent message - an outlined, empty-looking pill on both sides.
// ---------------------------------------------------------------------------

void BubblePainter::paintUnsent()
{
    std::string label = "Message unsent";
    float labelWidth = Fonts::measureWidth(label, MESSAGE_FONT);
    if (!drawing)
    {
        width = labelWidth + PADDING * 2.0f;
        height = LINE_HEIGHT + PADDING * 2.0f - 4.0f;
        return;
    }
    const Theme& theme = Theme::current();
    Widget::drawRoundedOutline(bubble, BUBBLE_RADIUS, 1.0f, Widget::toRaylib(theme.getBorder()));
    Fonts::drawText(label, bubble.x + PADDING, bubble.y + PADDING - 2.0f, MESSAGE_FONT,
                    Widget::toRaylib(theme.getTextFaint()));
}
