#include "ui/screens/AddToHighlightScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Highlight.h"
#include "models/Story.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 64.0f;

AddToHighlightScreen::AddToHighlightScreen(ScreenManager& screenManager, int shownStoryId)
    : Screen(screenManager),
      storyId(shownStoryId),
      titleBox("New highlight title"),
      createButton("Create", Button::PRIMARY),
      listTop(0.0f)
{
    titleBox.setMaxLength(Highlight::MAX_TITLE);
}

std::string AddToHighlightScreen::getTitle() const
{
    return "Add to highlight";
}

void AddToHighlightScreen::update(Rectangle area)
{
    AppServices& app = services();
    Time now = Time::now();
    const Story* story = app.stories.findVisibleStory(storyId, app.me(), now);
    if (story == nullptr || story->getOwnerId() != app.me())
    {
        return;   // draw() explains
    }

    // New highlight: title + Create.
    float y = area.y + Theme::SPACE_L + 20.0f;
    titleBox.setBounds({ area.x + Theme::SPACE_L, y, area.width - Theme::SPACE_L * 2.0f - 100.0f, 44.0f });
    createButton.setBounds({ area.x + area.width - Theme::SPACE_L - 92.0f, y + 2.0f, 92.0f, 40.0f });
    titleBox.update();
    createButton.update();
    listTop = y + 44.0f + Theme::SPACE_XL;

    // Existing highlights.
    DynamicArray<Highlight*> mine = app.stories.getHighlightsOf(app.me(), app.me());
    if (mine.size() != highlightIds.size())
    {
        addButtons.clear();
        for (std::size_t i = 0; i < mine.size(); i++)
        {
            addButtons.push_back(Button("Add", Button::SECONDARY));
        }
    }
    highlightIds.clear();
    for (std::size_t i = 0; i < mine.size(); i++)
    {
        highlightIds.push_back(mine[i]->getId());
    }
    Rectangle listArea = { area.x, listTop + 24.0f, area.width, area.y + area.height - listTop - 24.0f };
    scroll.setBounds(listArea);
    scroll.update();
    float rowY = scroll.getContentTop();
    for (std::size_t i = 0; i < mine.size(); i++)
    {
        bool already = mine[i]->containsStory(storyId);
        addButtons[i].setText(already ? "Added" : "Add");
        addButtons[i].setEnabled(!already);
        addButtons[i].setBounds({ area.x + area.width - Theme::SPACE_L - 80.0f, rowY + 14.0f, 80.0f,
                                  static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) + 4.0f });
        rowY += ROW_HEIGHT;
    }
    scroll.setContentHeight(rowY - scroll.getContentTop() + Theme::SPACE_L);
    scroll.beginInput();
    for (std::size_t i = 0; i < addButtons.size(); i++)
    {
        addButtons[i].update();
    }
    scroll.endInput();

    if (createButton.wasClicked() || titleBox.wasSubmitted())
    {
        app.stories.createHighlight(app.me(), titleBox.getText(), storyId, now);
        if (ErrorState::hasError())
        {
            titleBox.setError(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast("Highlight \"" + titleBox.getText() + "\" created");
        manager.goBack();
        return;
    }
    for (std::size_t i = 0; i < addButtons.size(); i++)
    {
        if (addButtons[i].wasClicked())
        {
            app.stories.addToHighlight(highlightIds[i], app.me(), storyId, now);
            if (ErrorState::hasError())
            {
                manager.showToast(ErrorState::getMessage());
                ErrorState::clear();
                return;
            }
            manager.showToast("Added to " + mine[i]->getTitle());
            return;
        }
    }
}

void AddToHighlightScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    const Story* story = app.stories.findVisibleStory(storyId, app.me(), Time::now());
    if (story == nullptr || story->getOwnerId() != app.me())
    {
        drawEmptyState(area, Icons::PLUS, "Story unavailable", "Only your active stories can be added to a highlight.");
        return;
    }
    drawSectionTitle("NEW HIGHLIGHT", area.x + Theme::SPACE_L, area.y + Theme::SPACE_L);
    titleBox.draw();
    createButton.draw();
    drawSectionTitle("YOUR HIGHLIGHTS", area.x + Theme::SPACE_L, listTop);

    DynamicArray<Highlight*> mine = app.stories.getHighlightsOf(app.me(), app.me());
    if (mine.empty())
    {
        Fonts::drawText("You have no highlights yet.", area.x + Theme::SPACE_L, listTop + 30.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMuted()));
        return;
    }
    scroll.beginDraw();
    float rowY = scroll.getContentTop();
    for (std::size_t i = 0; i < mine.size() && i < addButtons.size(); i++)
    {
        Vector2 centre = { area.x + Theme::SPACE_L + 24.0f, rowY + ROW_HEIGHT / 2.0f };
        DrawCircleV(centre, 25.0f, Widget::toRaylib(theme.getBorder()));
        if (!TextureCache::drawCircle(mine[i]->getCoverImageName(), centre, 23.0f))
        {
            DrawCircleV(centre, 23.0f, Widget::toRaylib(theme.getPrimarySoft()));
        }
        Fonts::drawText(mine[i]->getTitle(), area.x + Theme::SPACE_L + 60.0f, rowY + 14.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        int count = mine[i]->getItemCount();
        Fonts::drawText(std::to_string(count) + (count == 1 ? " story" : " stories"), area.x + Theme::SPACE_L + 60.0f,
                        rowY + 34.0f, Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
        addButtons[i].draw();
        rowY += ROW_HEIGHT;
    }
    scroll.endDraw();
    scroll.draw();
}
