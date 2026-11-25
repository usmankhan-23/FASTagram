#include "ui/screens/FollowRequestsScreen.h"

#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 72.0f;
static const int PENDING = 0;
static const int ACCEPTED = 1;
static const int DECLINED = 2;

FollowRequestsScreen::FollowRequestsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      rowX(0.0f),
      rowWidth(0.0f)
{
    // Pending requests first, then the ones declined earlier.
    AppServices& app = services();
    std::vector<int> pending = app.users.getRequesterIds(app.me());
    std::vector<int> declined = app.users.getDeclinedIds(app.me());
    for (std::size_t i = 0; i < pending.size(); i++)
    {
        requesterIds.push_back(pending[i]);
        states.push_back(PENDING);
    }
    for (std::size_t i = 0; i < declined.size(); i++)
    {
        requesterIds.push_back(declined[i]);
        states.push_back(DECLINED);
    }
    for (std::size_t i = 0; i < requesterIds.size(); i++)
    {
        acceptButtons.push_back(Button("Accept", Button::PRIMARY));
        declineButtons.push_back(Button("Decline", Button::SECONDARY));
        rowY.push_back(0.0f);
    }
}

std::string FollowRequestsScreen::getTitle() const
{
    return "Follow requests";
}

void FollowRequestsScreen::update(Rectangle area)
{
    AppServices& app = services();
    rowX = area.x + Theme::SPACE_L;
    rowWidth = area.width - Theme::SPACE_L * 2.0f;
    float y = area.y + Theme::SPACE_L;

    for (std::size_t i = 0; i < requesterIds.size(); i++)
    {
        rowY[i] = y;
        bool pending = states[i] == PENDING;
        acceptButtons[i].setVisible(pending);
        declineButtons[i].setVisible(pending);
        acceptButtons[i].setBounds({ rowX + rowWidth - 188.0f, y + 20.0f, 90.0f, 32.0f });
        declineButtons[i].setBounds({ rowX + rowWidth - 90.0f, y + 20.0f, 90.0f, 32.0f });
        acceptButtons[i].update();
        declineButtons[i].update();
        y += ROW_HEIGHT;
    }

    for (std::size_t i = 0; i < requesterIds.size(); i++)
    {
        std::string name = app.users.getDisplayName(requesterIds[i]);
        if (acceptButtons[i].wasClicked())
        {
            app.users.acceptRequest(app.me(), requesterIds[i]);   // the defined step
            states[i] = ACCEPTED;
            manager.showToast(name + " can now see your posts.");
        }
        else if (declineButtons[i].wasClicked())
        {
            app.users.declineRequest(app.me(), requesterIds[i]);
            states[i] = DECLINED;
            manager.showToast("Request from " + name + " declined.");
        }
    }
}

void FollowRequestsScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();

    if (requesterIds.empty())
    {
        drawEmptyState(area, Icons::USER, "No requests", "When someone asks to follow you, it shows up here.");
        return;
    }

    for (std::size_t i = 0; i < requesterIds.size(); i++)
    {
        Account* person = app.users.findAccount(requesterIds[i]);
        if (person == nullptr)
        {
            continue;
        }
        float y = rowY[i];

        Avatar avatar(person->getDisplayName());
        avatar.setImage(person->getAvatarName());
        avatar.setBounds({ rowX, y + 16.0f, 40.0f, 40.0f });
        avatar.draw();
        Fonts::drawText(person->getDisplayName(), rowX + 52.0f, y + 18.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawText("@" + person->getUsername(), rowX + 52.0f, y + 39.0f,
                        Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMuted()));

        if (states[i] == PENDING)
        {
            acceptButtons[i].draw();
            declineButtons[i].draw();
        }
        else
        {
            // The answer is final, so only the result is shown.
            std::string result = "Accepted";
            Color colour = Widget::toRaylib(theme.getSuccess());
            if (states[i] == DECLINED)
            {
                result = "Declined";
                colour = Widget::toRaylib(theme.getTextMuted());
            }
            float width = Fonts::measureWidth(result, Theme::FONT_BODY, true);
            Fonts::drawText(result, rowX + rowWidth - width, y + 26.0f, Theme::FONT_BODY, colour, true);
        }
        drawDivider(rowX, y + ROW_HEIGHT - 0.5f, rowWidth);
    }
}
