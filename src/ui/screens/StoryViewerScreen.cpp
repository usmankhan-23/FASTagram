#include "ui/screens/StoryViewerScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "models/Highlight.h"
#include "models/Story.h"
#include "ui/screens/AddToHighlightScreen.h"
#include "ui/screens/HighlightEditorScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StoryViewersScreen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const int CONFIRM_DELETE = 1;
static const float HEADER_HEIGHT = 64.0f;
static const float VIEWER_BAR_HEIGHT = 120.0f;   // reactions + reply box
static const float OWNER_BAR_HEIGHT = 64.0f;
static const float TAP_SECONDS = 0.3f;           // shorter than this = a tap, not a hold

StoryViewerScreen::StoryViewerScreen(ScreenManager& screenManager, const DynamicArray<int>& ownerIds,
                                     std::size_t startOwner)
    : Screen(screenManager),
      highlightMode(false),
      highlightId(0),
      owners(ownerIds),
      ownerIndex(startOwner),
      storyIndex(0),
      currentStoryId(0),
      lastViewedId(0),
      playerStoryId(-1),
      elapsed(0.0f),
      holdSeconds(0.0f),
      holding(false),
      closed(false),
      ownerId(0),
      closeButton("", Button::ICON),
      replyBox("Reply..."),
      sendButton("Send", Button::TEXT),
      viewersButton("Seen by 0", Button::TEXT),
      highlightButton("Highlight", Button::TEXT),
      deleteButton("Delete", Button::DANGER_TEXT),
      editHighlightButton("Edit highlight", Button::TEXT)
{
    closeButton.setIcon(Icons::CLOSE);
    closeButton.setTooltip("Close (Esc)");
    replyBox.setMaxLength(300);
    viewersButton.setIcon(Icons::USERS);
    highlightButton.setIcon(Icons::PLUS);
    highlightButton.setTooltip("Add this story to a highlight");
}

StoryViewerScreen::StoryViewerScreen(ScreenManager& screenManager, int shownHighlightId)
    : StoryViewerScreen(screenManager, DynamicArray<int>(), 0)   // constructor chaining (delegation)
{
    highlightMode = true;
    highlightId = shownHighlightId;
}

std::string StoryViewerScreen::getTitle() const
{
    return highlightMode ? "Highlight" : "Story";
}

bool StoryViewerScreen::showsTopBar() const
{
    return false;
}

void StoryViewerScreen::close()
{
    if (!closed)
    {
        closed = true;
        manager.goBack();
    }
}

bool StoryViewerScreen::isOwnStory() const
{
    return ownerId == services().me();
}

bool StoryViewerScreen::loadCurrent()
{
    AppServices& app = services();
    Time now = Time::now();
    itemStoryIds.clear();
    itemImages.clear();
    itemTimes.clear();
    itemVideos.clear();
    itemSeconds.clear();
    title = "";

    if (highlightMode)
    {
        const Highlight* highlight = app.stories.findVisibleHighlight(highlightId, app.me());
        if (highlight == nullptr)
        {
            return false;
        }
        ownerId = highlight->getOwnerId();
        title = highlight->getTitle();
        const DynamicArray<HighlightItem>& items = highlight->getItems();
        for (std::size_t i = 0; i < items.size(); i++)
        {
            itemStoryIds.push_back(items[i].getStoryId());
            itemImages.push_back(items[i].getImageName());
            itemTimes.push_back(items[i].getCreatedAt());
            itemVideos.push_back(items[i].getVideo().getVideoName());
            itemSeconds.push_back(items[i].getVideo().isEmpty() ? STORY_SECONDS
                                                                : static_cast<float>(items[i].getVideo().getDurationSeconds()));
        }
    }
    else
    {
        // Skip people whose stories have all gone (expired, deleted, hidden).
        while (ownerIndex < owners.size())
        {
            DynamicArray<Story*> stories = app.stories.getActiveStoriesOf(owners[ownerIndex], app.me(), now);
            if (!stories.empty())
            {
                ownerId = owners[ownerIndex];
                for (std::size_t i = 0; i < stories.size(); i++)
                {
                    itemStoryIds.push_back(stories[i]->getId());
                    itemImages.push_back(stories[i]->getImageName());
                    itemTimes.push_back(stories[i]->getCreatedAt());
                    const VideoClip& video = stories[i]->getVideo();
                    itemVideos.push_back(video.getVideoName());
                    itemSeconds.push_back(video.isEmpty() ? STORY_SECONDS : static_cast<float>(video.getDurationSeconds()));
                }
                break;
            }
            ownerIndex++;
            storyIndex = 0;
            currentStoryId = 0;
        }
        if (ownerIndex >= owners.size())
        {
            return false;
        }
    }
    if (itemStoryIds.empty())
    {
        return false;
    }

    // Keep showing the same story if it is still there; otherwise stay at
    // the same position (the next story moved into it).
    int count = static_cast<int>(itemStoryIds.size());
    if (currentStoryId != 0)
    {
        for (int i = 0; i < count; i++)
        {
            if (itemStoryIds[i] == currentStoryId)
            {
                storyIndex = i;
            }
        }
    }
    if (storyIndex < 0 || storyIndex >= count)
    {
        storyIndex = storyIndex < 0 ? count - 1 : count - 1;
    }
    if (currentStoryId != itemStoryIds[storyIndex])
    {
        currentStoryId = itemStoryIds[storyIndex];
        elapsed = 0.0f;
    }
    return true;
}

void StoryViewerScreen::goNext()
{
    elapsed = 0.0f;
    playerStoryId = -1;   // the next story's video (if any) starts from 0:00
    if (storyIndex + 1 < static_cast<int>(itemStoryIds.size()))
    {
        storyIndex++;
        currentStoryId = itemStoryIds[storyIndex];
        return;
    }
    if (highlightMode)
    {
        close();
        return;
    }
    ownerIndex++;          // the next person's stories
    storyIndex = 0;
    currentStoryId = 0;
    if (ownerIndex >= owners.size())
    {
        close();
    }
}

void StoryViewerScreen::goPrevious()
{
    elapsed = 0.0f;
    playerStoryId = -1;
    if (storyIndex > 0)
    {
        storyIndex--;
        currentStoryId = itemStoryIds[storyIndex];
        return;
    }
    if (!highlightMode && ownerIndex > 0)
    {
        ownerIndex--;      // the previous person's LAST story
        storyIndex = -1;
        currentStoryId = 0;
    }
}

float StoryViewerScreen::bottomBarHeight() const
{
    if (highlightMode)
    {
        return isOwnStory() ? OWNER_BAR_HEIGHT : 0.0f;
    }
    return isOwnStory() ? OWNER_BAR_HEIGHT : VIEWER_BAR_HEIGHT;
}

float StoryViewerScreen::currentStorySeconds() const
{
    if (storyIndex < 0 || storyIndex >= static_cast<int>(itemSeconds.size()) || itemSeconds[storyIndex] <= 0.0f)
    {
        return STORY_SECONDS;
    }
    return itemSeconds[storyIndex];
}

// B1: the player holds the CURRENT story's video, or nothing.
void StoryViewerScreen::syncPlayer(Rectangle picture)
{
    player.setBounds(picture);
    std::string video = "";
    if (storyIndex >= 0 && storyIndex < static_cast<int>(itemVideos.size()))
    {
        video = itemVideos[storyIndex];
    }
    if (video.empty())
    {
        player.unload();
        playerStoryId = -1;
        return;
    }
    if (playerStoryId == currentStoryId && player.isLoaded())
    {
        return;   // already playing this story
    }
    playerStoryId = currentStoryId;
    player.setShowControls(false);
    if (player.load(services().images.getFilePath(video)))
    {
        player.play();
    }
    // If it cannot be played the thumbnail shows for the usual 5 seconds.
}

Rectangle StoryViewerScreen::pictureRect(Rectangle area) const
{
    return { area.x, area.y, area.width, area.height - bottomBarHeight() };
}

void StoryViewerScreen::update(Rectangle area)
{
    if (closed)
    {
        return;
    }
    AppServices& app = services();
    if (!loadCurrent())
    {
        if (highlightMode)
        {
            manager.showToast("This highlight is no longer available.");
        }
        close();
        return;
    }

    // S4: the viewer saw this story (recorded once; never for the owner).
    if (!highlightMode && currentStoryId != lastViewedId)
    {
        app.stories.recordView(currentStoryId, app.me(), Time::now());
        lastViewedId = currentStoryId;
    }

    closeButton.setBounds({ area.x + area.width - 48.0f, area.y + 18.0f, 40.0f, 40.0f });
    closeButton.update();
    if (closeButton.wasClicked())
    {
        close();
        return;
    }

    if (isOwnStory())
    {
        updateOwnerControls(area);
    }
    else if (!highlightMode)
    {
        updateViewerControls(area);
    }
    if (closed)
    {
        return;
    }
    int shownStory = currentStoryId;

    // Taps on the picture move back / forward; holding pauses.
    Rectangle picture = pictureRect(area);
    picture.y += HEADER_HEIGHT;
    picture.height -= HEADER_HEIGHT;
    Vector2 mouse = GetMousePosition();
    bool typing = replyBox.isFocused();
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && CheckCollisionPointRec(mouse, picture))
    {
        holding = true;
        holdSeconds = 0.0f;
        replyBox.setFocused(false);
    }
    if (holding)
    {
        holdSeconds += GetFrameTime();
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            holding = false;
            if (holdSeconds < TAP_SECONDS && currentStoryId == shownStory)
            {
                if (mouse.x < picture.x + picture.width / 3.0f)
                {
                    goPrevious();
                }
                else
                {
                    goNext();
                }
                return;
            }
        }
    }
    if (!typing)
    {
        if (IsKeyPressed(KEY_RIGHT))
        {
            goNext();
            return;
        }
        if (IsKeyPressed(KEY_LEFT))
        {
            goPrevious();
            return;
        }
    }

    // Auto-advance, paused while holding, typing or choosing a reaction.
    bool paused = holding || typing || reactionPicker.isHovered();
    syncPlayer(pictureRect(area));
    if (player.isLoaded())
    {
        // B1: a video story follows its video, and ends when the video does.
        if (paused)
        {
            player.pause();
        }
        else if (!player.hasFinished())
        {
            player.play();
        }
        player.update();
        elapsed = static_cast<float>(player.getPosition());
        if (player.hasFinished())
        {
            goNext();
        }
    }
    else if (!paused)
    {
        elapsed += GetFrameTime();
        if (elapsed >= STORY_SECONDS)
        {
            goNext();
        }
    }
}

// Someone else's story: the reaction row and the reply box.
void StoryViewerScreen::updateViewerControls(Rectangle area)
{
    AppServices& app = services();
    float barTop = area.y + area.height - VIEWER_BAR_HEIGHT;
    float pickerWidth = ReactionPicker::getNeededWidth();
    reactionPicker.setBounds({ area.x + (area.width - pickerWidth) / 2.0f, barTop + 6.0f, pickerWidth,
                               ReactionPicker::getNeededHeight() });
    const Story* story = app.stories.findVisibleStory(currentStoryId, app.me(), Time::now());
    ReactionSet::Kind mine = story == nullptr ? ReactionSet::NONE : story->getReactions().getReactionOf(app.me());
    reactionPicker.setCurrent(mine);
    reactionPicker.update();

    float boxTop = barTop + ReactionPicker::getNeededHeight() + 12.0f;
    replyBox.setPlaceholder("Reply to " + app.users.getDisplayName(ownerId) + "...");
    replyBox.setBounds({ area.x + Theme::SPACE_L, boxTop, area.width - Theme::SPACE_L * 2.0f - 70.0f, 44.0f });
    sendButton.setBounds({ area.x + area.width - Theme::SPACE_L - 64.0f, boxTop + 2.0f, 64.0f, 40.0f });
    sendButton.setEnabled(!replyBox.getText().empty());
    replyBox.update();
    sendButton.update();

    ReactionSet::Kind picked = reactionPicker.getPicked();
    if (picked != ReactionSet::NONE && story != nullptr)
    {
        ReactionSet::Change change = app.stories.react(currentStoryId, app.me(), picked, Time::now());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast(change == ReactionSet::REMOVED ? "Reaction removed"
                                                         : "Reacted " + ReactionSet::getName(picked));
        return;
    }

    if ((sendButton.wasClicked() || replyBox.wasSubmitted()) && !replyBox.getText().empty())
    {
        if (story == nullptr)
        {
            manager.showToast("This story is no longer available.");
            return;
        }
        app.chats.sendStoryReply(app.me(), ownerId, currentStoryId, story->getImageName(), replyBox.getText());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());   // the text stays in the box
            ErrorState::clear();
            return;
        }
        replyBox.setText("");
        replyBox.setFocused(false);
        manager.showToast("Reply sent to " + app.users.getDisplayName(ownerId));
    }
}

// Your own story: who saw it, add it to a highlight, delete it.
// In a highlight of your own: edit the highlight.
void StoryViewerScreen::updateOwnerControls(Rectangle area)
{
    AppServices& app = services();
    float barTop = area.y + area.height - OWNER_BAR_HEIGHT;
    if (highlightMode)
    {
        editHighlightButton.setBounds({ area.x + Theme::SPACE_L, barTop + 12.0f, 140.0f, 40.0f });
        editHighlightButton.update();
        if (editHighlightButton.wasClicked())
        {
            manager.push(new HighlightEditorScreen(manager, highlightId));
        }
        return;
    }
    Time now = Time::now();
    DynamicArray<int> viewers = app.stories.getViewersFor(currentStoryId, app.me(), now);
    viewersButton.setText("Seen by " + std::to_string(viewers.size()));
    float third = (area.width - Theme::SPACE_L * 2.0f) / 3.0f;
    viewersButton.setBounds({ area.x + Theme::SPACE_L, barTop + 12.0f, third, 40.0f });
    highlightButton.setBounds({ area.x + Theme::SPACE_L + third, barTop + 12.0f, third, 40.0f });
    deleteButton.setBounds({ area.x + Theme::SPACE_L + third * 2.0f, barTop + 12.0f, third, 40.0f });
    viewersButton.update();
    highlightButton.update();
    deleteButton.update();

    if (viewersButton.wasClicked())
    {
        manager.push(new StoryViewersScreen(manager, currentStoryId));
    }
    else if (highlightButton.wasClicked())
    {
        manager.push(new AddToHighlightScreen(manager, currentStoryId));
    }
    else if (deleteButton.wasClicked())
    {
        manager.askToConfirm(this, CONFIRM_DELETE, "Delete story?",
                             "It disappears for everyone. Highlights keep their own copy.", "Delete", true);
    }
}

void StoryViewerScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId != CONFIRM_DELETE || !confirmed)
    {
        return;
    }
    AppServices& app = services();
    app.stories.deleteStory(currentStoryId, app.me());
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    manager.showToast("Story deleted");
    // The next frame's loadCurrent() moves on to the next story (or closes).
}

void StoryViewerScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    DrawRectangleRec(area, BLACK);
    if (itemStoryIds.empty() || storyIndex < 0 || storyIndex >= static_cast<int>(itemImages.size()))
    {
        return;
    }
    Rectangle picture = pictureRect(area);
    if (player.isLoaded())
    {
        player.draw();   // B1: a video story
    }
    else
    {
        TextureCache::drawPicture(itemImages[storyIndex], picture);
    }

    // A dark fade at the top so the bars and the name stay readable.
    DrawRectangleGradientV(static_cast<int>(picture.x), static_cast<int>(picture.y), static_cast<int>(picture.width),
                           90, Color{ 0, 0, 0, 150 }, Color{ 0, 0, 0, 0 });
    drawHeader(area);

    // Bottom controls on the page colour (so the theme's buttons stay readable).
    float barHeight = bottomBarHeight();
    if (barHeight > 0.0f)
    {
        DrawRectangleRec({ area.x, area.y + area.height - barHeight, area.width, barHeight },
                         Widget::toRaylib(theme.getBackground()));
    }
    if (isOwnStory() && highlightMode)
    {
        editHighlightButton.draw();
    }
    else if (isOwnStory())
    {
        viewersButton.draw();
        highlightButton.draw();
        deleteButton.draw();
    }
    else if (!highlightMode)
    {
        reactionPicker.draw();
        replyBox.draw();
        sendButton.draw();
    }
}

void StoryViewerScreen::drawHeader(Rectangle area) const
{
    AppServices& app = services();
    // Progress bars: full for seen stories, filling for the current one.
    int count = static_cast<int>(itemStoryIds.size());
    float gap = 4.0f;
    float barWidth = (area.width - 16.0f - gap * (count - 1)) / count;
    for (int i = 0; i < count; i++)
    {
        Rectangle bar = { area.x + 8.0f + i * (barWidth + gap), area.y + 8.0f, barWidth, 3.0f };
        DrawRectangleRounded(bar, 1.0f, 4, Color{ 255, 255, 255, 90 });
        float filled = 0.0f;
        if (i < storyIndex)
        {
            filled = 1.0f;
        }
        else if (i == storyIndex)
        {
            filled = elapsed / currentStorySeconds();
            if (filled > 1.0f) filled = 1.0f;
        }
        if (filled > 0.0f)
        {
            DrawRectangleRounded({ bar.x, bar.y, bar.width * filled, bar.height }, 1.0f, 4, WHITE);
        }
    }

    // Avatar, name (or highlight title) and the time since it was posted.
    Account* owner = app.users.findAccount(ownerId);
    std::string name = owner == nullptr ? "Deleted account" : owner->getDisplayName();
    Avatar avatar(name);
    if (owner != nullptr)
    {
        avatar.setImage(owner->getAvatarName());
    }
    avatar.setBounds({ area.x + 12.0f, area.y + 22.0f, 32.0f, 32.0f });
    avatar.draw();
    std::string heading = highlightMode ? title : name;
    std::string when = itemTimes[storyIndex].labelSince(Time::now());
    float textX = area.x + 52.0f;
    float nameWidth = Fonts::measureWidth(heading, Theme::FONT_BODY, true);
    Fonts::drawText(Fonts::fitText(heading, area.width - 160.0f, Theme::FONT_BODY, true), textX, area.y + 29.0f,
                    Theme::FONT_BODY, WHITE, true);
    if (nameWidth < area.width - 160.0f)
    {
        Fonts::drawText(when, textX + nameWidth + 8.0f, area.y + 31.0f, Theme::FONT_META, Color{ 255, 255, 255, 190 });
    }
    // The close button in white on the dark fade.
    Rectangle closeArea = closeButton.getBounds();
    Icons::draw(Icons::CLOSE, { closeArea.x + closeArea.width / 2.0f, closeArea.y + closeArea.height / 2.0f }, 20.0f,
                WHITE);
}
