#include "ui/screens/SwitchAccountScreen.h"

#include "core/Theme.h"
#include "ui/screens/LoginScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 64.0f;

SwitchAccountScreen::SwitchAccountScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      addAccountButton("Add account", Button::SECONDARY),
      listTitleY(0.0f)
{
    addAccountButton.setIcon(Icons::PLUS);
}

std::string SwitchAccountScreen::getTitle() const
{
    return "Switch account";
}

// Coming back from "Add account": the list may have grown.
void SwitchAccountScreen::onShow()
{
    rows.clear();
}

void SwitchAccountScreen::update(Rectangle area)
{
    // One row button per open account (the Session keeps the list, A7).
    AppServices& app = services();
    const std::vector<int>& open = app.session.getOpenAccountIds();
    while (rows.size() < open.size())
    {
        rows.push_back(Button("", Button::TEXT));
    }

    float x = area.x + 8.0f;
    float width = area.width - 16.0f;
    float y = area.y + Theme::SPACE_L;
    listTitleY = y;
    y += 26.0f;
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ x, y, width, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    y += Theme::SPACE_L;
    addAccountButton.setBounds({ area.x + Theme::SPACE_L, y, area.width - Theme::SPACE_L * 2.0f,
                                 static_cast<float>(Theme::BUTTON_HEIGHT) });

    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    addAccountButton.update();

    for (std::size_t i = 0; i < rows.size(); i++)
    {
        int account = open[i];
        if (rows[i].wasClicked())
        {
            if (account != app.me())
            {
                // Feature A7: switching is ONE call on the Session; the
                // account itself is untouched. The tabs are rebuilt for it.
                app.session.switchTo(account);
                app.chats.markDeliveredFor(account);
                manager.showToast("Switched to " + app.users.getDisplayName(account));
                manager.enterMainWindow();
            }
            else
            {
                manager.goBack();
            }
            return;
        }
    }
    if (addAccountButton.wasClicked())
    {
        manager.push(new LoginScreen(manager, true));
    }
}

void SwitchAccountScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    const std::vector<int>& open = app.session.getOpenAccountIds();
    drawSectionTitle("OPEN ACCOUNTS", area.x + Theme::SPACE_L, listTitleY);

    for (std::size_t i = 0; i < rows.size() && i < open.size(); i++)
    {
        Account* account = app.users.findAccount(open[i]);
        if (account == nullptr)
        {
            continue;
        }
        rows[i].draw();
        Rectangle row = rows[i].getBounds();

        Avatar avatar(account->getDisplayName());
        avatar.setImage(account->getAvatarName());
        avatar.setBounds({ row.x + 8.0f, row.y + 12.0f, 40.0f, 40.0f });
        avatar.draw();
        Fonts::drawText(account->getDisplayName(), row.x + 60.0f, row.y + 14.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawText("@" + account->getUsername() + "  -  " + account->getTypeName(),
                        row.x + 60.0f, row.y + 35.0f, Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMuted()));

        // A tick marks the account that is signed in now.
        if (open[i] == app.me())
        {
            Icons::draw(Icons::CHECK, { row.x + row.width - 24.0f, row.y + ROW_HEIGHT / 2.0f }, 20.0f,
                        Widget::toRaylib(theme.getPrimary()));
        }
    }
    addAccountButton.draw();
}
