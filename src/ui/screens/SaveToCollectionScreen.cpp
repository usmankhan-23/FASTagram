#include "ui/screens/SaveToCollectionScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 52.0f;

SaveToCollectionScreen::SaveToCollectionScreen(ScreenManager& screenManager, int savedPostId)
    : Screen(screenManager),
      postId(savedPostId),
      nameBox("New collection name"),
      createButton("Create", Button::PRIMARY),
      unsaveButton("Remove from saved", Button::DANGER_TEXT),
      listTitleY(0.0f)
{
    nameBox.setMaxLength(Collection::MAX_NAME_LENGTH);
    refresh();
}

std::string SaveToCollectionScreen::getTitle() const
{
    return "Add to collection";
}

void SaveToCollectionScreen::refresh()
{
    AppServices& app = services();
    collectionIds.clear();
    names.clear();
    rows.clear();
    DynamicArray<Collection*> own = app.saved.getCollectionsOf(app.me());
    for (std::size_t i = 0; i < own.size(); i++)
    {
        collectionIds.push_back(own[i]->getId());
        names.push_back(own[i]->getName());
        rows.push_back(Button("", Button::TEXT));
    }
}

void SaveToCollectionScreen::update(Rectangle area)
{
    AppServices& app = services();
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    float buttonWidth = 90.0f;
    nameBox.setBounds({ x, y, width - buttonWidth - Theme::SPACE_S, 44.0f });
    createButton.setBounds({ x + width - buttonWidth, y, buttonWidth, 44.0f });
    y += 44.0f + 26.0f;
    listTitleY = y;
    y += 26.0f;
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ x - 8.0f, y, width + 16.0f, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    y += Theme::SPACE_M;
    unsaveButton.setBounds({ x, y, width, 40.0f });
    unsaveButton.setVisible(app.saved.isSaved(app.me(), postId));
    y += 40.0f + Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    nameBox.update();
    createButton.update();
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    unsaveButton.update();
    scroll.endInput();

    if (createButton.wasClicked() || nameBox.wasSubmitted())
    {
        Collection* made = app.saved.createCollection(app.me(), nameBox.getText());
        if (!ErrorState::hasError() && made != nullptr)
        {
            app.saved.addToCollection(app.me(), postId, made->getId());
        }
        if (ErrorState::hasError())
        {
            nameBox.setError(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        nameBox.setText("");
        nameBox.setError("");
        manager.showToast("Saved to \"" + made->getName() + "\"");
        refresh();
        return;
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (rows[i].wasClicked())
        {
            if (app.saved.isInCollection(app.me(), postId, collectionIds[i]))
            {
                app.saved.removeFromCollection(app.me(), postId, collectionIds[i]);
            }
            else
            {
                app.saved.addToCollection(app.me(), postId, collectionIds[i]);   // saves first if needed
            }
            if (ErrorState::hasError())
            {
                manager.showToast(ErrorState::getMessage());
                ErrorState::clear();
            }
            return;
        }
    }
    if (unsaveButton.isVisible() && unsaveButton.wasClicked())
    {
        app.saved.unsave(app.me(), postId);
        manager.showToast("Removed from saved");
        manager.goBack();
    }
}

void SaveToCollectionScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    scroll.beginDraw();
    nameBox.draw();
    createButton.draw();
    drawSectionTitle("YOUR COLLECTIONS", area.x + Theme::SPACE_L, listTitleY);
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].draw();
        Rectangle row = rows[i].getBounds();
        bool inIt = app.saved.isInCollection(app.me(), postId, collectionIds[i]);
        Rectangle box = { row.x + 12.0f, row.y + 15.0f, 22.0f, 22.0f };
        if (inIt)
        {
            DrawRectangleRounded(box, 0.3f, 6, Widget::toRaylib(theme.getPrimary()));
            Icons::draw(Icons::CHECK, { box.x + 11.0f, box.y + 11.0f }, 16.0f, Widget::toRaylib(theme.getBackground()));
        }
        else
        {
            Widget::drawRoundedOutline(box, 5.0f, 1.5f, Widget::toRaylib(theme.getTextFaint()));
        }
        Fonts::drawText(names[i], row.x + 46.0f, row.y + 16.0f, Theme::FONT_BODY, textMain, inIt);
        UiDraw::hairline(row.x + 8.0f, row.y + row.height - 1.0f, row.width - 16.0f);
    }
    if (rows.empty())
    {
        Fonts::drawText("No collections yet - type a name above.", area.x + Theme::SPACE_L, listTitleY + 30.0f,
                        Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));
    }
    unsaveButton.draw();
    scroll.endDraw();
    scroll.draw();
}
