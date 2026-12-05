#include "ui/screens/YourStoriesScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Highlight.h"
#include "models/Story.h"
#include "ui/screens/AddToHighlightScreen.h"
#include "ui/screens/HighlightEditorScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StoryComposerScreen.h"
#include "ui/screens/StoryViewerScreen.h"
#include "ui/screens/StoryViewersScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const int CONFIRM_DELETE = 1;
static const float STORY_ROW_HEIGHT = 136.0f;
static const float THUMB_WIDTH = 68.0f;
static const float THUMB_HEIGHT = 120.0f;
static const float HIGHLIGHT_ROW_HEIGHT = 64.0f;

YourStoriesScreen::YourStoriesScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      addButton("Add a story", Button::PRIMARY),
      viewAllButton("View", Button::SECONDARY),
      highlightTitleY(0.0f),
      pendingDeleteId(0)
{
    addButton.setIcon(Icons::PLUS);
}

std::string YourStoriesScreen::getTitle() const
{
    return "Your stories";
}

void YourStoriesScreen::rebuildButtons(std::size_t storyCount, std::size_t highlightCount)
{
    if (viewerButtons.size() != storyCount)
    {
        viewerButtons.clear();
        highlightButtons.clear();
        deleteButtons.clear();
        for (std::size_t i = 0; i < storyCount; i++)
        {
            viewerButtons.push_back(Button("Viewers", Button::SECONDARY));
            highlightButtons.push_back(Button("Highlight", Button::SECONDARY));
            deleteButtons.push_back(Button("Delete", Button::DANGER_TEXT));
        }
    }
    if (editButtons.size() != highlightCount)
    {
        editButtons.clear();
        for (std::size_t i = 0; i < highlightCount; i++)
        {
            editButtons.push_back(Button("Edit", Button::SECONDARY));
        }
    }
}

void YourStoriesScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId != CONFIRM_DELETE || !confirmed || pendingDeleteId == 0)
    {
        return;
    }
    AppServices& app = services();
    app.stories.deleteStory(pendingDeleteId, app.me());
    pendingDeleteId = 0;
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    manager.showToast("Story deleted");
}

void YourStoriesScreen::update(Rectangle area)
{
    AppServices& app = services();
    Time now = Time::now();
    DynamicArray<Story*> stories = app.stories.getActiveStoriesOf(app.me(), app.me(), now);
    DynamicArray<Highlight*> highlights = app.stories.getHighlightsOf(app.me(), app.me());
    rebuildButtons(stories.size(), highlights.size());
    storyIds.clear();
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        storyIds.push_back(stories[i]->getId());
    }
    highlightIds.clear();
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        highlightIds.push_back(highlights[i]->getId());
    }

    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_L;
    float half = (width - Theme::SPACE_S) / 2.0f;
    addButton.setBounds({ x, y, stories.empty() ? width : half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    viewAllButton.setVisible(!stories.empty());
    viewAllButton.setBounds({ x + half + Theme::SPACE_S, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_L + 24.0f;

    storyY.clear();
    float buttonX = x + THUMB_WIDTH + Theme::SPACE_M;
    float buttonWidth = (width - THUMB_WIDTH - Theme::SPACE_M - Theme::SPACE_S * 2.0f) / 3.0f;
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        storyY.push_back(y);
        float buttonY = y + THUMB_HEIGHT - Theme::BUTTON_HEIGHT_SMALL;
        Rectangle first = { buttonX, buttonY, buttonWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) };
        viewerButtons[i].setBounds(first);
        highlightButtons[i].setBounds({ first.x + buttonWidth + Theme::SPACE_S, buttonY, buttonWidth, first.height });
        deleteButtons[i].setBounds({ first.x + (buttonWidth + Theme::SPACE_S) * 2.0f, buttonY, buttonWidth,
                                     first.height });
        y += STORY_ROW_HEIGHT;
    }
    if (stories.empty())
    {
        y += 40.0f;   // room for "No active stories"
    }
    y += Theme::SPACE_M;
    highlightTitleY = y;
    y += 28.0f;
    highlightY.clear();
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        highlightY.push_back(y);
        editButtons[i].setBounds({ x + width - 80.0f, y + 14.0f, 80.0f, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        y += HIGHLIGHT_ROW_HEIGHT;
    }
    if (highlights.empty())
    {
        y += 40.0f;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    addButton.update();
    viewAllButton.update();
    for (std::size_t i = 0; i < viewerButtons.size(); i++)
    {
        viewerButtons[i].update();
        highlightButtons[i].update();
        deleteButtons[i].update();
    }
    for (std::size_t i = 0; i < editButtons.size(); i++)
    {
        editButtons[i].update();
    }
    scroll.endInput();

    if (addButton.wasClicked())
    {
        manager.push(new StoryComposerScreen(manager));
        return;
    }
    if (viewAllButton.isVisible() && viewAllButton.wasClicked())
    {
        DynamicArray<int> justMe;
        justMe.push_back(app.me());
        manager.push(new StoryViewerScreen(manager, justMe, 0));
        return;
    }
    for (std::size_t i = 0; i < viewerButtons.size(); i++)
    {
        if (viewerButtons[i].wasClicked())
        {
            manager.push(new StoryViewersScreen(manager, storyIds[i]));
            return;
        }
        if (highlightButtons[i].wasClicked())
        {
            manager.push(new AddToHighlightScreen(manager, storyIds[i]));
            return;
        }
        if (deleteButtons[i].wasClicked())
        {
            pendingDeleteId = storyIds[i];
            manager.askToConfirm(this, CONFIRM_DELETE, "Delete story?",
                                 "It disappears for everyone. Highlights keep their own copy.", "Delete", true);
            return;
        }
    }
    for (std::size_t i = 0; i < editButtons.size(); i++)
    {
        if (editButtons[i].wasClicked())
        {
            manager.push(new HighlightEditorScreen(manager, highlightIds[i]));
            return;
        }
    }
}

void YourStoriesScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Time now = Time::now();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    Color main = Widget::toRaylib(theme.getTextMain());
    Color muted = Widget::toRaylib(theme.getTextMuted());

    scroll.beginDraw();
    addButton.draw();
    if (viewAllButton.isVisible())
    {
        viewAllButton.draw();
    }
    float sectionY = addButton.getBounds().y + Theme::BUTTON_HEIGHT + Theme::SPACE_L;
    drawSectionTitle("ACTIVE STORIES", x, sectionY);
    if (storyIds.empty())
    {
        Fonts::drawText("No active stories. Stories disappear after 24 hours.", x, sectionY + 30.0f, Theme::FONT_BODY,
                        muted);
    }
    for (std::size_t i = 0; i < storyIds.size() && i < storyY.size(); i++)
    {
        const Story* story = app.stories.findVisibleStory(storyIds[i], app.me(), now);
        if (story == nullptr)
        {
            continue;   // expired this frame
        }
        float y = storyY[i];
        Rectangle thumb = { x, y, THUMB_WIDTH, THUMB_HEIGHT };
        TextureCache::drawPicture(story->getImageName(), thumb);
        Widget::drawRoundedOutline(thumb, 6.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
        float textX = x + THUMB_WIDTH + Theme::SPACE_M;
        Fonts::drawText("Posted " + story->getCreatedAt().labelSince(now), textX, y + 4.0f, Theme::FONT_BODY, main,
                        true);
        Fonts::drawText(story->getTimeLeftLabel(now), textX, y + 26.0f, Theme::FONT_META,
                        Widget::toRaylib(theme.getAccent()), true);
        int views = static_cast<int>(app.stories.getViewersFor(storyIds[i], app.me(), now).size());
        int reactions = story->getReactions().getTotal();
        int replies = app.chats.countStoryReplies(storyIds[i]);
        std::string stats = std::to_string(views) + (views == 1 ? " view  ·  " : " views  ·  ") +
                            std::to_string(reactions) + (reactions == 1 ? " reaction  ·  " : " reactions  ·  ") +
                            std::to_string(replies) + (replies == 1 ? " reply" : " replies");
        Fonts::drawText(Fonts::fitText(stats, width - THUMB_WIDTH - Theme::SPACE_M, Theme::FONT_META), textX, y + 46.0f,
                        Theme::FONT_META, muted);
        viewerButtons[i].draw();
        highlightButtons[i].draw();
        deleteButtons[i].draw();
        UiDraw::hairline(x, y + STORY_ROW_HEIGHT - 8.0f, width);
    }

    drawSectionTitle("HIGHLIGHTS", x, highlightTitleY);
    if (highlightIds.empty())
    {
        Fonts::drawText("Add a story to a highlight to keep it on your profile.", x, highlightTitleY + 30.0f,
                        Theme::FONT_BODY, muted);
    }
    for (std::size_t i = 0; i < highlightIds.size() && i < highlightY.size(); i++)
    {
        const Highlight* highlight = app.stories.findVisibleHighlight(highlightIds[i], app.me());
        if (highlight == nullptr)
        {
            continue;
        }
        float y = highlightY[i];
        Vector2 centre = { x + 24.0f, y + HIGHLIGHT_ROW_HEIGHT / 2.0f };
        DrawCircleV(centre, 25.0f, Widget::toRaylib(theme.getBorder()));
        if (!TextureCache::drawCircle(highlight->getCoverImageName(), centre, 23.0f))
        {
            DrawCircleV(centre, 23.0f, Widget::toRaylib(theme.getPrimarySoft()));
        }
        Fonts::drawText(highlight->getTitle(), x + 60.0f, y + 14.0f, Theme::FONT_BODY, main, true);
        int count = highlight->getItemCount();
        Fonts::drawText(std::to_string(count) + (count == 1 ? " story" : " stories"), x + 60.0f, y + 34.0f,
                        Theme::FONT_META, muted);
        editButtons[i].draw();
    }
    scroll.endDraw();
    scroll.draw();
}
