#include "ui/screens/ScreenManager.h"

#include <iostream>

#include "core/Theme.h"
#include "ui/screens/ExploreScreen.h"
#include "ui/screens/HomeScreen.h"
#include "ui/screens/LoginScreen.h"
#include "ui/screens/NewPostScreen.h"
#include "ui/screens/NotificationScreen.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

ScreenManager::ScreenManager()
    : currentTab(HOME_TAB),
      inMainWindow(false),
      pendingBackCount(0),
      pendingTab(-1),
      pendingMode(0),
      modalOwner(nullptr),
      modalRequestId(0),
      toastOwner(nullptr),
      toastActionId(0),
      startupError("")
{
    // The five tab screens are created once and live until the end.
    // "*this" passes this ScreenManager to each screen so it can navigate.
    tabs[HOME_TAB] = new HomeScreen(*this);
    tabs[EXPLORE_TAB] = new ExploreScreen(*this);
    tabs[NEW_POST_TAB] = new NewPostScreen(*this);
    tabs[NOTIFICATIONS_TAB] = new NotificationScreen(*this);
    tabs[PROFILE_TAB] = new ProfileScreen(*this, 0, true);   // the signed-in user's own profile

    // The program opens on the Login screen (handbook section 2).
    authStack.push_back(new LoginScreen(*this, false));
}

ScreenManager::~ScreenManager()
{
    // Delete everything this manager owns (see the ownership notes in the header).
    for (std::size_t i = 0; i < pendingPush.size(); i++)
    {
        delete pendingPush[i];
    }
    for (std::size_t i = 0; i < detailStack.size(); i++)
    {
        delete detailStack[i];
    }
    for (int i = 0; i < BottomBar::TAB_COUNT; i++)
    {
        delete tabs[i];
    }
    for (std::size_t i = 0; i < authStack.size(); i++)
    {
        delete authStack[i];
    }
}

// ---------------------------------------------------------------------------
// Navigation requests (written down now, carried out in applyPendingChanges)
// ---------------------------------------------------------------------------

void ScreenManager::push(Screen* screen)
{
    if (screen != nullptr)
    {
        pendingPush.push_back(screen);
    }
}

void ScreenManager::goBack()
{
    pendingBackCount++;
}

void ScreenManager::switchTab(int tab)
{
    if (tab >= 0 && tab < BottomBar::TAB_COUNT)
    {
        pendingTab = tab;
    }
}

int ScreenManager::getCurrentTab() const
{
    return currentTab;
}

void ScreenManager::enterMainWindow()
{
    pendingMode = 1;
}

void ScreenManager::logOut()
{
    pendingMode = 2;
}

bool ScreenManager::isInMainWindow() const
{
    return inMainWindow;
}

// ---------------------------------------------------------------------------
// Toast and dialog
// ---------------------------------------------------------------------------

void ScreenManager::showToast(const std::string& message)
{
    toast.show(message);
    toastOwner = nullptr;
}

void ScreenManager::showToast(const std::string& message, const std::string& actionText,
                              Screen* owner, int actionId, float seconds)
{
    toast.show(message, actionText, seconds);
    toastOwner = owner;
    toastActionId = actionId;
}

void ScreenManager::askToConfirm(Screen* owner, int requestId, const std::string& title,
                                 const std::string& message, const std::string& confirmText,
                                 bool dangerous)
{
    modal.open(title, message, confirmText, "Cancel", dangerous);
    modalOwner = owner;
    modalRequestId = requestId;
}

void ScreenManager::setStartupError(const std::string& message)
{
    startupError = message;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

Screen* ScreenManager::getActiveScreen() const
{
    // Before logging in: the top screen of the auth stack (Login or Sign-up).
    if (!inMainWindow)
    {
        return authStack.back();
    }
    // In the main window: the top detail screen if there is one, otherwise the current tab.
    if (!detailStack.empty())
    {
        return detailStack.back();
    }
    return tabs[currentTab];
}

bool ScreenManager::canGoBack() const
{
    if (!inMainWindow)
    {
        return authStack.size() > 1;   // the Login screen itself cannot be closed
    }
    return !detailStack.empty();
}

// The tab bar is shown only in the main window, while a tab screen itself is visible.
bool ScreenManager::isBottomBarVisible() const
{
    return inMainWindow && detailStack.empty();
}

Rectangle ScreenManager::getTopBarArea(Rectangle column) const
{
    Rectangle area = { column.x, column.y, column.width, static_cast<float>(Theme::TOP_BAR_HEIGHT) };
    return area;
}

Rectangle ScreenManager::getBottomBarArea(Rectangle column) const
{
    float height = static_cast<float>(Theme::BOTTOM_BAR_HEIGHT);
    Rectangle area = { column.x, column.y + column.height - height, column.width, height };
    return area;
}

Rectangle ScreenManager::getContentArea(Rectangle column) const
{
    Rectangle area = column;
    Screen* active = getActiveScreen();

    if (active->showsTopBar())
    {
        area.y += Theme::TOP_BAR_HEIGHT;
        area.height -= Theme::TOP_BAR_HEIGHT;
    }
    if (isBottomBarVisible())
    {
        area.height -= Theme::BOTTOM_BAR_HEIGHT;
    }
    return area;
}

// Asks the visible screen what the top bar should show this frame.
void ScreenManager::configureTopBar()
{
    Screen* active = getActiveScreen();
    topBar.setTitle(active->getTitle());
    topBar.setShowBack(canGoBack());
    topBar.setShowLogo(active->showsLogo());
    topBar.clearActions();
    active->addTopBarActions(topBar);
}

// Feature T3: keyboard shortcuts, all handled in this one place.
void ScreenManager::handleShortcuts()
{
    bool controlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);

    // Esc: go back one screen (does nothing on a tab screen).
    if (IsKeyPressed(KEY_ESCAPE) && canGoBack())
    {
        goBack();
    }

    // Ctrl+N: new post (only after logging in).
    if (controlDown && IsKeyPressed(KEY_N) && inMainWindow)
    {
        switchTab(NEW_POST_TAB);
    }

    // F11: full screen on/off. "Borderless windowed" fills the monitor
    // without changing the screen resolution, which is safer than true full screen.
    if (IsKeyPressed(KEY_F11))
    {
        ToggleBorderlessWindowed();
    }

    // F1: show/hide the outlines of every widget.
    if (IsKeyPressed(KEY_F1))
    {
        Widget::setLayoutOverlay(!Widget::isLayoutOverlayOn());
    }
}

void ScreenManager::deleteScreen(Screen* screen)
{
    // A closed screen must never be called back later.
    if (modalOwner == screen)
    {
        modalOwner = nullptr;
        modal.close();
    }
    if (toastOwner == screen)
    {
        toastOwner = nullptr;
    }
    std::cout << "[FASTagram] Closed screen: " << screen->getTitle() << std::endl;
    delete screen;
}

void ScreenManager::closeScreens(std::vector<Screen*>& stack, std::size_t keep)
{
    while (stack.size() > keep)
    {
        deleteScreen(stack.back());
        stack.pop_back();
    }
}

void ScreenManager::applyPendingChanges()
{
    Screen* before = getActiveScreen();

    // 1. Going back: delete the top screen(s) of the stack in use.
    //    (The Login screen at the bottom of the auth stack is never deleted.)
    if (pendingBackCount > 0)
    {
        if (inMainWindow)
        {
            std::size_t keep = 0;
            if (detailStack.size() > static_cast<std::size_t>(pendingBackCount))
            {
                keep = detailStack.size() - pendingBackCount;
            }
            closeScreens(detailStack, keep);
        }
        else
        {
            std::size_t keep = 1;
            if (authStack.size() > static_cast<std::size_t>(pendingBackCount) + 1)
            {
                keep = authStack.size() - pendingBackCount;
            }
            closeScreens(authStack, keep);
        }
        pendingBackCount = 0;
    }

    // 2. Logging in or out.
    if (pendingMode == 1)
    {
        closeScreens(authStack, 1);      // e.g. close the Sign-up form
        inMainWindow = true;
        currentTab = HOME_TAB;           // logging in opens the Home tab
    }
    else if (pendingMode == 2)
    {
        closeScreens(detailStack, 0);
        inMainWindow = false;
        currentTab = HOME_TAB;
    }
    pendingMode = 0;

    // 3. Switching tab: close all detail screens, then show the tab.
    if (pendingTab != -1)
    {
        if (inMainWindow)
        {
            closeScreens(detailStack, 0);
            currentTab = pendingTab;
        }
        pendingTab = -1;
    }

    // 4. Opening new screens: they go on top of the stack in use.
    for (std::size_t i = 0; i < pendingPush.size(); i++)
    {
        std::cout << "[FASTagram] Opened screen: " << pendingPush[i]->getTitle() << std::endl;
        if (inMainWindow)
        {
            detailStack.push_back(pendingPush[i]);
        }
        else
        {
            authStack.push_back(pendingPush[i]);
        }
    }
    pendingPush.clear();

    // Let the newly visible screen refresh itself (e.g. Home after publishing).
    Screen* after = getActiveScreen();
    if (after != before)
    {
        after->onShow();
    }
}

// ---------------------------------------------------------------------------
// Update and draw
// ---------------------------------------------------------------------------

void ScreenManager::update(Rectangle column)
{
    // D3: with a startup problem, nothing else can be used.
    if (!startupError.empty())
    {
        return;
    }

    // While the dialog is open, ONLY the dialog reacts to input.
    if (modal.isOpen())
    {
        modal.setBounds(column);
        modal.update();
        if (modal.wasConfirmed() || modal.wasCancelled())
        {
            Screen* owner = modalOwner;
            modalOwner = nullptr;
            if (owner != nullptr)
            {
                owner->onConfirmResult(modalRequestId, modal.wasConfirmed());
            }
        }
        applyPendingChanges();
        configureTopBar();
        return;
    }

    handleShortcuts();

    Rectangle content = getContentArea(column);

    // The toast first: while the mouse is on its action, nothing below reacts.
    toast.setBounds(content);
    toast.update();
    if (toast.wasActionClicked() && toastOwner != nullptr)
    {
        toastOwner->onToastAction(toastActionId);
    }

    if (!toast.isHovered())
    {
        Screen* active = getActiveScreen();

        if (active->showsTopBar())
        {
            configureTopBar();
            topBar.setBounds(getTopBarArea(column));
            topBar.update();
            if (topBar.wasBackClicked())
            {
                goBack();
            }
            if (topBar.getClickedAction() != -1)
            {
                active->onTopBarAction(topBar.getClickedAction());
            }
        }

        if (isBottomBarVisible())
        {
            bottomBar.setActiveTab(currentTab);
            bottomBar.setBounds(getBottomBarArea(column));
            bottomBar.update();
            if (bottomBar.getClickedTab() != -1)
            {
                switchTab(bottomBar.getClickedTab());
            }
        }

        active->update(content);
    }

    applyPendingChanges();

    // The visible screen may have changed: prepare the top bar for drawing.
    configureTopBar();
    topBar.setBounds(getTopBarArea(column));
    bottomBar.setActiveTab(currentTab);
    bottomBar.setBounds(getBottomBarArea(column));
}

void ScreenManager::draw(Rectangle column) const
{
    if (!startupError.empty())
    {
        drawStartupError(column);
        return;
    }

    Screen* active = getActiveScreen();
    Rectangle content = getContentArea(column);

    // The screen first, then the bars on top (so nothing can cover them),
    // then the toast and the dialog above everything.
    active->draw(content);

    if (active->showsTopBar())
    {
        topBar.draw();
    }
    if (isBottomBarVisible())
    {
        bottomBar.draw();
    }

    toast.draw();
    modal.draw();

    // F1 overlay: also outline the three main areas.
    if (Widget::isLayoutOverlayOn())
    {
        Color overlayColour = { 40, 120, 230, 200 };
        DrawRectangleLinesEx(content, 2.0f, overlayColour);
        DrawRectangleLinesEx(column, 2.0f, overlayColour);
    }
}

void ScreenManager::drawStartupError(Rectangle column) const
{
    const Theme& theme = Theme::current();
    Rectangle box = { column.x + 24.0f, column.y + column.height * 0.3f, column.width - 48.0f, 150.0f };

    Widget::drawRoundedRect(box, 12.0f, Widget::toRaylib(theme.getSurface()));
    Widget::drawRoundedOutline(box, 12.0f, 1.5f, Widget::toRaylib(theme.getDanger()));
    Fonts::drawText("FASTagram could not start", box.x + 16.0f, box.y + 16.0f, Theme::FONT_TITLE,
                    Widget::toRaylib(theme.getDanger()), true);

    std::vector<std::string> lines = Fonts::wrapText(startupError, box.width - 32.0f, Theme::FONT_BODY);
    float y = box.y + 52.0f;
    for (std::size_t i = 0; i < lines.size() && i < 4; i++)
    {
        Fonts::drawText(lines[i], box.x + 16.0f, y, Theme::FONT_BODY, Widget::toRaylib(theme.getTextMain()));
        y += Theme::FONT_BODY + 6.0f;
    }
}
