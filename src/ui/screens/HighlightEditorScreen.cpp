#include "ui/screens/HighlightEditorScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "models/Highlight.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StoryViewerScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const int CONFIRM_DELETE = 1;
static const int COLUMNS = 3;

HighlightEditorScreen::HighlightEditorScreen(ScreenManager& screenManager, int editedHighlightId)
    : Screen(screenManager),
      highlightId(editedHighlightId),
      titleLoaded(false),
      selectedItem(-1),
      titleBox("Title"),
      renameButton("Rename", Button::SECONDARY),
      viewButton("View", Button::SECONDARY),
      coverButton("Make cover", Button::SECONDARY),
      removeButton("Remove", Button::DANGER_TEXT),
      deleteButton("Delete highlight", Button::DANGER_TEXT),
      gridTop(0.0f)
{
    titleBox.setMaxLength(Highlight::MAX_TITLE);
}

std::string HighlightEditorScreen::getTitle() const
{
    return "Edit highlight";
}

void HighlightEditorScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId != CONFIRM_DELETE || !confirmed)
    {
        return;
    }
    AppServices& app = services();
    app.stories.deleteHighlight(highlightId, app.me());
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    manager.showToast("Highlight deleted");
    manager.goBack();
}

void HighlightEditorScreen::update(Rectangle area)
{
    AppServices& app = services();
    const Highlight* highlight = app.stories.findVisibleHighlight(highlightId, app.me());
    if (highlight == nullptr || highlight->getOwnerId() != app.me())
    {
        return;   // draw() explains
    }
    if (!titleLoaded)
    {
        titleBox.setText(highlight->getTitle());
        titleLoaded = true;
    }
    const DynamicArray<HighlightItem>& items = highlight->getItems();
    if (selectedItem >= static_cast<int>(items.size()))
    {
        selectedItem = -1;
    }

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = area.y + Theme::SPACE_L;
    titleBox.setBounds({ x, y, width - 108.0f, 44.0f });
    renameButton.setBounds({ x + width - 100.0f, y + 2.0f, 100.0f, 40.0f });
    y += 44.0f + Theme::SPACE_M;
    float third = (width - Theme::SPACE_S * 2.0f) / 3.0f;
    viewButton.setBounds({ x, y, third, 40.0f });
    coverButton.setBounds({ x + third + Theme::SPACE_S, y, third, 40.0f });
    removeButton.setBounds({ x + (third + Theme::SPACE_S) * 2.0f, y, third, 40.0f });
    coverButton.setEnabled(selectedItem != -1);
    removeButton.setEnabled(selectedItem != -1);
    coverButton.setTooltip("Choose a story below first");
    removeButton.setTooltip("Choose a story below first");
    y += 40.0f + Theme::SPACE_L;
    gridTop = y;

    // Thumbnails of the highlight's stories (3 per row, 9:16).
    if (itemButtons.size() != items.size())
    {
        itemButtons.clear();
        for (std::size_t i = 0; i < items.size(); i++)
        {
            itemButtons.push_back(Button("", Button::TEXT));
        }
    }
    float footer = 56.0f;
    Rectangle gridArea = { area.x, gridTop + 24.0f, area.width, area.y + area.height - gridTop - 24.0f - footer };
    scroll.setBounds(gridArea);
    scroll.update();
    float cell = (width - Theme::SPACE_S * (COLUMNS - 1)) / COLUMNS;
    float cellHeight = cell * 16.0f / 9.0f;
    float top = scroll.getContentTop();
    for (std::size_t i = 0; i < itemButtons.size(); i++)
    {
        int column = static_cast<int>(i) % COLUMNS;
        int row = static_cast<int>(i) / COLUMNS;
        itemButtons[i].setBounds({ x + column * (cell + Theme::SPACE_S), top + row * (cellHeight + Theme::SPACE_S), cell,
                                   cellHeight });
    }
    int rows = (static_cast<int>(itemButtons.size()) + COLUMNS - 1) / COLUMNS;
    scroll.setContentHeight(rows * (cellHeight + Theme::SPACE_S));
    deleteButton.setBounds({ x, area.y + area.height - footer + 8.0f, width, 40.0f });

    titleBox.update();
    renameButton.update();
    viewButton.update();
    coverButton.update();
    removeButton.update();
    deleteButton.update();
    scroll.beginInput();
    for (std::size_t i = 0; i < itemButtons.size(); i++)
    {
        itemButtons[i].update();
    }
    scroll.endInput();

    for (std::size_t i = 0; i < itemButtons.size(); i++)
    {
        if (itemButtons[i].wasClicked())
        {
            selectedItem = selectedItem == static_cast<int>(i) ? -1 : static_cast<int>(i);
        }
    }
    if (renameButton.wasClicked() || titleBox.wasSubmitted())
    {
        app.stories.renameHighlight(highlightId, app.me(), titleBox.getText());
        if (ErrorState::hasError())
        {
            titleBox.setError(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast("Highlight renamed");
    }
    else if (viewButton.wasClicked())
    {
        manager.push(new StoryViewerScreen(manager, highlightId));
    }
    else if (selectedItem != -1 && coverButton.wasClicked())
    {
        app.stories.setHighlightCover(highlightId, app.me(), items[selectedItem].getImageName());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast("Cover changed");
    }
    else if (selectedItem != -1 && removeButton.wasClicked())
    {
        int storyId = items[selectedItem].getStoryId();
        selectedItem = -1;
        bool highlightGone = app.stories.removeFromHighlight(highlightId, app.me(), storyId);
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        if (highlightGone)
        {
            manager.showToast("Highlight deleted (it had no stories left)");
            manager.goBack();
            return;
        }
        manager.showToast("Removed from the highlight");
    }
    else if (deleteButton.wasClicked())
    {
        manager.askToConfirm(this, CONFIRM_DELETE, "Delete highlight?",
                             "It disappears from your profile. Your stories are not affected.", "Delete", true);
    }
}

void HighlightEditorScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    const Highlight* highlight = app.stories.findVisibleHighlight(highlightId, app.me());
    if (highlight == nullptr || highlight->getOwnerId() != app.me())
    {
        drawEmptyState(area, Icons::PLUS, "Highlight unavailable", "It was deleted.");
        return;
    }
    titleBox.draw();
    renameButton.draw();
    viewButton.draw();
    coverButton.draw();
    removeButton.draw();
    int count = highlight->getItemCount();
    drawSectionTitle(std::to_string(count) + (count == 1 ? " STORY" : " STORIES") + " - CLICK ONE TO CHOOSE IT",
                     area.x + Theme::SPACE_L, gridTop);

    const DynamicArray<HighlightItem>& items = highlight->getItems();
    scroll.beginDraw();
    for (std::size_t i = 0; i < itemButtons.size() && i < items.size(); i++)
    {
        Rectangle cell = itemButtons[i].getBounds();
        TextureCache::drawPicture(items[i].getImageName(), cell);
        if (items[i].getImageName() == highlight->getCoverImageName())
        {
            Rectangle tag = { cell.x + 6.0f, cell.y + 6.0f, 50.0f, 18.0f };
            Widget::drawRoundedRect(tag, 9.0f, Color{ 0, 0, 0, 150 });
            Fonts::drawTextCentred("Cover", tag, Theme::FONT_FINE, WHITE, true);
        }
        if (static_cast<int>(i) == selectedItem)
        {
            Widget::drawRoundedOutline(cell, 4.0f, 3.0f, Widget::toRaylib(theme.getLink()));
        }
        else if (itemButtons[i].isHovered())
        {
            Widget::drawRoundedOutline(cell, 4.0f, 2.0f, Widget::toRaylib(theme.getTextMuted()));
        }
    }
    scroll.endDraw();
    scroll.draw();
    UiDraw::hairline(area.x, deleteButton.getBounds().y - 8.0f, area.width);
    deleteButton.draw();
}
