#include "ui/screens/ProfileScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "services/ProfileSummary.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/EditProfileScreen.h"
#include "ui/screens/FollowRequestsScreen.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/screens/ArchivedPostsScreen.h"
#include "ui/screens/SavedScreen.h"
#include "ui/screens/AnalyticsScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SettingsScreen.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/screens/StudyGroupScreen.h"
#include "ui/screens/StoryViewerScreen.h"
#include "ui/screens/SwitchAccountScreen.h"
#include "ui/screens/YourStoriesScreen.h"
#include "models/Highlight.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float AVATAR_SIZE = 88.0f;
static const float TILE_GAP = 2.0f;
static const float HIGHLIGHT_SLOT = 76.0f;   // one highlight circle with its title
static const float HIGHLIGHT_ROW = 88.0f;

ProfileScreen::ProfileScreen(ScreenManager& screenManager, int shownAccountId, bool isOwnTab)
    : Screen(screenManager),
      ownTab(isOwnTab),
      accountId(shownAccountId),
      accountMissing(false),
      followersButton("", Button::TEXT),
      followingButton("", Button::TEXT),
      editButton("Edit profile", Button::SECONDARY),
      exportButton("Export summary", Button::SECONDARY),
      followButton("Follow", Button::PRIMARY),
      messageButton("Message", Button::SECONDARY),
      requestsRow("", Button::TEXT),
      groupsRow("", Button::TEXT),
      archivedRow("", Button::TEXT),
      savedRow("", Button::TEXT),
      insightsRow("", Button::TEXT),
      streakDays(0),
      menuOpen(false),
      blockButton("Block", Button::TEXT),
      muteButton("Mute", Button::TEXT),
      restrictButton("Restrict", Button::TEXT),
      headerY(0.0f), nameY(0.0f), statsX(0.0f), statsWidth(0.0f),
      badgesTitleY(0.0f), postsTitleY(0.0f), lockedY(0.0f),
      storiesCircle("", Button::TEXT),
      highlightsTitleY(-1.0f),
      highlightsRow({ 0.0f, 0.0f, 0.0f, 0.0f }),
      highlightsOffset(0.0f),
      highlightsContentWidth(0.0f),
      highlightsDragging(false),
      highlightsDragMoved(false),
      highlightsDragStartX(0.0f),
      highlightsDragStartOffset(0.0f),
      hasStoryRing(false),
      storyRingUnseen(false),
      storyRingTurn(0.0f)
{
    storiesCircle.setTooltip("Your stories and highlights");
    followersButton.setTooltip("See followers");
    followingButton.setTooltip("See who this account follows");
    exportButton.setTooltip("Write a profile summary to a text file (D5)");
    refresh();
}

void ProfileScreen::openProfile(ScreenManager& screenManager, int accountId)
{
    AppServices& app = screenManager.getServices();
    Account* account = app.users.findAccount(accountId);
    if (account == nullptr)
    {
        screenManager.showToast("This account no longer exists.");
        return;
    }
    if (accountId == app.me())
    {
        screenManager.switchTab(ScreenManager::PROFILE_TAB);
    }
    else if (account->hasSocietyPage())
    {
        // A Society account has its own page (screen 12, feature X5). The
        // ACCOUNT answers (virtual function) - the screen does not check types.
        screenManager.push(new SocietyScreen(screenManager, accountId));
    }
    else
    {
        screenManager.push(new ProfileScreen(screenManager, accountId, false));
    }
}

bool ProfileScreen::isOwnProfile() const
{
    return accountId == services().me();
}

// Features A5 and R4: the ONE visibility rule decides.
bool ProfileScreen::canSeePosts() const
{
    return services().visibility.canSeePostsOf(services().me(), accountId);
}

std::string ProfileScreen::getTitle() const
{
    Account* account = services().users.findAccount(accountId);
    if (account == nullptr)
    {
        return "Profile";
    }
    if (ownTab)
    {
        return "@" + account->getUsername();
    }
    return account->getDisplayName();
}

void ProfileScreen::addTopBarActions(TopBar& bar) const
{
    if (ownTab)
    {
        bar.setIconAction(0, Icons::GEAR, "Settings");
        bar.setIconAction(1, Icons::USERS, "Switch account");
    }
    else if (!accountMissing)
    {
        bar.setIconAction(0, Icons::DOTS, "More options");
    }
}

void ProfileScreen::onTopBarAction(int slot)
{
    if (ownTab && slot == 0)
    {
        manager.push(new SettingsScreen(manager));
    }
    else if (ownTab && slot == 1)
    {
        manager.push(new SwitchAccountScreen(manager));
    }
    else if (!ownTab && slot == 0)
    {
        menuOpen = !menuOpen;
    }
}

void ProfileScreen::onShow()
{
    refresh();   // names, posts and follows may have changed elsewhere
}

void ProfileScreen::refresh()
{
    AppServices& app = services();
    posts.clear();
    tiles.clear();
    badgeChips.clear();

    Account* account = app.users.findAccount(accountId);
    accountMissing = account == nullptr;
    if (accountMissing)
    {
        return;
    }
    avatar.setName(account->getDisplayName());
    avatar.setImage(account->getAvatarName());

    // Creator analytics: opening someone else's profile is a profile visit
    // (counted once per 30 minutes; never your own, never when blocked).
    if (!isOwnProfile() && app.visibility.canSeeAccount(app.me(), accountId))
    {
        app.analytics.recordProfileVisit(app.me(), accountId, Time::now());
    }

    // R1: the account's posts (empty if the visibility rule says no).
    DynamicArray<Post*> list = app.posts.getPostsBy(accountId, app.me());
    for (std::size_t i = 0; i < list.size(); i++)
    {
        PostCard card;
        fillCard(card, *list[i]);
        posts.push_back(card);
        tiles.push_back(Button("", Button::TEXT));
    }

    // X8: every badge, highlighted if earned (each badge decided for itself).
    DynamicArray<const Badge*> earned = app.badges.getEarnedBadges(accountId);
    const DynamicArray<Badge*>& all = app.badges.getAllBadges();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        bool isEarned = false;
        for (std::size_t e = 0; e < earned.size(); e++)
        {
            if (earned[e] == all[i])
            {
                isEarned = true;
            }
        }
        Button chip(all[i]->getName(), Button::CHIP);
        chip.setSelected(isEarned);
        chip.setEnabled(isEarned);
        if (isEarned)
        {
            chip.setTooltip("Earned: " + all[i]->getDescription());
        }
        else
        {
            chip.setTooltip("Not earned yet: " + all[i]->getDescription());
        }
        badgeChips.push_back(chip);
    }
    streakDays = app.badges.getStreak(accountId);
}

void ProfileScreen::toggleFollow()
{
    AppServices& app = services();
    std::string name = app.users.getDisplayName(accountId);
    std::string doneMessage;
    if (app.users.isFollowing(app.me(), accountId))
    {
        app.users.unfollow(app.me(), accountId);
        doneMessage = "You unfollowed " + name;
    }
    else if (app.users.hasRequested(app.me(), accountId))
    {
        app.users.unfollow(app.me(), accountId);   // cancels the request
        doneMessage = "Follow request cancelled";
    }
    else if (app.users.follow(app.me(), accountId))
    {
        // R2: one call updates both accounts and every count.
        doneMessage = "You are now following " + name;
    }
    else
    {
        // A5 + R6: a private account must accept a request first.
        doneMessage = "Follow request sent to " + name;
    }
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
    }
    else
    {
        manager.showToast(doneMessage);
    }
    refresh();
}

// D5: the summary is put together here and written by the TextStore with
// ProfileSummary's stream insertion operator.
void ProfileScreen::exportSummary(ScreenManager& manager, int accountId)
{
    AppServices& app = manager.getServices();
    Account* account = app.users.findAccount(accountId);
    if (account == nullptr)
    {
        return;
    }
    DynamicArray<Post*> list = app.posts.getPostsBy(accountId, accountId);
    int likes = 0;
    for (std::size_t i = 0; i < list.size(); i++)
    {
        likes += list[i]->getLikeCount();
    }

    ProfileSummary summary(account->getDisplayName(), account->getUsername(), account->getDetailLine(),
                           account->getBio(), app.users.countFollowers(accountId),
                           app.users.countFollowing(accountId), static_cast<int>(list.size()), likes,
                           app.badges.getStreak(accountId));
    DynamicArray<const Badge*> earned = app.badges.getEarnedBadges(accountId);
    for (std::size_t i = 0; i < earned.size(); i++)
    {
        summary.addBadge(earned[i]->getName() + " - " + earned[i]->getDescription());
    }
    for (std::size_t i = 0; i < list.size(); i++)
    {
        summary.addPostLine(list[i]->getCreatedAt().toDateText() + "  " + list[i]->getShortText() + "  (" +
                            std::to_string(list[i]->getLikeCount()) + " likes)");
    }

    std::string fileName = app.text.exportProfile(summary, account->getUsername());
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    app.events.publish(InteractionEvent(InteractionEvent::PROFILE_EXPORTED, accountId, -1, -1, fileName));
    manager.showToast("Saved data/" + fileName);
}

void ProfileScreen::layout(Rectangle area)
{
    AppServices& app = services();
    Account* account = app.users.findAccount(accountId);
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_L;

    // Avatar with the three counts beside it.
    headerY = y;
    avatar.setBounds({ x, y, AVATAR_SIZE, AVATAR_SIZE });
    statsX = x + AVATAR_SIZE + Theme::SPACE_L;
    statsWidth = width - AVATAR_SIZE - Theme::SPACE_L;
    float columnWidth = statsWidth / 3.0f;
    followersButton.setBounds({ statsX + columnWidth, y + 14.0f, columnWidth, 60.0f });
    followingButton.setBounds({ statsX + columnWidth * 2.0f, y + 14.0f, columnWidth, 60.0f });
    y += AVATAR_SIZE + Theme::SPACE_M;

    // Name, username and bio.
    nameY = y;
    y += 26.0f + 20.0f;
    DynamicArray<std::string> bioLines = Fonts::wrapText(account->getBio(), width, Theme::FONT_BODY);
    y += bioLines.size() * 21.0f + Theme::SPACE_M;

    // Badges (feature X8).
    badgesTitleY = y;
    y += 24.0f;
    float chipX = x;
    for (std::size_t i = 0; i < badgeChips.size(); i++)
    {
        float chipWidth = Fonts::measureWidth(badgeChips[i].getText(), Theme::FONT_CAPTION + 1) + 26.0f;
        if (chipX + chipWidth > x + width)
        {
            chipX = x;
            y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_S;
        }
        badgeChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_L;

    // Buttons.
    float buttonHeight = static_cast<float>(Theme::BUTTON_HEIGHT);
    float half = (width - Theme::SPACE_M) / 2.0f;
    if (isOwnProfile())
    {
        editButton.setBounds({ x, y, half, buttonHeight });
        exportButton.setBounds({ x + half + Theme::SPACE_M, y, half, buttonHeight });
    }
    else
    {
        followButton.setBounds({ x, y, half, buttonHeight });
        messageButton.setBounds({ x + half + Theme::SPACE_M, y, half, buttonHeight });
    }
    y += buttonHeight + Theme::SPACE_M;

    // Study groups row (own profile, feature X6).
    groupsRow.setVisible(isOwnProfile());
    if (groupsRow.isVisible())
    {
        groupsRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
        y += 48.0f;
    }

    // Archived posts row (own profile, feature P9).
    archivedRow.setVisible(isOwnProfile());
    if (archivedRow.isVisible())
    {
        archivedRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
        y += 48.0f;
    }

    // Saved posts and collections row (own profile, feature P8).
    savedRow.setVisible(isOwnProfile());
    if (savedRow.isVisible())
    {
        savedRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
        y += 48.0f;
    }

    // Creator analytics row (own profile only).
    insightsRow.setVisible(isOwnProfile());
    if (insightsRow.isVisible())
    {
        insightsRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
        y += 48.0f;
    }

    // Follow requests row (own private account, feature R6).
    requestsRow.setVisible(isOwnProfile() && account->isPrivate());
    if (requestsRow.isVisible())
    {
        requestsRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
        y += 48.0f + Theme::SPACE_S;
    }

    // Highlights row (R5): the same visibility rule as posts and stories.
    DynamicArray<Highlight*> highlights = services().stories.getHighlightsOf(accountId, services().me());
    highlightIds.clear();
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        highlightIds.push_back(highlights[i]->getId());
    }
    if (highlightCircles.size() != highlightIds.size())
    {
        highlightCircles.clear();
        for (std::size_t i = 0; i < highlightIds.size(); i++)
        {
            highlightCircles.push_back(Button("", Button::TEXT));
        }
    }
    storiesCircle.setVisible(isOwnProfile());
    highlightsTitleY = -1.0f;
    std::size_t circleCount = highlightIds.size() + (isOwnProfile() ? 1 : 0);
    if (circleCount > 0)
    {
        y += Theme::SPACE_S;
        highlightsTitleY = y;
        y += 26.0f;
        // One row: circles that do not fit are reached by scrolling sideways.
        highlightsRow = { x - 4.0f, y, width + 8.0f, HIGHLIGHT_ROW };
        highlightsContentWidth = circleCount * HIGHLIGHT_SLOT;
        float maxOffset = highlightsContentWidth - highlightsRow.width;
        if (maxOffset < 0.0f) maxOffset = 0.0f;
        if (highlightsOffset > maxOffset) highlightsOffset = maxOffset;
        if (highlightsOffset < 0.0f) highlightsOffset = 0.0f;
        for (std::size_t i = 0; i < circleCount; i++)
        {
            Rectangle slot = { highlightsRow.x + i * HIGHLIGHT_SLOT - highlightsOffset, y,
                               HIGHLIGHT_SLOT, HIGHLIGHT_ROW };
            if (isOwnProfile() && i == 0)
            {
                storiesCircle.setBounds(slot);
            }
            else
            {
                highlightCircles[i - (isOwnProfile() ? 1 : 0)].setBounds(slot);
            }
        }
        y += HIGHLIGHT_ROW;
    }

    // Posts grid (feature R1), or a "private" / "blocked" message.
    y += Theme::SPACE_S;
    postsTitleY = y;
    y += 26.0f;
    if (canSeePosts())
    {
        float tileSize = (area.width - TILE_GAP * 2.0f) / 3.0f;
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            int column = static_cast<int>(i % 3);
            int row = static_cast<int>(i / 3);
            tiles[i].setBounds({ area.x + column * (tileSize + TILE_GAP), y + row * (tileSize + TILE_GAP),
                                 tileSize, tileSize });
        }
        int rows = static_cast<int>((tiles.size() + 2) / 3);
        y += rows * (tileSize + TILE_GAP);
        if (tiles.empty())
        {
            y += 40.0f;
        }
    }
    else
    {
        lockedY = y;
        y += 150.0f;
    }

    scroll.setContentHeight(y + Theme::SPACE_L - scroll.getContentTop());
}

// S1: asks the StoryManager - the one source of truth also used by Home's
// story row - whether this account has an active story the viewer may see.
// getActiveStoriesOf() applies the same visibility rule as everywhere else
// (private accounts, blocks) and leaves out expired stories, so a viewer who
// may not see the stories gets no ring and nothing to click.
void ProfileScreen::refreshStoryRing()
{
    AppServices& app = services();
    Time now = Time::now();
    hasStoryRing = !app.stories.getActiveStoriesOf(accountId, app.me(), now).empty();
    // Someone else's ring is colourful while there is an unseen story and
    // grey once all are seen (like Home). Your own ring is always coloured:
    // it tells you that your story is live.
    storyRingUnseen = isOwnProfile() || app.stories.hasUnseenStories(accountId, app.me(), now);

    avatar.setClickable(hasStoryRing);
    avatar.setTooltip(hasStoryRing ? "View story" : "");

    storyRingTurn += GetFrameTime() * 40.0f;
    if (storyRingTurn > 360.0f)
    {
        storyRingTurn -= 360.0f;
    }
}

// R5: moves the highlights row sideways (same rules as Home's story row).
// The new offset is used by layout() on the next frame.
void ProfileScreen::scrollHighlightsRow()
{
    if (highlightsTitleY < 0.0f)
    {
        highlightsDragging = false;
        return;   // no row on this profile
    }
    Vector2 mouse = GetMousePosition();
    Rectangle visibleRow = GetCollisionRec(highlightsRow, scroll.getBounds());
    bool overRow = !menuOpen && CheckCollisionPointRec(mouse, visibleRow);

    // A horizontal wheel / touchpad, or Shift + the normal wheel.
    if (overRow)
    {
        Vector2 wheel = GetMouseWheelMoveV();
        float sideways = wheel.x;
        if (IsKeyDown(KEY_LEFT_SHIFT) || IsKeyDown(KEY_RIGHT_SHIFT))
        {
            sideways += wheel.y;
        }
        highlightsOffset -= sideways * 40.0f;
    }

    // Dragging the row with the mouse.
    if (overRow && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        highlightsDragging = true;
        highlightsDragMoved = false;
        highlightsDragStartX = mouse.x;
        highlightsDragStartOffset = highlightsOffset;
    }
    if (highlightsDragging)
    {
        float moved = mouse.x - highlightsDragStartX;
        if (moved > 6.0f || moved < -6.0f)
        {
            highlightsDragMoved = true;   // a real drag, not a shaky click
        }
        if (highlightsDragMoved)
        {
            highlightsOffset = highlightsDragStartOffset - moved;
        }
        if (!IsMouseButtonDown(MOUSE_BUTTON_LEFT))
        {
            highlightsDragging = false;
        }
    }

    // Keep the offset inside the row (layout() checks it again).
    float maxOffset = highlightsContentWidth - highlightsRow.width;
    if (maxOffset < 0.0f) maxOffset = 0.0f;
    if (highlightsOffset > maxOffset) highlightsOffset = maxOffset;
    if (highlightsOffset < 0.0f) highlightsOffset = 0.0f;
}

void ProfileScreen::update(Rectangle area)
{
    AppServices& app = services();
    if (accountMissing || app.users.findAccount(accountId) == nullptr)
    {
        accountMissing = true;
        return;
    }
    std::string name = app.users.getDisplayName(accountId);

    // The story ring is asked again every frame (also while the menu is open),
    // so it can never show an expired or deleted story.
    refreshStoryRing();

    // The "..." menu: while open, only the menu reacts (feature R4).
    if (menuOpen)
    {
        // The page under the menu still follows the window size (it may be
        // resized while the menu is open); it just does not scroll or react.
        scroll.setBounds(area);
        layout(area);

        Rectangle panel = { area.x + area.width - 200.0f, area.y + 6.0f, 188.0f, 136.0f };
        blockButton.setBounds({ panel.x + 8.0f, panel.y + 8.0f, panel.width - 16.0f, 36.0f });
        muteButton.setBounds({ panel.x + 8.0f, panel.y + 50.0f, panel.width - 16.0f, 36.0f });
        restrictButton.setBounds({ panel.x + 8.0f, panel.y + 92.0f, panel.width - 16.0f, 36.0f });
        bool blocked = app.users.hasBlocked(app.me(), accountId);
        bool muted = app.users.hasMuted(app.me(), accountId);
        bool restricted = app.users.hasRestricted(app.me(), accountId);

        // Each menu entry shows what clicking it will do now.
        // "Block" is shown in pink (a strong action); "Unblock" in the normal colour.
        blockButton.setText("Block");
        blockButton.setStyle(Button::DANGER_TEXT);
        if (blocked)
        {
            blockButton.setText("Unblock");
            blockButton.setStyle(Button::TEXT);
        }
        muteButton.setText("Mute");
        if (muted)
        {
            muteButton.setText("Unmute");
        }
        restrictButton.setText("Restrict");
        if (restricted)
        {
            restrictButton.setText("Unrestrict");
        }
        blockButton.update();
        muteButton.update();
        restrictButton.update();

        if (blockButton.wasClicked())
        {
            menuOpen = false;
            if (blocked)
            {
                app.users.unblock(app.me(), accountId);
                manager.showToast(name + " is unblocked.");
            }
            else
            {
                // Handbook section 7: any follow between the two ends, and they
                // vanish from each other's feed, search, chats and notifications.
                app.users.block(app.me(), accountId);
                manager.showToast(name + " is blocked. You will not see each other.");
            }
            refresh();
        }
        else if (muteButton.wasClicked())
        {
            menuOpen = false;
            app.users.setMuted(app.me(), accountId, !muted);
            if (muted)
            {
                manager.showToast(name + " is unmuted.");
            }
            else
            {
                manager.showToast(name + "'s posts are hidden from your feed.");
            }
        }
        else if (restrictButton.wasClicked())
        {
            menuOpen = false;
            app.users.setRestricted(app.me(), accountId, !restricted);
            if (restricted)
            {
                manager.showToast(name + " is no longer restricted.");
            }
            else
            {
                manager.showToast(name + "'s comments on your posts are now only visible to the two of you.");
            }
        }
        else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && !CheckCollisionPointRec(GetMousePosition(), panel)
                 && GetMousePosition().y > area.y)
        {
            menuOpen = false;
        }
        return;
    }

    // Follow button text follows the state (Follow / Following / Request / Requested).
    if (!isOwnProfile())
    {
        Account* account = app.users.findAccount(accountId);
        bool blockedEitherWay = app.users.isBlockedEitherWay(app.me(), accountId);
        if (app.users.isFollowing(app.me(), accountId))
        {
            followButton.setText("Following");
            followButton.setStyle(Button::SECONDARY);
        }
        else if (app.users.hasRequested(app.me(), accountId))
        {
            followButton.setText("Requested");
            followButton.setStyle(Button::SECONDARY);
        }
        else if (account->isPrivate())
        {
            followButton.setText("Request to follow");
            followButton.setStyle(Button::PRIMARY);
        }
        else
        {
            followButton.setText("Follow");
            followButton.setStyle(Button::PRIMARY);
        }
        followButton.setEnabled(!blockedEitherWay);
        messageButton.setEnabled(!blockedEitherWay);   // blocked people cannot message each other (R4)
    }

    scroll.setBounds(area);
    scroll.update();
    layout(area);

    scroll.beginInput();
    avatar.update();   // only clickable while there is a story to open
    followersButton.update();
    followingButton.update();
    for (std::size_t i = 0; i < badgeChips.size(); i++)
    {
        badgeChips[i].update();
    }
    if (isOwnProfile())
    {
        editButton.update();
        exportButton.update();
        requestsRow.update();
        groupsRow.update();
        archivedRow.update();
        savedRow.update();
        insightsRow.update();
    }
    else
    {
        followButton.update();
        messageButton.update();
    }
    if (canSeePosts())
    {
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            tiles[i].update();
        }
    }
    scroll.endInput();

    // The highlights row: scroll it sideways first, then let its circles
    // react only inside the visible part of the row (circles scrolled out of
    // the row must not be clickable at the screen's edges).
    scrollHighlightsRow();
    if (highlightsTitleY >= 0.0f)
    {
        Widget::setInputClip(GetCollisionRec(highlightsRow, scroll.getBounds()));
        if (storiesCircle.isVisible())
        {
            storiesCircle.update();
        }
        for (std::size_t i = 0; i < highlightCircles.size(); i++)
        {
            highlightCircles[i].update();
        }
        Widget::clearInputClip();
    }

    // S1: the profile picture with a story ring opens this account's active
    // stories, oldest first, in the SAME viewer the Home story row uses.
    if (hasStoryRing && avatar.wasClicked())
    {
        DynamicArray<int> owner;
        owner.push_back(accountId);
        manager.push(new StoryViewerScreen(manager, owner, 0));
        return;
    }

    // R5 / S1: your stories and highlights, or one highlight in the viewer.
    // (Letting go after dragging the row is not a click.)
    if (storiesCircle.isVisible() && storiesCircle.wasClicked() && !highlightsDragMoved)
    {
        manager.push(new YourStoriesScreen(manager));
        return;
    }
    for (std::size_t i = 0; i < highlightCircles.size() && i < highlightIds.size(); i++)
    {
        if (highlightCircles[i].wasClicked() && !highlightsDragMoved)
        {
            manager.push(new StoryViewerScreen(manager, highlightIds[i]));
            return;
        }
    }

    // ----- React -----
    if (followersButton.wasClicked())
    {
        manager.push(new PeopleListScreen(manager, "Followers", app.users.getFollowerIds(accountId)));
    }
    if (followingButton.wasClicked())
    {
        manager.push(new PeopleListScreen(manager, "Following", app.users.getFollowingIds(accountId)));
    }
    if (editButton.wasClicked())
    {
        manager.push(new EditProfileScreen(manager));
    }
    if (exportButton.wasClicked())
    {
        exportSummary(manager, accountId);
    }
    if (!isOwnProfile() && followButton.wasClicked())
    {
        toggleFollow();
        layout(area);
    }
    if (requestsRow.isVisible() && requestsRow.wasClicked())
    {
        manager.push(new FollowRequestsScreen(manager));
    }
    if (archivedRow.isVisible() && archivedRow.wasClicked())
    {
        manager.push(new ArchivedPostsScreen(manager));
    }
    if (savedRow.isVisible() && savedRow.wasClicked())
    {
        manager.push(new SavedScreen(manager));
    }
    if (insightsRow.isVisible() && insightsRow.wasClicked())
    {
        manager.push(new AnalyticsScreen(manager));
    }
    if (groupsRow.isVisible() && groupsRow.wasClicked())
    {
        manager.push(new StudyGroupScreen(manager, -1));
    }
    if (!isOwnProfile() && messageButton.wasClicked())
    {
        Chat* chat = app.chats.openChat(app.me(), accountId);
        if (ErrorState::hasError() || chat == nullptr)
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
        }
        else
        {
            manager.push(new ChatScreen(manager, chat->getId()));
        }
    }
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        if (canSeePosts() && tiles[i].wasClicked())
        {
            openPost(posts[i].getPostId());
        }
    }
}

void ProfileScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    AppServices& app = services();
    Account* account = app.users.findAccount(accountId);

    if (accountMissing || account == nullptr)
    {
        drawEmptyState(area, Icons::USER, "Account not found", "This account was deleted.");
        return;
    }

    scroll.beginDraw();

    // S1: the story ring sits OUTSIDE the picture with a small gap, so the
    // picture keeps its size. The same colours as Home's story row: the
    // turning brand-colour ring = a story to watch, a thin grey ring = all
    // seen. (Highlights are separate circles further down the page.)
    if (hasStoryRing)
    {
        Rectangle picture = avatar.getBounds();
        Vector2 centre = { picture.x + picture.width / 2.0f, picture.y + picture.height / 2.0f };
        float radius = picture.width / 2.0f;
        if (storyRingUnseen)
        {
            Color ringColours[3] = { Widget::toRaylib(theme.getMarkStem()), Widget::toRaylib(theme.getMarkTop()),
                                     Widget::toRaylib(theme.getMarkMiddle()) };
            UiDraw::gradientRing(centre, radius + 4.0f, radius + 7.0f, ringColours, 3, storyRingTurn, 1.0f);
        }
        else
        {
            DrawRing(centre, radius + 4.0f, radius + 5.5f, 0.0f, 360.0f, 64, Widget::toRaylib(theme.getBorder()));
        }
    }
    avatar.draw();

    // Counts: posts, followers, following (feature R1), computed by the
    // managers' const functions. The two buttons are drawn first so their
    // hover colour sits behind the numbers.
    followersButton.draw();
    followingButton.draw();
    int counts[3] = { app.posts.countPostsBy(accountId), app.users.countFollowers(accountId),
                      app.users.countFollowing(accountId) };
    const char* labels[3] = { "Posts", "Followers", "Following" };
    float columnWidth = statsWidth / 3.0f;
    for (int i = 0; i < 3; i++)
    {
        Rectangle column = { statsX + columnWidth * i, headerY + 20.0f, columnWidth, 24.0f };
        Fonts::drawTitleCentred(std::to_string(counts[i]), column, Theme::FONT_TITLE, textMain);
        Rectangle label = { column.x, column.y + 28.0f, columnWidth, 16.0f };
        Fonts::drawTextCentred(labels[i], label, Theme::FONT_META, textMuted);
    }

    // Name with account badge (A3) and "Private" mark (A5), username and bio.
    std::string name = account->getDisplayName();
    Fonts::drawTitle(name, x, nameY, 18, textMain);   // Inter Bold
    float badgeX = x + Fonts::measureTitleWidth(name, 18) + Theme::SPACE_S;
    std::string type = account->getTypeName();
    Rectangle typeChip = { badgeX, nameY + 1.0f, Fonts::measureWidth(type, 11, true) + 14.0f, 20.0f };
    Widget::drawRoundedRect(typeChip, 10.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Fonts::drawTextCentred(type, typeChip, 11, textMuted, true);
    if (account->isPrivate())
    {
        Rectangle privateChip = { typeChip.x + typeChip.width + 6.0f, typeChip.y,
                                  Fonts::measureWidth("Private", 11, true) + 14.0f, 20.0f };
        Widget::drawRoundedOutline(privateChip, 10.0f, 1.0f, textMuted);
        Fonts::drawTextCentred("Private", privateChip, 11, textMuted, true);
    }
    std::string handle = "@" + account->getUsername();
    if (!account->getRollNumberText().empty())
    {
        handle += "  -  " + account->getRollNumberText();
    }
    Fonts::drawText(handle, x, nameY + 26.0f, Theme::FONT_META, textMuted);
    DynamicArray<std::string> bioLines = Fonts::wrapText(account->getBio(), area.width - Theme::SPACE_L * 2.0f,
                                                        Theme::FONT_BODY);
    for (std::size_t i = 0; i < bioLines.size(); i++)
    {
        Fonts::drawText(bioLines[i], x, nameY + 46.0f + i * 21.0f, Theme::FONT_BODY, textMain);
    }

    // Streak and badges (X8).
    drawSectionTitle("BADGES", x, badgesTitleY);
    std::string streak = std::to_string(streakDays) + "-day posting streak";
    // The streak in the brand orange (the colour of the app mark's stem).
    Color accent = Widget::toRaylib(theme.getAccent());
    float streakWidth = Fonts::measureWidth(streak, Theme::FONT_META, true);
    float streakX = area.x + area.width - Theme::SPACE_L - streakWidth;
    Icons::draw(Icons::CALENDAR, { streakX - 12.0f, badgesTitleY + 7.0f }, 14.0f, accent);
    Fonts::drawText(streak, streakX, badgesTitleY, Theme::FONT_META, accent, true);
    for (std::size_t i = 0; i < badgeChips.size(); i++)
    {
        if (badgeChips[i].isEnabled())
        {
            badgeChips[i].draw();   // earned: a filled chip
        }
        else
        {
            // Not earned yet: a quiet outlined chip with readable muted text
            // (instead of the whole chip at 40% opacity, which was hard to read).
            // The chip stays disabled, so its tooltip still explains it.
            Rectangle chip = badgeChips[i].getBounds();
            Widget::drawRoundedOutline(chip, chip.height / 2.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
            Fonts::drawTextCentred(badgeChips[i].getText(), chip, Theme::FONT_META, textMuted);
        }
    }

    if (isOwnProfile())
    {
        editButton.draw();
        exportButton.draw();
    }
    else
    {
        followButton.draw();
        messageButton.draw();
    }

    if (groupsRow.isVisible())
    {
        groupsRow.draw();
        Rectangle row = groupsRow.getBounds();
        Icons::draw(Icons::USERS, { row.x + 20.0f, row.y + 24.0f }, 20.0f, textMain);
        Fonts::drawText("Study groups", row.x + 40.0f, row.y + 14.0f, Theme::FONT_BODY, textMain, true);
        Fonts::drawText(">", row.x + row.width - 20.0f, row.y + 14.0f, Theme::FONT_BODY, textMuted, true);
    }
    if (archivedRow.isVisible())
    {
        archivedRow.draw();
        Rectangle row = archivedRow.getBounds();
        Icons::draw(Icons::BOOKMARK, { row.x + 20.0f, row.y + 24.0f }, 18.0f, textMain);
        int archivedCount = static_cast<int>(services().posts.getArchivedPosts(accountId, services().me()).size());
        Fonts::drawText("Archived posts (" + std::to_string(archivedCount) + ")", row.x + 40.0f, row.y + 14.0f,
                        Theme::FONT_BODY, textMain, true);
        Fonts::drawText(">", row.x + row.width - 20.0f, row.y + 14.0f, Theme::FONT_BODY, textMuted, true);
    }
    if (savedRow.isVisible())
    {
        savedRow.draw();
        Rectangle row = savedRow.getBounds();
        Icons::draw(Icons::BOOKMARK, { row.x + 20.0f, row.y + 24.0f }, 18.0f, textMain, true);
        int savedCount = services().saved.countSaved(services().me());
        Fonts::drawText("Saved (" + std::to_string(savedCount) + ")", row.x + 40.0f, row.y + 14.0f,
                        Theme::FONT_BODY, textMain, true);
        Fonts::drawText(">", row.x + row.width - 20.0f, row.y + 14.0f, Theme::FONT_BODY, textMuted, true);
    }
    if (insightsRow.isVisible())
    {
        insightsRow.draw();
        Rectangle row = insightsRow.getBounds();
        // A tiny bar-chart mark drawn in code (three bars).
        DrawRectangleRec({ row.x + 12.0f, row.y + 26.0f, 4.0f, 8.0f }, textMain);
        DrawRectangleRec({ row.x + 18.0f, row.y + 20.0f, 4.0f, 14.0f }, textMain);
        DrawRectangleRec({ row.x + 24.0f, row.y + 15.0f, 4.0f, 19.0f }, textMain);
        Fonts::drawText("Insights", row.x + 40.0f, row.y + 14.0f, Theme::FONT_BODY, textMain, true);
        Fonts::drawText(">", row.x + row.width - 20.0f, row.y + 14.0f, Theme::FONT_BODY, textMuted, true);
    }

    if (requestsRow.isVisible())
    {
        requestsRow.draw();
        Rectangle row = requestsRow.getBounds();
        Icons::draw(Icons::USER, { row.x + 20.0f, row.y + 24.0f }, 20.0f, textMain);
        Fonts::drawText("Follow requests", row.x + 40.0f, row.y + 14.0f, Theme::FONT_BODY, textMain, true);
        int pending = static_cast<int>(app.users.getRequesterIds(accountId).size());
        if (pending > 0)
        {
            std::string countText = std::to_string(pending);
            Rectangle countPill = { row.x + row.width - 52.0f, row.y + 12.0f, 26.0f, 24.0f };
            // Waiting requests: a pink count, like the unread badge on the bell.
            Widget::drawRoundedRect(countPill, 12.0f, Widget::toRaylib(theme.getLike()));
            Fonts::drawTextCentred(countText, countPill, Theme::FONT_FINE, WHITE, true);
        }
        Fonts::drawText(">", row.x + row.width - 20.0f, row.y + 14.0f, Theme::FONT_BODY, textMuted, true);
    }

    // Highlights row (R5).
    if (highlightsTitleY >= 0.0f)
    {
        drawSectionTitle("HIGHLIGHTS", x, highlightsTitleY);

        // Circles scrolled sideways out of the row are cut off at its edges.
        // raylib's scissor areas do not nest, so the scroll view's own clip
        // is switched on again after the row (scroll.beginDraw()).
        Rectangle rowClip = GetCollisionRec(highlightsRow, scroll.getBounds());
        BeginScissorMode(static_cast<int>(rowClip.x), static_cast<int>(rowClip.y),
                         static_cast<int>(rowClip.width), static_cast<int>(rowClip.height));
        if (storiesCircle.isVisible())
        {
            Rectangle slot = storiesCircle.getBounds();
            Vector2 centre = { slot.x + slot.width / 2.0f, slot.y + 30.0f };
            DrawRing(centre, 27.0f, 28.5f, 0.0f, 360.0f, 48, Widget::toRaylib(theme.getBorder()));
            DrawCircleV(centre, 25.0f, Widget::toRaylib(storiesCircle.isHovered() ? theme.getPrimarySoft()
                                                                                   : theme.getSurface()));
            Icons::draw(Icons::PLUS, centre, 20.0f, Widget::toRaylib(theme.getTextMain()));
            Fonts::drawTextCentred("Stories", { slot.x, slot.y + 64.0f, slot.width, 14.0f }, Theme::FONT_FINE,
                                   Widget::toRaylib(theme.getTextMain()));
        }
        for (std::size_t i = 0; i < highlightCircles.size() && i < highlightIds.size(); i++)
        {
            const Highlight* highlight = app.stories.findVisibleHighlight(highlightIds[i], app.me());
            if (highlight == nullptr)
            {
                continue;
            }
            Rectangle slot = highlightCircles[i].getBounds();
            Vector2 centre = { slot.x + slot.width / 2.0f, slot.y + 30.0f };
            DrawRing(centre, 27.0f, 28.5f, 0.0f, 360.0f, 48, Widget::toRaylib(theme.getBorder()));
            if (!TextureCache::drawCircle(highlight->getCoverImageName(), centre, 25.0f))
            {
                DrawCircleV(centre, 25.0f, Widget::toRaylib(theme.getPrimarySoft()));
            }
            if (highlightCircles[i].isHovered())
            {
                DrawCircleV(centre, 25.0f, Widget::toRaylib(theme.getOverlay(), 0.15f));
            }
            Fonts::drawTextCentred(Fonts::fitText(highlight->getTitle(), slot.width - 4.0f, Theme::FONT_FINE),
                                   { slot.x, slot.y + 64.0f, slot.width, 14.0f }, Theme::FONT_FINE,
                                   Widget::toRaylib(theme.getTextMain()));
        }
        EndScissorMode();
        scroll.beginDraw();
    }

    // Posts grid or a message.
    drawSectionTitle("POSTS", x, postsTitleY);
    if (canSeePosts())
    {
        for (std::size_t i = 0; i < tiles.size(); i++)
        {
            PostCard::drawTile(tiles[i].getBounds(), posts[i], tiles[i].isHovered());
        }
        if (tiles.empty())
        {
            Icons::draw(Icons::PLUS, { x + 9.0f, postsTitleY + 40.0f }, 18.0f, Widget::toRaylib(theme.getTextFaint()));
            Fonts::drawText("No posts yet.", x + 26.0f, postsTitleY + 32.0f, Theme::FONT_BODY, textMuted);
        }
    }
    else
    {
        std::string title = "This account is private";
        std::string message = "Follow this account to see its posts.";
        if (app.users.hasBlocked(app.me(), accountId))
        {
            title = "You blocked this account";
            message = "Unblock it from the ... menu to see its posts again.";
        }
        else if (app.users.hasBlocked(accountId, app.me()))
        {
            title = "Posts are not available";
            message = "You cannot see this account's posts.";
        }
        Rectangle panel = { area.x + Theme::SPACE_L, lockedY, area.width - Theme::SPACE_L * 2.0f, 130.0f };
        UiDraw::card(panel, static_cast<float>(Theme::RADIUS_CARD));
        DrawCircleV({ panel.x + panel.width / 2.0f, panel.y + 34.0f }, 22.0f, Widget::toRaylib(theme.getPrimarySoft()));
        Icons::draw(Icons::USER, { panel.x + panel.width / 2.0f, panel.y + 34.0f }, 24.0f, textMuted);
        Fonts::drawTextCentred(title, { panel.x, panel.y + 62.0f, panel.width, 22.0f }, Theme::FONT_EMPHASIS, textMain, true);
        Fonts::drawTextCentred(message, { panel.x, panel.y + 90.0f, panel.width, 20.0f }, Theme::FONT_META, textMuted);
    }

    scroll.endDraw();
    scroll.draw();

    // "..." menu on top of everything.
    if (menuOpen)
    {
        Rectangle panel = { area.x + area.width - 200.0f, area.y + 6.0f, 188.0f, 136.0f };
        UiDraw::raisedCard(panel, static_cast<float>(Theme::RADIUS_CARD));   // soft shadow + hairline
        blockButton.draw();
        muteButton.draw();
        restrictButton.draw();
    }
}
