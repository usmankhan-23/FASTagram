#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"

// ProfileScreen (screen 06). One class, used in two ways:
//   - as the fifth tab: the signed-in user's own profile, with the gear
//     (Settings), Switch account (A7), Edit profile (A4), Export summary (D5)
//     and, for a private account, the follow requests (R6);
//   - as a detail screen for anyone else: Follow / Unfollow (R2), the "..."
//     menu with Block, Mute and Restrict (R4), and the private-account rule (A5).
//
// Both show: avatar, name, account badge (A3), counts and the photo grid
// (R1), and the streak with badges (X8). The counts open the people lists (R3).
class ProfileScreen : public Screen
{
public:
    // ownTab = true for the Profile tab (always shows the signed-in user).
    ProfileScreen(ScreenManager& screenManager, int person, bool ownTab);

    // Opens the right screen for a person: the Profile tab for yourself,
    // otherwise a new ProfileScreen on top. Static so any screen can use it.
    static void openProfile(ScreenManager& screenManager, int person);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int BADGE_COUNT = 4;

    int getPerson() const;
    bool isOwnProfile() const;
    bool canSeePosts() const;
    void loadPosts();
    void updateBadges();
    void layout(Rectangle area);
    void toggleFollow();

    bool ownTab;
    int personIndex;          // used when ownTab is false
    int loadedFor;            // whose posts are loaded (-1 = none yet)

    ScrollView scroll;
    Avatar avatar;
    Button followersButton;
    Button followingButton;
    Button editButton;
    Button exportButton;
    Button followButton;
    Button messageButton;     // other people: open the chat (M2)
    Button requestsRow;
    Button groupsRow;         // own profile: study groups (X6)
    Button badgeChips[BADGE_COUNT];

    // "..." menu for other people (feature R4)
    bool menuOpen;
    Button blockButton;
    Button muteButton;
    Button restrictButton;
    bool blocked;
    bool muted;
    bool restricted;
    bool requested;           // a follow request was sent to a private account

    std::vector<PostCard> posts;
    std::vector<int> postIndexes;
    std::vector<Button> tiles;

    // Positions worked out in layout()
    float headerY;
    float nameY;
    float statsX;
    float statsWidth;
    float badgesTitleY;
    float postsTitleY;
    float lockedY;
};
