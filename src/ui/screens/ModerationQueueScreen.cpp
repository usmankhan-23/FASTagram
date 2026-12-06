#include "ui/screens/ModerationQueueScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/PostReport.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const int REMOVE_REQUEST = 1;
static const float ROW_HEIGHT = 178.0f;

ModerationQueueScreen::ModerationQueueScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      removingPostId(-1)
{
    refresh();
}

std::string ModerationQueueScreen::getTitle() const
{
    return "Review reports";
}

void ModerationQueueScreen::onShow()
{
    refresh();
}

void ModerationQueueScreen::refresh()
{
    AppServices& app = services();
    postIds = app.moderation.getReviewQueue(app.me());
    openButtons.clear();
    keepButtons.clear();
    removeButtons.clear();
    for (std::size_t i = 0; i < postIds.size(); i++)
    {
        openButtons.push_back(Button("Open", Button::SECONDARY));
        keepButtons.push_back(Button("Keep", Button::PRIMARY));
        removeButtons.push_back(Button("Remove", Button::DANGER));
    }
}

void ModerationQueueScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId != REMOVE_REQUEST || !confirmed || removingPostId == -1)
    {
        return;
    }
    AppServices& app = services();
    app.moderation.removePost(removingPostId, app.me());
    removingPostId = -1;
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
    }
    else
    {
        manager.showToast("Post removed - the author got a strike");
    }
    refresh();
}

void ModerationQueueScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    float third = (width - 24.0f - Theme::SPACE_S * 2.0f) / 3.0f;
    for (std::size_t i = 0; i < postIds.size(); i++)
    {
        float buttonY = y + ROW_HEIGHT - 52.0f;
        openButtons[i].setBounds({ x + 12.0f, buttonY, third, 36.0f });
        keepButtons[i].setBounds({ x + 12.0f + third + Theme::SPACE_S, buttonY, third, 36.0f });
        removeButtons[i].setBounds({ x + 12.0f + (third + Theme::SPACE_S) * 2.0f, buttonY, third, 36.0f });
        y += ROW_HEIGHT + Theme::SPACE_M;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    for (std::size_t i = 0; i < postIds.size(); i++)
    {
        openButtons[i].update();
        keepButtons[i].update();
        removeButtons[i].update();
    }
    scroll.endInput();

    AppServices& app = services();
    for (std::size_t i = 0; i < postIds.size(); i++)
    {
        if (openButtons[i].wasClicked())
        {
            manager.push(new PostDetailScreen(manager, postIds[i]));
            return;
        }
        if (keepButtons[i].wasClicked())
        {
            app.moderation.approvePost(postIds[i], app.me());
            if (ErrorState::hasError())
            {
                manager.showToast(ErrorState::getMessage());
                ErrorState::clear();
            }
            else
            {
                manager.showToast("Kept - the reports are closed");
            }
            refresh();
            return;
        }
        if (removeButtons[i].wasClicked())
        {
            removingPostId = postIds[i];
            manager.askToConfirm(this, REMOVE_REQUEST, "Remove this post?",
                                 "It is deleted for everyone and its author gets a strike.", "Remove", true);
            return;
        }
    }
}

void ModerationQueueScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    Time now = Time::now();
    if (postIds.empty())
    {
        drawEmptyState(area, Icons::CHECK, "Nothing to review", "Reported posts will appear here.");
        return;
    }
    scroll.beginDraw();
    float y = scroll.getContentTop() + Theme::SPACE_M;
    for (std::size_t i = 0; i < postIds.size(); i++)
    {
        Post* post = app.posts.findPost(postIds[i]);
        if (post == nullptr)
        {
            y += ROW_HEIGHT + Theme::SPACE_M;
            continue;
        }
        Rectangle card = { x, y, width, ROW_HEIGHT };
        UiDraw::card(card, 14.0f);
        Account* author = app.users.findAccount(post->getAuthorId());
        std::string who = author == nullptr ? "deleted account" : "@" + author->getUsername();
        std::string header = post->getKindName() + " post by " + who + "  -  " + post->getCreatedAt().labelSince(now);
        Fonts::drawText(Fonts::fitText(header, width - 24.0f, Theme::FONT_META, true), x + 12.0f, y + 12.0f,
                        Theme::FONT_META, textMain, true);
        std::string state = post->isHiddenByModeration() ? "Hidden until reviewed" : "Still visible";
        int strikes = app.moderation.getStrikes(post->getAuthorId());
        state += "  -  author strikes: " + std::to_string(strikes);
        Fonts::drawText(state, x + 12.0f, y + 32.0f, Theme::FONT_CAPTION,
                        Widget::toRaylib(post->isHiddenByModeration() ? theme.getDanger() : theme.getTextMuted()));
        DynamicArray<std::string> lines = Fonts::wrapText(post->getShortText(), width - 24.0f, Theme::FONT_BODY);
        for (std::size_t line = 0; line < lines.size() && line < 2; line++)
        {
            Fonts::drawText(lines[line], x + 12.0f, y + 52.0f + line * 19.0f, Theme::FONT_BODY, textMain);
        }
        DynamicArray<PostReport*> reports = app.moderation.getReportsFor(postIds[i], app.me());
        std::string reasons = std::to_string(reports.size()) + (reports.size() == 1 ? " report: " : " reports: ");
        for (std::size_t r = 0; r < reports.size(); r++)
        {
            reasons += (r > 0 ? ", " : "") + PostReport::getReasonName(reports[r]->getReason());
            if (!reports[r]->getNote().empty())
            {
                reasons += " (\"" + reports[r]->getNote() + "\")";
            }
        }
        DynamicArray<std::string> reasonLines = Fonts::wrapText(reasons, width - 24.0f, Theme::FONT_CAPTION);
        for (std::size_t line = 0; line < reasonLines.size() && line < 2; line++)
        {
            Fonts::drawText(reasonLines[line], x + 12.0f, y + 94.0f + line * 15.0f, Theme::FONT_CAPTION, textMuted);
        }
        openButtons[i].draw();
        keepButtons[i].draw();
        removeButtons[i].draw();
        y += ROW_HEIGHT + Theme::SPACE_M;
    }
    scroll.endDraw();
    scroll.draw();
}
