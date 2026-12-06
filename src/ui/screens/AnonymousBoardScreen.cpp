#include "ui/screens/AnonymousBoardScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/AnonymousPost.h"
#include "ui/screens/ModerationQueueScreen.h"
#include "ui/screens/ReportPostScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float REPORT_ROW_HEIGHT = 30.0f;

AnonymousBoardScreen::AnonymousBoardScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      postBox("Say it anonymously ..."),
      postButton("Post anonymously", Button::PRIMARY),
      introY(0.0f),
      composerTitleY(0.0f),
      filterTitleY(0.0f),
      listTop(0.0f)
{
    postBox.setMaxLength(AnonymousPost::MAX_TEXT_LENGTH);
    filterChips.addOption("All");
    for (int i = 0; i < AnonymousPost::TOPIC_COUNT; i++)
    {
        topicChips.addOption(AnonymousPost::getTopicName(i));
        filterChips.addOption(AnonymousPost::getTopicName(i));
    }
    refresh();
}

std::string AnonymousBoardScreen::getTitle() const
{
    return "Anonymous";
}

bool AnonymousBoardScreen::isAdmin() const
{
    Account* me = services().users.findAccount(services().me());
    return me != nullptr && me->canDeleteAnyPost();
}

void AnonymousBoardScreen::addTopBarActions(TopBar& bar) const
{
    if (isAdmin())
    {
        int waiting = static_cast<int>(services().moderation.getReviewQueue(services().me()).size());
        bar.setTextAction(0, "Review (" + std::to_string(waiting) + ")");
    }
}

void AnonymousBoardScreen::onTopBarAction(int slot)
{
    if (slot == 0 && isAdmin())
    {
        manager.push(new ModerationQueueScreen(manager));
    }
}

void AnonymousBoardScreen::onShow()
{
    refresh();
}

void AnonymousBoardScreen::refresh()
{
    AppServices& app = services();
    DynamicArray<PostCard> oldCards = cards;
    cards.clear();
    reportButtons.clear();
    int topic = filterChips.getSelected() - 1;   // chip 0 = all topics
    DynamicArray<Post*> board = app.moderation.getAnonymousBoard(app.me(), topic);
    for (std::size_t i = 0; i < board.size(); i++)
    {
        PostCard card;
        fillCard(card, *board[i]);
        cards.push_back(card);
        bool reported = app.moderation.hasReported(board[i]->getId(), app.me());
        Button report(reported ? "Reported" : "Report", Button::TEXT);
        report.setVisible(board[i]->getAuthorId() != app.me());
        reportButtons.push_back(report);
    }
    keepCardMotion(cards, oldCards);
}

void AnonymousBoardScreen::publish()
{
    AppServices& app = services();
    app.moderation.postAnonymously(app.me(), TextParser::trim(postBox.getText()), topicChips.getSelected(),
                                   Time::now());
    if (ErrorState::hasError())
    {
        postBox.setError(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    postBox.setText("");
    manager.showToast("Posted - your name is not shown");
    refresh();
    scroll.scrollToTop();
}

void AnonymousBoardScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    introY = y;
    y += 70.0f;
    composerTitleY = y;
    y += 24.0f;
    postBox.setBounds({ x, y, width, 44.0f });
    y += 44.0f + (postBox.hasError() ? 24.0f : Theme::SPACE_S);
    y += topicChips.layoutChips(x, y, width) + Theme::SPACE_S;
    postButton.setBounds({ x, y, width, 40.0f });
    y += 40.0f + Theme::SPACE_L;
    filterTitleY = y;
    y += 24.0f;
    y += filterChips.layoutChips(x, y, width) + Theme::SPACE_M;
    listTop = y;
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        y += cards[i].layoutCard(area.x, y, area.width);
        reportButtons[i].setBounds({ x + width - 90.0f, y, 90.0f, 26.0f });
        y += REPORT_ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    postBox.update();
    topicChips.update();
    postButton.update();
    filterChips.update();
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        cards[i].update();
        reportButtons[i].update();
    }
    scroll.endInput();

    if (postButton.wasClicked() || postBox.wasSubmitted())
    {
        publish();
        return;
    }
    if (filterChips.wasChanged())
    {
        refresh();
        scroll.scrollToTop();
        return;
    }
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        if (reportButtons[i].isVisible() && reportButtons[i].wasClicked())
        {
            manager.push(new ReportPostScreen(manager, cards[i].getPostId()));
            return;
        }
    }
    bool changed = false;
    for (std::size_t i = 0; i < cards.size(); i++)
    {
        if (handleCard(cards[i]))
        {
            changed = true;
        }
    }
    if (changed)
    {
        refresh();
    }
}

void AnonymousBoardScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    Time now = Time::now();
    scroll.beginDraw();

    // The rules, and how many posts are left today (or the ban).
    Rectangle intro = { x, introY, width, 60.0f };
    Widget::drawRoundedRect(intro, 12.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Fonts::drawText("Your name is never shown - not on the post, your profile or in comments.", x + 12.0f,
                    introY + 10.0f, Theme::FONT_CAPTION, textMain);
    std::string limits;
    if (app.moderation.isBannedFromAnonymous(app.me()))
    {
        limits = "Moderators removed your posts more than once: anonymous posting is off for you.";
    }
    else
    {
        int left = ModerationManager::MAX_ANONYMOUS_PER_DAY - app.moderation.countAnonymousPostsToday(app.me(), now);
        limits = std::to_string(left < 0 ? 0 : left) + " posts left today. No @mentions, contact details or insults.";
    }
    Fonts::drawText(Fonts::fitText(limits, width - 24.0f, Theme::FONT_CAPTION), x + 12.0f, introY + 32.0f,
                    Theme::FONT_CAPTION, textMuted);

    drawSectionTitle("NEW ANONYMOUS POST", x, composerTitleY);
    postBox.draw();
    topicChips.draw();
    postButton.draw();
    drawSectionTitle("TOPIC", x, filterTitleY);
    filterChips.draw();

    for (std::size_t i = 0; i < cards.size(); i++)
    {
        Rectangle card = cards[i].getBounds();
        if (card.y > area.y + area.height || card.y + card.height + REPORT_ROW_HEIGHT < area.y)
        {
            continue;
        }
        cards[i].draw();
        reportButtons[i].draw();
        if (!reportButtons[i].isVisible())
        {
            Fonts::drawText("Only you know you wrote this.", x, card.y + card.height + 6.0f, Theme::FONT_CAPTION,
                            textMuted);
        }
        UiDraw::hairline(area.x, card.y + card.height + REPORT_ROW_HEIGHT - 1.0f, area.width);
    }
    if (cards.empty())
    {
        Fonts::drawText("Nothing here yet - be the first to post.", x, listTop + 10.0f, Theme::FONT_META, textMuted);
    }
    scroll.endDraw();
    scroll.draw();
}
