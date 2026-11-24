#include "ui/widgets/PostCard.h"

#include <cctype>

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"

static const float HEADER_HEIGHT = 56.0f;
static const float ACTIONS_HEIGHT = 44.0f;
static const float DOUBLE_CLICK_SECONDS = 0.35f;

PostCard::PostCard()
    : Widget(),
      kind(PHOTO), authorName(""), accountType(""), timeLabel(""), ageMinutes(0),
      caption(""), title(""), place(""), status("Open"), lostOrFound("Lost"),
      likeCount(0), liked(false), commentCount(0),
      pictureCount(1), pictureSeed(0), currentPicture(0),
      myVote(-1), showCommentLink(true),
      likeButton("", Button::ICON),
      commentButton("", Button::ICON),
      previousButton("<", Button::CHIP),
      nextButton(">", Button::CHIP),
      avatarArea({ 0, 0, 0, 0 }), authorNameArea({ 0, 0, 0, 0 }), pictureArea({ 0, 0, 0, 0 }),
      bodyArea({ 0, 0, 0, 0 }), commentLinkArea({ 0, 0, 0, 0 }), actionsY(0.0f),
      captionFontSize(Theme::FONT_BODY),
      openRequested(false), authorClicked(false), bodyClicked(false), likeChanged(false), clickedLink(""),
      secondsSincePictureClick(10.0f), likePopSeconds(0.0f)
{
    likeButton.setIcon(Icons::HEART);
    likeButton.setTooltip("Like");
    commentButton.setIcon(Icons::COMMENT);
    commentButton.setTooltip("Comments");
    previousButton.setTooltip("Previous picture");
    nextButton.setTooltip("Next picture");
    avatar.setClickable(true);

    for (int i = 0; i < MAX_POLL_OPTIONS; i++)
    {
        pollButtons[i] = Button("", Button::SECONDARY);
    }
}

// ---------------------------------------------------------------------------
// Content setters and getters
// ---------------------------------------------------------------------------

void PostCard::setKind(Kind newKind) { kind = newKind; }
PostCard::Kind PostCard::getKind() const { return kind; }

void PostCard::setAuthor(const std::string& name, const std::string& type)
{
    authorName = name;
    accountType = type;
    avatar.setName(name);
}

std::string PostCard::getAuthorName() const { return authorName; }
std::string PostCard::getAccountType() const { return accountType; }
void PostCard::setTimeLabel(const std::string& label) { timeLabel = label; }
void PostCard::setAgeMinutes(int minutes) { ageMinutes = minutes; }
int PostCard::getAgeMinutes() const { return ageMinutes; }
void PostCard::setCaption(const std::string& text) { caption = text; }
std::string PostCard::getCaption() const { return caption; }
void PostCard::setTitle(const std::string& text) { title = text; }
std::string PostCard::getTitle() const { return title; }
void PostCard::setPlace(const std::string& text) { place = text; }
void PostCard::setStatus(const std::string& text) { status = text; }
void PostCard::setLostOrFound(const std::string& text) { lostOrFound = text; }

void PostCard::setLikes(int count, bool likedByMe)
{
    likeCount = count;
    liked = likedByMe;
}

int PostCard::getLikeCount() const { return likeCount; }
bool PostCard::isLiked() const { return liked; }
void PostCard::setCommentCount(int count) { commentCount = count; }
int PostCard::getCommentCount() const { return commentCount; }

void PostCard::setPictures(int count, int firstPictureSeed)
{
    // A carousel holds at most five pictures (feature P3).
    if (count < 1)
    {
        count = 1;
    }
    if (count > MAX_PICTURES)
    {
        count = MAX_PICTURES;
    }
    pictureCount = count;
    pictureSeed = firstPictureSeed;
    currentPicture = 0;
}

int PostCard::getPictureCount() const { return pictureCount; }
int PostCard::getPictureSeed() const { return pictureSeed; }

void PostCard::addPollOption(const std::string& text, int votes)
{
    // A poll has two to four options (feature P4).
    if (static_cast<int>(pollOptions.size()) < MAX_POLL_OPTIONS)
    {
        pollOptions.push_back(text);
        pollVotes.push_back(votes);
    }
}

void PostCard::setShowCommentLink(bool show) { showCommentLink = show; }

bool PostCard::wasOpenRequested() const { return openRequested; }
bool PostCard::wasAuthorClicked() const { return authorClicked; }
bool PostCard::wasBodyClicked() const { return bodyClicked; }
bool PostCard::wasLikeChanged() const { return likeChanged; }
std::string PostCard::getClickedLink() const { return clickedLink; }

int PostCard::getHoverCursor() const
{
    return MOUSE_CURSOR_DEFAULT;
}

// One method changes the like state AND the count together, so the two can
// never disagree (feature I1 - in Stage 3 this moves into the Post class).
void PostCard::toggleLike()
{
    liked = !liked;
    if (liked)
    {
        likeCount++;
        likePopSeconds = 0.35f;
    }
    else
    {
        likeCount--;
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

        // Links are drawn in bold, so measure them the same way.
        bool isLink = (word[0] == '#' || word[0] == '@');
        float wordWidth = Fonts::measureWidth(word, fontSize, isLink);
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

    if (kind == PHOTO || kind == CAROUSEL)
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
        std::vector<std::string> lines = Fonts::wrapText(caption, width - 32.0f, Theme::FONT_EMPHASIS, true);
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
        std::vector<std::string> titleLines = Fonts::wrapText(title, width - 56.0f, 17, true);
        std::vector<std::string> bodyLines = Fonts::wrapText(caption, width - 56.0f, Theme::FONT_BODY);
        float height = 16.0f + 24.0f + 8.0f + titleLines.size() * 24.0f + bodyLines.size() * 21.0f + 16.0f;
        bodyArea = { x + 12.0f, cursorY, width - 24.0f, height };
        cursorY += height + 8.0f;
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
    authorClicked = false;
    bodyClicked = false;
    likeChanged = false;
    clickedLink = "";

    float frameTime = GetFrameTime();
    secondsSincePictureClick += frameTime;
    if (likePopSeconds > 0.0f)
    {
        likePopSeconds -= frameTime;
    }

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

    avatar.update();
    if (avatar.wasClicked())
    {
        authorClicked = true;
    }

    // Carousel arrows: the post pages through its own pictures (feature P3).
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
                myVote = static_cast<int>(i);
                pollVotes[i]++;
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
    if (kind == NOTICE && CheckCollisionPointRec(mouse, bodyArea))
    {
        requestCursor(MOUSE_CURSOR_POINTING_HAND);
        if (clickNow)
        {
            bodyClicked = true;
        }
    }

    // Double-click on the picture likes the post (it never un-likes it).
    if (clickNow && CheckCollisionPointRec(mouse, pictureArea))
    {
        if (secondsSincePictureClick < DOUBLE_CLICK_SECONDS)
        {
            if (!liked)
            {
                toggleLike();
            }
            else
            {
                likePopSeconds = 0.35f;
            }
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
        drawRoundedRect(badge, 8.0f, toRaylib(theme.getPrimarySoft()));
        Fonts::drawTextCentred(accountType, badge, 11, toRaylib(theme.getPrimary()), true);
    }

    Fonts::drawText(timeLabel, authorNameArea.x, authorNameArea.y + 21.0f, Theme::FONT_CAPTION,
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
            colour = toRaylib(theme.getPrimary());
        }
        Fonts::drawText(word, captionWordAreas[i].x, captionWordAreas[i].y, captionFontSize, colour, isLink);
    }
}

void PostCard::drawBody() const
{
    const Theme& theme = Theme::current();

    if (kind == PHOTO || kind == CAROUSEL)
    {
        drawPicture(pictureArea, pictureSeed + currentPicture, FILTER_NONE, 0.0f);

        if (kind == CAROUSEL && pictureCount > 1)
        {
            // "2/5" in the corner, arrows, and one dot per picture.
            std::string counter = std::to_string(currentPicture + 1) + "/" + std::to_string(pictureCount);
            Rectangle pill = { pictureArea.x + pictureArea.width - 52.0f, pictureArea.y + 12.0f, 40.0f, 22.0f };
            drawRoundedRect(pill, 11.0f, Color{ 0, 0, 0, 120 });
            Fonts::drawTextCentred(counter, pill, Theme::FONT_CAPTION, WHITE, true);

            if (currentPicture > 0)
            {
                previousButton.draw();
            }
            if (currentPicture < pictureCount - 1)
            {
                nextButton.draw();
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

        // The heart that pops up after a double-click like.
        if (likePopSeconds > 0.0f)
        {
            float progress = likePopSeconds / 0.35f;
            Vector2 centre = { pictureArea.x + pictureArea.width / 2.0f, pictureArea.y + pictureArea.height / 2.0f };
            Icons::draw(Icons::HEART, centre, 90.0f + 30.0f * (1.0f - progress),
                        Color{ 255, 255, 255, static_cast<unsigned char>(230 * progress) }, true);
        }
    }
    else if (kind == TEXT)
    {
        drawRoundedRect(bodyArea, static_cast<float>(Theme::RADIUS_CARD), toRaylib(theme.getPrimarySoft()));
        drawCaption();
    }
    else if (kind == POLL)
    {
        std::vector<std::string> lines = Fonts::wrapText(caption, bodyArea.width, Theme::FONT_EMPHASIS, true);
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

        std::vector<std::string> titleLines = Fonts::wrapText(title, bodyArea.width - 32.0f, 17, true);
        for (std::size_t i = 0; i < titleLines.size(); i++)
        {
            Fonts::drawText(titleLines[i], x, y, 17, toRaylib(theme.getTextMain()), true);
            y += 24.0f;
        }
        std::vector<std::string> bodyLines = Fonts::wrapText(caption, bodyArea.width - 32.0f, Theme::FONT_BODY);
        for (std::size_t i = 0; i < bodyLines.size(); i++)
        {
            Fonts::drawText(bodyLines[i], x, y, Theme::FONT_BODY, toRaylib(theme.getTextMuted()));
            y += 21.0f;
        }
    }
    else if (kind == LOST_FOUND)
    {
        // Lost-and-found item (feature X4): kind, status, item and place.
        drawRoundedRect(bodyArea, static_cast<float>(Theme::RADIUS_CARD), toRaylib(theme.getSurface()));
        drawRoundedOutline(bodyArea, static_cast<float>(Theme::RADIUS_CARD), 1.0f, toRaylib(theme.getBorder()));
        float x = bodyArea.x + 16.0f;
        float y = bodyArea.y + 16.0f;

        Color kindColour = toRaylib(theme.getDanger());
        if (lostOrFound == "Found")
        {
            kindColour = toRaylib(theme.getSuccess());
        }
        std::string kindText = "LOST";
        if (lostOrFound == "Found")
        {
            kindText = "FOUND";
        }
        float kindWidth = Fonts::measureWidth(kindText, Theme::FONT_CAPTION, true) + 16.0f;
        Rectangle kindChip = { x, y, kindWidth, 24.0f };
        drawRoundedRect(kindChip, 12.0f, kindColour);
        Fonts::drawTextCentred(kindText, kindChip, Theme::FONT_CAPTION, toRaylib(theme.getSurface()), true);

        Color statusColour = toRaylib(theme.getWarning());
        if (status == "Claimed")
        {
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

void PostCard::draw() const
{
    const Theme& theme = Theme::current();
    DrawRectangleRec(bounds, toRaylib(theme.getSurface()));

    drawHeader();
    drawBody();

    // Like and comment counts next to their buttons.
    likeButton.draw();
    float countY = actionsY + (ACTIONS_HEIGHT - Theme::FONT_BODY) / 2.0f;
    Rectangle likeArea = likeButton.getBounds();
    Fonts::drawText(std::to_string(likeCount), likeArea.x + likeArea.width, countY, Theme::FONT_BODY,
                    toRaylib(theme.getTextMain()), true);
    commentButton.draw();
    Rectangle commentArea = commentButton.getBounds();
    Fonts::drawText(std::to_string(commentCount), commentArea.x + commentArea.width, countY, Theme::FONT_BODY,
                    toRaylib(theme.getTextMain()), true);

    if (kind == PHOTO || kind == CAROUSEL || kind == LOST_FOUND)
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
// Picture placeholder
// ---------------------------------------------------------------------------

// Applies a filter to one colour (preview only; the real pixel filters are
// functor classes in Stage 3, feature C4).
static Color applyFilter(Color colour, PostCard::Filter filter, float strength)
{
    float r = colour.r;
    float g = colour.g;
    float b = colour.b;

    if (filter == PostCard::FILTER_GRAYSCALE)
    {
        float grey = 0.3f * r + 0.59f * g + 0.11f * b;   // how bright the colour looks
        r = r + (grey - r) * strength;
        g = g + (grey - g) * strength;
        b = b + (grey - b) * strength;
    }
    else if (filter == PostCard::FILTER_BRIGHTNESS)
    {
        r = r + (255.0f - r) * 0.5f * strength;
        g = g + (255.0f - g) * 0.5f * strength;
        b = b + (255.0f - b) * 0.5f * strength;
    }
    else if (filter == PostCard::FILTER_CONTRAST)
    {
        float factor = 1.0f + strength;
        r = 128.0f + (r - 128.0f) * factor;
        g = 128.0f + (g - 128.0f) * factor;
        b = 128.0f + (b - 128.0f) * factor;
    }

    // Keep every value between 0 and 255.
    if (r < 0.0f) { r = 0.0f; }
    if (g < 0.0f) { g = 0.0f; }
    if (b < 0.0f) { b = 0.0f; }
    if (r > 255.0f) { r = 255.0f; }
    if (g > 255.0f) { g = 255.0f; }
    if (b > 255.0f) { b = 255.0f; }

    Color result = { static_cast<unsigned char>(r), static_cast<unsigned char>(g),
                     static_cast<unsigned char>(b), colour.a };
    return result;
}

void PostCard::drawPicture(Rectangle area, int seed, Filter filter, float strength)
{
    // Five small "scenes": sky top, sky bottom, sun, two hills.
    // The seed chooses one, so the same post always shows the same picture.
    Color palettes[5][5] = {
        { { 242, 177, 121, 255 }, { 247, 220, 180, 255 }, { 255, 240, 200, 255 }, { 44, 95, 70, 255 },   { 30, 70, 52, 255 } },
        { { 150, 196, 230, 255 }, { 220, 236, 245, 255 }, { 255, 255, 240, 255 }, { 70, 130, 90, 255 },  { 40, 95, 65, 255 } },
        { { 35, 45, 80, 255 },    { 80, 90, 130, 255 },   { 230, 230, 210, 255 }, { 25, 40, 45, 255 },   { 15, 28, 32, 255 } },
        { { 196, 224, 190, 255 }, { 238, 244, 226, 255 }, { 255, 250, 220, 255 }, { 88, 140, 90, 255 },  { 60, 110, 70, 255 } },
        { { 236, 214, 170, 255 }, { 246, 236, 210, 255 }, { 255, 245, 215, 255 }, { 150, 110, 70, 255 }, { 110, 80, 50, 255 } }
    };
    int index = seed % 5;
    if (index < 0)
    {
        index = -index;
    }

    Color skyTop = applyFilter(palettes[index][0], filter, strength);
    Color skyBottom = applyFilter(palettes[index][1], filter, strength);
    Color sun = applyFilter(palettes[index][2], filter, strength);
    Color hillBack = applyFilter(palettes[index][3], filter, strength);
    Color hillFront = applyFilter(palettes[index][4], filter, strength);

    float x = area.x;
    float y = area.y;
    float w = area.width;
    float h = area.height;

    DrawRectangleGradientV(static_cast<int>(x), static_cast<int>(y), static_cast<int>(w),
                           static_cast<int>(h), skyTop, skyBottom);
    DrawCircleV({ x + w * 0.72f, y + h * 0.30f }, w * 0.09f, sun);

    // Triangles are given as top, bottom-left, bottom-right (raylib wants
    // counter-clockwise order).
    DrawTriangle({ x + w * 0.30f, y + h * 0.52f }, { x, y + h }, { x + w * 0.72f, y + h }, hillBack);
    DrawTriangle({ x + w * 0.80f, y + h * 0.60f }, { x + w * 0.36f, y + h }, { x + w, y + h }, hillFront);

    // A simple campus building with windows.
    Color building = hillFront;
    DrawRectangleRec({ x + w * 0.12f, y + h * 0.64f, w * 0.18f, h * 0.36f }, building);
    for (int row = 0; row < 3; row++)
    {
        for (int col = 0; col < 2; col++)
        {
            DrawRectangleRec({ x + w * (0.145f + col * 0.07f), y + h * (0.69f + row * 0.09f), w * 0.04f, h * 0.045f }, sun);
        }
    }

    // Blur preview: a soft haze over the picture.
    if (filter == FILTER_BLUR)
    {
        DrawRectangleRec(area, Color{ 255, 255, 255, static_cast<unsigned char>(110 * strength) });
    }
}

void PostCard::drawTile(Rectangle tile, const PostCard& post, bool hovered)
{
    const Theme& theme = Theme::current();
    float padding = 10.0f;

    if (post.kind == PHOTO || post.kind == CAROUSEL)
    {
        drawPicture(tile, post.pictureSeed, FILTER_NONE, 0.0f);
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
        Fonts::drawText(label, tile.x + padding, tile.y + padding, 11, toRaylib(theme.getPrimary()), true);
        std::vector<std::string> lines = Fonts::wrapText(text, tile.width - padding * 2.0f, Theme::FONT_CAPTION + 1);
        for (std::size_t i = 0; i < lines.size() && i < 4; i++)
        {
            Fonts::drawText(lines[i], tile.x + padding, tile.y + padding + 20.0f + i * 18.0f,
                            Theme::FONT_CAPTION + 1, toRaylib(theme.getTextMain()));
        }
    }

    // A light layer while the mouse is over the tile.
    if (hovered)
    {
        DrawRectangleRec(tile, Color{ 255, 255, 255, 60 });
    }
}
