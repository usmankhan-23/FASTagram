#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "raylib.h"
#include "models/Post.h"
#include "services/AppServices.h"
#include "ui/widgets/Icons.h"

// These two classes are only used through references here, so a
// "forward declaration" (just telling the compiler the name exists) is
// enough. This also stops Screen.h and ScreenManager.h including each other.
class ScreenManager;
class TopBar;
class PostCard;

// Screen is the base class of every page in FASTagram (Home, Explore,
// Profile, Settings, ...).
//
// OOP concepts:
// - ABSTRACT CLASS: getTitle(), update() and draw() are pure virtual, so
//   only real screens can be created.
// - INHERITANCE + POLYMORPHISM (feature F3): the ScreenManager keeps every
//   screen as a Screen* and simply calls update()/draw(); the right
//   version for Home, Profile, ... runs automatically.
// - VIRTUAL DESTRUCTOR: the ScreenManager deletes screens through Screen*
//   pointers, so the derived destructor must run too.
// - Screens are never copied (they are created with "new" and owned by the
//   ScreenManager), so copying is switched off with "= delete".
class Screen
{
public:
    explicit Screen(ScreenManager& screenManager);
    virtual ~Screen();

    Screen(const Screen&) = delete;
    Screen& operator=(const Screen&) = delete;

    // The title shown in the top bar.
    virtual std::string getTitle() const = 0;

    // "area" is the space between the top bar and the bottom bar.
    virtual void update(Rectangle area) = 0;
    virtual void draw(Rectangle area) const = 0;

    // Optional extras, with simple default behaviour in Screen.cpp:
    virtual bool showsTopBar() const;          // false for the login screen
    virtual bool showsLogo() const;            // true for Home (logo instead of title)
    virtual void addTopBarActions(TopBar& bar) const;   // icons/text on the right
    virtual void onTopBarAction(int slot);     // one of those actions was clicked
    virtual void onShow();                     // the screen became visible again

    // Answers from the shared dialog and toast (see ScreenManager).
    virtual void onConfirmResult(int requestId, bool confirmed);
    virtual void onToastAction(int actionId);

protected:
    // Every screen can ask its manager to open or close screens,
    // switch tabs, or show the shared toast and dialog.
    ScreenManager& manager;

    // The Session and the managers (owned by the Application), reached
    // through the ScreenManager.
    AppServices& services() const;

    // Shared navigation helpers (feature P6): a "#tag" opens the tag page,
    // an "@name" opens that person's profile.
    void openLink(const std::string& link);
    void openProfile(int accountId);
    void openPost(int postId);

    // Fills a card from a post: looks up the author by Id and counts the
    // comments this viewer may see.
    void fillCard(PostCard& card, const Post& post) const;

    // Passes what happened on a card this frame to the right place: a like
    // or vote to the PostManager, a link or author click to a new screen.
    // Returns true if the post changed (the screen should refresh its cards).
    // "ignoredLink" is a link that should do nothing (e.g. the tag page's own
    // tag); "openOnRequest" is false on the post's own detail screen.
    bool handleCard(PostCard& card, const std::string& ignoredLink = "", bool openOnRequest = true);

    // After a screen rebuilds its post cards (e.g. after a like), each new
    // card continues the animations of the old card for the same post (the
    // heart pop, the like-count tick). Changes nothing else.
    static void keepCardMotion(DynamicArray<PostCard>& newCards, const DynamicArray<PostCard>& oldCards);

    // Small drawing helpers shared by all screens.
    // P8: the toast after saving a post offers "Add to collection"; its
    // action number (no screen uses it for anything else) and the post.
    static const int SAVE_TOAST_ACTION = 7700;
    int lastSavedPostId;

    static void drawEmptyState(Rectangle area, Icons::Type icon, const std::string& title,
                               const std::string& message);
    static void drawSectionTitle(const std::string& text, float x, float y);
    static void drawDivider(float x, float y, float width);
};
