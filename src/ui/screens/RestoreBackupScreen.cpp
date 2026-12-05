#include "ui/screens/RestoreBackupScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 56.0f;

RestoreBackupScreen::RestoreBackupScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      cancelScheduledButton("Cancel scheduled restore", Button::SECONDARY),
      chosenIndex(-1),
      listTitleY(0.0f),
      noticeY(0.0f)
{
    reload();
}

std::string RestoreBackupScreen::getTitle() const
{
    return "Restore a backup";
}

void RestoreBackupScreen::onShow()
{
    reload();
}

void RestoreBackupScreen::reload()
{
    backups.clear();
    rows.clear();
    scheduled = "";
    backups = services().backups.listBackups();
    if (!ErrorState::hasError())
    {
        scheduled = services().backups.getScheduledRestore();
    }
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
    }
    for (std::size_t i = 0; i < backups.size(); i++)
    {
        rows.push_back(Button("", Button::TEXT));
    }
}

std::string RestoreBackupScreen::describeBackup(const std::string& backupName)
{
    // The name starts with the time in seconds, then "_".
    std::size_t underscore = backupName.find('_');
    std::string label = backupName;
    if (underscore != std::string::npos && underscore > 0)
    {
        // The seconds are read digit by digit (at most 18 digits, so the
        // number always fits in 64 bits).
        bool allDigits = underscore <= 18;
        std::int64_t seconds = 0;
        for (std::size_t i = 0; i < underscore && allDigits; i++)
        {
            if (backupName[i] < '0' || backupName[i] > '9')
            {
                allDigits = false;
            }
            else
            {
                seconds = seconds * 10 + (backupName[i] - '0');
            }
        }
        if (allDigits)
        {
            label = Time(seconds).toDateTimeText();
        }
    }
    if (backupName.find("before-restore") != std::string::npos)
    {
        label += " - safety copy";
    }
    return label;
}

void RestoreBackupScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId != RESTORE_REQUEST || !confirmed || chosenIndex < 0 ||
        chosenIndex >= static_cast<int>(backups.size()))
    {
        return;
    }
    // Checked completely BEFORE anything is scheduled (files, headers,
    // records and a trial load); a bad backup is refused here.
    services().backups.scheduleRestore(backups[chosenIndex]);
    if (ErrorState::hasError())
    {
        manager.showToast(std::string("Cannot restore: ") + ErrorState::getMessage(), "OK", nullptr, 0, 10.0f);
        ErrorState::clear();
    }
    else
    {
        manager.showToast("Restore scheduled: restart FASTagram to finish.", "OK", nullptr, 0, 10.0f);
    }
    reload();
}

void RestoreBackupScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_L;

    // A scheduled restore is shown first, with a way to cancel it.
    noticeY = y;
    if (!scheduled.empty())
    {
        y += 44.0f;
        cancelScheduledButton.setBounds({ x, y, width, static_cast<float>(Theme::BUTTON_HEIGHT) });
        y += Theme::BUTTON_HEIGHT + Theme::SPACE_L;
    }

    listTitleY = y;
    y += 26.0f;
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ area.x + 8.0f, y, area.width - 16.0f, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    y += Theme::SPACE_L;
    scroll.setContentHeight(y - scroll.getContentTop());

    scroll.beginInput();
    if (!scheduled.empty())
    {
        cancelScheduledButton.update();
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    scroll.endInput();

    if (!scheduled.empty() && cancelScheduledButton.wasClicked())
    {
        services().backups.cancelScheduledRestore();
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
        }
        else
        {
            manager.showToast("The scheduled restore was cancelled.");
        }
        reload();
        return;
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (rows[i].wasClicked())
        {
            chosenIndex = static_cast<int>(i);
            manager.askToConfirm(this, RESTORE_REQUEST, "Restore this backup?",
                                 "It replaces all data the next time FASTagram starts. Your data at that moment "
                                 "is kept in a safety copy.",
                                 "Restore", true);
            return;
        }
    }
}

void RestoreBackupScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;

    scroll.beginDraw();
    if (!scheduled.empty())
    {
        Fonts::drawText("Scheduled for the next start:", x, noticeY, Theme::FONT_CAPTION + 1, textMuted);
        Fonts::drawText(describeBackup(scheduled), x, noticeY + 20.0f, Theme::FONT_BODY, textMain, true);
        cancelScheduledButton.draw();
    }

    drawSectionTitle("BACKUPS", x, listTitleY);
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].draw();
        Rectangle row = rows[i].getBounds();
        Icons::draw(Icons::CALENDAR, { row.x + 24.0f, row.y + ROW_HEIGHT / 2.0f }, 20.0f, textMuted);
        Fonts::drawText(describeBackup(backups[i]), row.x + 48.0f, row.y + 10.0f, Theme::FONT_BODY, textMain, true);
        Fonts::drawText(backups[i], row.x + 48.0f, row.y + 32.0f, Theme::FONT_META, textMuted);
        if (backups[i] == scheduled)
        {
            Icons::draw(Icons::CHECK, { row.x + row.width - 24.0f, row.y + ROW_HEIGHT / 2.0f }, 20.0f,
                        Widget::toRaylib(theme.getLink()));   // the scheduled backup
        }
    }
    scroll.endDraw();
    scroll.draw();

    if (rows.empty())
    {
        drawEmptyState({ area.x, listTitleY + 30.0f, area.width, area.height - (listTitleY + 30.0f - area.y) },
                       Icons::CALENDAR, "No backups yet", "Use \"Back up data now\" in Settings.");
    }
}
