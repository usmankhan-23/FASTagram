#include "ui/widgets/Modal.h"

#include "core/DynamicArray.h"

#include "core/Theme.h"
#include "ui/widgets/Easing.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"

static const float CARD_PADDING = 20.0f;
static const float MAX_CARD_WIDTH = 360.0f;

// Opening motion: the background dims and the card grows from 92% to 100%
// with a small overshoot (easeOutBack) in this time.
static const float OPEN_SECONDS = 0.22f;
static const float START_SCALE = 0.92f;

Modal::Modal()
    : Widget(),
      title(""),
      message(""),
      confirmButton("OK", Button::PRIMARY),
      cancelButton("Cancel", Button::SECONDARY),
      openNow(false),
      confirmed(false),
      cancelled(false),
      openSeconds(0.0f)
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
    openSeconds = 0.0f;   // start the opening motion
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
    DynamicArray<std::string> lines = Fonts::wrapText(message, textWidth, Theme::FONT_BODY);
    float messageHeight = lines.size() * (Theme::FONT_BODY + 6.0f);
    float height = CARD_PADDING + Theme::FONT_TITLE + 12.0f + messageHeight + 20.0f
                   + Theme::BUTTON_HEIGHT + CARD_PADDING;

    Rectangle card = { bounds.x + (bounds.width - width) / 2.0f,
                       bounds.y + (bounds.height - height) / 2.0f,
                       width, height };

    // While opening, the card is drawn (and its buttons placed) slightly smaller.
    float grow = Easing::easeOutBack(openSeconds / OPEN_SECONDS);
    float scale = START_SCALE + (1.0f - START_SCALE) * grow;
    return UiDraw::scaleAroundCentre(card, scale);
}

void Modal::update()
{
    confirmed = false;
    cancelled = false;
    if (!openNow)
    {
        return;
    }
    openSeconds += GetFrameTime();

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
    // It fades in while the dialog opens.
    float dim = Easing::easeOutCubic(openSeconds / OPEN_SECONDS);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), toRaylib(theme.getOverlay(), dim));

    Rectangle card = getCardRect();
    UiDraw::raisedCard(card, static_cast<float>(Theme::RADIUS_CARD + 4));

    float x = card.x + CARD_PADDING;
    float y = card.y + CARD_PADDING;
    Fonts::drawTitle(title, x, y, Theme::FONT_TITLE, toRaylib(theme.getTextMain()));
    y += Theme::FONT_TITLE + 12.0f;

    // The message, wrapped onto as many lines as it needs.
    float textWidth = card.width - CARD_PADDING * 2.0f;
    DynamicArray<std::string> lines = Fonts::wrapText(message, textWidth, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        Fonts::drawText(lines[i], x, y, Theme::FONT_BODY, toRaylib(theme.getTextMuted()));
        y += Theme::FONT_BODY + 6.0f;
    }

    cancelButton.draw();
    confirmButton.draw();
}
