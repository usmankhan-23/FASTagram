#include "ui/screens/EventsScreen.h"

#include "core/Theme.h"
#include "core/Time.h"
#include "models/EventInfo.h"
#include "ui/screens/EventDetailScreen.h"
#include "ui/screens/EventFormScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 84.0f;

// The "when" chips, in the same order as EventManager::When.
static const char* WHEN_NAMES[] = { "All", "Upcoming", "This week", "Going", "Mine", "Past" };
static const int WHEN_COUNT = 6;

EventsScreen::EventsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      searchBox("Search events, venues, categories"),
      lastSearch(""),
      listTop(0.0f)
{
    for (int i = 0; i < WHEN_COUNT; i++)
    {
        whenChips.addOption(WHEN_NAMES[i]);
    }
    whenChips.setSelected(EventManager::UPCOMING);
    categoryChips.addOption("Any category");
    for (int i = 0; i < EventInfo::CATEGORY_COUNT; i++)
    {
        categoryChips.addOption(EventInfo::getCategoryName(i));
    }
    refresh();
}

std::string EventsScreen::getTitle() const
{
    return "Events";
}

void EventsScreen::addTopBarActions(TopBar& bar) const
{
    bar.setTextAction(0, "Create");
}

void EventsScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        manager.push(new EventFormScreen(manager, -1));
    }
}

void EventsScreen::onShow()
{
    refresh();
}

void EventsScreen::refresh()
{
    AppServices& app = services();
    eventIds.clear();
    rows.clear();
    int category = categoryChips.getSelected() - 1;   // chip 0 = any category
    DynamicArray<EventPost*> list = app.campusEvents.discover(app.me(), category, whenChips.getSelected(),
                                                              searchBox.getText(), Time::now());
    for (std::size_t i = 0; i < list.size(); i++)
    {
        eventIds.push_back(list[i]->getId());
        rows.push_back(Button("", Button::TEXT));
    }
    lastSearch = searchBox.getText();
}

void EventsScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    searchBox.setBounds({ x, y, width, 42.0f });
    y += 42.0f + Theme::SPACE_M;
    y += whenChips.layoutChips(x, y, width) + Theme::SPACE_S;
    y += categoryChips.layoutChips(x, y, width) + Theme::SPACE_M;
    listTop = y;
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ x - 8.0f, y, width + 16.0f, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    searchBox.update();
    whenChips.update();
    categoryChips.update();
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    scroll.endInput();

    if (whenChips.wasChanged() || categoryChips.wasChanged() || searchBox.getText() != lastSearch)
    {
        refresh();
        return;
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (rows[i].wasClicked())
        {
            manager.push(new EventDetailScreen(manager, eventIds[i]));
            return;
        }
    }
}

void EventsScreen::drawDateBadge(Rectangle area, const Time& when, bool faded)
{
    const Theme& theme = Theme::current();
    int year = 0, month = 0, day = 0, hour = 0, minute = 0;
    when.toLocalParts(year, month, day, hour, minute);
    static const char* months[12] = { "JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                      "JUL", "AUG", "SEP", "OCT", "NOV", "DEC" };
    Widget::drawRoundedRect(area, 10.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Color main = Widget::toRaylib(faded ? theme.getTextMuted() : theme.getTextMain());
    Fonts::drawTextCentred(std::to_string(day), { area.x, area.y + 6.0f, area.width, 24.0f }, Theme::FONT_TITLE, main, true);
    Fonts::drawTextCentred(months[month - 1], { area.x, area.y + 31.0f, area.width, 16.0f }, Theme::FONT_CAPTION,
                           Widget::toRaylib(theme.getTextMuted()), true);
}

void EventsScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    Time now = Time::now();
    scroll.beginDraw();
    searchBox.draw();
    whenChips.draw();
    categoryChips.draw();

    for (std::size_t i = 0; i < rows.size(); i++)
    {
        Rectangle row = rows[i].getBounds();
        if (row.y > area.y + area.height || row.y + row.height < area.y)
        {
            continue;   // off screen
        }
        EventPost* event = app.campusEvents.findEvent(eventIds[i]);
        if (event == nullptr)
        {
            continue;
        }
        rows[i].draw();
        EventInfo info = app.campusEvents.getInfo(eventIds[i]);
        bool ended = app.campusEvents.hasEnded(eventIds[i], now);
        drawDateBadge({ row.x + 10.0f, row.y + 14.0f, 52.0f, 54.0f }, event->getStartsAt(), ended || info.isCancelled());

        float textX = row.x + 74.0f;
        float textWidth = row.width - 84.0f;
        Fonts::drawText(Fonts::fitText(event->getTitle(), textWidth, Theme::FONT_BODY, true), textX, row.y + 12.0f,
                        Theme::FONT_BODY, textMain, true);
        int year = 0, month = 0, day = 0, hour = 0, minute = 0;
        event->getStartsAt().toLocalParts(year, month, day, hour, minute);
        std::string clock = (hour < 10 ? "0" : "") + std::to_string(hour) + ":" + (minute < 10 ? "0" : "") +
                            std::to_string(minute);
        Fonts::drawText(Fonts::fitText(clock + "  -  " + event->getVenue(), textWidth, Theme::FONT_META), textX,
                        row.y + 34.0f, Theme::FONT_META, textMuted);

        // Status line: category, how many are going, and a tag.
        int going = event->countAnswers(EventPost::GOING);
        std::string status = EventInfo::getCategoryName(info.getCategory()) + "  -  " + std::to_string(going) + " going";
        int spots = app.campusEvents.getSpotsLeft(eventIds[i]);
        if (spots > 0)
        {
            status += "  -  " + std::to_string(spots) + (spots == 1 ? " spot left" : " spots left");
        }
        Fonts::drawText(Fonts::fitText(status, textWidth - 80.0f, Theme::FONT_CAPTION), textX, row.y + 56.0f,
                        Theme::FONT_CAPTION, textMuted);
        std::string tag = "";
        if (info.isCancelled())
        {
            tag = "Cancelled";
        }
        else if (ended)
        {
            tag = "Ended";
        }
        else if (event->getAnswerOf(app.me()) == EventPost::GOING)
        {
            tag = "Going";
        }
        else if (spots == 0)
        {
            tag = "Full";
        }
        if (!tag.empty())
        {
            float tagWidth = Fonts::measureWidth(tag, Theme::FONT_CAPTION, true) + 16.0f;
            Rectangle pill = { row.x + row.width - tagWidth - 10.0f, row.y + 52.0f, tagWidth, 20.0f };
            Widget::drawRoundedRect(pill, 10.0f, Widget::toRaylib(theme.getPrimarySoft()));
            Fonts::drawTextCentred(tag, pill, Theme::FONT_CAPTION, textMain, true);
        }
        UiDraw::hairline(row.x + 8.0f, row.y + row.height - 1.0f, row.width - 16.0f);
    }
    scroll.endDraw();
    scroll.draw();

    if (rows.empty())
    {
        drawEmptyState({ area.x, listTop, area.width, area.y + area.height - listTop },
                       Icons::CALENDAR, "No events here", "Try another filter, or create one with \"Create\".");
    }
}
