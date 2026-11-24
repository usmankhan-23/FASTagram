#include "ui/screens/Screen.h"

#include <vector>

#include "core/Theme.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/TagScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/Widget.h"

Screen::Screen(ScreenManager& screenManager)
    : manager(screenManager)
{
}

Screen::~Screen()
{
}

bool Screen::showsTopBar() const
{
    return true;
}

bool Screen::showsLogo() const
{
    return false;
}

void Screen::addTopBarActions(TopBar& bar) const
{
    // Default: no actions. "(void)" tells the compiler the unused
    // parameter is intentional.
    (void)bar;
}

void Screen::onTopBarAction(int slot)
{
    (void)slot;
}

void Screen::onShow()
{
}

void Screen::onConfirmResult(int requestId, bool confirmed)
{
    (void)requestId;
    (void)confirmed;
}

void Screen::onToastAction(int actionId)
{
    (void)actionId;
}

void Screen::openLink(const std::string& link)
{
    if (link.size() < 2)
    {
        return;
    }
    if (link[0] == '#')
    {
        manager.push(new TagScreen(manager, link));
    }
    else if (link[0] == '@')
    {
        int person = SampleContent::findPersonByUsername(link.substr(1));
        if (person == -1)
        {
            manager.showToast("No account called " + link);
        }
        else
        {
            ProfileScreen::openProfile(manager, person);
        }
    }
}

void Screen::openAuthor(const std::string& authorName)
{
    ProfileScreen::openProfile(manager, SampleContent::findPersonByName(authorName));
}

void Screen::drawEmptyState(Rectangle area, Icons::Type icon, const std::string& title,
                            const std::string& message)
{
    const Theme& theme = Theme::current();
    float centreX = area.x + area.width / 2.0f;
    float y = area.y + area.height * 0.28f;

    // A soft circle with the icon, then a title and a short wrapped message.
    DrawCircleV({ centreX, y }, 40.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Icons::draw(icon, { centreX, y }, 36.0f, Widget::toRaylib(theme.getPrimary()));
    y += 64.0f;

    float titleWidth = Fonts::measureWidth(title, Theme::FONT_TITLE, true);
    Fonts::drawText(title, centreX - titleWidth / 2.0f, y, Theme::FONT_TITLE,
                    Widget::toRaylib(theme.getTextMain()), true);
    y += Theme::FONT_TITLE + 10.0f;

    std::vector<std::string> lines = Fonts::wrapText(message, area.width - 64.0f, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        float lineWidth = Fonts::measureWidth(lines[i], Theme::FONT_BODY);
        Fonts::drawText(lines[i], centreX - lineWidth / 2.0f, y, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMuted()));
        y += Theme::FONT_BODY + 6.0f;
    }
}

void Screen::drawSectionTitle(const std::string& text, float x, float y)
{
    Fonts::drawText(text, x, y, Theme::FONT_CAPTION + 1,
                    Widget::toRaylib(Theme::current().getTextMuted()), true);
}

void Screen::drawDivider(float x, float y, float width)
{
    DrawLineEx({ x, y }, { x + width, y }, 1.0f, Widget::toRaylib(Theme::current().getBorder()));
}
