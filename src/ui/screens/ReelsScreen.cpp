#include "ui/screens/ReelsScreen.h"

#include "core/Theme.h"
#include "models/Post.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SharePostScreen.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"

static const float ACTION_SIZE = 44.0f;          // the round buttons on the right
static const float WHEEL_COOLDOWN = 0.35f;       // seconds before the wheel moves again
static const float DOUBLE_CLICK_SECONDS = 0.35f;
static const float BIG_HEART_SECONDS = 0.8f;

ReelsScreen::ReelsScreen(ScreenManager& screenManager, int startPostId)
    : Screen(screenManager),
      current(0),
      shownPostId(-1),
      videoProblem(false),
      authorButton("", Button::TEXT),
      likeButton("", Button::ICON),
      commentButton("", Button::ICON),
      shareButton("", Button::ICON),
      upButton("", Button::ICON),
      downButton("", Button::ICON),
      likeCount(0),
      liked(false),
      commentCount(0),
      wheelCooldown(0.0f),
      secondsSinceClick(10.0f),
      bigHeartSeconds(0.0f)
{
    player.setLooping(true);   // reels start again by themselves
    likeButton.setTooltip("Like");
    commentButton.setTooltip("Comments");
    shareButton.setTooltip("Send in a chat");
    upButton.setTooltip("Previous reel (Up arrow)");
    downButton.setTooltip("Next reel (Down arrow)");

    reloadList();
    for (std::size_t i = 0; i < reelIds.size(); i++)
    {
        if (reelIds[i] == startPostId)
        {
            current = i;
        }
    }
    if (!reelIds.empty())
    {
        showReel(current);
    }
}

std::string ReelsScreen::getTitle() const
{
    return "Reels";
}

// Back from a post's comments or a share: the list may have changed.
void ReelsScreen::onShow()
{
    int keep = shownPostId;
    reloadList();
    current = 0;
    for (std::size_t i = 0; i < reelIds.size(); i++)
    {
        if (reelIds[i] == keep)
        {
            current = i;
        }
    }
}

void ReelsScreen::reloadList()
{
    AppServices& app = services();
    DynamicArray<Post*> reels = app.posts.getReels(app.me());
    reelIds.clear();
    for (std::size_t i = 0; i < reels.size(); i++)
    {
        reelIds.push_back(reels[i]->getId());
    }
}

// The current reel still exists and this viewer may still see it.
bool ReelsScreen::currentIsAvailable() const
{
    if (current >= reelIds.size())
    {
        return false;
    }
    AppServices& app = services();
    Post* post = app.posts.findPost(reelIds[current]);
    return post != nullptr && post->getVideo() != nullptr && app.visibility.showsInDiscovery(app.me(), *post);
}

// Loads reel number "index" into the (one) player and starts it.
void ReelsScreen::showReel(std::size_t index)
{
    if (index >= reelIds.size())
    {
        return;
    }
    current = index;
    AppServices& app = services();
    Post* post = app.posts.findPost(reelIds[index]);
    shownPostId = reelIds[index];
    videoProblem = false;
    bigHeartSeconds = 0.0f;
    if (post == nullptr || post->getVideo() == nullptr ||
        !player.load(app.images.getFilePath(post->getVideo()->getVideoName())))
    {
        player.unload();
        videoProblem = true;   // drawn as "Video unavailable"; the rest still works
        return;
    }
    player.play();
    // Creator analytics: showing a reel is a view (from Reels).
    app.analytics.recordView(app.me(), post->getId(), AnalyticsRecord::REEL, Time::now());
}

void ReelsScreen::moveBy(int step)
{
    if (reelIds.empty())
    {
        return;
    }
    int target = static_cast<int>(current) + step;
    if (target < 0 || target >= static_cast<int>(reelIds.size()))
    {
        manager.showToast(step > 0 ? "That was the last reel." : "This is the newest reel.");
        return;
    }
    showReel(static_cast<std::size_t>(target));
}

void ReelsScreen::layout(Rectangle area)
{
    player.setBounds(area);

    // The right-hand column, from the bottom up: share, comments, like.
    float x = area.x + area.width - ACTION_SIZE - Theme::SPACE_M;
    float y = area.y + area.height - 150.0f;
    shareButton.setBounds({ x, y, ACTION_SIZE, ACTION_SIZE });
    commentButton.setBounds({ x, y - 64.0f, ACTION_SIZE, ACTION_SIZE });
    likeButton.setBounds({ x, y - 128.0f, ACTION_SIZE, ACTION_SIZE });
    upButton.setBounds({ x, area.y + Theme::SPACE_M, ACTION_SIZE, ACTION_SIZE });
    downButton.setBounds({ x, area.y + Theme::SPACE_M + ACTION_SIZE + 8.0f, ACTION_SIZE, ACTION_SIZE });

    // The author at the bottom left, above the caption (above the player's bar).
    float authorY = area.y + area.height - 112.0f;
    authorAvatar.setBounds({ area.x + Theme::SPACE_L, authorY, 32.0f, 32.0f });
    float nameWidth = Fonts::measureWidth(authorName, Theme::FONT_BODY, true) + 8.0f;
    authorButton.setBounds({ area.x + Theme::SPACE_L + 40.0f, authorY + 4.0f, nameWidth, 24.0f });
}

void ReelsScreen::update(Rectangle area)
{
    AppServices& app = services();
    float frameTime = GetFrameTime();
    wheelCooldown -= frameTime;
    secondsSinceClick += frameTime;
    if (bigHeartSeconds > 0.0f)
    {
        bigHeartSeconds -= frameTime;
    }

    // A reel deleted or hidden while it was open is skipped.
    if (!reelIds.empty() && !currentIsAvailable())
    {
        reelIds.erase(reelIds.begin() + current);
        if (current >= reelIds.size() && current > 0)
        {
            current = reelIds.size() - 1;
        }
        shownPostId = -1;
    }
    if (reelIds.empty())
    {
        player.unload();
        return;
    }
    if (shownPostId != reelIds[current])
    {
        showReel(current);
    }

    // Copies for drawing, asked again every frame.
    Post* post = app.posts.findPost(reelIds[current]);
    Account* author = app.users.findAccount(post->getAuthorId());
    authorName = author == nullptr ? "Unknown" : author->getDisplayName();
    authorAvatar.setName(authorName);
    authorAvatar.setImage(author == nullptr ? "" : author->getAvatarName());
    caption = post->getCaption();
    likeCount = post->getLikeCount();
    liked = post->isLikedBy(app.me());
    commentCount = 0;
    DynamicArray<Comment*> visible = app.posts.getVisibleComments(*post, app.me());
    for (std::size_t i = 0; i < visible.size(); i++)
    {
        commentCount += 1 + visible[i]->countAllReplies();
    }

    layout(area);
    likeButton.update();
    commentButton.update();
    shareButton.update();
    upButton.update();
    downButton.update();
    authorButton.update();
    authorAvatar.update();

    bool onAction = likeButton.isHovered() || commentButton.isHovered() || shareButton.isHovered() ||
                    upButton.isHovered() || downButton.isHovered() || authorButton.isHovered() ||
                    authorAvatar.isHovered();
    if (!onAction)
    {
        player.update();
    }

    int postId = reelIds[current];
    if (likeButton.wasClicked())
    {
        app.posts.toggleLike(postId, app.me());   // I1: notification + activity log follow
        return;
    }
    if (commentButton.wasClicked())
    {
        player.pause();
        openPost(postId);
        return;
    }
    if (shareButton.wasClicked())
    {
        player.pause();
        manager.push(new SharePostScreen(manager, postId));
        return;
    }
    if (authorButton.wasClicked() || authorAvatar.wasClicked())
    {
        player.pause();
        openProfile(post->getAuthorId());
        return;
    }

    // Double-click on the video: like it. The first click paused the
    // video, so the second one (which played it again) is simply kept.
    if (player.wasPictureClicked())
    {
        if (secondsSinceClick < DOUBLE_CLICK_SECONDS)
        {
            player.play();
            if (!liked)
            {
                app.posts.toggleLike(postId, app.me());
            }
            bigHeartSeconds = BIG_HEART_SECONDS;
            secondsSinceClick = 10.0f;
        }
        else
        {
            secondsSinceClick = 0.0f;
        }
    }

    // Moving between reels.
    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f && wheelCooldown <= 0.0f)
    {
        wheelCooldown = WHEEL_COOLDOWN;
        moveBy(wheel < 0.0f ? 1 : -1);
    }
    else if (IsKeyPressed(KEY_DOWN) || downButton.wasClicked())
    {
        moveBy(1);
    }
    else if (IsKeyPressed(KEY_UP) || upButton.wasClicked())
    {
        moveBy(-1);
    }
    else if (IsKeyPressed(KEY_SPACE))
    {
        player.togglePlay();
    }
}

void ReelsScreen::draw(Rectangle area) const
{
    if (reelIds.empty())
    {
        drawEmptyState(area, Icons::PLUS, "No reels yet",
                       "Share a video from New post and it shows up here.");
        return;
    }

    player.draw();   // black with "Video unavailable" if the file cannot be played

    // A soft dark layer at the bottom so the white text reads on any video.
    DrawRectangleGradientV(static_cast<int>(area.x), static_cast<int>(area.y + area.height - 190.0f),
                           static_cast<int>(area.width), 150, Color{ 0, 0, 0, 0 }, Color{ 0, 0, 0, 140 });

    // "3 / 7" in the top-left corner.
    std::string position = std::to_string(current + 1) + " / " + std::to_string(reelIds.size());
    Rectangle pill = { area.x + Theme::SPACE_M, area.y + Theme::SPACE_M,
                       Fonts::measureWidth(position, Theme::FONT_CAPTION, true) + 18.0f, 24.0f };
    Widget::drawRoundedRect(pill, 12.0f, Color{ 0, 0, 0, 130 });
    Fonts::drawTextCentred(position, pill, Theme::FONT_CAPTION, WHITE, true);

    // Author and caption.
    authorAvatar.draw();
    Rectangle nameArea = authorButton.getBounds();
    Fonts::drawText(authorName, nameArea.x, nameArea.y + 3.0f, Theme::FONT_BODY, WHITE, true);
    float textWidth = area.width - Theme::SPACE_L * 2.0f - ACTION_SIZE - Theme::SPACE_M;
    DynamicArray<std::string> lines = Fonts::wrapText(caption, textWidth, Theme::FONT_BODY);
    float lineY = nameArea.y + 34.0f;
    for (std::size_t i = 0; i < lines.size() && i < 2; i++)
    {
        std::string line = lines[i];
        if (i == 1 && lines.size() > 2)
        {
            line = Fonts::fitText(line + " ...", textWidth, Theme::FONT_BODY);
        }
        Fonts::drawText(line, area.x + Theme::SPACE_L, lineY + i * 20.0f, Theme::FONT_BODY, WHITE);
    }

    // The action column: white icons on dark circles, counts underneath.
    const Button* buttons[5] = { &likeButton, &commentButton, &shareButton, &upButton, &downButton };
    for (int i = 0; i < 5; i++)
    {
        Rectangle box = buttons[i]->getBounds();
        Vector2 centre = { box.x + box.width / 2.0f, box.y + box.height / 2.0f };
        unsigned char backing = buttons[i]->isHovered() ? 150 : 90;
        DrawCircleV(centre, box.width / 2.0f, Color{ 0, 0, 0, backing });
    }
    Rectangle likeBox = likeButton.getBounds();
    Vector2 likeCentre = { likeBox.x + ACTION_SIZE / 2.0f, likeBox.y + ACTION_SIZE / 2.0f };
    Color heartColour = liked ? Widget::toRaylib(Theme::current().getLike()) : WHITE;
    Icons::draw(Icons::HEART, likeCentre, 24.0f, heartColour, liked);
    Fonts::drawTextCentred(std::to_string(likeCount), { likeBox.x - 10.0f, likeBox.y + ACTION_SIZE + 2.0f, ACTION_SIZE + 20.0f, 16.0f },
                           Theme::FONT_CAPTION, WHITE, true);
    Rectangle commentBox = commentButton.getBounds();
    Icons::draw(Icons::COMMENT, { commentBox.x + ACTION_SIZE / 2.0f, commentBox.y + ACTION_SIZE / 2.0f }, 24.0f, WHITE);
    Fonts::drawTextCentred(std::to_string(commentCount), { commentBox.x - 10.0f, commentBox.y + ACTION_SIZE + 2.0f, ACTION_SIZE + 20.0f, 16.0f },
                           Theme::FONT_CAPTION, WHITE, true);
    Rectangle shareBox = shareButton.getBounds();
    Icons::draw(Icons::SEND, { shareBox.x + ACTION_SIZE / 2.0f, shareBox.y + ACTION_SIZE / 2.0f }, 22.0f, WHITE);

    // Up and down: small arrows drawn as triangles.
    Rectangle upBox = upButton.getBounds();
    Vector2 up = { upBox.x + ACTION_SIZE / 2.0f, upBox.y + ACTION_SIZE / 2.0f };
    DrawTriangle({ up.x, up.y - 7.0f }, { up.x - 8.0f, up.y + 5.0f }, { up.x + 8.0f, up.y + 5.0f }, WHITE);
    Rectangle downBox = downButton.getBounds();
    Vector2 down = { downBox.x + ACTION_SIZE / 2.0f, downBox.y + ACTION_SIZE / 2.0f };
    DrawTriangle({ down.x - 8.0f, down.y - 5.0f }, { down.x, down.y + 7.0f }, { down.x + 8.0f, down.y - 5.0f }, WHITE);

    // The big heart after a double-click like.
    if (bigHeartSeconds > 0.0f)
    {
        float age = BIG_HEART_SECONDS - bigHeartSeconds;
        float grow = Easing::easeOutBack(age / 0.25f);
        float fade = bigHeartSeconds < 0.3f ? bigHeartSeconds / 0.3f : 1.0f;
        Vector2 centre = { area.x + area.width / 2.0f, area.y + area.height / 2.0f };
        Icons::draw(Icons::HEART, centre, 110.0f * grow, Color{ 255, 255, 255, static_cast<unsigned char>(235 * fade) }, true);
    }
}
