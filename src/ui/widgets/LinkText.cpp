#include "ui/widgets/LinkText.h"

#include "core/TextParser.h"
#include "core/Theme.h"
#include "ui/widgets/Fonts.h"

LinkText::LinkText()
    : LinkText("", Theme::FONT_BODY)
{
}

LinkText::LinkText(const std::string& startText, int size)
    : Widget(),
      text(startText),
      fontSize(size),
      clickedLink("")
{
}

void LinkText::setText(const std::string& newText)
{
    text = newText;
}

bool LinkText::isLinkWord(const std::string& word)
{
    return word.size() > 1 && (word[0] == '#' || word[0] == '@') && TextParser::isNameCharacter(word[1]);
}

float LinkText::layout(float x, float y, float width)
{
    words.clear();
    wordAreas.clear();

    float lineHeight = fontSize + 5.0f;
    float spaceWidth = Fonts::measureWidth(" ", fontSize);
    float cursorX = x;
    float cursorY = y;

    // Split at spaces; each word is placed after the previous one and moves
    // to a new line when it does not fit.
    std::string word;
    for (std::size_t i = 0; i <= text.size(); i++)
    {
        bool endOfWord = (i == text.size() || text[i] == ' ' || text[i] == '\n');
        if (!endOfWord)
        {
            word += text[i];
            continue;
        }
        if (word.empty())
        {
            continue;
        }
        // Links are drawn in the link colour at the same weight, so every
        // word is measured the same way.
        float wordWidth = Fonts::measureWidth(word, fontSize);
        if (cursorX + wordWidth > x + width && cursorX > x)
        {
            cursorX = x;
            cursorY += lineHeight;
        }
        words.push_back(word);
        wordAreas.push_back({ cursorX, cursorY, wordWidth, static_cast<float>(fontSize) + 2.0f });
        cursorX += wordWidth + spaceWidth;
        word.clear();
    }

    float height = 0.0f;
    if (!words.empty())
    {
        height = cursorY + lineHeight - y;
    }
    bounds = { x, y, width, height };
    return height;
}

int LinkText::getHoverCursor() const
{
    return MOUSE_CURSOR_DEFAULT;   // only the link words show the hand
}

void LinkText::update()
{
    Widget::update();
    clickedLink = "";
    if (!hovered)
    {
        return;
    }

    Vector2 mouse = GetMousePosition();
    for (std::size_t i = 0; i < words.size(); i++)
    {
        if (isLinkWord(words[i]) && CheckCollisionPointRec(mouse, wordAreas[i]))
        {
            requestCursor(MOUSE_CURSOR_POINTING_HAND);
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            {
                // The link is the marker plus the name characters, so
                // "#exams," becomes "#exams" (the TextParser's rule).
                std::string link = words[i].substr(0, 1);
                for (std::size_t c = 1; c < words[i].size() && TextParser::isNameCharacter(words[i][c]); c++)
                {
                    link += words[i][c];
                }
                while (link.size() > 1 && link[link.size() - 1] == '.')
                {
                    link.erase(link.size() - 1);
                }
                clickedLink = link;
            }
        }
    }
}

void LinkText::draw() const
{
    const Theme& theme = Theme::current();
    for (std::size_t i = 0; i < words.size(); i++)
    {
        Color colour = toRaylib(theme.getTextMain());
        if (isLinkWord(words[i]))
        {
            colour = toRaylib(theme.getLink());   // #tags and @names in the link blue
        }
        Fonts::drawText(words[i], wordAreas[i].x, wordAreas[i].y, fontSize, colour);
    }
}

std::string LinkText::getClickedLink() const
{
    return clickedLink;
}
