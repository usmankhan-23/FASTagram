#include "ui/screens/EventFormScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/EventInfo.h"
#include "ui/screens/EventDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 42.0f;
static const float LABEL_HEIGHT = 22.0f;

EventFormScreen::EventFormScreen(ScreenManager& screenManager, int eventPostId)
    : Screen(screenManager),
      postId(eventPostId),
      titleBox("e.g. AI Club meetup"),
      venueBox("e.g. Auditorium, Block C"),
      startBox("YYYY-MM-DD HH:MM"),
      endBox("Optional, YYYY-MM-DD HH:MM"),
      capacityBox("0 = no limit"),
      detailsBox("What happens, what to bring ..."),
      submitButton(eventPostId == -1 ? "Publish event" : "Save changes", Button::PRIMARY),
      problem("")
{
    titleBox.setMaxLength(EventPost::MAX_TITLE_LENGTH);
    venueBox.setMaxLength(EventPost::MAX_VENUE_LENGTH);
    startBox.setMaxLength(16);
    endBox.setMaxLength(16);
    capacityBox.setMaxLength(5);
    detailsBox.setMaxLength(Post::MAX_CAPTION_LENGTH);
    for (int i = 0; i < EventInfo::CATEGORY_COUNT; i++)
    {
        categoryChips.addOption(EventInfo::getCategoryName(i));
    }
    for (int i = 0; i < 7; i++)
    {
        labelsY[i] = 0.0f;
    }

    AppServices& app = services();
    EventPost* event = app.campusEvents.findEvent(postId);
    if (event != nullptr)
    {
        // Editing: start from the event's current values.
        EventInfo info = app.campusEvents.getInfo(postId);
        titleBox.setText(event->getTitle());
        venueBox.setText(event->getVenue());
        startBox.setText(event->getStartsAt().toInputText());
        endBox.setText(info.hasEndTime() ? info.getEndsAt().toInputText() : "");
        capacityBox.setText(std::to_string(info.getCapacity()));
        detailsBox.setText(event->getCaption());
        categoryChips.setSelected(info.getCategory());
        detailsBox.setVisible(false);   // the details are the post's caption: edit them on the post
    }
    else
    {
        // A new event: tomorrow at 15:00 as a starting suggestion.
        Time tomorrow(Time::now().getSeconds() + 24 * 60 * 60);
        int year = 0, month = 0, day = 0, hour = 0, minute = 0;
        tomorrow.toLocalParts(year, month, day, hour, minute);
        std::string text = std::to_string(year) + "-" + (month < 10 ? "0" : "") + std::to_string(month) + "-" +
                           (day < 10 ? "0" : "") + std::to_string(day) + " 15:00";
        startBox.setText(text);
        capacityBox.setText("0");
        categoryChips.setSelected(EventInfo::SOCIAL);
    }
}

std::string EventFormScreen::getTitle() const
{
    return postId == -1 ? "New event" : "Edit event";
}

void EventFormScreen::submit()
{
    AppServices& app = services();
    int capacity = 0;
    if (!TextParser::trim(capacityBox.getText()).empty() && !TextParser::parseWholeNumber(capacityBox.getText(), capacity))
    {
        problem = "Places must be a whole number (0 = no limit).";
        return;
    }
    if (postId == -1)
    {
        PostDraft draft;
        draft.kind = PostDraft::EVENT;
        draft.title = TextParser::trim(titleBox.getText());
        draft.place = TextParser::trim(venueBox.getText());
        draft.when = TextParser::trim(startBox.getText());
        draft.caption = detailsBox.getText();
        EventPost* made = app.campusEvents.createEvent(app.me(), draft, categoryChips.getSelected(),
                                                       TextParser::trim(endBox.getText()), capacity);
        if (ErrorState::hasError() || made == nullptr)
        {
            problem = ErrorState::getMessage();
            ErrorState::clear();
            return;
        }
        manager.showToast("Event published");
        manager.goBack();
        manager.push(new EventDetailScreen(manager, made->getId()));
        return;
    }
    app.campusEvents.updateEvent(postId, app.me(), TextParser::trim(titleBox.getText()),
                                 TextParser::trim(venueBox.getText()), TextParser::trim(startBox.getText()),
                                 TextParser::trim(endBox.getText()), categoryChips.getSelected(), capacity);
    if (ErrorState::hasError())
    {
        problem = ErrorState::getMessage();
        ErrorState::clear();
        return;
    }
    manager.showToast("Event updated");
    manager.goBack();
}

void EventFormScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    TextBox* boxes[6] = { &titleBox, &venueBox, &startBox, &endBox, &capacityBox, &detailsBox };
    for (int i = 0; i < 6; i++)
    {
        if (!boxes[i]->isVisible())
        {
            continue;
        }
        labelsY[i] = y;
        y += LABEL_HEIGHT;
        boxes[i]->setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + Theme::SPACE_M;
    }
    labelsY[6] = y;
    y += LABEL_HEIGHT;
    y += categoryChips.layoutChips(x, y, width) + Theme::SPACE_L;
    submitButton.setBounds({ x, y, width, 44.0f });
    y += 44.0f + 60.0f;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    for (int i = 0; i < 6; i++)
    {
        boxes[i]->update();
    }
    categoryChips.update();
    submitButton.update();
    scroll.endInput();

    if (submitButton.wasClicked())
    {
        submit();
    }
}

void EventFormScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    scroll.beginDraw();
    static const char* labels[7] = { "Title", "Venue", "Starts", "Ends", "Places", "Details", "Category" };
    const TextBox* boxes[6] = { &titleBox, &venueBox, &startBox, &endBox, &capacityBox, &detailsBox };
    for (int i = 0; i < 7; i++)
    {
        if (i < 6 && !boxes[i]->isVisible())
        {
            continue;
        }
        Fonts::drawText(labels[i], x, labelsY[i], Theme::FONT_CAPTION + 1, textMuted, true);
    }
    for (int i = 0; i < 6; i++)
    {
        boxes[i]->draw();
    }
    categoryChips.draw();
    submitButton.draw();
    if (!problem.empty())
    {
        Rectangle button = submitButton.getBounds();
        DynamicArray<std::string> lines = Fonts::wrapText(problem, button.width, Theme::FONT_CAPTION + 1);
        for (std::size_t i = 0; i < lines.size() && i < 3; i++)
        {
            Fonts::drawText(lines[i], x, button.y + button.height + 8.0f + i * 17.0f, Theme::FONT_CAPTION + 1,
                            Widget::toRaylib(theme.getDanger()));
        }
    }
    scroll.endDraw();
    scroll.draw();
}
