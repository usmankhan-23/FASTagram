#include "ui/screens/LostFoundFormScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/ItemInfo.h"
#include "models/LostFoundPost.h"
#include "ui/screens/LostFoundDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float FIELD_HEIGHT = 42.0f;
static const float LABEL_HEIGHT = 22.0f;

LostFoundFormScreen::LostFoundFormScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      nameBox("What is it? e.g. Blue Casio calculator"),
      placeBox("Where? e.g. CS block, room 204"),
      detailsBox("Anything else people should know"),
      colourBox("Colour (optional)"),
      whenBox("When (optional), e.g. 2026-11-30 14:00"),
      secretBox("Private detail only you see (optional)"),
      submitButton("Publish", Button::PRIMARY),
      problem("")
{
    kindChips.addOption("I lost something");
    kindChips.addOption("I found something");
    for (int i = 0; i < ItemInfo::CATEGORY_COUNT; i++)
    {
        categoryChips.addOption(ItemInfo::getCategoryName(i));
    }
    categoryChips.setSelected(ItemInfo::OTHER);
    nameBox.setMaxLength(LostFoundPost::MAX_NAME_LENGTH);
    placeBox.setMaxLength(60);
    detailsBox.setMaxLength(300);
    colourBox.setMaxLength(ItemInfo::MAX_COLOUR_LENGTH);
    whenBox.setMaxLength(16);
    secretBox.setMaxLength(ItemInfo::MAX_SECRET_LENGTH);
    for (int i = 0; i < 8; i++)
    {
        labelsY[i] = 0.0f;
    }
}

std::string LostFoundFormScreen::getTitle() const
{
    return "Report an item";
}

void LostFoundFormScreen::submit()
{
    AppServices& app = services();
    bool lost = kindChips.getSelected() == 0;
    LostFoundPost* item = app.lostFound.reportItem(app.me(), lost, TextParser::trim(nameBox.getText()),
                                                   TextParser::trim(placeBox.getText()),
                                                   TextParser::trim(detailsBox.getText()), categoryChips.getSelected(),
                                                   TextParser::trim(colourBox.getText()),
                                                   TextParser::trim(whenBox.getText()),
                                                   TextParser::trim(secretBox.getText()));
    if (ErrorState::hasError() || item == nullptr)
    {
        problem = ErrorState::getMessage();
        ErrorState::clear();
        return;
    }
    manager.showToast(lost ? "Posted - we will look for matches" : "Thanks for reporting it");
    int postId = item->getId();
    manager.goBack();
    manager.push(new LostFoundDetailScreen(manager, postId));
}

void LostFoundFormScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    y += kindChips.layoutChips(x, y, width) + Theme::SPACE_M;
    TextBox* boxes[3] = { &nameBox, &placeBox, &detailsBox };
    for (int i = 0; i < 3; i++)
    {
        labelsY[i] = y;
        y += LABEL_HEIGHT;
        boxes[i]->setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + Theme::SPACE_M;
    }
    labelsY[3] = y;
    y += LABEL_HEIGHT;
    y += categoryChips.layoutChips(x, y, width) + Theme::SPACE_M;
    TextBox* extra[3] = { &colourBox, &whenBox, &secretBox };
    for (int i = 0; i < 3; i++)
    {
        labelsY[4 + i] = y;
        y += LABEL_HEIGHT;
        extra[i]->setBounds({ x, y, width, FIELD_HEIGHT });
        y += FIELD_HEIGHT + Theme::SPACE_M;
    }
    labelsY[7] = y;   // the hint under the private detail
    y += 34.0f;
    submitButton.setBounds({ x, y, width, 44.0f });
    y += 44.0f + 70.0f;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    kindChips.update();
    for (int i = 0; i < 3; i++)
    {
        boxes[i]->update();
        extra[i]->update();
    }
    categoryChips.update();
    submitButton.update();
    scroll.endInput();
    if (submitButton.wasClicked())
    {
        submit();
    }
}

void LostFoundFormScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    scroll.beginDraw();
    kindChips.draw();
    static const char* labels[7] = { "Item", "Place", "Details", "Category", "Colour", "When", "Private detail" };
    for (int i = 0; i < 7; i++)
    {
        Fonts::drawText(labels[i], x, labelsY[i], Theme::FONT_CAPTION + 1, textMuted, true);
    }
    nameBox.draw();
    placeBox.draw();
    detailsBox.draw();
    categoryChips.draw();
    colourBox.draw();
    whenBox.draw();
    secretBox.draw();
    DynamicArray<std::string> hint = Fonts::wrapText(
        "e.g. a sticker on the back or the wallpaper. Ask claimers to describe it before you accept.", width,
        Theme::FONT_CAPTION);
    for (std::size_t i = 0; i < hint.size() && i < 2; i++)
    {
        Fonts::drawText(hint[i], x, labelsY[7] - 6.0f + i * 15.0f, Theme::FONT_CAPTION, textMuted);
    }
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
