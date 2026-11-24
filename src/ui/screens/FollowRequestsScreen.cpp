#include "ui/screens/FollowRequestsScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 72.0f;

FollowRequestsScreen::FollowRequestsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      rowX(0.0f),
      rowWidth(0.0f)
{
    for (int i = 0; i < SampleContent::getRequestCount(); i++)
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
    rowX = area.x + Theme::SPACE_L;
    rowWidth = area.width - Theme::SPACE_L * 2.0f;
    float y = area.y + Theme::SPACE_L;

    for (int i = 0; i < SampleContent::getRequestCount(); i++)
    {
        rowY[i] = y;
        bool pending = SampleContent::getRequestState(i) == SampleContent::REQUEST_PENDING;
        acceptButtons[i].setVisible(pending);
        declineButtons[i].setVisible(pending);
        acceptButtons[i].setBounds({ rowX + rowWidth - 188.0f, y + 20.0f, 90.0f, 32.0f });
        declineButtons[i].setBounds({ rowX + rowWidth - 90.0f, y + 20.0f, 90.0f, 32.0f });
        acceptButtons[i].update();
        declineButtons[i].update();
        y += ROW_HEIGHT;
    }

    for (int i = 0; i < SampleContent::getRequestCount(); i++)
    {
        std::string name = SampleContent::getPersonName(SampleContent::getRequestFrom(i));
        if (acceptButtons[i].wasClicked())
        {
            SampleContent::answerRequest(i, true);
            manager.showToast(name + " can now see your posts.");
        }
        else if (declineButtons[i].wasClicked())
        {
            SampleContent::answerRequest(i, false);
            manager.showToast("Request from " + name + " declined.");
        }
    }
}

void FollowRequestsScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    (void)area;

    for (int i = 0; i < SampleContent::getRequestCount(); i++)
    {
        int person = SampleContent::getRequestFrom(i);
        float y = rowY[i];

        Avatar avatar(SampleContent::getPersonName(person));
        avatar.setBounds({ rowX, y + 16.0f, 40.0f, 40.0f });
        avatar.draw();
        Fonts::drawText(SampleContent::getPersonName(person), rowX + 52.0f, y + 18.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawText("@" + SampleContent::getPersonUsername(person), rowX + 52.0f, y + 39.0f,
                        Theme::FONT_CAPTION, Widget::toRaylib(theme.getTextMuted()));

        int state = SampleContent::getRequestState(i);
        if (state == SampleContent::REQUEST_PENDING)
        {
            acceptButtons[i].draw();
            declineButtons[i].draw();
        }
        else
        {
            // The answer is final, so only the result is shown.
            std::string result = "Accepted";
            Color colour = Widget::toRaylib(theme.getSuccess());
            if (state == SampleContent::REQUEST_DECLINED)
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
