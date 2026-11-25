#include "ui/screens/SettingsScreen.h"

#include "core/Theme.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/SwitchAccountScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 56.0f;
static const float SECTION_GAP = 26.0f;
static const float TITLE_HEIGHT = 24.0f;

SettingsScreen::SettingsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      switchAccountRow("", Button::TEXT),
      exportRow("", Button::TEXT),
      logOutRow("", Button::TEXT),
      deleteRow("", Button::TEXT),
      contentX(0.0f), contentWidth(0.0f),
      appearanceTitleY(0.0f), windowTitleY(0.0f), accountTitleY(0.0f), aboutTitleY(0.0f),
      darkRow({ 0, 0, 0, 0 }), fullScreenRow({ 0, 0, 0, 0 }), overlayRow({ 0, 0, 0, 0 }),
      privateRow({ 0, 0, 0, 0 }), windowInfoY(0.0f)
{
    darkThemeToggle.setOn(Theme::isDarkMode());
    fullScreenToggle.setOn(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE));
    overlayToggle.setOn(Widget::isLayoutOverlayOn());
    Account* me = services().users.findAccount(services().me());
    privateToggle.setOn(me != nullptr && me->isPrivate());
}

std::string SettingsScreen::getTitle() const
{
    return "Settings";
}

void SettingsScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (!confirmed)
    {
        return;
    }
    AppServices& app = services();
    int me = app.me();
    if (requestId == LOG_OUT_REQUEST)
    {
        app.events.publish(InteractionEvent(InteractionEvent::LOGGED_OUT, me, -1, -1, ""));
        app.session.logOut();
        leaveCurrentAccount();
    }
    else if (requestId == DELETE_REQUEST)
    {
        // Feature A6: the UserManager removes the account; its listeners
        // remove what depends on it (posts, comments, follows, chats,
        // memberships, notifications), and other people's counts change.
        app.users.deleteAccount(me);
        app.session.forget(me);
        manager.showToast("Account deleted.");
        leaveCurrentAccount();
    }
}

void SettingsScreen::leaveCurrentAccount()
{
    // A7: if another account is still open, it becomes current;
    // otherwise the Login screen comes back.
    if (services().session.isSignedIn())
    {
        manager.enterMainWindow();
    }
    else
    {
        manager.logOut();
    }
}

void SettingsScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    contentX = area.x + Theme::SPACE_L;
    contentWidth = area.width - Theme::SPACE_L * 2.0f;
    float x = contentX;
    float width = contentWidth;
    float y = scroll.getContentTop() + Theme::SPACE_L;

    // Where a toggle sits inside its row (right edge, vertically centred).
    float toggleOffsetX = width - Theme::SPACE_L - 46.0f;
    float toggleOffsetY = (ROW_HEIGHT - 26.0f) / 2.0f;

    appearanceTitleY = y;
    y += TITLE_HEIGHT;
    darkRow = { x, y, width, ROW_HEIGHT };
    darkThemeToggle.setBounds({ x + toggleOffsetX, y + toggleOffsetY, 46.0f, 26.0f });
    y += ROW_HEIGHT + SECTION_GAP;

    windowTitleY = y;
    y += TITLE_HEIGHT;
    fullScreenRow = { x, y, width, ROW_HEIGHT };
    fullScreenToggle.setBounds({ x + toggleOffsetX, y + toggleOffsetY, 46.0f, 26.0f });
    y += ROW_HEIGHT;
    overlayRow = { x, y, width, ROW_HEIGHT };
    overlayToggle.setBounds({ x + toggleOffsetX, y + toggleOffsetY, 46.0f, 26.0f });
    y += ROW_HEIGHT + 6.0f;
    windowInfoY = y;
    y += 34.0f + SECTION_GAP;   // room for two lines of hint text

    accountTitleY = y;
    y += TITLE_HEIGHT;
    privateRow = { x, y, width, ROW_HEIGHT };
    privateToggle.setBounds({ x + toggleOffsetX, y + toggleOffsetY, 46.0f, 26.0f });
    y += ROW_HEIGHT;
    switchAccountRow.setBounds({ x, y, width, ROW_HEIGHT });
    y += ROW_HEIGHT;
    exportRow.setBounds({ x, y, width, ROW_HEIGHT });
    y += ROW_HEIGHT;
    logOutRow.setBounds({ x, y, width, ROW_HEIGHT });
    y += ROW_HEIGHT;
    deleteRow.setBounds({ x, y, width, ROW_HEIGHT });
    y += ROW_HEIGHT + SECTION_GAP;

    aboutTitleY = y;
    y += TITLE_HEIGHT + 40.0f;
    scroll.setContentHeight(y - scroll.getContentTop());

    // Keep the switches in step with changes made elsewhere (e.g. the F11 key).
    fullScreenToggle.setOn(IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE));
    overlayToggle.setOn(Widget::isLayoutOverlayOn());

    scroll.beginInput();
    darkThemeToggle.update();
    fullScreenToggle.update();
    overlayToggle.update();
    privateToggle.update();
    switchAccountRow.update();
    exportRow.update();
    logOutRow.update();
    deleteRow.update();
    scroll.endInput();

    // Feature T1: one static Theme for the whole program. Switching it here
    // changes every screen and widget in the very next frame.
    // (The Application saves the choice in config.txt.)
    if (darkThemeToggle.wasChanged())
    {
        Theme::setDarkMode(darkThemeToggle.isOn());
        std::string themeName = "light";
        if (darkThemeToggle.isOn())
        {
            themeName = "dark";
        }
        services().events.publish(InteractionEvent(InteractionEvent::THEME_CHANGED, services().me(), -1, -1,
                                                   themeName));
    }
    // T3: the switches run the same action objects as F11 and F1.
    if (fullScreenToggle.wasChanged())
    {
        manager.runAction(ScreenManager::FULL_SCREEN_ACTION);
    }
    if (overlayToggle.wasChanged())
    {
        manager.runAction(ScreenManager::LAYOUT_OVERLAY_ACTION);
    }
    // Feature A5: only approved followers see a private account's posts.
    if (privateToggle.wasChanged())
    {
        services().users.setPrivate(services().me(), privateToggle.isOn());
        if (privateToggle.isOn())
        {
            manager.showToast("Your account is now private.");
        }
        else
        {
            manager.showToast("Your account is now public.");
        }
    }
    if (switchAccountRow.wasClicked())
    {
        manager.push(new SwitchAccountScreen(manager));
    }
    if (exportRow.wasClicked())
    {
        ProfileScreen::exportSummary(manager, services().me());
    }
    if (logOutRow.wasClicked())
    {
        manager.askToConfirm(this, LOG_OUT_REQUEST, "Log out?",
                             "You can log in again at any time.", "Log out", false);
    }
    if (deleteRow.wasClicked())
    {
        manager.askToConfirm(this, DELETE_REQUEST, "Delete your account?",
                             "Your profile, posts, comments, chats and follows will be removed. This cannot be undone.",
                             "Delete", true);
    }
}

void SettingsScreen::drawToggleRow(Rectangle row, const std::string& label, const std::string& hint,
                                   const Toggle& toggle) const
{
    const Theme& theme = Theme::current();
    Widget::drawRoundedRect(row, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getSurface()));
    float textY = row.y + (ROW_HEIGHT - Theme::FONT_BODY) / 2.0f;
    if (!hint.empty())
    {
        textY = row.y + 10.0f;
        Fonts::drawText(hint, row.x + Theme::SPACE_L, row.y + 31.0f, Theme::FONT_CAPTION,
                        Widget::toRaylib(theme.getTextMuted()));
    }
    Fonts::drawText(label, row.x + Theme::SPACE_L, textY, Theme::FONT_BODY, Widget::toRaylib(theme.getTextMain()));
    toggle.draw();
}

void SettingsScreen::drawLinkRow(const Button& row, const std::string& label, bool danger) const
{
    const Theme& theme = Theme::current();
    Rectangle area = row.getBounds();
    Widget::drawRoundedRect(area, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getSurface()));
    row.draw();   // hover colour

    Color colour = Widget::toRaylib(theme.getTextMain());
    if (danger)
    {
        colour = Widget::toRaylib(theme.getDanger());
    }
    Fonts::drawText(label, area.x + Theme::SPACE_L, area.y + (ROW_HEIGHT - Theme::FONT_BODY) / 2.0f,
                    Theme::FONT_BODY, colour, danger);
    Fonts::drawText(">", area.x + area.width - Theme::SPACE_L - 8.0f, area.y + (ROW_HEIGHT - Theme::FONT_BODY) / 2.0f,
                    Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()), true);
}

void SettingsScreen::draw(Rectangle area) const
{
    (void)area;
    const Theme& theme = Theme::current();
    scroll.beginDraw();

    drawSectionTitle("APPEARANCE", contentX, appearanceTitleY);
    drawToggleRow(darkRow, "Dark theme", "", darkThemeToggle);

    drawSectionTitle("WINDOW", contentX, windowTitleY);
    const ScreenAction& fullScreen = manager.getAction(ScreenManager::FULL_SCREEN_ACTION);
    const ScreenAction& overlay = manager.getAction(ScreenManager::LAYOUT_OVERLAY_ACTION);
    drawToggleRow(fullScreenRow, fullScreen.getName(), "Shortcut: " + fullScreen.getShortcut(), fullScreenToggle);
    drawToggleRow(overlayRow, overlay.getName(), "Shortcut: " + overlay.getShortcut() + " - outlines every control",
                  overlayToggle);
    std::vector<std::string> infoLines = Fonts::wrapText(
        "The window can be resized (smallest 360 x 640). Esc goes back, Ctrl+N starts a new post.",
        contentWidth - 8.0f, Theme::FONT_CAPTION);
    for (std::size_t i = 0; i < infoLines.size() && i < 2; i++)
    {
        Fonts::drawText(infoLines[i], contentX + 4.0f, windowInfoY + i * 17.0f, Theme::FONT_CAPTION,
                        Widget::toRaylib(theme.getTextMuted()));
    }

    drawSectionTitle("ACCOUNT", contentX, accountTitleY);
    drawToggleRow(privateRow, "Private account", "Only approved followers see your posts", privateToggle);
    drawLinkRow(switchAccountRow, "Switch account", false);
    drawLinkRow(exportRow, "Export profile summary", false);
    drawLinkRow(logOutRow, "Log out", false);
    drawLinkRow(deleteRow, "Delete account", true);

    drawSectionTitle("ABOUT", contentX, aboutTitleY);
    Fonts::drawText("FASTagram - Object-Oriented Programming semester project", contentX + 4.0f,
                    aboutTitleY + TITLE_HEIGHT, Theme::FONT_CAPTION + 1, Widget::toRaylib(theme.getTextMuted()));

    scroll.endDraw();
    scroll.draw();
}
