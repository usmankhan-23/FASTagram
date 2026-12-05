#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "raylib.h"
#include "core/UsageListener.h"
#include "services/NotificationObserver.h"
#include "services/AppServices.h"
#include "ui/screens/Screen.h"
#include "ui/screens/ScreenAction.h"
#include "ui/widgets/BottomBar.h"
#include "ui/widgets/Modal.h"
#include "ui/widgets/Toast.h"
#include "ui/widgets/TopBar.h"

// ScreenManager runs the main window (feature F3): the top bar, the screen
// area, the five-tab bottom bar, and the shared Toast and Modal (T4).
//
// TWO MODES (handbook section 2, Navigation):
//   - Before logging in, the "auth" screens are shown: the Login screen,
//     and the Sign-up form pushed on top of it. There is no tab bar.
//   - After logging in, the main window is shown: top bar, five tabs and
//     detail screens. Logging out returns to the Login screen.
//
// OWNERSHIP (dynamic memory, stated here as the handbook asks):
//   - authStack    : the Login screen (created once, kept until the end) and
//                    the screens pushed on top of it before logging in.
//   - tabs[]       : the five tab screens. Created with "new" when an account
//                    signs in and kept ALIVE while it stays signed in, so
//                    each tab remembers its state while you look at another.
//                    They are made fresh for each account (log in, switch).
//   - detailStack  : every other screen ("detail screens", e.g. Settings).
//                    push() takes ownership of a screen created with "new";
//                    going back deletes the top one.
//   - pendingPush  : screens waiting to be opened at the end of this frame.
//   - actions[]    : the shortcut action objects (T3), created in the constructor.
//   The destructor deletes every screen and action that is still owned.
//
// SERVICES: the manager holds a reference to the AppServices bundle (the
// Session and the managers, owned by the Application) and hands it to every
// screen it creates, through getServices().
//
// Copying a ScreenManager is forbidden ("= delete"): two copies would hold
// the same pointers and both would try to delete the same screens. This is
// the "rule of three": a class that deletes memory in its destructor must
// also decide what copying means - here, that it is not allowed.
//
// DEFERRED CHANGES: when a screen asks to open, close or switch screens in
// the middle of its own update(), the request is only written down. It is
// carried out after all updates of the frame are finished, so a screen is
// never deleted while its own code is still running.
//
// T5: the ScreenManager is a UsageListener. The UsageClock announces when the
// chosen time in the program has passed, and the shared Toast shows the
// reminder (the clock never knows who listens).
//
// F6: the ScreenManager is also a NotificationObserver. When notifications
// change, it asks for the signed-in account's unread count once and gives
// it to the bottom bar (also when the account changes).
class ScreenManager : public UsageListener, public NotificationObserver
{
public:
    // Tab positions in the bottom bar.
    enum Tab { HOME_TAB = 0, EXPLORE_TAB = 1, NEW_POST_TAB = 2, NOTIFICATIONS_TAB = 3, PROFILE_TAB = 4 };

    // T3: the shortcut actions (one object per action, used by keys and menus).
    enum ActionId { BACK_ACTION = 0, NEW_POST_ACTION = 1, FULL_SCREEN_ACTION = 2, LAYOUT_OVERLAY_ACTION = 3 };
    static const int ACTION_COUNT = 4;

    explicit ScreenManager(AppServices& appServices);
    ~ScreenManager();

    ScreenManager(const ScreenManager&) = delete;
    ScreenManager& operator=(const ScreenManager&) = delete;

    // Called once per frame by the Application with the app column.
    void update(Rectangle column);
    void draw(Rectangle column) const;

    // --- Navigation (requests are carried out at the end of the frame) ---
    void push(Screen* screen);      // opens a detail screen; takes ownership
    void goBack();                  // closes the top detail screen (back arrow / Esc)
    void switchTab(int tab);        // shows a tab and closes all detail screens
    int getCurrentTab() const;
    bool canGoBack() const;

    // Login screen -> main window (Home tab), and back again on log out.
    // enterMainWindow() is also used after switching account (A7): the
    // tabs are made fresh for the account that is now signed in.
    void enterMainWindow();
    void logOut();
    bool isInMainWindow() const;

    // The Session and managers, for the screens.
    AppServices& getServices();

    // T3: runs one of the shared action objects (keys and menus both call this).
    void runAction(int actionId);
    const ScreenAction& getAction(int actionId) const;

    // Closes every screen (used before the last save on exit, so a pending
    // "Undo" delete becomes final first).
    void closeAllScreens();

    // --- Shared toast and dialog (T4) ---
    // Simple message without an action.
    void showToast(const std::string& message);
    // T5: called by the UsageClock when the chosen time has passed.
    void onUsageLimitReached(int minutesUsed) override;
    // F6: called by the NotificationManager after every change.
    void onNotificationsChanged() override;
    // Message with an action button (e.g. "Undo"). When it is clicked,
    // owner->onToastAction(actionId) is called (if the owner still exists).
    void showToast(const std::string& message, const std::string& actionText,
                   Screen* owner, int actionId, float seconds);
    // "Are you sure?" dialog. When answered, owner->onConfirmResult(requestId, confirmed).
    void askToConfirm(Screen* owner, int requestId, const std::string& title,
                      const std::string& message, const std::string& confirmText,
                      bool dangerous);

    // Feature D3: a startup problem is shown instead of the screens.
    void setStartupError(const std::string& message);

private:
    Screen* getActiveScreen() const;
    bool isBottomBarVisible() const;
    void createTabs();
    void refreshUnreadBadge();   // F6
    void deleteTabs();

    // The three areas of the window for the current screen.
    Rectangle getTopBarArea(Rectangle column) const;
    Rectangle getContentArea(Rectangle column) const;
    Rectangle getBottomBarArea(Rectangle column) const;

    void configureTopBar();
    void handleShortcuts();
    void applyPendingChanges();

    // Screen transitions (drawing only; see ScreenTransition.h).
    void startTransitionIfNeeded(Rectangle column);   // just before applyPendingChanges()
    void finishTransitionCheck();                      // just after it
    void drawScene(Rectangle column) const;           // background + screen + bars
    void deleteScreen(Screen* screen);
    void drawStartupError(Rectangle column) const;

    // Closes every screen on a stack except the first "keep" ones.
    void closeScreens(DynamicArray<Screen*>& stack, std::size_t keep);

    AppServices& services;
    ScreenAction* actions[ACTION_COUNT];

    DynamicArray<Screen*> authStack;
    Screen* tabs[BottomBar::TAB_COUNT];
    DynamicArray<Screen*> detailStack;
    int currentTab;
    bool inMainWindow;

    // Requests written down during the frame (see DEFERRED CHANGES above).
    DynamicArray<Screen*> pendingPush;
    int pendingBackCount;
    int pendingTab;          // -1 = no tab change requested
    int pendingMode;         // 0 = no change, 1 = enter main window, 2 = log out

    TopBar topBar;
    BottomBar bottomBar;
    Modal modal;
    Toast toast;

    // Who should hear about the dialog answer / toast action.
    // Set back to nullptr if that screen is closed in the meantime.
    Screen* modalOwner;
    int modalRequestId;
    Screen* toastOwner;
    int toastActionId;

    std::string startupError;

    // The screen shown when a transition picture was taken (only compared,
    // never used to call the screen; nullptr outside that moment).
    Screen* screenBeforeTransition;
};
