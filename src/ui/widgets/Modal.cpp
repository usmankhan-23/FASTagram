#include "ui/widgets/Modal.h"

#include <vector>

#include "core/Theme.h"
#include "ui/widgets/Fonts.h"

static const float CARD_PADDING = 20.0f;
static const float MAX_CARD_WIDTH = 360.0f;

Modal::Modal()
    : Widget(),
      title(""),
      message(""),
      confirmButton("OK", Button::PRIMARY),
      cancelButton("Cancel", Button::SECONDARY),
      openNow(false),
      confirmed(false),
      cancelled(false)
{
}

void Modal::open(const std::string& titleText, const std::string& messageText,
                 const std::string& confirmText, const std::string& cancelText,
                 bool dangerous)
{
    title = titleText;
    message = messageText;
    confirmButton.setText(confirmText);
    cancelButton.setText(cancelText);

    if (dangerous)
    {
        confirmButton.setStyle(Button::DANGER);
    }
    else
    {
        confirmButton.setStyle(Button::PRIMARY);
    }

    openNow = true;
    confirmed = false;
    cancelled = false;
}

void Modal::close()
{
    openNow = false;
}

bool Modal::isOpen() const
{
    return openNow;
}

bool Modal::wasConfirmed() const
{
    return confirmed;
}

bool Modal::wasCancelled() const
{
    return cancelled;
}

Rectangle Modal::getCardRect() const
{
    float width = bounds.width - 48.0f;
    if (width > MAX_CARD_WIDTH)
    {
        width = MAX_CARD_WIDTH;
    }

    // Height: padding + title + gap + message + gap + buttons + padding.
    // (The message height depends on the width, which is already known here.)
    float textWidth = width - CARD_PADDING * 2.0f;
    std::vector<std::string> lines = Fonts::wrapText(message, textWidth, Theme::FONT_BODY);
    float messageHeight = lines.size() * (Theme::FONT_BODY + 6.0f);
    float height = CARD_PADDING + Theme::FONT_TITLE + 12.0f + messageHeight + 20.0f
                   + Theme::BUTTON_HEIGHT + CARD_PADDING;

    Rectangle card = { bounds.x + (bounds.width - width) / 2.0f,
                       bounds.y + (bounds.height - height) / 2.0f,
                       width, height };
    return card;
}

void Modal::update()
{
    confirmed = false;
    cancelled = false;
    if (!openNow)
    {
        return;
    }

    // Place the two buttons side by side at the bottom of the card.
    Rectangle card = getCardRect();
    float buttonY = card.y + card.height - CARD_PADDING - Theme::BUTTON_HEIGHT;
    float buttonWidth = (card.width - CARD_PADDING * 2.0f - Theme::SPACE_M) / 2.0f;

    cancelButton.setBounds({ card.x + CARD_PADDING, buttonY, buttonWidth,
                             static_cast<float>(Theme::BUTTON_HEIGHT) });
    confirmButton.setBounds({ card.x + CARD_PADDING + buttonWidth + Theme::SPACE_M, buttonY,
                              buttonWidth, static_cast<float>(Theme::BUTTON_HEIGHT) });

    cancelButton.update();
    confirmButton.update();

    // Esc means "Cancel"; Enter means "Confirm".
    if (cancelButton.wasClicked() || IsKeyPressed(KEY_ESCAPE))
    {
        cancelled = true;
        openNow = false;
    }
    else if (confirmButton.wasClicked() || IsKeyPressed(KEY_ENTER))
    {
        confirmed = true;
        openNow = false;
    }
}

void Modal::draw() const
{
    if (!openNow)
    {
        return;
    }

    const Theme& theme = Theme::current();

    // Dark see-through layer over the WHOLE window, not just the column.
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), toRaylib(theme.getOverlay()));

    Rectangle card = getCardRect();
    drawRoundedRect(card, 14.0f, toRaylib(theme.getSurface()));

    float x = card.x + CARD_PADDING;
    float y = card.y + CARD_PADDING;
    Fonts::drawText(title, x, y, Theme::FONT_TITLE, toRaylib(theme.getTextMain()), true);
    y += Theme::FONT_TITLE + 12.0f;

    // The message, wrapped onto as many lines as it needs.
    float textWidth = card.width - CARD_PADDING * 2.0f;
    std::vector<std::string> lines = Fonts::wrapText(message, textWidth, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        Fonts::drawText(lines[i], x, y, Theme::FONT_BODY, toRaylib(theme.getTextMuted()));
        y += Theme::FONT_BODY + 6.0f;
    }

    cancelButton.draw();
    confirmButton.draw();
}
