#include "ui/screens/StoryViewersScreen.h"

#include "core/Theme.h"
#include "core/Time.h"
#include "models/Story.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/ReactionIcons.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 60.0f;

StoryViewersScreen::StoryViewersScreen(ScreenManager& screenManager, int shownStoryId)
    : Screen(screenManager),
      storyId(shownStoryId),
      available(false)
{
}

std::string StoryViewersScreen::getTitle() const
{
    return "Viewers";
}

void StoryViewersScreen::update(Rectangle area)
{
    AppServices& app = services();
    Time now = Time::now();
    const Story* story = app.stories.findVisibleStory(storyId, app.me(), now);
    available = story != nullptr && story->getOwnerId() == app.me();
    if (!available)
    {
        return;
    }
    // Refilled every frame: new viewers appear, and an expired story ends it.
    DynamicArray<int> current = app.stories.getViewersFor(storyId, app.me(), now);
    if (current.size() != viewerIds.size())
    {
        rows.clear();
        for (std::size_t i = 0; i < current.size(); i++)
        {
            rows.push_back(Button("", Button::TEXT));
        }
    }
    viewerIds = current;

    scroll.setBounds(area);
    scroll.update();
    float y = scroll.getContentTop() + 44.0f;
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ area.x + 8.0f, y, area.width - 16.0f, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);
    scroll.beginInput();
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    scroll.endInput();
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (rows[i].wasClicked())
        {
            openProfile(viewerIds[i]);
            return;
        }
    }
}

void StoryViewersScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    if (!available)
    {
        drawEmptyState(area, Icons::USERS, "Story unavailable", "This story has expired or was deleted.");
        return;
    }
    const Story* story = app.stories.findVisibleStory(storyId, app.me(), Time::now());
    scroll.beginDraw();
    float top = scroll.getContentTop();
    std::string summary = std::to_string(viewerIds.size()) + (viewerIds.size() == 1 ? " view" : " views");
    if (story != nullptr)
    {
        int reactions = story->getReactions().getTotal();
        summary += "  ·  " + std::to_string(reactions) + (reactions == 1 ? " reaction" : " reactions");
        summary += "  ·  " + story->getTimeLeftLabel(Time::now());
    }
    Fonts::drawText(summary, area.x + Theme::SPACE_L, top + 14.0f, Theme::FONT_META,
                    Widget::toRaylib(theme.getTextMuted()));
    for (std::size_t i = 0; i < rows.size() && i < viewerIds.size(); i++)
    {
        Account* person = app.users.findAccount(viewerIds[i]);
        if (person == nullptr)
        {
            continue;
        }
        Rectangle row = rows[i].getBounds();
        rows[i].draw();
        Avatar avatar(person->getDisplayName());
        avatar.setImage(person->getAvatarName());
        avatar.setBounds({ row.x + 8.0f, row.y + 10.0f, 40.0f, 40.0f });
        avatar.draw();
        Fonts::drawText(Fonts::fitText(person->getDisplayName(), row.width - 120.0f, Theme::FONT_BODY, true),
                        row.x + 60.0f, row.y + 12.0f, Theme::FONT_BODY, Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawText("@" + person->getUsername(), row.x + 60.0f, row.y + 32.0f, Theme::FONT_META,
                        Widget::toRaylib(theme.getTextMuted()));
        // Their reaction, if any.
        ReactionSet::Kind kind = story == nullptr ? ReactionSet::NONE : story->getReactions().getReactionOf(viewerIds[i]);
        if (kind != ReactionSet::NONE)
        {
            ReactionIcons::draw(kind, { row.x + row.width - 26.0f, row.y + row.height / 2.0f }, 24.0f);
        }
    }
    if (viewerIds.empty())
    {
        Fonts::drawTextCentred("No one has seen this story yet.", { area.x, top + 80.0f, area.width, 20.0f },
                               Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));
    }
    scroll.endDraw();
    scroll.draw();
}
