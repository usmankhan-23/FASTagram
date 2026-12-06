#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// ProfileScreen (screen 06). One class, used in two ways:
//   - as the fifth tab: the signed-in user's own profile, with the gear
//     (Settings), Switch account (A7), Edit profile (A4), Export summary (D5),
//     study groups (X6) and, for a private account, the follow requests (R6);
//   - as a detail screen for anyone else: Follow / Unfollow / Request (R2,
//     R6), Message (M2) and the "..." menu with Block, Mute and Restrict (R4).
//
// R1: a profile is an account TOGETHER WITH its posts - the screen asks the
// managers for both (by the account's Id) and never copies the account.
// The counts are worked out by the managers' const functions.
// A5/R4: whether the posts can be seen is decided by the one VisibilityRule.
// X8: the streak and badges come from the BadgeManager (each badge decides
// for itself whether it is earned).
class ProfileScreen : public Screen
{
public:
    // ownTab = true for the Profile tab (the signed-in user's own profile).
    ProfileScreen(ScreenManager& screenManager, int accountId, bool ownTab);

    // Opens the right screen for an account: the Profile tab for yourself,
    // the society page for a society (X5), otherwise a new ProfileScreen on
    // top. Static so any screen can use it.
    static void openProfile(ScreenManager& screenManager, int accountId);

    // D5: writes export_<username>.txt for an account (used here and in Settings).
    static void exportSummary(ScreenManager& screenManager, int accountId);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    bool isOwnProfile() const;
    bool canSeePosts() const;
    void refresh();
    void layout(Rectangle area);
    void toggleFollow();

    bool ownTab;
    int accountId;
    bool accountMissing;

    ScrollView scroll;
    Avatar avatar;

    // S1 on the profile: a story ring around the profile picture while this
    // account has an active story the viewer may see. Asked from the one
    // StoryManager EVERY frame (no copy), so creating, deleting or expiring
    // a story changes the ring at once. Clicking the picture then opens the
    // same story viewer as Home, with all of this account's active stories.
    void refreshStoryRing();
    bool hasStoryRing;       // at least one active, visible story
    bool storyRingUnseen;    // someone else's story the viewer has not seen yet
    float storyRingTurn;     // turns the coloured ring slowly (like Home)
    Button followersButton;
    Button followingButton;
    Button editButton;
    Button exportButton;
    Button followButton;
    Button messageButton;     // other people: open the chat (M2)
    Button requestsRow;
    Button groupsRow;         // own profile: study groups (X6)
    Button archivedRow;       // own profile: archived posts (P9)
    Button savedRow;          // own profile: saved posts and collections (P8)
    Button insightsRow;       // own profile: creator analytics (Insights)
    DynamicArray<Button> badgeChips;
    int streakDays;

    // "..." menu for other people (feature R4)
    bool menuOpen;
    Button blockButton;
    Button muteButton;
    Button restrictButton;

    DynamicArray<PostCard> posts;
    DynamicArray<Button> tiles;

    // R5 highlights row (and, on your own profile, a "Stories" circle that
    // opens your stories and highlights). Ids only - asked again each frame.
    Button storiesCircle;
    DynamicArray<int> highlightIds;
    DynamicArray<Button> highlightCircles;
    float highlightsTitleY;

    // The highlights are ONE row that scrolls sideways (horizontal wheel,
    // Shift + wheel, or drag) - the same rules as the story row on Home.
    // A drag that moved the row is not also a click on a circle.
    void scrollHighlightsRow();
    Rectangle highlightsRow;        // the visible strip (set in layout())
    float highlightsOffset;         // how far the row is scrolled sideways
    float highlightsContentWidth;   // all circles side by side
    bool highlightsDragging;
    bool highlightsDragMoved;
    float highlightsDragStartX;
    float highlightsDragStartOffset;

    // Positions worked out in layout()
    float headerY;
    float nameY;
    float statsX;
    float statsWidth;
    float badgesTitleY;
    float postsTitleY;
    float lockedY;
};
