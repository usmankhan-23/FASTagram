#include "ui/screens/EventDetailScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Account.h"
#include "models/EventInfo.h"
#include "ui/screens/EventFormScreen.h"
#include "ui/screens/EventsScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float PERSON_ROW = 44.0f;

EventDetailScreen::EventDetailScreen(ScreenManager& screenManager, int eventPostId)
    : Screen(screenManager),
      postId(eventPostId),
      leaveButton("Leave", Button::SECONDARY),
      checkInButton("Check in", Button::PRIMARY),
      commentsButton("Open post and comments", Button::SECONDARY),
      cancelButton("Cancel event", Button::DANGER_TEXT),
      headerY(0.0f), detailsY(0.0f), detailsHeight(0.0f), peopleTitleY(0.0f)
{
    for (int i = 0; i < 3; i++)
    {
        answerButtons[i] = Button(EventPost::getAnswerName(i), Button::CHIP);
    }
    organiserAvatar.setClickable(true);
    refreshPeople();
}

bool EventDetailScreen::isOrganiser() const
{
    EventPost* event = services().campusEvents.findEvent(postId);
    return event != nullptr && event->getAuthorId() == services().me();
}

std::string EventDetailScreen::getTitle() const
{
    return "Event";
}

void EventDetailScreen::addTopBarActions(TopBar& bar) const
{
    if (isOrganiser() && !services().campusEvents.getInfo(postId).isCancelled())
    {
        bar.setTextAction(0, "Edit");
    }
}

void EventDetailScreen::onTopBarAction(int slot)
{
    if (slot == 0 && isOrganiser())
    {
        manager.push(new EventFormScreen(manager, postId));
    }
}

void EventDetailScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId == CANCEL_REQUEST && confirmed)
    {
        services().campusEvents.cancelEvent(postId, services().me());
        showResult("Event cancelled. Everyone who was coming has been told.");
    }
}

void EventDetailScreen::onShow()
{
    refreshPeople();
}

void EventDetailScreen::showResult(const std::string& success)
{
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
    }
    else if (!success.empty())
    {
        manager.showToast(success);
    }
    refreshPeople();
}

void EventDetailScreen::refreshPeople()
{
    AppServices& app = services();
    EventPost* event = app.campusEvents.findEvent(postId);
    Account* organiser = event == nullptr ? nullptr : app.users.findAccount(event->getAuthorId());
    organiserAvatar.setName(organiser == nullptr ? "?" : organiser->getDisplayName());
    organiserAvatar.setImage(organiser == nullptr ? "" : organiser->getAvatarName());
    peopleIds = app.campusEvents.getAttendees(postId, app.me());
    peopleAvatars.clear();
    for (std::size_t i = 0; i < peopleIds.size(); i++)
    {
        Avatar avatar;
        Account* account = app.users.findAccount(peopleIds[i]);
        avatar.setName(account == nullptr ? "?" : account->getDisplayName());
        avatar.setImage(account == nullptr ? "" : account->getAvatarName());
        avatar.setClickable(true);
        peopleAvatars.push_back(avatar);
    }
}

void EventDetailScreen::update(Rectangle area)
{
    AppServices& app = services();
    EventPost* event = app.campusEvents.findEvent(postId);
    if (event == nullptr || !app.visibility.canSeePost(app.me(), *event))
    {
        manager.showToast("This event is no longer available.");
        manager.goBack();
        return;
    }
    EventInfo info = app.campusEvents.getInfo(postId);
    Time now = Time::now();
    bool ended = app.campusEvents.hasEnded(postId, now);
    int myAnswer = event->getAnswerOf(app.me());

    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    headerY = y;
    organiserAvatar.setBounds({ x, y + 96.0f, 28.0f, 28.0f });
    y += 136.0f;

    // Details text height.
    DynamicArray<std::string> lines = Fonts::wrapText(event->getCaption(), width, Theme::FONT_BODY);
    detailsY = y;
    detailsHeight = lines.empty() ? 0.0f : lines.size() * 21.0f + Theme::SPACE_M;
    y += detailsHeight;

    // Answer chips (not for the organiser, not once over or cancelled).
    bool canAnswer = !isOrganiser() && !ended && !info.isCancelled();
    float chipX = x;
    for (int i = 0; i < 3; i++)
    {
        answerButtons[i].setVisible(canAnswer);
        answerButtons[i].setSelected(myAnswer == i);
        float chipWidth = Fonts::measureWidth(answerButtons[i].getText(), Theme::FONT_CAPTION + 1) + 34.0f;
        answerButtons[i].setBounds({ chipX, y, chipWidth, 36.0f });
        chipX += chipWidth + Theme::SPACE_S;
    }
    leaveButton.setVisible(canAnswer && myAnswer != -1);
    leaveButton.setBounds({ x + width - 80.0f, y, 80.0f, 36.0f });
    if (canAnswer)
    {
        y += 36.0f + Theme::SPACE_M;
    }
    bool checkInOpen = myAnswer == EventPost::GOING && !info.isCancelled() && !ended &&
                       !(now < event->getStartsAt().minus(EventManager::CHECK_IN_EARLY_SECONDS)) &&
                       !info.isCheckedIn(app.me());
    checkInButton.setVisible(checkInOpen);
    if (checkInOpen)
    {
        checkInButton.setBounds({ x, y, width, 40.0f });
        y += 40.0f + Theme::SPACE_M;
    }
    commentsButton.setBounds({ x, y, width, 40.0f });
    y += 40.0f + Theme::SPACE_M;
    cancelButton.setVisible(isOrganiser() && !info.isCancelled() && !ended);
    if (cancelButton.isVisible())
    {
        cancelButton.setBounds({ x, y, width, 36.0f });
        y += 36.0f + Theme::SPACE_M;
    }
    peopleTitleY = y;
    y += 28.0f;
    for (std::size_t i = 0; i < peopleAvatars.size(); i++)
    {
        peopleAvatars[i].setBounds({ x, y + 6.0f, 32.0f, 32.0f });
        y += PERSON_ROW;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    organiserAvatar.update();
    for (int i = 0; i < 3; i++)
    {
        answerButtons[i].update();
    }
    leaveButton.update();
    checkInButton.update();
    commentsButton.update();
    cancelButton.update();
    for (std::size_t i = 0; i < peopleAvatars.size(); i++)
    {
        peopleAvatars[i].update();
    }
    scroll.endInput();

    for (int i = 0; i < 3; i++)
    {
        if (answerButtons[i].isVisible() && answerButtons[i].wasClicked() && myAnswer != i)
        {
            app.campusEvents.answer(postId, app.me(), i, now);
            showResult(i == EventPost::GOING ? "You're going! The organiser has been told." : "Answer saved.");
            return;
        }
    }
    if (leaveButton.isVisible() && leaveButton.wasClicked())
    {
        app.campusEvents.leave(postId, app.me());
        showResult("You left the event.");
        return;
    }
    if (checkInButton.isVisible() && checkInButton.wasClicked())
    {
        app.campusEvents.checkIn(postId, app.me(), now);
        showResult("Checked in. Enjoy the event!");
        return;
    }
    if (commentsButton.wasClicked())
    {
        openPost(postId);
        return;
    }
    if (cancelButton.isVisible() && cancelButton.wasClicked())
    {
        manager.askToConfirm(this, CANCEL_REQUEST, "Cancel this event?",
                             "Everyone who answered Going or Maybe will be notified. This cannot be undone.",
                             "Cancel event", true);
        return;
    }
    if (organiserAvatar.wasClicked())
    {
        openProfile(event->getAuthorId());
        return;
    }
    for (std::size_t i = 0; i < peopleAvatars.size(); i++)
    {
        if (peopleAvatars[i].wasClicked())
        {
            openProfile(peopleIds[i]);
            return;
        }
    }
}

void EventDetailScreen::draw(Rectangle area) const
{
    AppServices& app = services();
    EventPost* event = app.campusEvents.findEvent(postId);
    if (event == nullptr)
    {
        return;
    }
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    EventInfo info = app.campusEvents.getInfo(postId);
    Time now = Time::now();
    bool ended = app.campusEvents.hasEnded(postId, now);
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;

    scroll.beginDraw();
    EventsScreen::drawDateBadge({ x, headerY, 56.0f, 58.0f }, event->getStartsAt(), ended || info.isCancelled());
    float textX = x + 70.0f;
    DynamicArray<std::string> titleLines = Fonts::wrapText(event->getTitle(), width - 70.0f, Theme::FONT_TITLE, true);
    for (std::size_t i = 0; i < titleLines.size() && i < 2; i++)
    {
        Fonts::drawTitle(titleLines[i], textX, headerY + i * 24.0f, Theme::FONT_TITLE, textMain);
    }
    std::string when = event->getStartsAt().toDateTimeText() + " - " + app.campusEvents.getEndsAt(postId).toDateTimeText();
    Fonts::drawText(Fonts::fitText(when, width - 70.0f, Theme::FONT_META), textX, headerY + 50.0f, Theme::FONT_META, textMuted);
    Fonts::drawText(Fonts::fitText(event->getVenue() + "  -  " + EventInfo::getCategoryName(info.getCategory()),
                                   width - 70.0f, Theme::FONT_META), textX, headerY + 68.0f, Theme::FONT_META, textMuted);

    organiserAvatar.draw();
    Account* organiser = app.users.findAccount(event->getAuthorId());
    std::string organiserName = organiser == nullptr ? "Deleted account" : organiser->getDisplayName();
    Fonts::drawText("Organised by " + organiserName, x + 36.0f, headerY + 102.0f, Theme::FONT_BODY, textMain, true);

    // Status pill on the right of the organiser line.
    int going = event->countAnswers(EventPost::GOING);
    std::string count = std::to_string(going) + (info.getCapacity() > 0 ? " / " + std::to_string(info.getCapacity()) : "") + " going";
    if (info.isCancelled())
    {
        count = "Cancelled";
    }
    else if (ended)
    {
        count = "Ended - " + std::to_string(app.campusEvents.countCheckedIn(postId)) + " checked in";
    }
    float pillWidth = Fonts::measureWidth(count, Theme::FONT_CAPTION, true) + 18.0f;
    Rectangle pill = { x + width - pillWidth, headerY + 98.0f, pillWidth, 24.0f };
    Widget::drawRoundedRect(pill, 12.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Fonts::drawTextCentred(count, pill, Theme::FONT_CAPTION, textMain, true);

    DynamicArray<std::string> lines = Fonts::wrapText(event->getCaption(), width, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        Fonts::drawText(lines[i], x, detailsY + i * 21.0f, Theme::FONT_BODY, textMain);
    }

    for (int i = 0; i < 3; i++)
    {
        answerButtons[i].draw();
    }
    leaveButton.draw();
    checkInButton.draw();
    if (info.isCheckedIn(app.me()))
    {
        Fonts::drawText("You checked in.", x, commentsButton.getBounds().y - 20.0f, Theme::FONT_CAPTION, textMuted);
    }
    commentsButton.draw();
    cancelButton.draw();

    std::string peopleTitle = isOrganiser() ? "GOING (" + std::to_string(peopleIds.size()) + ")"
                                            : "PEOPLE YOU FOLLOW WHO ARE GOING";
    drawSectionTitle(peopleTitle, x, peopleTitleY);
    for (std::size_t i = 0; i < peopleAvatars.size(); i++)
    {
        peopleAvatars[i].draw();
        Rectangle avatarArea = peopleAvatars[i].getBounds();
        std::string line = peopleAvatars[i].getName();
        if (isOrganiser() && info.isCheckedIn(peopleIds[i]))
        {
            line += "  (checked in)";
        }
        Fonts::drawText(line, avatarArea.x + 42.0f, avatarArea.y + 7.0f, Theme::FONT_BODY, textMain);
    }
    if (peopleAvatars.empty())
    {
        Fonts::drawText(isOrganiser() ? "Nobody has answered Going yet." : "Nobody you follow is going yet.", x,
                        peopleTitleY + 28.0f, Theme::FONT_BODY, textMuted);
    }
    scroll.endDraw();
    scroll.draw();
}
