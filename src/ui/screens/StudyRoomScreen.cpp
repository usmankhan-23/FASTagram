#include "ui/screens/StudyRoomScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Group.h"
#include "models/StudyRoomInfo.h"
#include "models/StudySession.h"
#include "ui/screens/EventsScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyGroupScreen.h"
#include "ui/screens/StudyRoomFormScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const int LEAVE_REQUEST = 1;
static const float SESSION_ROW_HEIGHT = 74.0f;
static const float LEADER_ROW_HEIGHT = 30.0f;
static const std::size_t LEADERBOARD_SIZE = 5;

StudyRoomScreen::StudyRoomScreen(ScreenManager& screenManager, int roomGroupId)
    : Screen(screenManager),
      groupId(roomGroupId),
      joinButton("Join room", Button::PRIMARY),
      leaveButton("Leave", Button::DANGER_TEXT),
      feedButton("Group feed and members", Button::SECONDARY),
      focusStartedAt(-1.0),
      focusButton("Start focus timer", Button::PRIMARY),
      planButton("Plan a session", Button::SECONDARY),
      planning(false),
      topicBox("Topic, e.g. Past paper practice"),
      whenBox("Date and time, e.g. 2026-12-01 15:00"),
      minutesBox("Length in minutes (15 - 480)"),
      placeBox("Place, e.g. Library 2nd floor"),
      scheduleButton("Schedule session", Button::PRIMARY),
      headerHeight(0.0f),
      focusY(0.0f),
      sessionsTitleY(0.0f),
      formY(0.0f),
      leaderTitleY(0.0f)
{
    topicBox.setMaxLength(StudySession::MAX_TOPIC_LENGTH);
    whenBox.setMaxLength(16);
    minutesBox.setMaxLength(3);
    minutesBox.setText("60");
    placeBox.setMaxLength(StudySession::MAX_PLACE_LENGTH);
    whenBox.setText(Time::now().minus(-24 * 3600).toInputText());   // tomorrow, same time
    refresh();
}

std::string StudyRoomScreen::getTitle() const
{
    Group* group = services().groups.findGroup(groupId);
    return group == nullptr ? "Study room" : group->getName();
}

void StudyRoomScreen::addTopBarActions(TopBar& bar) const
{
    if (isOwner())
    {
        bar.setTextAction(0, "Edit");
    }
}

void StudyRoomScreen::onTopBarAction(int slot)
{
    if (slot == 0 && isOwner())
    {
        manager.push(new StudyRoomFormScreen(manager, groupId));
    }
}

void StudyRoomScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId != LEAVE_REQUEST || !confirmed)
    {
        return;
    }
    AppServices& app = services();
    app.rooms.leaveRoom(groupId, app.me());
    if (!showProblem())
    {
        manager.showToast("You left the room");
        manager.goBack();
    }
}

void StudyRoomScreen::onShow()
{
    refresh();
}

bool StudyRoomScreen::isMember() const
{
    Group* group = services().groups.findGroup(groupId);
    return group != nullptr && group->isMember(services().me());
}

bool StudyRoomScreen::isOwner() const
{
    Group* group = services().groups.findGroup(groupId);
    return group != nullptr && group->getOwnerId() == services().me();
}

bool StudyRoomScreen::showProblem()
{
    if (!ErrorState::hasError())
    {
        return false;
    }
    manager.showToast(ErrorState::getMessage());
    ErrorState::clear();
    return true;
}

void StudyRoomScreen::refresh()
{
    AppServices& app = services();
    sessionIds.clear();
    goingButtons.clear();
    cancelButtons.clear();
    DynamicArray<StudySession*> list = app.rooms.getSessions(groupId, app.me(), Time::now(), false);
    for (std::size_t i = 0; i < list.size(); i++)
    {
        sessionIds.push_back(list[i]->getId());
        bool going = list[i]->isAttending(app.me());
        goingButtons.push_back(Button(going ? "Going" : "I'm going", going ? Button::PRIMARY : Button::SECONDARY));
        cancelButtons.push_back(Button("Cancel", Button::DANGER_TEXT));
        bool canCancel = list[i]->getOrganiserId() == app.me() || isOwner();
        cancelButtons[cancelButtons.size() - 1].setVisible(canCancel);
    }
    leaderIds.clear();
    leaderMinutes.clear();
    app.rooms.getLeaderboard(groupId, leaderIds, leaderMinutes);
}

void StudyRoomScreen::stopFocus()
{
    AppServices& app = services();
    int minutes = static_cast<int>((GetTime() - focusStartedAt) / 60.0);
    focusStartedAt = -1.0;
    focusButton.setText("Start focus timer");
    if (minutes < 1)
    {
        manager.showToast("Focus for at least one minute to count it.");
        return;
    }
    if (minutes > StudyRoomManager::MAX_FOCUS_MINUTES)
    {
        minutes = StudyRoomManager::MAX_FOCUS_MINUTES;   // one sitting counts at most 3 hours
    }
    app.rooms.recordFocus(groupId, app.me(), minutes);
    if (!showProblem())
    {
        manager.showToast("Recorded " + std::to_string(minutes) + (minutes == 1 ? " focus minute" : " focus minutes"));
    }
    refresh();
}

void StudyRoomScreen::update(Rectangle area)
{
    AppServices& app = services();
    if (app.groups.findGroup(groupId) == nullptr || app.rooms.findRoomInfo(groupId) == nullptr)
    {
        return;   // the room was deleted; draw() says so
    }
    bool member = isMember();
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;

    // Header: name, facts and description are drawn; buttons below them.
    y += 110.0f;
    joinButton.setVisible(!member);
    leaveButton.setVisible(member && !isOwner());   // the owner keeps the room (it can be handed over in the group)
    feedButton.setVisible(member);
    joinButton.setBounds({ x, y, width, 40.0f });
    // The owner has no Leave button, so the feed button takes the whole row.
    feedButton.setBounds({ x, y, leaveButton.isVisible() ? width - 100.0f : width, 40.0f });
    leaveButton.setBounds({ x + width - 90.0f, y, 90.0f, 40.0f });
    y += 40.0f + Theme::SPACE_L;
    headerHeight = y;

    focusY = y;
    focusButton.setVisible(member);
    if (member)
    {
        focusButton.setBounds({ x + width - 170.0f, y + 22.0f, 170.0f, 40.0f });
        y += 84.0f + Theme::SPACE_M;
    }

    sessionsTitleY = y;
    y += 30.0f;
    for (std::size_t i = 0; i < sessionIds.size(); i++)
    {
        goingButtons[i].setVisible(member);
        goingButtons[i].setBounds({ x + width - 96.0f, y + 12.0f, 96.0f, 32.0f });
        cancelButtons[i].setBounds({ x + width - 96.0f, y + 46.0f, 96.0f, 24.0f });
        y += SESSION_ROW_HEIGHT;
    }
    if (sessionIds.empty())
    {
        y += 30.0f;
    }
    planButton.setVisible(member);
    planButton.setText(planning ? "Close" : "Plan a session");
    if (member)
    {
        planButton.setBounds({ x, y + Theme::SPACE_S, 150.0f, 36.0f });
        y += 36.0f + Theme::SPACE_M;
    }
    formY = y;
    if (member && planning)
    {
        TextBox* boxes[4] = { &topicBox, &whenBox, &minutesBox, &placeBox };
        for (int i = 0; i < 4; i++)
        {
            boxes[i]->setBounds({ x, y, width, 40.0f });
            y += 40.0f + (boxes[i]->hasError() ? 24.0f : Theme::SPACE_S);   // room for an error line
        }
        scheduleButton.setBounds({ x, y, width, 42.0f });
        y += 42.0f + Theme::SPACE_M;
    }
    leaderTitleY = y + Theme::SPACE_S;
    y += 30.0f + Theme::SPACE_S;
    std::size_t shown = leaderIds.size() < LEADERBOARD_SIZE ? leaderIds.size() : LEADERBOARD_SIZE;
    y += (shown == 0 ? 30.0f : shown * LEADER_ROW_HEIGHT) + Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    joinButton.update();
    feedButton.update();
    leaveButton.update();
    focusButton.update();
    for (std::size_t i = 0; i < sessionIds.size(); i++)
    {
        goingButtons[i].update();
        cancelButtons[i].update();
    }
    planButton.update();
    if (member && planning)
    {
        topicBox.update();
        whenBox.update();
        minutesBox.update();
        placeBox.update();
        scheduleButton.update();
    }
    scroll.endInput();
    handleActions();
}

void StudyRoomScreen::handleActions()
{
    AppServices& app = services();
    if (joinButton.isVisible() && joinButton.wasClicked())
    {
        app.rooms.joinRoom(groupId, app.me());
        if (!showProblem())
        {
            manager.showToast("Welcome to the room");
        }
        refresh();
        return;
    }
    if (feedButton.isVisible() && feedButton.wasClicked())
    {
        manager.push(new StudyGroupScreen(manager, groupId));
        return;
    }
    if (leaveButton.isVisible() && leaveButton.wasClicked())
    {
        manager.askToConfirm(this, LEAVE_REQUEST, "Leave this room?",
                             "Your focus minutes and session places here are removed.", "Leave", true);
        return;
    }
    if (focusButton.isVisible() && focusButton.wasClicked())
    {
        if (focusStartedAt < 0.0)
        {
            focusStartedAt = GetTime();
            focusButton.setText("Stop and save");
        }
        else
        {
            stopFocus();
        }
        return;
    }
    for (std::size_t i = 0; i < sessionIds.size(); i++)
    {
        if (goingButtons[i].isVisible() && goingButtons[i].wasClicked())
        {
            bool going = app.rooms.toggleAttending(sessionIds[i], app.me());
            if (!showProblem())
            {
                manager.showToast(going ? "See you there" : "You are no longer going");
            }
            refresh();
            return;
        }
        if (cancelButtons[i].isVisible() && cancelButtons[i].wasClicked())
        {
            app.rooms.cancelSession(sessionIds[i], app.me());
            if (!showProblem())
            {
                manager.showToast("Session cancelled");
            }
            refresh();
            return;
        }
    }
    if (planButton.isVisible() && planButton.wasClicked())
    {
        planning = !planning;
        return;
    }
    if (planning && (scheduleButton.wasClicked() || placeBox.wasSubmitted()))
    {
        int minutes = 0;
        if (!TextParser::parseWholeNumber(minutesBox.getText(), minutes))
        {
            minutesBox.setError("Enter the length in minutes.");
            return;
        }
        app.rooms.scheduleSession(groupId, app.me(), TextParser::trim(topicBox.getText()),
                                  TextParser::trim(whenBox.getText()), minutes, TextParser::trim(placeBox.getText()),
                                  Time::now());
        if (!showProblem())
        {
            manager.showToast("Session planned - members were told");
            planning = false;
            topicBox.setText("");
            placeBox.setText("");
        }
        refresh();
    }
}

void StudyRoomScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Group* group = app.groups.findGroup(groupId);
    StudyRoomInfo* info = app.rooms.findRoomInfo(groupId);
    if (group == nullptr || info == nullptr)
    {
        drawEmptyState(area, Icons::USERS, "Room not found", "This study room was deleted.");
        return;
    }
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float top = scroll.getContentTop() + Theme::SPACE_M;
    bool member = isMember();
    scroll.beginDraw();

    // Header
    Fonts::drawTitle(Fonts::fitText(group->getName(), width, Theme::FONT_TITLE, true), x, top, Theme::FONT_TITLE, textMain);
    std::string facts = info->getSubject();
    if (!info->getCourseCode().empty())
    {
        facts += "  -  " + info->getCourseCode();
    }
    facts += "  -  " + std::to_string(group->countMembers()) + "/" + std::to_string(info->getMaxMembers()) + " members";
    facts += info->isOpen() ? "  -  open" : "  -  invite only";
    Fonts::drawText(Fonts::fitText(facts, width, Theme::FONT_META), x, top + 32.0f, Theme::FONT_META, textMuted);
    DynamicArray<std::string> lines = Fonts::wrapText(group->getDescription(), width, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size() && i < 2; i++)
    {
        Fonts::drawText(lines[i], x, top + 56.0f + i * 20.0f, Theme::FONT_BODY, textMain);
    }
    if (!member && !info->isOpen())
    {
        Fonts::drawText("Invite only - ask the owner to add you.", x, top + 96.0f, Theme::FONT_CAPTION, textMuted);
    }
    joinButton.draw();
    feedButton.draw();
    leaveButton.draw();

    // Focus timer card
    if (member)
    {
        Rectangle card = { x, focusY, width, 84.0f };
        UiDraw::card(card, 14.0f);
        Fonts::drawText("FOCUS TIMER", x + 14.0f, focusY + 12.0f, Theme::FONT_CAPTION, textMuted, true);
        std::string clock = "00:00";
        if (focusStartedAt >= 0.0)
        {
            int seconds = static_cast<int>(GetTime() - focusStartedAt);
            int m = seconds / 60;
            int s = seconds % 60;
            clock = (m < 10 ? "0" : "") + std::to_string(m) + ":" + (s < 10 ? "0" : "") + std::to_string(s);
        }
        Fonts::drawTitle(clock, x + 14.0f, focusY + 32.0f, Theme::FONT_TITLE + 6, textMain);
        std::string total = "You: " + std::to_string(info->getStudyMinutes(app.me())) + " min here";
        Fonts::drawText(total, x + 110.0f, focusY + 42.0f, Theme::FONT_CAPTION, textMuted);
        focusButton.draw();
    }

    // Sessions
    drawSectionTitle("UPCOMING SESSIONS", x, sessionsTitleY + 6.0f);
    float y = sessionsTitleY + 30.0f;
    for (std::size_t i = 0; i < sessionIds.size(); i++)
    {
        StudySession* session = app.rooms.findSession(sessionIds[i]);
        if (session == nullptr)
        {
            continue;
        }
        EventsScreen::drawDateBadge({ x, y + 10.0f, 48.0f, 50.0f }, session->getStartsAt(), false);
        float textX = x + 60.0f;
        float textWidth = width - 60.0f - 104.0f;
        Fonts::drawText(Fonts::fitText(session->getTopic(), textWidth, Theme::FONT_BODY, true), textX, y + 10.0f,
                        Theme::FONT_BODY, textMain, true);
        std::string when = session->getStartsAt().toDateTimeText() + "  (" + std::to_string(session->getMinutes()) + " min)";
        Fonts::drawText(Fonts::fitText(when, textWidth, Theme::FONT_META), textX, y + 32.0f, Theme::FONT_META, textMuted);
        std::string who = session->getPlace() + "  -  " + std::to_string(session->getAttendeeIds().size()) +
                          " going  -  by " + app.users.getDisplayName(session->getOrganiserId());
        Fonts::drawText(Fonts::fitText(who, textWidth, Theme::FONT_CAPTION), textX, y + 50.0f, Theme::FONT_CAPTION,
                        textMuted);
        goingButtons[i].draw();
        cancelButtons[i].draw();
        UiDraw::hairline(x, y + SESSION_ROW_HEIGHT - 1.0f, width);
        y += SESSION_ROW_HEIGHT;
    }
    if (sessionIds.empty())
    {
        Fonts::drawText(member ? "Nothing planned yet." : "Join the room to see and plan sessions.", x, y + 4.0f,
                        Theme::FONT_META, textMuted);
    }
    planButton.draw();
    if (member && planning)
    {
        topicBox.draw();
        whenBox.draw();
        minutesBox.draw();
        placeBox.draw();
        scheduleButton.draw();
    }

    // Leaderboard: a bar per member, as long as their share of the top score.
    drawSectionTitle("FOCUS LEADERBOARD", x, leaderTitleY);
    y = leaderTitleY + 26.0f;
    std::size_t shown = leaderIds.size() < LEADERBOARD_SIZE ? leaderIds.size() : LEADERBOARD_SIZE;
    int best = shown > 0 ? leaderMinutes[0] : 0;
    for (std::size_t i = 0; i < shown; i++)
    {
        std::string name = std::to_string(i + 1) + ". " + app.users.getDisplayName(leaderIds[i]);
        Fonts::drawText(Fonts::fitText(name, 130.0f, Theme::FONT_META), x, y + 6.0f, Theme::FONT_META, textMain);
        float barMax = width - 140.0f - 70.0f;
        float barWidth = best > 0 ? barMax * leaderMinutes[i] / best : 0.0f;
        Widget::drawRoundedRect({ x + 140.0f, y + 6.0f, barMax, 14.0f }, 7.0f, Widget::toRaylib(theme.getPrimarySoft()));
        if (barWidth > 0.0f)
        {
            Widget::drawRoundedRect({ x + 140.0f, y + 6.0f, barWidth < 14.0f ? 14.0f : barWidth, 14.0f }, 7.0f,
                                    Widget::toRaylib(theme.getPrimary()));
        }
        Fonts::drawText(std::to_string(leaderMinutes[i]) + " min", x + width - 62.0f, y + 6.0f, Theme::FONT_CAPTION,
                        textMuted);
        y += LEADER_ROW_HEIGHT;
    }
    if (shown == 0)
    {
        Fonts::drawText("No focus time recorded yet.", x, y + 4.0f, Theme::FONT_META, textMuted);
    }
    scroll.endDraw();
    scroll.draw();
}
