#include "ui/screens/StudyRoomFormScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/Group.h"
#include "models/StudyRoomInfo.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyRoomScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 42.0f;
static const float LABEL_HEIGHT = 22.0f;

StudyRoomFormScreen::StudyRoomFormScreen(ScreenManager& screenManager, int roomGroupId)
    : Screen(screenManager),
      groupId(roomGroupId),
      nameBox("Room name, e.g. OOP Night Owls"),
      descriptionBox("What the room is for"),
      subjectBox("Subject, e.g. Object-Oriented Programming"),
      courseBox("Course code (optional), e.g. CS1004"),
      sizeBox("Most members (2 - 200)"),
      submitButton(roomGroupId == -1 ? "Create room" : "Save changes", Button::PRIMARY),
      problem("")
{
    nameBox.setMaxLength(Group::MAX_NAME_LENGTH);
    descriptionBox.setMaxLength(150);
    subjectBox.setMaxLength(StudyRoomInfo::MAX_SUBJECT_LENGTH);
    courseBox.setMaxLength(StudyRoomInfo::MAX_COURSE_LENGTH);
    sizeBox.setMaxLength(3);
    sizeBox.setText("30");
    accessChips.addOption("Open - anyone can join");
    accessChips.addOption("Invite only");
    for (int i = 0; i < 6; i++)
    {
        labelsY[i] = 0.0f;
    }
    StudyRoomInfo* info = services().rooms.findRoomInfo(groupId);
    if (info != nullptr)
    {
        subjectBox.setText(info->getSubject());
        courseBox.setText(info->getCourseCode());
        sizeBox.setText(std::to_string(info->getMaxMembers()));
        accessChips.setSelected(info->isOpen() ? 0 : 1);
    }
}

std::string StudyRoomFormScreen::getTitle() const
{
    return groupId == -1 ? "New study room" : "Edit room";
}

void StudyRoomFormScreen::submit()
{
    AppServices& app = services();
    int size = 0;
    if (!TextParser::parseWholeNumber(sizeBox.getText(), size))
    {
        problem = "Enter the most members as a number (2 - 200).";
        return;
    }
    bool open = accessChips.getSelected() == 0;
    std::string subject = TextParser::trim(subjectBox.getText());
    std::string course = TextParser::trim(courseBox.getText());
    if (groupId == -1)
    {
        Group* room = app.rooms.createRoom(app.me(), TextParser::trim(nameBox.getText()),
                                           TextParser::trim(descriptionBox.getText()), subject, course, open, size);
        if (ErrorState::hasError() || room == nullptr)
        {
            problem = ErrorState::getMessage();
            ErrorState::clear();
            return;
        }
        manager.showToast("Room created - you are its owner");
        manager.goBack();
        manager.push(new StudyRoomScreen(manager, room->getId()));
        return;
    }
    app.rooms.editRoom(groupId, app.me(), subject, course, open, size);
    if (ErrorState::hasError())
    {
        problem = ErrorState::getMessage();
        ErrorState::clear();
        return;
    }
    manager.showToast("Room updated");
    manager.goBack();
}

void StudyRoomFormScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    bool creating = groupId == -1;
    TextBox* boxes[5] = { &nameBox, &descriptionBox, &subjectBox, &courseBox, &sizeBox };
    for (int i = 0; i < 5; i++)
    {
        bool shown = creating || i >= 2;   // name and description only when creating
        boxes[i]->setVisible(shown);
        if (!shown)
        {
            continue;
        }
        labelsY[i] = y;
        y += LABEL_HEIGHT;
        boxes[i]->setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + Theme::SPACE_M;
    }
    labelsY[5] = y;
    y += LABEL_HEIGHT;
    y += accessChips.layoutChips(x, y, width) + Theme::SPACE_L;
    submitButton.setBounds({ x, y, width, 44.0f });
    y += 44.0f + 70.0f;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    for (int i = 0; i < 5; i++)
    {
        if (boxes[i]->isVisible())
        {
            boxes[i]->update();
        }
    }
    accessChips.update();
    submitButton.update();
    scroll.endInput();
    if (submitButton.wasClicked())
    {
        submit();
    }
}

void StudyRoomFormScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    scroll.beginDraw();
    static const char* labels[6] = { "Name", "Description", "Subject", "Course code", "Most members", "Who can join" };
    const TextBox* boxes[5] = { &nameBox, &descriptionBox, &subjectBox, &courseBox, &sizeBox };
    for (int i = 0; i < 5; i++)
    {
        if (boxes[i]->isVisible())
        {
            Fonts::drawText(labels[i], x, labelsY[i], Theme::FONT_CAPTION + 1, textMuted, true);
            boxes[i]->draw();
        }
    }
    Fonts::drawText(labels[5], x, labelsY[5], Theme::FONT_CAPTION + 1, textMuted, true);
    accessChips.draw();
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
