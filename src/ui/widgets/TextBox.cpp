#include "ui/widgets/TextBox.h"

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

static const float FOCUS_FADE_SECONDS = 0.15f;

TextBox::TextBox()
    : TextBox("")
{
}

TextBox::TextBox(const std::string& placeholderText)
    : Widget(),
      text(""),
      placeholder(placeholderText),
      errorMessage(""),
      maxLength(100),
      passwordMode(false),
      showCounter(false),
      focused(false),
      submitted(false),
      blinkTimer(0.0f),
      focusAmount(0.0f)
{
}

void TextBox::setText(const std::string& newText)
{
    text = newText;
    if (static_cast<int>(text.size()) > maxLength)
    {
        text = text.substr(0, maxLength);
    }
}

std::string TextBox::getText() const
{
    return text;
}

void TextBox::setPlaceholder(const std::string& newPlaceholder)
{
    placeholder = newPlaceholder;
}

void TextBox::setMaxLength(int maxCharacters)
{
    maxLength = maxCharacters;
}

void TextBox::setPasswordMode(bool isPassword)
{
    passwordMode = isPassword;
}

void TextBox::setShowCounter(bool show)
{
    showCounter = show;
}

void TextBox::setError(const std::string& message)
{
    errorMessage = message;
}

bool TextBox::hasError() const
{
    return !errorMessage.empty();
}

void TextBox::setFocused(bool isFocused)
{
    focused = isFocused;
}

bool TextBox::isFocused() const
{
    return focused;
}

bool TextBox::wasSubmitted() const
{
    return submitted;
}

int TextBox::getHoverCursor() const
{
    return MOUSE_CURSOR_IBEAM;
}

void TextBox::update()
{
    // Motion first (it only follows the focus state; it changes nothing else).
    float wantedFocus = 0.0f;
    if (focused)
    {
        wantedFocus = 1.0f;
    }
    if (focusAmount.getTarget() != wantedFocus)
    {
        focusAmount.animateTo(wantedFocus, FOCUS_FADE_SECONDS);
    }
    focusAmount.update(GetFrameTime());

    Widget::update();   // hover, click and cursor from the base class
    submitted = false;

    if (!visible || !enabled)
    {
        focused = false;
        return;
    }

    // A mouse click decides focus: on the box = focused, anywhere else = not.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
    {
        focused = hovered;
        blinkTimer = 0.0f;
    }

    if (!focused)
    {
        return;
    }

    blinkTimer += GetFrameTime();

    // Remember the text before this frame's typing, to notice any change.
    std::string textBefore = text;

    // Typed characters wait in a queue; GetCharPressed() returns them one by
    // one and returns 0 when the queue is empty. We only accept normal
    // keyboard characters (codes 32 to 126).
    int character = GetCharPressed();
    while (character > 0)
    {
        if (character >= 32 && character <= 126 && static_cast<int>(text.size()) < maxLength)
        {
            text += static_cast<char>(character);
            blinkTimer = 0.0f;
        }
        character = GetCharPressed();
    }

    // Backspace: once when pressed, and again while it is held down.
    if ((IsKeyPressed(KEY_BACKSPACE) || IsKeyPressedRepeat(KEY_BACKSPACE)) && !text.empty())
    {
        text.pop_back();
        blinkTimer = 0.0f;
    }

    // Ctrl+V: paste from the clipboard (only allowed characters, up to the limit).
    bool controlDown = IsKeyDown(KEY_LEFT_CONTROL) || IsKeyDown(KEY_RIGHT_CONTROL);
    if (controlDown && IsKeyPressed(KEY_V))
    {
        const char* clipboard = GetClipboardText();
        if (clipboard != nullptr)
        {
            std::string pasted = clipboard;
            for (std::size_t i = 0; i < pasted.size(); i++)
            {
                char c = pasted[i];
                if (c >= 32 && c <= 126 && static_cast<int>(text.size()) < maxLength)
                {
                    text += c;
                }
            }
        }
    }

    // As soon as the user edits the text, an old error message no longer
    // applies, so it is removed. (The form checks again on the next submit.)
    if (text != textBefore)
    {
        errorMessage = "";
    }

    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_KP_ENTER))
    {
        submitted = true;
    }
}

void TextBox::draw() const
{
    if (!visible)
    {
        return;
    }

    const Theme& theme = Theme::current();
    float radius = static_cast<float>(Theme::RADIUS_FIELD);
    float padding = static_cast<float>(Theme::SPACE_M);
    int fontSize = Theme::FONT_BODY;

    // Box: a soft surface with an outline. The outline shows the state:
    // pink = error; otherwise it fades from the quiet border colour to the
    // text colour (and gets a little thicker) as the box gets the keyboard.
    drawRoundedRect(bounds, radius, toRaylib(theme.getSurface()));
    if (hasError())
    {
        drawRoundedOutline(bounds, radius, 1.5f, toRaylib(theme.getDanger()));
    }
    else
    {
        float focus = focusAmount.get();
        Color outline = UiDraw::mixColours(toRaylib(theme.getBorder()), toRaylib(theme.getTextMain()), focus);
        drawRoundedOutline(bounds, radius, 1.0f + 0.5f * focus, outline);
    }

    // The counter ("12/200") sits at the right end and takes some space.
    float counterWidth = 0.0f;
    std::string counter;
    if (showCounter)
    {
        counter = std::to_string(text.size()) + "/" + std::to_string(maxLength);
        counterWidth = Fonts::measureWidth(counter, Theme::FONT_CAPTION) + padding;
        Fonts::drawText(counter, bounds.x + bounds.width - counterWidth,
                        bounds.y + (bounds.height - Theme::FONT_CAPTION) / 2.0f,
                        Theme::FONT_CAPTION, toRaylib(theme.getTextMuted()));
    }

    float textX = bounds.x + padding;
    float textY = bounds.y + (bounds.height - fontSize) / 2.0f;
    float availableWidth = bounds.width - padding * 2.0f - counterWidth;

    // Empty and not focused: show the grey placeholder instead.
    if (text.empty() && !focused)
    {
        Fonts::drawText(Fonts::fitText(placeholder, availableWidth, fontSize),
                        textX, textY, fontSize, toRaylib(theme.getTextMuted()));
    }
    else
    {
        // What is shown: the text itself, or one '*' per character.
        std::string shown = text;
        if (passwordMode)
        {
            shown = std::string(text.size(), '*');
        }

        // If the text is longer than the box:
        // - while typing, show its END (the part being typed), by removing
        //   characters from the front;
        // - otherwise show its START and finish it with "...".
        if (focused)
        {
            while (!shown.empty() && Fonts::measureWidth(shown, fontSize) > availableWidth)
            {
                shown.erase(0, 1);
            }
        }
        else
        {
            shown = Fonts::fitText(shown, availableWidth, fontSize);
        }
        Fonts::drawText(shown, textX, textY, fontSize, toRaylib(theme.getTextMain()));

        // Blinking typing cursor: visible for half of every second.
        bool cursorVisible = static_cast<int>(blinkTimer * 2.0f) % 2 == 0;
        if (focused && cursorVisible)
        {
            float cursorX = textX + Fonts::measureWidth(shown, fontSize) + 1.0f;
            DrawLineEx({ cursorX, textY - 1.0f }, { cursorX, textY + fontSize + 1.0f },
                       1.5f, toRaylib(theme.getTextMain()));
        }
    }

    // Error message in red, just below the box.
    if (hasError())
    {
        Fonts::drawText(errorMessage, bounds.x + 4.0f, bounds.y + bounds.height + 4.0f,
                        Theme::FONT_CAPTION, toRaylib(theme.getDanger()));
    }
}
