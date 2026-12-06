#include "ui/screens/ReportPostScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/PostReport.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

ReportPostScreen::ReportPostScreen(ScreenManager& screenManager, int reportedPostId)
    : Screen(screenManager),
      postId(reportedPostId),
      noteBox("Anything the moderators should know (optional)"),
      sendButton("Send report", Button::DANGER),
      problem(""),
      introY(0.0f),
      reasonTitleY(0.0f),
      noteTitleY(0.0f)
{
    for (int i = 0; i < PostReport::REASON_COUNT; i++)
    {
        reasonChips.addOption(PostReport::getReasonName(i));
    }
    reasonChips.setSelected(PostReport::HARASSMENT);
    noteBox.setMaxLength(PostReport::MAX_NOTE_LENGTH);
}

std::string ReportPostScreen::getTitle() const
{
    return "Report post";
}

void ReportPostScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    introY = y;
    y += 64.0f;
    reasonTitleY = y;
    y += 24.0f;
    y += reasonChips.layoutChips(x, y, width) + Theme::SPACE_L;
    noteTitleY = y;
    y += 24.0f;
    noteBox.setBounds({ x, y, width, 42.0f });
    y += 42.0f + Theme::SPACE_L;
    sendButton.setBounds({ x, y, width, 44.0f });
    y += 44.0f + 70.0f;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    reasonChips.update();
    noteBox.update();
    sendButton.update();
    scroll.endInput();

    if (sendButton.wasClicked())
    {
        AppServices& app = services();
        app.moderation.reportPost(postId, app.me(), reasonChips.getSelected(), noteBox.getText(), Time::now());
        if (ErrorState::hasError())
        {
            problem = ErrorState::getMessage();
            ErrorState::clear();
            return;
        }
        manager.showToast("Thanks - the moderators will review it");
        manager.goBack();
    }
}

void ReportPostScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    scroll.beginDraw();
    DynamicArray<std::string> intro = Fonts::wrapText(
        "Reports are private: the author is never told who reported. Several reports hide an anonymous post "
        "until a moderator reviews it.", width, Theme::FONT_META);
    for (std::size_t i = 0; i < intro.size() && i < 3; i++)
    {
        Fonts::drawText(intro[i], x, introY + i * 18.0f, Theme::FONT_META, textMain);
    }
    Fonts::drawText("Why are you reporting it?", x, reasonTitleY, Theme::FONT_CAPTION + 1, textMuted, true);
    reasonChips.draw();
    Fonts::drawText("Note", x, noteTitleY, Theme::FONT_CAPTION + 1, textMuted, true);
    noteBox.draw();
    sendButton.draw();
    if (!problem.empty())
    {
        Rectangle button = sendButton.getBounds();
        DynamicArray<std::string> lines = Fonts::wrapText(problem, width, Theme::FONT_CAPTION + 1);
        for (std::size_t i = 0; i < lines.size() && i < 3; i++)
        {
            Fonts::drawText(lines[i], x, button.y + button.height + 8.0f + i * 17.0f, Theme::FONT_CAPTION + 1,
                            Widget::toRaylib(theme.getDanger()));
        }
    }
    scroll.endDraw();
    scroll.draw();
}
