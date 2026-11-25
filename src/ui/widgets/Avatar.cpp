#include "ui/widgets/Avatar.h"

#include <cctype>

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TextureCache.h"

Avatar::Avatar()
    : Avatar("")
{
}

Avatar::Avatar(const std::string& personName)
    : Widget(),
      name(personName),
      clickable(false)
{
}

void Avatar::setName(const std::string& personName)
{
    name = personName;
}

std::string Avatar::getName() const
{
    return name;
}

void Avatar::setImage(const std::string& imageName)
{
    image = imageName;
}

void Avatar::setClickable(bool isClickable)
{
    clickable = isClickable;
}

int Avatar::getHoverCursor() const
{
    if (clickable)
    {
        return MOUSE_CURSOR_POINTING_HAND;
    }
    return MOUSE_CURSOR_DEFAULT;
}

std::string Avatar::getInitials() const
{
    std::string initials;
    bool atStartOfWord = true;

    // Take the first letter of each word, at most two letters.
    for (std::size_t i = 0; i < name.size() && initials.size() < 2; i++)
    {
        char c = name[i];
        if (c == ' ')
        {
            atStartOfWord = true;
        }
        else if (atStartOfWord)
        {
            initials += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            atStartOfWord = false;
        }
    }
    return initials;
}

void Avatar::draw() const
{
    if (!visible)
    {
        return;
    }

    const Theme& theme = Theme::current();
    float radius = bounds.width / 2.0f;
    Vector2 centre = { bounds.x + radius, bounds.y + bounds.height / 2.0f };

    // A thin ring when hovered shows that a clickable avatar can be clicked.
    if (clickable && hovered)
    {
        DrawCircleV(centre, radius + 2.0f, toRaylib(theme.getPrimary()));
    }

    // The profile picture, if there is one and it can be loaded.
    if (TextureCache::drawCircle(image, centre, radius))
    {
        return;
    }

    DrawCircleV(centre, radius, toRaylib(theme.getPrimarySoft()));

    // Initials: about 40% of the circle's width, centred.
    int fontSize = static_cast<int>(bounds.width * 0.4f);
    if (fontSize < Theme::FONT_CAPTION)
    {
        fontSize = Theme::FONT_CAPTION;
    }
    Fonts::drawTextCentred(getInitials(), bounds, fontSize, toRaylib(theme.getPrimary()), true);
}
