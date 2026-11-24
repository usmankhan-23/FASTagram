#include "ui/screens/SettingsScreen.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 52.0f;

SettingsScreen::SettingsScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      appearanceCard({ 0.0f, 0.0f, 0.0f, 0.0f })
{
    darkThemeToggle.setOn(Theme::isDarkMode());
}

std::string SettingsScreen::getTitle() const
{
    return "Settings";
}

void SettingsScreen::update(Rectangle area)
{
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    appearanceCard = { x, area.y + Theme::SPACE_L + 24.0f, width, ROW_HEIGHT };

    darkThemeToggle.setBounds({ x + width - Theme::SPACE_L - 46.0f,
                                appearanceCard.y + (ROW_HEIGHT - 26.0f) / 2.0f, 46.0f, 26.0f });
    darkThemeToggle.update();

    // Feature T1: one static Theme for the whole program. Switching it here
    // changes every screen and widget in the very next frame.
    if (darkThemeToggle.wasChanged())
    {
        Theme::setDarkMode(darkThemeToggle.isOn());
    }
}

void SettingsScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();

    drawSectionTitle("APPEARANCE", area.x + Theme::SPACE_L, area.y + Theme::SPACE_L);
    Widget::drawRoundedRect(appearanceCard, static_cast<float>(Theme::RADIUS_CARD),
                            Widget::toRaylib(theme.getSurface()));

    Fonts::drawText("Dark theme", appearanceCard.x + Theme::SPACE_L,
                    appearanceCard.y + (ROW_HEIGHT - Theme::FONT_BODY) / 2.0f,
                    Theme::FONT_BODY, Widget::toRaylib(theme.getTextMain()));
    darkThemeToggle.draw();
}
