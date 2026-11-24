#include "ui/screens/ProfileScreen.h"

#include "core/Theme.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/EditProfileScreen.h"
#include "ui/screens/FollowRequestsScreen.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SettingsScreen.h"
#include "ui/screens/SocietyScreen.h"
#include "ui/screens/StudyGroupScreen.h"
#include "ui/screens/SwitchAccountScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/Widget.h"

static const float AVATAR_SIZE = 88.0f;
static const float TILE_GAP = 2.0f;

ProfileScreen::ProfileScreen(ScreenManager& screenManager, int person, bool isOwnTab)
    : Screen(screenManager),
      ownTab(isOwnTab),
      personIndex(person),
      loadedFor(-1),
      followersButton("", Button::TEXT),
      followingButton("", Button::TEXT),
      editButton("Edit profile", Button::SECONDARY),
      exportButton("Export summary", Button::SECONDARY),
      followButton("Follow", Button::PRIMARY),
      messageButton("Message", Button::SECONDARY),
      requestsRow("", Button::TEXT),
      groupsRow("", Button::TEXT),
      menuOpen(false),
      blockButton("Block", Button::TEXT),
      muteButton("Mute", Button::TEXT),
      restrictButton("Restrict", Button::TEXT),
      blocked(false), muted(false), restricted(false), requested(false),
      headerY(0.0f), nameY(0.0f), statsX(0.0f), statsWidth(0.0f),
      badgesTitleY(0.0f), postsTitleY(0.0f), lockedY(0.0f)
{
    followersButton.setTooltip("See followers");
    followingButton.setTooltip("See who this account follows");
    exportButton.setTooltip("Write a profile summary to a text file (D5)");

    const char* badgeNames[BADGE_COUNT] = { "First post", "3-day streak", "Popular", "7-day streak" };
    for (int i = 0; i < BADGE_COUNT; i++)
    {
        badgeChips[i] = Button(badgeNames[i], Button::CHIP);
    }
}

void ProfileScreen::openProfile(ScreenManager& screenManager, int person)
{
    if (person < 0)
    {
        return;
    }
    if (person == SampleContent::getCurrentUser())
    {
        screenManager.switchTab(ScreenManager::PROFILE_TAB);
    }
    else if (SampleContent::getPersonType(person) == "Society")
    {
        // A Society account has its own page (screen 12, feature X5).
        screenManager.push(new SocietyScreen(screenManager, person));
    }
    else
    {
        screenManager.push(new ProfileScreen(screenManager, person, false));
    }
}

// The Profile tab always shows whoever is signed in right now (this
// changes after Switch account); a detail profile always shows one person.
int ProfileScreen::getPerson() const
{
    if (ownTab)
    {
        return SampleContent::getCurrentUser();
    }
    return personIndex;
}

bool ProfileScreen::isOwnProfile() const
{
    return getPerson() == SampleContent::getCurrentUser();
}

// Feature A5 and R4: one rule decides whether the posts can be seen.
// (In Stage 3 this is a single method on the Account, asked by every screen.)
bool ProfileScreen::canSeePosts() const
{
    if (isOwnProfile())
    {
        return true;
    }
    if (blocked)
    {
        return false;
    }
    if (SampleContent::isPrivate(getPerson()) && !SampleContent::isFollowedIndex(getPerson()))
    {
        return false;
    }
    return true;
}

std::string ProfileScreen::getTitle() const
{
    if (ownTab)
    {
        return "@" + SampleContent::getPersonUsername(getPerson());
    }
    return SampleContent::getPersonName(getPerson());
}

void ProfileScreen::addTopBarActions(TopBar& bar) const
{
    if (ownTab)
    {
        bar.setIconAction(0, Icons::GEAR, "Settings");
        bar.setIconAction(1, Icons::USERS, "Switch account");
    }
    else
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
    loadPosts();   // the name or the signed-in account may have changed
}

void ProfileScreen::loadPosts()
{
    posts.clear();
    postIndexes.clear();
    tiles.clear();
    loadedFor = getPerson();

    std::string name = SampleContent::getPersonName(loadedFor);
    for (int i = 0; i < SampleContent::POST_COUNT; i++)
    {
        PostCard card;
        SampleContent::loadPost(i, card);
        if (card.getAuthorName() == name)
        {
            posts.push_back(card);
            postIndexes.push_back(i);
            tiles.push_back(Button("", Button::TEXT));
        }
    }
    updateBadges();
}

// Feature X8: each badge decides for itself whether it is earned. (In Stage 3
// every badge is its own class with a virtual isEarned() - no if-ladder.)
void ProfileScreen::updateBadges()
{
    int streak = SampleContent::getStreakDays(getPerson());
    bool popular = false;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i].getLikeCount() >= 50)
        {
            popular = true;
        }
    }

    bool earned[BADGE_COUNT] = { !posts.empty(), streak >= 3, popular, streak >= 7 };
    const char* rules[BADGE_COUNT] = { "Share a first post", "Post on 3 days in a row",
                                       "Get 50 likes on one post", "Post on 7 days in a row" };
    for (int i = 0; i < BADGE_COUNT; i++)
    {
        badgeChips[i].setSelected(earned[i]);
        badgeChips[i].setEnabled(earned[i]);
        if (earned[i])
        {
            badgeChips[i].setTooltip(std::string("Earned: ") + rules[i]);
        }
        else
        {
            badgeChips[i].setTooltip(std::string("Not earned yet: ") + rules[i]);
        }
    }
}

void ProfileScreen::toggleFollow()
{
    int person = getPerson();
    std::string name = SampleContent::getPersonName(person);

    // A private account needs a follow request first (features A5, R6).
    if (SampleContent::isPrivate(person) && !SampleContent::isFollowedIndex(person))
    {
        requested = !requested;
        if (requested)
        {
            manager.showToast("Follow request sent to " + name);
        }
        else
        {
            manager.showToast("Follow request cancelled");
        }
        return;
    }

    // Feature R2: one call updates both accounts and every count.
    bool nowFollowing = !SampleContent::isFollowedIndex(person);
    SampleContent::setFollowed(person, nowFollowing);
    if (nowFollowing)
    {
        manager.showToast("You are now following " + name);
    }
    else
    {
        manager.showToast("You unfollowed " + name);
    }
}

void ProfileScreen::layout(Rectangle area)
{
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_L;
    int person = getPerson();

    // Avatar with the three counts beside it.
    headerY = y;
    avatar.setName(SampleContent::getPersonName(person));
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
    std::vector<std::string> bioLines = Fonts::wrapText(SampleContent::getPersonBio(person), width, Theme::FONT_BODY);
    y += bioLines.size() * 21.0f + Theme::SPACE_M;

    // Badges (feature X8).
    badgesTitleY = y;
    y += 24.0f;
    float chipX = x;
    for (int i = 0; i < BADGE_COUNT; i++)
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
    if (isOwnProfile())
    {
        float half = (width - Theme::SPACE_M) / 2.0f;
        editButton.setBounds({ x, y, half, buttonHeight });
        exportButton.setBounds({ x + half + Theme::SPACE_M, y, half, buttonHeight });
    }
    else
    {
        float half = (width - Theme::SPACE_M) / 2.0f;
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

    // Follow requests row (own private account, feature R6).
    requestsRow.setVisible(isOwnProfile() && SampleContent::isPrivate(person));
    if (requestsRow.isVisible())
    {
        requestsRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
        y += 48.0f + Theme::SPACE_S;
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

void ProfileScreen::update(Rectangle area)
{
    if (loadedFor != getPerson())
    {
        loadPosts();
    }

    // The "..." menu: while open, only the menu reacts (feature R4).
    if (menuOpen)
    {
        Rectangle panel = { area.x + area.width - 200.0f, area.y + 6.0f, 188.0f, 136.0f };
        blockButton.setBounds({ panel.x + 8.0f, panel.y + 8.0f, panel.width - 16.0f, 36.0f });
        muteButton.setBounds({ panel.x + 8.0f, panel.y + 50.0f, panel.width - 16.0f, 36.0f });
        restrictButton.setBounds({ panel.x + 8.0f, panel.y + 92.0f, panel.width - 16.0f, 36.0f });
        // Each menu entry shows what clicking it will do now.
        blockButton.setText("Block");
        if (blocked)
        {
            blockButton.setText("Unblock");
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

        std::string name = SampleContent::getPersonName(getPerson());
        if (blockButton.wasClicked())
        {
            blocked = !blocked;
            menuOpen = false;
            if (blocked)
            {
                // Blocking also ends any follow between the two people.
                SampleContent::setFollowed(getPerson(), false);
                manager.showToast(name + " is blocked. You will not see each other.");
            }
            else
            {
                manager.showToast(name + " is unblocked.");
            }
        }
        else if (muteButton.wasClicked())
        {
            muted = !muted;
            menuOpen = false;
            if (muted)
            {
                manager.showToast(name + "'s posts are hidden from your feed.");
            }
            else
            {
                manager.showToast(name + " is unmuted.");
            }
        }
        else if (restrictButton.wasClicked())
        {
            restricted = !restricted;
            menuOpen = false;
            if (restricted)
            {
                manager.showToast(name + "'s comments are now only visible to the two of you.");
            }
            else
            {
                manager.showToast(name + " is no longer restricted.");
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
    int person = getPerson();
    if (!isOwnProfile())
    {
        bool following = SampleContent::isFollowedIndex(person);
        bool needsRequest = SampleContent::isPrivate(person) && !following;
        if (following)
        {
            followButton.setText("Following");
            followButton.setStyle(Button::SECONDARY);
        }
        else if (needsRequest && requested)
        {
            followButton.setText("Requested");
            followButton.setStyle(Button::SECONDARY);
        }
        else if (needsRequest)
        {
            followButton.setText("Request to follow");
            followButton.setStyle(Button::PRIMARY);
        }
        else
        {
            followButton.setText("Follow");
            followButton.setStyle(Button::PRIMARY);
        }
        followButton.setEnabled(!blocked);
        messageButton.setEnabled(!blocked);   // blocked people cannot message each other (R4)
    }

    scroll.setBounds(area);
    scroll.update();
    layout(area);

    scroll.beginInput();
    followersButton.update();
    followingButton.update();
    for (int i = 0; i < BADGE_COUNT; i++)
    {
        badgeChips[i].update();
    }
    if (isOwnProfile())
    {
        editButton.update();
        exportButton.update();
        requestsRow.update();
        groupsRow.update();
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

    // ----- React -----
    if (followersButton.wasClicked() || followingButton.wasClicked())
    {
        // Sample lists: in Stage 3 the UserManager gives the real ones.
        std::vector<int> people;
        for (int i = 0; i < SampleContent::PERSON_COUNT; i++)
        {
            if (i == person)
            {
                continue;
            }
            if (followingButton.wasClicked() && isOwnProfile() && !SampleContent::isFollowedIndex(i))
            {
                continue;   // your own "Following" list = people you follow
            }
            people.push_back(i);
        }
        std::string title = "Followers";
        if (followingButton.wasClicked())
        {
            title = "Following";
        }
        manager.push(new PeopleListScreen(manager, title, people));
    }
    if (editButton.wasClicked())
    {
        manager.push(new EditProfileScreen(manager));
    }
    if (exportButton.wasClicked())
    {
        // Feature D5: Stage 3 writes export_<username>.txt with stream insertion.
        manager.showToast("Summary for @" + SampleContent::getPersonUsername(person) +
                          " is ready - saving it to a file comes in Stage 3.");
    }
    if (!isOwnProfile() && followButton.wasClicked())
    {
        toggleFollow();
    }
    if (requestsRow.isVisible() && requestsRow.wasClicked())
    {
        manager.push(new FollowRequestsScreen(manager));
    }
    if (groupsRow.isVisible() && groupsRow.wasClicked())
    {
        manager.push(new StudyGroupScreen(manager, 0));
    }
    if (!isOwnProfile() && messageButton.wasClicked())
    {
        manager.push(new ChatScreen(manager, SampleContent::findOrCreateChat(person)));
    }
    for (int i = 0; i < BADGE_COUNT; i++)
    {
        if (badgeChips[i].wasClicked())
        {
            manager.showToast("Badge \"" + badgeChips[i].getText() + "\" - earned!");
        }
    }
    for (std::size_t i = 0; i < tiles.size(); i++)
    {
        if (canSeePosts() && tiles[i].wasClicked())
        {
            manager.push(new PostDetailScreen(manager, postIndexes[i]));
        }
    }
}

void ProfileScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    int person = getPerson();

    scroll.beginDraw();

    avatar.draw();

    // Counts: posts, followers, following (feature R1). The two buttons are
    // drawn first so their hover colour sits behind the numbers.
    followersButton.draw();
    followingButton.draw();
    int counts[3] = { static_cast<int>(posts.size()), SampleContent::getFollowerCount(person),
                      SampleContent::getFollowingCount(person) };
    const char* labels[3] = { "Posts", "Followers", "Following" };
    float columnWidth = statsWidth / 3.0f;
    for (int i = 0; i < 3; i++)
    {
        Rectangle column = { statsX + columnWidth * i, headerY + 20.0f, columnWidth, 24.0f };
        Fonts::drawTextCentred(std::to_string(counts[i]), column, Theme::FONT_TITLE, textMain, true);
        Rectangle label = { column.x, column.y + 28.0f, columnWidth, 16.0f };
        Fonts::drawTextCentred(labels[i], label, Theme::FONT_CAPTION, textMuted);
    }

    // Name with account badge (A3) and "Private" mark (A5), username and bio.
    std::string name = SampleContent::getPersonName(person);
    Fonts::drawText(name, x, nameY, 18, textMain, true);
    float badgeX = x + Fonts::measureWidth(name, 18, true) + Theme::SPACE_S;
    std::string type = SampleContent::getPersonType(person);
    Rectangle typeChip = { badgeX, nameY + 1.0f, Fonts::measureWidth(type, 11, true) + 14.0f, 20.0f };
    Widget::drawRoundedRect(typeChip, 10.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Fonts::drawTextCentred(type, typeChip, 11, Widget::toRaylib(theme.getPrimary()), true);
    if (SampleContent::isPrivate(person))
    {
        Rectangle privateChip = { typeChip.x + typeChip.width + 6.0f, typeChip.y,
                                  Fonts::measureWidth("Private", 11, true) + 14.0f, 20.0f };
        Widget::drawRoundedOutline(privateChip, 10.0f, 1.0f, textMuted);
        Fonts::drawTextCentred("Private", privateChip, 11, textMuted, true);
    }
    Fonts::drawText("@" + SampleContent::getPersonUsername(person), x, nameY + 26.0f, Theme::FONT_CAPTION + 1, textMuted);
    std::vector<std::string> bioLines = Fonts::wrapText(SampleContent::getPersonBio(person),
                                                        area.width - Theme::SPACE_L * 2.0f, Theme::FONT_BODY);
    for (std::size_t i = 0; i < bioLines.size(); i++)
    {
        Fonts::drawText(bioLines[i], x, nameY + 46.0f + i * 21.0f, Theme::FONT_BODY, textMain);
    }

    // Streak and badges (X8).
    drawSectionTitle("BADGES", x, badgesTitleY);
    std::string streak = std::to_string(SampleContent::getStreakDays(person)) + "-day posting streak";
    float streakWidth = Fonts::measureWidth(streak, Theme::FONT_CAPTION + 1, true);
    float streakX = area.x + area.width - Theme::SPACE_L - streakWidth;
    Icons::draw(Icons::CALENDAR, { streakX - 12.0f, badgesTitleY + 7.0f }, 14.0f, Widget::toRaylib(theme.getWarning()));
    Fonts::drawText(streak, streakX, badgesTitleY, Theme::FONT_CAPTION + 1, Widget::toRaylib(theme.getWarning()), true);
    for (int i = 0; i < BADGE_COUNT; i++)
    {
        badgeChips[i].draw();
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
        Icons::draw(Icons::USERS, { row.x + 20.0f, row.y + 24.0f }, 20.0f, Widget::toRaylib(theme.getPrimary()));
        Fonts::drawText("Groups", row.x + 40.0f, row.y + 14.0f, Theme::FONT_BODY, textMain, true);
        Fonts::drawText(">", row.x + row.width - 20.0f, row.y + 14.0f, Theme::FONT_BODY, textMuted, true);
    }

    if (requestsRow.isVisible())
    {
        requestsRow.draw();
        Rectangle row = requestsRow.getBounds();
        // Same layout as the Groups row: icon, then the label.
        Icons::draw(Icons::USER, { row.x + 20.0f, row.y + 24.0f }, 20.0f, Widget::toRaylib(theme.getPrimary()));
        Fonts::drawText("Follow requests", row.x + 40.0f, row.y + 14.0f, Theme::FONT_BODY, textMain, true);
        int pending = SampleContent::getPendingRequestCount();
        if (pending > 0)
        {
            std::string countText = std::to_string(pending);
            Rectangle countPill = { row.x + row.width - 52.0f, row.y + 12.0f, 26.0f, 24.0f };
            Widget::drawRoundedRect(countPill, 12.0f, Widget::toRaylib(theme.getPrimary()));
            Fonts::drawTextCentred(countText, countPill, Theme::FONT_CAPTION, Widget::toRaylib(theme.getOnPrimary()), true);
        }
        Fonts::drawText(">", row.x + row.width - 20.0f, row.y + 14.0f, Theme::FONT_BODY, textMuted, true);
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
            Fonts::drawText("No posts yet.", x, postsTitleY + 30.0f, Theme::FONT_BODY, textMuted);
        }
    }
    else
    {
        std::string title = "This account is private";
        std::string message = "Follow this account to see its posts.";
        if (blocked)
        {
            title = "You blocked this account";
            message = "Unblock it from the ... menu to see its posts again.";
        }
        Rectangle panel = { area.x + Theme::SPACE_L, lockedY, area.width - Theme::SPACE_L * 2.0f, 130.0f };
        Widget::drawRoundedRect(panel, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getSurface()));
        Icons::draw(Icons::USER, { panel.x + panel.width / 2.0f, panel.y + 34.0f }, 30.0f, textMuted);
        Fonts::drawTextCentred(title, { panel.x, panel.y + 62.0f, panel.width, 22.0f }, Theme::FONT_EMPHASIS, textMain, true);
        Fonts::drawTextCentred(message, { panel.x, panel.y + 90.0f, panel.width, 20.0f }, Theme::FONT_CAPTION + 1, textMuted);
    }

    scroll.endDraw();
    scroll.draw();

    // "..." menu on top of everything.
    if (menuOpen)
    {
        Rectangle panel = { area.x + area.width - 200.0f, area.y + 6.0f, 188.0f, 136.0f };
        Widget::drawRoundedRect({ panel.x, panel.y + 2.0f, panel.width, panel.height }, 12.0f,
                                Widget::toRaylib(theme.getOverlay(), 0.5f));
        Widget::drawRoundedRect(panel, 12.0f, Widget::toRaylib(theme.getSurface()));
        Widget::drawRoundedOutline(panel, 12.0f, 1.0f, Widget::toRaylib(theme.getBorder()));
        blockButton.draw();
        muteButton.draw();
        restrictButton.draw();
    }
}
