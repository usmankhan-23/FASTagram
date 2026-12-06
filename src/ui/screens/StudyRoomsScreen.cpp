#include "ui/screens/StudyRoomsScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Group.h"
#include "models/StudyRoomInfo.h"
#include "models/StudySession.h"
#include "ui/screens/EventsScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyRoomFormScreen.h"
#include "ui/screens/StudyRoomScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROOM_ROW_HEIGHT = 70.0f;
static const float SESSION_ROW_HEIGHT = 66.0f;
static const float TITLE_HEIGHT = 30.0f;

StudyRoomsScreen::StudyRoomsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      searchBox("Find rooms by name, subject or course"),
      lastSearch(""),
      myTitleY(0.0f),
      sessionsTitleY(0.0f),
      discoverTitleY(0.0f)
{
    refresh();
}

std::string StudyRoomsScreen::getTitle() const
{
    return "Study rooms";
}

void StudyRoomsScreen::addTopBarActions(TopBar& bar) const
{
    bar.setTextAction(0, "Create");
}

void StudyRoomsScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        manager.push(new StudyRoomFormScreen(manager, -1));
    }
}

void StudyRoomsScreen::onShow()
{
    refresh();
}

void StudyRoomsScreen::refresh()
{
    AppServices& app = services();
    Time now = Time::now();
    myRoomIds.clear();
    myRoomRows.clear();
    sessionIds.clear();
    sessionRows.clear();
    discoverIds.clear();
    discoverRows.clear();
    joinButtons.clear();

    DynamicArray<Group*> mine = app.rooms.getRoomsOf(app.me());
    for (std::size_t i = 0; i < mine.size(); i++)
    {
        myRoomIds.push_back(mine[i]->getId());
        myRoomRows.push_back(Button("", Button::TEXT));
    }
    DynamicArray<StudySession*> next = app.rooms.getUpcomingSessionsFor(app.me(), now);
    for (std::size_t i = 0; i < next.size() && i < 5; i++)
    {
        sessionIds.push_back(next[i]->getId());
        sessionRows.push_back(Button("", Button::TEXT));
    }
    DynamicArray<Group*> open = app.rooms.discoverRooms(app.me(), searchBox.getText());
    for (std::size_t i = 0; i < open.size(); i++)
    {
        discoverIds.push_back(open[i]->getId());
        discoverRows.push_back(Button("", Button::TEXT));
        joinButtons.push_back(Button("Join", Button::SECONDARY));
    }
    lastSearch = searchBox.getText();
}

void StudyRoomsScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;

    myTitleY = y;
    y += TITLE_HEIGHT;
    for (std::size_t i = 0; i < myRoomRows.size(); i++)
    {
        myRoomRows[i].setBounds({ x - 8.0f, y, width + 16.0f, ROOM_ROW_HEIGHT });
        y += ROOM_ROW_HEIGHT;
    }
    if (myRoomRows.empty())
    {
        y += 40.0f;   // room for the "no rooms yet" line
    }
    y += Theme::SPACE_M;

    sessionsTitleY = y;
    y += TITLE_HEIGHT;
    for (std::size_t i = 0; i < sessionRows.size(); i++)
    {
        sessionRows[i].setBounds({ x - 8.0f, y, width + 16.0f, SESSION_ROW_HEIGHT });
        y += SESSION_ROW_HEIGHT;
    }
    if (sessionRows.empty())
    {
        y += 40.0f;
    }
    y += Theme::SPACE_M;

    discoverTitleY = y;
    y += TITLE_HEIGHT;
    searchBox.setBounds({ x, y, width, 42.0f });
    y += 42.0f + Theme::SPACE_S;
    for (std::size_t i = 0; i < discoverRows.size(); i++)
    {
        discoverRows[i].setBounds({ x - 8.0f, y, width + 16.0f - 86.0f, ROOM_ROW_HEIGHT });
        joinButtons[i].setBounds({ x + width - 70.0f, y + 18.0f, 70.0f, 34.0f });
        y += ROOM_ROW_HEIGHT;
    }
    if (discoverRows.empty())
    {
        y += 40.0f;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    for (std::size_t i = 0; i < myRoomRows.size(); i++)
    {
        myRoomRows[i].update();
    }
    for (std::size_t i = 0; i < sessionRows.size(); i++)
    {
        sessionRows[i].update();
    }
    searchBox.update();
    for (std::size_t i = 0; i < discoverRows.size(); i++)
    {
        discoverRows[i].update();
        joinButtons[i].update();
    }
    scroll.endInput();

    AppServices& app = services();
    if (searchBox.getText() != lastSearch)
    {
        refresh();
        return;
    }
    for (std::size_t i = 0; i < myRoomRows.size(); i++)
    {
        if (myRoomRows[i].wasClicked())
        {
            manager.push(new StudyRoomScreen(manager, myRoomIds[i]));
            return;
        }
    }
    for (std::size_t i = 0; i < sessionRows.size(); i++)
    {
        StudySession* session = app.rooms.findSession(sessionIds[i]);
        if (sessionRows[i].wasClicked() && session != nullptr)
        {
            manager.push(new StudyRoomScreen(manager, session->getGroupId()));
            return;
        }
    }
    for (std::size_t i = 0; i < discoverRows.size(); i++)
    {
        if (joinButtons[i].wasClicked())
        {
            app.rooms.joinRoom(discoverIds[i], app.me());
            if (ErrorState::hasError())
            {
                manager.showToast(ErrorState::getMessage());
                ErrorState::clear();
                refresh();
                return;
            }
            int joined = discoverIds[i];
            manager.showToast("You joined the room");
            refresh();
            manager.push(new StudyRoomScreen(manager, joined));
            return;
        }
        if (discoverRows[i].wasClicked())
        {
            manager.push(new StudyRoomScreen(manager, discoverIds[i]));   // a preview, with a Join button
            return;
        }
    }
}

// One room: a round badge with the course code, the name, subject and size.
void StudyRoomsScreen::drawRoomRow(Rectangle row, int groupId, bool showMembership) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Group* group = app.groups.findGroup(groupId);
    StudyRoomInfo* info = app.rooms.findRoomInfo(groupId);
    if (group == nullptr || info == nullptr)
    {
        return;
    }
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    Rectangle badge = { row.x + 10.0f, row.y + 11.0f, 48.0f, 48.0f };
    Widget::drawRoundedRect(badge, 14.0f, Widget::toRaylib(theme.getPrimarySoft()));
    std::string code = info->getCourseCode().empty() ? info->getSubject().substr(0, 2) : info->getCourseCode();
    Fonts::drawTextCentred(Fonts::fitText(code, badge.width - 4.0f, Theme::FONT_CAPTION, true), badge,
                           Theme::FONT_CAPTION, Widget::toRaylib(theme.getPrimary()), true);

    float textX = row.x + 70.0f;
    float textWidth = row.width - 80.0f;
    Fonts::drawText(Fonts::fitText(group->getName(), textWidth, Theme::FONT_BODY, true), textX, row.y + 12.0f,
                    Theme::FONT_BODY, textMain, true);
    std::string line = info->getSubject() + "  -  " + std::to_string(group->countMembers()) + "/" +
                       std::to_string(info->getMaxMembers()) + " members";
    if (!info->isOpen())
    {
        line += "  -  invite only";
    }
    Fonts::drawText(Fonts::fitText(line, textWidth, Theme::FONT_META), textX, row.y + 36.0f, Theme::FONT_META, textMuted);
    if (showMembership)
    {
        int minutes = info->getStudyMinutes(app.me());
        std::string mine = minutes > 0 ? "You studied " + std::to_string(minutes) + " min here" : "No focus time yet";
        Fonts::drawText(mine, textX, row.y + 52.0f, Theme::FONT_CAPTION, textMuted);
    }
    UiDraw::hairline(row.x + 8.0f, row.y + row.height - 1.0f, row.width - 16.0f);
}

void StudyRoomsScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    scroll.beginDraw();

    drawSectionTitle("YOUR ROOMS", x, myTitleY + 6.0f);
    for (std::size_t i = 0; i < myRoomRows.size(); i++)
    {
        myRoomRows[i].draw();
        drawRoomRow(myRoomRows[i].getBounds(), myRoomIds[i], true);
    }
    if (myRoomRows.empty())
    {
        Fonts::drawText("You are not in a study room yet - join one below or create your own.", x,
                        myTitleY + TITLE_HEIGHT + 8.0f, Theme::FONT_META, textMuted);
    }

    drawSectionTitle("NEXT SESSIONS", x, sessionsTitleY + 6.0f);
    for (std::size_t i = 0; i < sessionRows.size(); i++)
    {
        StudySession* session = app.rooms.findSession(sessionIds[i]);
        if (session == nullptr)
        {
            continue;
        }
        sessionRows[i].draw();
        Rectangle row = sessionRows[i].getBounds();
        EventsScreen::drawDateBadge({ row.x + 10.0f, row.y + 8.0f, 48.0f, 50.0f }, session->getStartsAt(), false);
        Group* group = app.groups.findGroup(session->getGroupId());
        float textX = row.x + 70.0f;
        float textWidth = row.width - 80.0f;
        Fonts::drawText(Fonts::fitText(session->getTopic(), textWidth, Theme::FONT_BODY, true), textX, row.y + 10.0f,
                        Theme::FONT_BODY, textMain, true);
        std::string line = session->getStartsAt().toDateTimeText() + "  -  " + session->getPlace();
        Fonts::drawText(Fonts::fitText(line, textWidth, Theme::FONT_META), textX, row.y + 32.0f, Theme::FONT_META,
                        textMuted);
        std::string room = (group == nullptr ? std::string("") : group->getName()) +
                           (session->isAttending(app.me()) ? "  -  you are going" : "");
        Fonts::drawText(Fonts::fitText(room, textWidth, Theme::FONT_CAPTION), textX, row.y + 48.0f,
                        Theme::FONT_CAPTION, textMuted);
        UiDraw::hairline(row.x + 8.0f, row.y + row.height - 1.0f, row.width - 16.0f);
    }
    if (sessionRows.empty())
    {
        Fonts::drawText("No sessions planned in your rooms.", x, sessionsTitleY + TITLE_HEIGHT + 8.0f,
                        Theme::FONT_META, textMuted);
    }

    drawSectionTitle("DISCOVER OPEN ROOMS", x, discoverTitleY + 6.0f);
    searchBox.draw();
    for (std::size_t i = 0; i < discoverRows.size(); i++)
    {
        discoverRows[i].draw();
        drawRoomRow(discoverRows[i].getBounds(), discoverIds[i], false);
        joinButtons[i].draw();
    }
    if (discoverRows.empty())
    {
        Rectangle box = searchBox.getBounds();
        Fonts::drawText("No open rooms match.", x, box.y + box.height + 14.0f, Theme::FONT_META, textMuted);
    }
    scroll.endDraw();
    scroll.draw();
}
