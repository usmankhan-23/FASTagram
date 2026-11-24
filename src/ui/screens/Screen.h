#pragma once

#include <string>

#include "raylib.h"
#include "ui/widgets/Icons.h"

// These two classes are only used through references here, so a
// "forward declaration" (just telling the compiler the name exists) is
// enough. This also stops Screen.h and ScreenManager.h including each other.
class ScreenManager;
class TopBar;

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

    // Shared navigation helpers (feature P6): a "#tag" opens the tag page,
    // an "@name" opens that person's profile; an author name opens the profile.
    void openLink(const std::string& link);
    void openAuthor(const std::string& authorName);

    // Small drawing helpers shared by all screens.
    static void drawEmptyState(Rectangle area, Icons::Type icon, const std::string& title,
                               const std::string& message);
    static void drawSectionTitle(const std::string& text, float x, float y);
    static void drawDivider(float x, float y, float width);
};
