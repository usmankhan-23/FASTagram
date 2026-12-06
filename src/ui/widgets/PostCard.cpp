#include "ui/widgets/PostCard.h"

#include <cctype>

#include "core/Theme.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"

static const float HEADER_HEIGHT = 56.0f;
static const float ACTIONS_HEIGHT = 44.0f;
static const float DOUBLE_CLICK_SECONDS = 0.35f;

// Motion settings.
static const float BIG_HEART_SECONDS = 0.8f;    // how long the double-click heart stays
static const float BIG_HEART_GROW = 0.25f;      // ... of which it grows in (with overshoot)
static const float COUNT_TICK_SECONDS = 0.22f;  // the like number sliding to its new value
static const float HEART_ICON_SIZE = 24.0f;

PostCard::PostCard()
    : Widget(),
      postId(-1), authorId(-1), viewerId(-1),
      kind(TEXT), authorName(""), accountType(""), timeLabel(""),
      caption(""), title(""), place(""), lostItem(true), claimed(false),
      likeCount(0), liked(false), commentCount(0), currentPicture(0),
      myVote(-1), eventWhen(""), eventCounts{ 0, 0, 0 }, eventStarted(false), profilePinned(false), showCommentLink(true),
      likeButton("", Button::ICON),
      commentButton("", Button::ICON),
      shareButton("", Button::ICON),
      previousButton("<", Button::CHIP),
      nextButton(">", Button::CHIP),
      avatarArea({ 0, 0, 0, 0 }), authorNameArea({ 0, 0, 0, 0 }), pictureArea({ 0, 0, 0, 0 }),
      bodyArea({ 0, 0, 0, 0 }), commentLinkArea({ 0, 0, 0, 0 }), actionsY(0.0f),
      captionFontSize(Theme::FONT_BODY),
      openRequested(false), shareRequested(false), authorClicked(false), bodyClicked(false), playRequested(false), likeChanged(false),
      voteRequested(-1), clickedLink(""),
      secondsSincePictureClick(10.0f), likePopSeconds(0.0f),
      heartScale(1.0f), countTick(1.0f), tickFromCount(0)
{
    likeButton.setIcon(Icons::HEART);
    likeButton.setTooltip("Like");
    commentButton.setIcon(Icons::COMMENT);
    commentButton.setTooltip("Comments");
    shareButton.setIcon(Icons::SEND);
    shareButton.setTooltip("Send in a chat");
    // P8: the bookmark on the right saves the post (filled while saved).
    saveButton = Button("", Button::ICON);
    saveButton.setIcon(Icons::BOOKMARK);
    saveButton.setTooltip("Save");
    saved = false;
    saveRequested = false;
    previousButton.setTooltip("Previous picture");
    nextButton.setTooltip("Next picture");
    avatar.setClickable(true);

    for (int i = 0; i < MAX_POLL_OPTIONS; i++)
    {
        pollButtons[i] = Button("", Button::SECONDARY);
    }
    for (int i = 0; i < RSVP_COUNT; i++)
    {
        rsvpButtons[i] = Button("", Button::CHIP);
    }
}

// ---------------------------------------------------------------------------
// Filling the card from a post
// ---------------------------------------------------------------------------

void PostCard::showPost(const Post& post, const std::string& name, const std::string& type,
                        const std::string& avatarImage, int comments, int viewer)
{
    // Keep the carousel page when the SAME post is shown again (refresh).
    if (post.getId() != postId)
    {
        currentPicture = 0;
    }

    postId = post.getId();
    authorId = post.getAuthorId();
    viewerId = viewer;
    authorName = name;
    accountType = type;
    avatar.setName(name);
    avatar.setImage(avatarImage);
    timeLabel = post.getCreatedAt().labelSince(Time::now());   // P7
    caption = post.getCaption();
    likeCount = post.getLikeCount();
    liked = post.isLikedBy(viewer);
    commentCount = comments;

    // Forget the previous body, then let the post describe its own body.
    kind = TEXT;
    title = "";
    place = "";
    pictures.clear();
    pollOptions.clear();
    pollVotes.clear();
    myVote = -1;
    eventWhen = "";
    eventStarted = false;
    profilePinned = post.isPinnedToProfile();   // P9 (not the notice pin)
    post.paint(*this);   // POLYMORPHISM: the post's own paint() calls the functions below

    if (currentPicture >= static_cast<int>(pictures.size()))
    {
        currentPicture = 0;
    }
}

int PostCard::getPostId() const { return postId; }

// The screen made a fresh card for the same post (after a like, for
// example): keep the animations that were running on the old one.
void PostCard::copyMotionFrom(const PostCard& older)
{
    if (older.postId != postId)
    {
        return;
    }
    heartScale = older.heartScale;
    countTick = older.countTick;
    tickFromCount = older.tickFromCount;
    likePopSeconds = older.likePopSeconds;
    burst = older.burst;
}
int PostCard::getAuthorId() const { return authorId; }
bool PostCard::isOpenItem() const { return kind == LOST_FOUND && !claimed; }
int PostCard::getViewerId() const { return viewerId; }

void PostCard::showPicture(const std::string& imageName)
{
    kind = PHOTO;
    pictures.clear();
    pictures.push_back(imageName);
}

// B1: a video shows as its thumbnail (a picture) with a play mark; the
// screen plays it when the picture is clicked (wasPlayRequested).
void PostCard::showVideo(const VideoClip& clip)
{
    kind = VIDEO;
    pictures.clear();
    pictures.push_back(clip.getThumbnailName());
    videoLength = clip.getDurationLabel();
}

void PostCard::showPictures(const DynamicArray<std::string>& imageNames)
{
    kind = CAROUSEL;
    pictures = imageNames;
}

void PostCard::showLargeText()
{
    kind = TEXT;
}

void PostCard::showPollOption(const std::string& text, int votes, bool isMyVote)
{
    kind = POLL;
    if (static_cast<int>(pollOptions.size()) < MAX_POLL_OPTIONS)
    {
        if (isMyVote)
        {
            myVote = static_cast<int>(pollOptions.size());
        }
        pollOptions.push_back(text);
        pollVotes.push_back(votes);
    }
}

void PostCard::showNotice(const std::string& noticeTitle)
{
    kind = NOTICE;
    title = noticeTitle;
}

void PostCard::showLostFound(const std::string& itemName, const std::string& where,
                             bool lost, bool isClaimed)
{
    kind = LOST_FOUND;
    title = itemName;
    place = where;
    lostItem = lost;
    claimed = isClaimed;
}

// X3: an event. myVote holds the viewer's answer (-1 = none).
void PostCard::showEvent(const std::string& eventTitle, const std::string& when, const std::string& venue,
                         int going, int maybe, int cannotGo, int myAnswer, bool started)
{
    kind = EVENT;
    title = eventTitle;
    place = venue;
    eventWhen = when;
    eventCounts[0] = going;
    eventCounts[1] = maybe;
    eventCounts[2] = cannotGo;
    myVote = myAnswer;
    eventStarted = started;
}

void PostCard::setShowCommentLink(bool show) { showCommentLink = show; }
void PostCard::setSaved(bool isSaved) { saved = isSaved; }
bool PostCard::wasSaveRequested() const { return saveRequested; }

bool PostCard::wasOpenRequested() const { return openRequested; }
bool PostCard::wasShareRequested() const { return shareRequested; }
bool PostCard::wasAuthorClicked() const { return authorClicked; }
bool PostCard::wasBodyClicked() const { return bodyClicked; }
bool PostCard::wasPlayRequested() const { return playRequested; }
bool PostCard::isVideo() const { return kind == VIDEO; }
Rectangle PostCard::getPictureArea() const { return pictureArea; }
bool PostCard::wasLikeChanged() const { return likeChanged; }
int PostCard::getVoteRequested() const { return voteRequested; }
std::string PostCard::getClickedLink() const { return clickedLink; }

int PostCard::getHoverCursor() const
{
    return MOUSE_CURSOR_DEFAULT;
}

// Shows the new like state at once; the screen then asks the PostManager
// to change the post itself (feature I1), and the next showPost() reads the
// real count back from the post.
void PostCard::toggleLike()
{
    // The like count slides from the old number to the new one.
    tickFromCount = likeCount;
    countTick.snapTo(0.0f);
    countTick.animateTo(1.0f, COUNT_TICK_SECONDS);

    liked = !liked;
    if (liked)
    {
        likeCount++;
        // Pop: start small and let a spring pull the heart past full size and back.
        heartScale.snapTo(0.6f);
        heartScale.springTo(1.0f, 600.0f, 14.0f);
    }
    else
    {
        likeCount--;
        heartScale.snapTo(0.85f);
        heartScale.springTo(1.0f);
    }
    likeChanged = true;
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

// Places the caption word by word (so #tags and @names can be clicked) and
// returns the height it needs. Words move to a new line when they do not fit.
float PostCard::layoutCaption(float x, float y, float width, int fontSize)
{
    captionWords.clear();
    captionWordAreas.clear();
    captionFontSize = fontSize;
    if (caption.empty())
    {
        return 0.0f;
    }

    float lineHeight = fontSize + 6.0f;
    float spaceWidth = Fonts::measureWidth(" ", fontSize);
    float cursorX = x;
    float cursorY = y;

    std::string word;
    for (std::size_t i = 0; i <= caption.size(); i++)
    {
        bool endOfWord = (i == caption.size() || caption[i] == ' ');
        if (!endOfWord)
        {
            word += caption[i];
            continue;
        }
        if (word.empty())
        {
            continue;
        }

        // Links are drawn in the link colour, in the same (regular) weight.
        float wordWidth = Fonts::measureWidth(word, fontSize);
        if (cursorX + wordWidth > x + width && cursorX > x)
        {
            cursorX = x;
            cursorY += lineHeight;
        }

        captionWords.push_back(word);
        captionWordAreas.push_back({ cursorX, cursorY, wordWidth, static_cast<float>(fontSize) + 2.0f });
        cursorX += wordWidth + spaceWidth;
        word.clear();
    }
    return cursorY + lineHeight - y;
}

float PostCard::layoutCard(float x, float y, float width)
{
    bounds = { x, y, width, 0.0f };
    float cursorY = y;

    // Header: avatar, author name and badge, time label.
    avatarArea = { x + 12.0f, y + 10.0f, 36.0f, 36.0f };
    avatar.setBounds(avatarArea);
    authorNameArea = { x + 56.0f, y + 10.0f, Fonts::measureWidth(authorName, Theme::FONT_BODY, true), 18.0f };
    cursorY += HEADER_HEIGHT;

    pictureArea = { 0, 0, 0, 0 };
    bodyArea = { 0, 0, 0, 0 };
    bool captionBelowActions = false;

    if (kind == PHOTO || kind == CAROUSEL || kind == VIDEO)
    {
        // A square picture across the full width.
        pictureArea = { x, cursorY, width, width };
        cursorY += width;
        if (kind == CAROUSEL)
        {
            float middleY = pictureArea.y + width / 2.0f - 16.0f;
            previousButton.setBounds({ x + 10.0f, middleY, 32.0f, 32.0f });
            nextButton.setBounds({ x + width - 42.0f, middleY, 32.0f, 32.0f });
            cursorY += 22.0f;   // the row of position dots
        }
        captionBelowActions = true;
    }
    else if (kind == TEXT)
    {
        // The text itself is the post: larger letters on a soft card.
        float textHeight = layoutCaption(x + 28.0f, cursorY + 16.0f, width - 56.0f, 17);
        bodyArea = { x + 12.0f, cursorY, width - 24.0f, textHeight + 32.0f };
        cursorY += bodyArea.height + 8.0f;
    }
    else if (kind == POLL)
    {
        DynamicArray<std::string> lines = Fonts::wrapText(caption, width - 32.0f, Theme::FONT_EMPHASIS, true);
        float questionHeight = lines.size() * 22.0f;
        bodyArea = { x + 16.0f, cursorY, width - 32.0f, questionHeight };
        cursorY += questionHeight + 10.0f;
        for (std::size_t i = 0; i < pollOptions.size(); i++)
        {
            pollButtons[i].setText(pollOptions[i]);
            pollButtons[i].setBounds({ x + 16.0f, cursorY, width - 32.0f, 40.0f });
            cursorY += 48.0f;
        }
        cursorY += 22.0f;   // "123 votes"
    }
    else if (kind == NOTICE)
    {
        // The body text uses the caption layout, so its #tags and @names
        // are links too (P6).
        DynamicArray<std::string> titleLines = Fonts::wrapText(title, width - 56.0f, 17, true);
        float textY = cursorY + 16.0f + 24.0f + 8.0f + titleLines.size() * 24.0f;
        float bodyHeight = layoutCaption(x + 28.0f, textY, width - 56.0f, Theme::FONT_BODY);
        float height = 16.0f + 24.0f + 8.0f + titleLines.size() * 24.0f + bodyHeight + 16.0f;
        bodyArea = { x + 12.0f, cursorY, width - 24.0f, height };
        cursorY += height + 8.0f;
    }
    else if (kind == EVENT)
    {
        // X3: chip, title, date and time, venue, then the three answers.
        DynamicArray<std::string> titleLines = Fonts::wrapText(title, width - 56.0f, 17, true);
        float height = 16.0f + 24.0f + 10.0f + titleLines.size() * 24.0f + 22.0f + 22.0f + 12.0f + 34.0f + 16.0f;
        bodyArea = { x + 12.0f, cursorY, width - 24.0f, height };
        const char* names[RSVP_COUNT] = { "Going", "Maybe", "Can't go" };
        float buttonWidth = (bodyArea.width - 32.0f - 2.0f * 8.0f) / RSVP_COUNT;
        for (int i = 0; i < RSVP_COUNT; i++)
        {
            rsvpButtons[i].setText(std::string(names[i]) + "  " + std::to_string(eventCounts[i]));
            rsvpButtons[i].setBounds({ bodyArea.x + 16.0f + i * (buttonWidth + 8.0f),
                                       bodyArea.y + height - 16.0f - 34.0f, buttonWidth, 34.0f });
        }
        cursorY += height + 8.0f;
        captionBelowActions = true;   // the details
    }
    else if (kind == LOST_FOUND)
    {
        float height = 16.0f + 26.0f + 10.0f + 24.0f + 20.0f + 16.0f;
        bodyArea = { x + 12.0f, cursorY, width - 24.0f, height };
        cursorY += height + 8.0f;
        captionBelowActions = true;
    }

    // Like and comment buttons.
    actionsY = cursorY;
    likeButton.setBounds({ x + 6.0f, cursorY + 2.0f, 40.0f, 40.0f });
    float likeCountWidth = Fonts::measureWidth(std::to_string(likeCount), Theme::FONT_BODY, true);
    commentButton.setBounds({ x + 6.0f + 40.0f + likeCountWidth + 16.0f, cursorY + 2.0f, 40.0f, 40.0f });
    float commentCountWidth = Fonts::measureWidth(std::to_string(commentCount), Theme::FONT_BODY, true);
    Rectangle commentBounds = commentButton.getBounds();
    shareButton.setBounds({ commentBounds.x + 40.0f + commentCountWidth + 12.0f, cursorY + 2.0f, 40.0f, 40.0f });
    saveButton.setBounds({ x + width - 46.0f, cursorY + 2.0f, 40.0f, 40.0f });
    cursorY += ACTIONS_HEIGHT;

    // Caption under the picture (photo, carousel, lost-and-found).
    if (captionBelowActions)
    {
        float captionHeight = layoutCaption(x + 16.0f, cursorY, width - 32.0f, Theme::FONT_BODY);
        if (captionHeight > 0.0f)
        {
            cursorY += captionHeight + 4.0f;
        }
    }

    // "View all N comments"
    commentLinkArea = { 0, 0, 0, 0 };
    if (showCommentLink && commentCount > 0)
    {
        std::string text = "View all " + std::to_string(commentCount) + " comments";
        commentLinkArea = { x + 16.0f, cursorY, Fonts::measureWidth(text, Theme::FONT_CAPTION + 1), 18.0f };
        cursorY += 22.0f;
    }

    cursorY += 10.0f;
    bounds.height = cursorY - y;
    return bounds.height;
}

// ---------------------------------------------------------------------------
// Input
// ---------------------------------------------------------------------------

void PostCard::update()
{
    Widget::update();
    openRequested = false;
    shareRequested = false;
    saveRequested = false;
    authorClicked = false;
    bodyClicked = false;
    playRequested = false;
    likeChanged = false;
    voteRequested = -1;
    clickedLink = "";

    float frameTime = GetFrameTime();
    secondsSincePictureClick += frameTime;
    if (likePopSeconds > 0.0f)
    {
        likePopSeconds -= frameTime;
    }
    heartScale.update(frameTime);
    countTick.update(frameTime);
    burst.update(frameTime);

    // Heart and comment buttons.
    likeButton.setSelected(liked);
    likeButton.update();
    if (likeButton.wasClicked())
    {
        toggleLike();
    }
    commentButton.update();
    if (commentButton.wasClicked())
    {
        openRequested = true;
    }
    shareButton.update();
    if (shareButton.wasClicked())
    {
        shareRequested = true;
    }
    saveButton.setSelected(saved);
    saveButton.setTooltip(saved ? "Saved - click to remove" : "Save");
    saveButton.update();
    if (saveButton.wasClicked())
    {
        saveRequested = true;
    }

    avatar.update();
    if (avatar.wasClicked())
    {
        authorClicked = true;
    }

    // Carousel arrows: the post pages through its own pictures (feature P3).
    int pictureCount = static_cast<int>(pictures.size());
    if (kind == CAROUSEL && pictureCount > 1)
    {
        previousButton.setEnabled(currentPicture > 0);
        nextButton.setEnabled(currentPicture < pictureCount - 1);
        previousButton.update();
        nextButton.update();
        if (previousButton.wasClicked())
        {
            currentPicture--;
        }
        if (nextButton.wasClicked())
        {
            currentPicture++;
        }
    }

    // X3: one answer per user; clicking another answer CHANGES it. The card
    // shows the change at once; the screen gives it to the event (through
    // PostManager::vote), which checks it. A started event takes no answers.
    if (kind == EVENT)
    {
        for (int i = 0; i < RSVP_COUNT; i++)
        {
            rsvpButtons[i].setEnabled(!eventStarted);
            rsvpButtons[i].setSelected(myVote == i);
            rsvpButtons[i].update();
            if (rsvpButtons[i].wasClicked() && !eventStarted && myVote != i)
            {
                if (myVote >= 0 && myVote < RSVP_COUNT)
                {
                    eventCounts[myVote]--;
                }
                eventCounts[i]++;
                myVote = i;
                voteRequested = i;
            }
        }
    }

    // Poll: one vote per user (feature P4). After voting the options are
    // locked and the results are shown.
    if (kind == POLL)
    {
        for (std::size_t i = 0; i < pollOptions.size(); i++)
        {
            pollButtons[i].setEnabled(myVote == -1);
            pollButtons[i].update();
            if (pollButtons[i].wasClicked() && myVote == -1)
            {
                // Shown at once; the screen submits the vote to the poll,
                // which checks it (one vote per user, P4).
                myVote = static_cast<int>(i);
                pollVotes[i]++;
                voteRequested = static_cast<int>(i);
            }
        }
    }

    // The remaining clickable parts are areas, not separate widgets.
    // "hovered" (from Widget) is only true when the card is really under the
    // mouse, which also respects scroll-view clipping.
    if (!hovered)
    {
        return;
    }
    Vector2 mouse = GetMousePosition();
    bool clickNow = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    if (CheckCollisionPointRec(mouse, authorNameArea))
    {
        requestCursor(MOUSE_CURSOR_POINTING_HAND);
        if (clickNow)
        {
            authorClicked = true;
        }
    }

    if (CheckCollisionPointRec(mouse, commentLinkArea))
    {
        requestCursor(MOUSE_CURSOR_POINTING_HAND);
        if (clickNow)
        {
            openRequested = true;
        }
    }

    // #tags and @names
    for (std::size_t i = 0; i < captionWords.size(); i++)
    {
        const std::string& word = captionWords[i];
        bool isLink = (word[0] == '#' || word[0] == '@');
        if (isLink && CheckCollisionPointRec(mouse, captionWordAreas[i]))
        {
            requestCursor(MOUSE_CURSOR_POINTING_HAND);
            if (clickNow)
            {
                // Remove punctuation at the end, e.g. "#exams," -> "#exams".
                std::string link = word;
                while (link.size() > 1 && !std::isalnum(static_cast<unsigned char>(link.back()))
                       && link.back() != '_')
                {
                    link.pop_back();
                }
                clickedLink = link;
            }
        }
    }

    // The main body of a notice card is clickable as a whole.
    if (kind == NOTICE && clickedLink.empty() && CheckCollisionPointRec(mouse, bodyArea))
    {
        requestCursor(MOUSE_CURSOR_POINTING_HAND);
        if (clickNow)
        {
            bodyClicked = true;
        }
    }

    // B1: one click on a video's picture plays it (so a double-click like
    // is done on the playing video instead, e.g. in Reels).
    if (kind == VIDEO && CheckCollisionPointRec(mouse, pictureArea))
    {
        requestCursor(MOUSE_CURSOR_POINTING_HAND);
        if (clickNow)
        {
            playRequested = true;
        }
    }
    // Double-click on the picture likes the post (it never un-likes it).
    else if (clickNow && CheckCollisionPointRec(mouse, pictureArea))
    {
        if (secondsSincePictureClick < DOUBLE_CLICK_SECONDS)
        {
            if (!liked)
            {
                toggleLike();
            }
            // The big heart and its burst appear whether or not it was liked before.
            likePopSeconds = BIG_HEART_SECONDS;
            Vector2 centre = { pictureArea.x + pictureArea.width / 2.0f, pictureArea.y + pictureArea.height / 2.0f };
            burst.start(centre, 60.0f);
            secondsSincePictureClick = 10.0f;
        }
        else
        {
            secondsSincePictureClick = 0.0f;
        }
    }
}

// ---------------------------------------------------------------------------
// Drawing
// ---------------------------------------------------------------------------

void PostCard::drawHeader() const
{
    const Theme& theme = Theme::current();
    avatar.draw();

    Fonts::drawText(authorName, authorNameArea.x, authorNameArea.y, Theme::FONT_BODY,
                    toRaylib(theme.getTextMain()), true);

    // Account badge (feature A3), e.g. "Faculty".
    if (!accountType.empty())
    {
        float badgeX = authorNameArea.x + authorNameArea.width + 8.0f;
        float badgeWidth = Fonts::measureWidth(accountType, 11, true) + 12.0f;
        Rectangle badge = { badgeX, authorNameArea.y + 1.0f, badgeWidth, 16.0f };
        drawRoundedRect(badge, 8.0f, toRaylib(theme.getPrimarySoft()));   // a soft grey chip in both themes
        Fonts::drawTextCentred(accountType, badge, 11, toRaylib(theme.getTextMuted()), true);
    }

    Fonts::drawText(timeLabel, authorNameArea.x, authorNameArea.y + 21.0f, Theme::FONT_META,
                    toRaylib(theme.getTextMuted()));
}

void PostCard::drawCaption() const
{
    const Theme& theme = Theme::current();
    for (std::size_t i = 0; i < captionWords.size(); i++)
    {
        const std::string& word = captionWords[i];
        bool isLink = (word[0] == '#' || word[0] == '@');
        Color colour = toRaylib(theme.getTextMain());
        if (isLink)
        {
            colour = toRaylib(theme.getLink());   // #tags and @names in the link blue
        }
        Fonts::drawText(word, captionWordAreas[i].x, captionWordAreas[i].y, captionFontSize, colour);
    }
}

void PostCard::drawBody() const
{
    const Theme& theme = Theme::current();

    if (kind == PHOTO || kind == CAROUSEL || kind == VIDEO)
    {
        std::string picture = "";
        if (!pictures.empty())
        {
            picture = pictures[currentPicture];
        }
        TextureCache::drawPicture(picture, pictureArea);
        if (kind == VIDEO)
        {
            UiDraw::videoMark(pictureArea, videoLength);
        }

        int pictureCount = static_cast<int>(pictures.size());
        if (kind == CAROUSEL && pictureCount > 1)
        {
            // "2/5" in the corner, arrows, and one dot per picture.
            std::string counter = std::to_string(currentPicture + 1) + "/" + std::to_string(pictureCount);
            Rectangle pill = { pictureArea.x + pictureArea.width - 52.0f, pictureArea.y + 12.0f, 40.0f, 22.0f };
            drawRoundedRect(pill, 11.0f, Color{ 0, 0, 0, 120 });
            Fonts::drawTextCentred(counter, pill, Theme::FONT_CAPTION, WHITE, true);

            // The arrow buttons are drawn as dark circles with white arrows, so
            // they stay visible on any picture (the buttons still do the clicking).
            const char* arrowText[2] = { "<", ">" };
            bool arrowShown[2] = { currentPicture > 0, currentPicture < pictureCount - 1 };
            for (int a = 0; a < 2; a++)
            {
                if (!arrowShown[a])
                {
                    continue;
                }
                Rectangle arrowArea = previousButton.getBounds();
                bool arrowHovered = previousButton.isHovered();
                if (a == 1)
                {
                    arrowArea = nextButton.getBounds();
                    arrowHovered = nextButton.isHovered();
                }
                unsigned char backing = 110;
                if (arrowHovered)
                {
                    backing = 170;
                }
                Vector2 middle = { arrowArea.x + arrowArea.width / 2.0f, arrowArea.y + arrowArea.height / 2.0f };
                DrawCircleV(middle, arrowArea.width / 2.0f, Color{ 0, 0, 0, backing });
                Fonts::drawTextCentred(arrowText[a], arrowArea, Theme::FONT_BODY, WHITE, true);
            }

            float dotsWidth = pictureCount * 12.0f;
            float dotX = pictureArea.x + (pictureArea.width - dotsWidth) / 2.0f + 6.0f;
            float dotY = pictureArea.y + pictureArea.height + 11.0f;
            for (int i = 0; i < pictureCount; i++)
            {
                Color dotColour = toRaylib(theme.getBorder());
                if (i == currentPicture)
                {
                    dotColour = toRaylib(theme.getPrimary());
                }
                DrawCircleV({ dotX + i * 12.0f, dotY }, 3.5f, dotColour);
            }
        }

        // The big heart after a double-click like: it grows in with a small
        // overshoot, stays, then fades out; the burst flies out around it.
        if (likePopSeconds > 0.0f)
        {
            float age = BIG_HEART_SECONDS - likePopSeconds;
            float grow = Easing::easeOutBack(age / BIG_HEART_GROW);
            float fade = 1.0f;
            if (likePopSeconds < 0.3f)
            {
                fade = likePopSeconds / 0.3f;
            }
            Vector2 centre = { pictureArea.x + pictureArea.width / 2.0f, pictureArea.y + pictureArea.height / 2.0f };
            // A soft shadow under the heart keeps it visible on light pictures.
            Icons::draw(Icons::HEART, { centre.x, centre.y + 3.0f }, 100.0f * grow, Color{ 0, 0, 0, static_cast<unsigned char>(60 * fade) }, true);
            Icons::draw(Icons::HEART, centre, 100.0f * grow, Color{ 255, 255, 255, static_cast<unsigned char>(240 * fade) }, true);
            burst.draw();   // on top, so the dots are never hidden by the heart
        }
    }
    else if (kind == TEXT)
    {
        UiDraw::card(bodyArea, static_cast<float>(Theme::RADIUS_CARD));
        drawCaption();
    }
    else if (kind == POLL)
    {
        DynamicArray<std::string> lines = Fonts::wrapText(caption, bodyArea.width, Theme::FONT_EMPHASIS, true);
        for (std::size_t i = 0; i < lines.size(); i++)
        {
            Fonts::drawText(lines[i], bodyArea.x, bodyArea.y + i * 22.0f, Theme::FONT_EMPHASIS,
                            toRaylib(theme.getTextMain()), true);
        }

        int totalVotes = 0;
        for (std::size_t i = 0; i < pollVotes.size(); i++)
        {
            totalVotes += pollVotes[i];
        }

        for (std::size_t i = 0; i < pollOptions.size(); i++)
        {
            if (myVote == -1)
            {
                pollButtons[i].draw();   // not voted yet: plain choices
                continue;
            }

            // Voted: a bar shows each option's share of the votes.
            Rectangle row = pollButtons[i].getBounds();
            float share = 0.0f;
            if (totalVotes > 0)
            {
                share = static_cast<float>(pollVotes[i]) / totalVotes;
            }
            drawRoundedRect(row, 10.0f, toRaylib(theme.getSurface()));
            drawRoundedRect({ row.x, row.y, row.width * share, row.height }, 10.0f, toRaylib(theme.getPrimarySoft()));
            drawRoundedOutline(row, 10.0f, 1.0f, toRaylib(theme.getBorder()));

            bool mine = (static_cast<int>(i) == myVote);
            float textX = row.x + 12.0f;
            if (mine)
            {
                Icons::draw(Icons::CHECK, { row.x + 20.0f, row.y + row.height / 2.0f }, 16.0f,
                            toRaylib(theme.getPrimary()));
                textX += 18.0f;
            }
            Fonts::drawText(pollOptions[i], textX, row.y + 12.0f, Theme::FONT_BODY,
                            toRaylib(theme.getTextMain()), mine);
            std::string percent = std::to_string(static_cast<int>(share * 100.0f + 0.5f)) + "%";
            Fonts::drawText(percent, row.x + row.width - 12.0f - Fonts::measureWidth(percent, Theme::FONT_BODY, true),
                            row.y + 12.0f, Theme::FONT_BODY, toRaylib(theme.getTextMain()), true);
        }

        float votesY = bodyArea.y + bodyArea.height + 10.0f + pollOptions.size() * 48.0f;
        Fonts::drawText(std::to_string(totalVotes) + " votes", bodyArea.x, votesY, Theme::FONT_CAPTION,
                        toRaylib(theme.getTextMuted()));
    }
    else if (kind == NOTICE)
    {
        // Notice: warm card with a coloured strip on the left (feature X2).
        drawRoundedRect(bodyArea, static_cast<float>(Theme::RADIUS_CARD), toRaylib(theme.getWarning(), 0.14f));
        DrawRectangleRec({ bodyArea.x, bodyArea.y + 6.0f, 4.0f, bodyArea.height - 12.0f }, toRaylib(theme.getWarning()));

        float x = bodyArea.x + 16.0f;
        float y = bodyArea.y + 16.0f;
        Icons::draw(Icons::MEGAPHONE, { x + 9.0f, y + 9.0f }, 18.0f, toRaylib(theme.getWarning()));
        Fonts::drawText("NOTICE", x + 26.0f, y + 2.0f, Theme::FONT_CAPTION, toRaylib(theme.getWarning()), true);
        Icons::draw(Icons::PIN, { bodyArea.x + bodyArea.width - 70.0f, y + 9.0f }, 14.0f, toRaylib(theme.getTextMuted()));
        Fonts::drawText("Pinned", bodyArea.x + bodyArea.width - 60.0f, y + 2.0f, Theme::FONT_CAPTION,
                        toRaylib(theme.getTextMuted()));
        y += 24.0f + 8.0f;

        DynamicArray<std::string> titleLines = Fonts::wrapText(title, bodyArea.width - 32.0f, 17, true);
        for (std::size_t i = 0; i < titleLines.size(); i++)
        {
            Fonts::drawText(titleLines[i], x, y, 17, toRaylib(theme.getTextMain()), true);
            y += 24.0f;
        }
        drawCaption();   // body text with clickable #tags and @names
    }
    else if (kind == EVENT)
    {
        // X3: an event card.
        UiDraw::card(bodyArea, static_cast<float>(Theme::RADIUS_CARD));
        float x = bodyArea.x + 16.0f;
        float y = bodyArea.y + 16.0f;
        std::string chipText = "EVENT";
        if (eventStarted)
        {
            chipText = "EVENT - STARTED";
        }
        float chipWidth = Fonts::measureWidth(chipText, Theme::FONT_CAPTION, true) + 34.0f;
        Rectangle chip = { x, y, chipWidth, 24.0f };
        drawRoundedRect(chip, 12.0f, toRaylib(theme.getPrimary()));
        Icons::draw(Icons::CALENDAR, { chip.x + 13.0f, chip.y + 12.0f }, 13.0f, toRaylib(theme.getOnPrimary()));
        Fonts::drawText(chipText, chip.x + 24.0f, chip.y + 5.0f, Theme::FONT_CAPTION, toRaylib(theme.getOnPrimary()), true);
        y += 24.0f + 10.0f;
        DynamicArray<std::string> titleLines = Fonts::wrapText(title, bodyArea.width - 32.0f, 17, true);
        for (std::size_t i = 0; i < titleLines.size(); i++)
        {
            Fonts::drawText(titleLines[i], x, y, 17, toRaylib(theme.getTextMain()), true);
            y += 24.0f;
        }
        Icons::draw(Icons::CALENDAR, { x + 7.0f, y + 8.0f }, 13.0f, toRaylib(theme.getTextMuted()));
        Fonts::drawText(eventWhen, x + 18.0f, y, Theme::FONT_CAPTION + 1, toRaylib(theme.getTextMain()));
        y += 22.0f;
        Icons::draw(Icons::PIN, { x + 7.0f, y + 8.0f }, 13.0f, toRaylib(theme.getTextMuted()));
        Fonts::drawText(place, x + 18.0f, y, Theme::FONT_CAPTION + 1, toRaylib(theme.getTextMuted()));
        for (int i = 0; i < RSVP_COUNT; i++)
        {
            rsvpButtons[i].draw();
        }
    }
    else if (kind == LOST_FOUND)
    {
        // Lost-and-found item (feature X4): kind, status, item and place.
        UiDraw::card(bodyArea, static_cast<float>(Theme::RADIUS_CARD));
        float x = bodyArea.x + 16.0f;
        float y = bodyArea.y + 16.0f;

        Color kindColour = toRaylib(theme.getDanger());
        std::string kindText = "LOST";
        if (!lostItem)
        {
            kindColour = toRaylib(theme.getSuccess());
            kindText = "FOUND";
        }
        float kindWidth = Fonts::measureWidth(kindText, Theme::FONT_CAPTION, true) + 16.0f;
        Rectangle kindChip = { x, y, kindWidth, 24.0f };
        drawRoundedRect(kindChip, 12.0f, kindColour);
        // Background colour = black text on dark, white text on light: readable on pink or green.
        Fonts::drawTextCentred(kindText, kindChip, Theme::FONT_CAPTION, toRaylib(theme.getBackground()), true);

        std::string status = "Open";
        Color statusColour = toRaylib(theme.getWarning());
        if (claimed)
        {
            status = "Claimed";
            statusColour = toRaylib(theme.getSuccess());
        }
        float statusWidth = Fonts::measureWidth(status, Theme::FONT_CAPTION, true) + 16.0f;
        Rectangle statusChip = { x + kindWidth + 8.0f, y, statusWidth, 24.0f };
        drawRoundedOutline(statusChip, 12.0f, 1.5f, statusColour);
        Fonts::drawTextCentred(status, statusChip, Theme::FONT_CAPTION, statusColour, true);
        y += 26.0f + 10.0f;

        Fonts::drawText(title, x, y, 17, toRaylib(theme.getTextMain()), true);
        y += 24.0f;
        Icons::draw(Icons::PIN, { x + 6.0f, y + 8.0f }, 13.0f, toRaylib(theme.getTextMuted()));
        Fonts::drawText(place, x + 16.0f, y, Theme::FONT_CAPTION + 1, toRaylib(theme.getTextMuted()));
    }
}

// The like heart: outline when not liked, solid pink when liked, scaled by
// the pop animation (and a little smaller while the mouse is held on it).
void PostCard::drawHeart() const
{
    const Theme& theme = Theme::current();
    Rectangle area = likeButton.getBounds();
    Vector2 centre = { area.x + area.width / 2.0f, area.y + area.height / 2.0f };

    if (likeButton.isHovered())
    {
        DrawCircleV(centre, area.width / 2.0f, toRaylib(theme.getPrimarySoft()));
    }
    float scale = heartScale.get();
    if (likeButton.isPressed())
    {
        scale *= 0.9f;
    }
    Color colour = toRaylib(theme.getTextMain());
    if (liked)
    {
        colour = toRaylib(theme.getLike());
    }
    Icons::draw(Icons::HEART, centre, HEART_ICON_SIZE * scale, colour, liked);
}

// The like count. Right after a change, the old number slides up and fades
// out while the new one slides in from below.
void PostCard::drawLikeCount(float x, float y) const
{
    const Theme& theme = Theme::current();
    Color colour = toRaylib(theme.getTextMain());
    float t = countTick.get();
    if (t >= 1.0f || tickFromCount == likeCount)
    {
        Fonts::drawText(std::to_string(likeCount), x, y, Theme::FONT_BODY, colour, true);
        return;
    }
    // Going up: numbers move upwards; going down: downwards.
    float direction = 1.0f;
    if (likeCount < tickFromCount)
    {
        direction = -1.0f;
    }
    float distance = 10.0f;
    Fonts::drawText(std::to_string(tickFromCount), x, y - direction * distance * t, Theme::FONT_BODY,
                    UiDraw::fade(colour, 1.0f - t), true);
    Fonts::drawText(std::to_string(likeCount), x, y + direction * distance * (1.0f - t), Theme::FONT_BODY,
                    UiDraw::fade(colour, t), true);
}

void PostCard::draw() const
{
    const Theme& theme = Theme::current();

    // Instagram-style feed: posts sit straight on the page, separated by a hairline.
    DrawRectangleRec(bounds, toRaylib(theme.getBackground()));
    UiDraw::hairline(bounds.x, bounds.y + bounds.height - 1.0f, bounds.width);

    drawHeader();
    drawBody();

    // Like and comment counts next to their buttons.
    drawHeart();
    float countY = actionsY + (ACTIONS_HEIGHT - Theme::FONT_BODY) / 2.0f;
    Rectangle likeArea = likeButton.getBounds();
    drawLikeCount(likeArea.x + likeArea.width, countY);
    commentButton.draw();
    Rectangle commentArea = commentButton.getBounds();
    Fonts::drawText(std::to_string(commentCount), commentArea.x + commentArea.width, countY, Theme::FONT_BODY,
                    toRaylib(theme.getTextMain()), true);
    shareButton.draw();
    saveButton.draw();

    if (kind == PHOTO || kind == CAROUSEL || kind == VIDEO || kind == LOST_FOUND || kind == EVENT)
    {
        drawCaption();
    }

    if (commentLinkArea.width > 0.0f)
    {
        std::string text = "View all " + std::to_string(commentCount) + " comments";
        Fonts::drawText(text, commentLinkArea.x, commentLinkArea.y, Theme::FONT_CAPTION + 1,
                        toRaylib(theme.getTextMuted()));
    }
}

// ---------------------------------------------------------------------------
// Grid tile
// ---------------------------------------------------------------------------

void PostCard::drawTile(Rectangle tile, const PostCard& post, bool hovered)
{
    const Theme& theme = Theme::current();
    float padding = 10.0f;

    if (post.kind == PHOTO || post.kind == CAROUSEL || post.kind == VIDEO)
    {
        std::string picture = "";
        if (!post.pictures.empty())
        {
            picture = post.pictures[0];
        }
        TextureCache::drawPicture(picture, tile);
        if (post.kind == VIDEO)
        {
            UiDraw::videoMark(tile, "");   // just the play mark: tiles are small
        }
        if (post.kind == CAROUSEL)
        {
            // Two small squares in the corner mean "several pictures".
            Color mark = { 255, 255, 255, 230 };
            DrawRectangleLinesEx({ tile.x + tile.width - 24.0f, tile.y + 8.0f, 12.0f, 12.0f }, 2.0f, mark);
            DrawRectangleLinesEx({ tile.x + tile.width - 20.0f, tile.y + 12.0f, 12.0f, 12.0f }, 2.0f, mark);
        }
    }
    else
    {
        // Text-based posts: a soft square with a label and a few words.
        DrawRectangleRec(tile, toRaylib(theme.getPrimarySoft()));
        std::string label = "TEXT";
        std::string text = post.caption;
        if (post.kind == POLL)
        {
            label = "POLL";
        }
        else if (post.kind == NOTICE)
        {
            label = "NOTICE";
            text = post.title;
        }
        else if (post.kind == LOST_FOUND)
        {
            label = "LOST & FOUND";
            text = post.title;
        }
        else if (post.kind == EVENT)
        {
            label = "EVENT";
            text = post.title + " - " + post.eventWhen;
        }
        Fonts::drawText(label, tile.x + padding, tile.y + padding, 11, toRaylib(theme.getTextMuted()), true);
        DynamicArray<std::string> lines = Fonts::wrapText(text, tile.width - padding * 2.0f, Theme::FONT_CAPTION + 1);
        for (std::size_t i = 0; i < lines.size() && i < 4; i++)
        {
            Fonts::drawText(lines[i], tile.x + padding, tile.y + padding + 20.0f + i * 18.0f,
                            Theme::FONT_CAPTION + 1, toRaylib(theme.getTextMain()));
        }
    }

    // P9: a pinned post has a small pin badge in the bottom-right corner
    // (the other corners hold the kind label and the carousel mark).
    if (post.profilePinned)
    {
        Rectangle badge = { tile.x + tile.width - 30.0f, tile.y + tile.height - 30.0f, 24.0f, 24.0f };
        drawRoundedRect(badge, 12.0f, toRaylib(theme.getPrimary()));
        Icons::draw(Icons::PIN, { badge.x + 12.0f, badge.y + 12.0f }, 13.0f, toRaylib(theme.getOnPrimary()));
    }

    // A soft layer while the mouse is over the tile, in the text colour so
    // it shows on both themes (light on dark, dark on light).
    if (hovered)
    {
        DrawRectangleRec(tile, toRaylib(theme.getTextMain(), 0.12f));
    }
}

void PostCard::drawThumb(Rectangle square, const PostCard& post)
{
    const Theme& theme = Theme::current();
    float radius = 8.0f;

    if ((post.kind == PHOTO || post.kind == CAROUSEL || post.kind == VIDEO) && !post.pictures.empty())
    {
        TextureCache::drawPicture(post.pictures[0], square);
        if (post.kind == VIDEO)
        {
            UiDraw::playButton({ square.x + square.width / 2.0f, square.y + square.height / 2.0f }, square.width * 0.2f);
        }
        return;
    }

    // Which icon stands for this kind of post.
    Icons::Type icon = Icons::COMMENT;   // a text post
    if (post.kind == POLL)
    {
        icon = Icons::CHECK;
    }
    else if (post.kind == NOTICE)
    {
        icon = Icons::MEGAPHONE;
    }
    else if (post.kind == LOST_FOUND)
    {
        icon = Icons::PIN;
    }
    else if (post.kind == EVENT)
    {
        icon = Icons::CALENDAR;
    }
    drawRoundedRect(square, radius, toRaylib(theme.getPrimarySoft()));
    Vector2 centre = { square.x + square.width / 2.0f, square.y + square.height / 2.0f };
    Icons::draw(icon, centre, square.width * 0.45f, toRaylib(theme.getTextMuted()));
}