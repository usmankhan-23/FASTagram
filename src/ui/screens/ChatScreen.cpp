#include "ui/screens/ChatScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/Widget.h"

static const float COMPOSER_HEIGHT = 64.0f;
static const float BUBBLE_PADDING = 12.0f;
static const float PHOTO_SIZE = 180.0f;
static const int MESSAGE_FONT = 15;

// Delivery timing (seconds after sending) - feature M3 and the bot (M6).
static const float DELIVERED_AFTER = 0.7f;
static const float SEEN_AFTER = 1.4f;
static const float BOT_REPLY_AFTER = 2.2f;

ChatScreen::ChatScreen(ScreenManager& screenManager, int chatIndex)
    : Screen(screenManager),
      chat(chatIndex),
      messageBox("Message..."),
      photoButton("", Button::ICON),
      sendButton("", Button::ICON),
      statusY(0.0f),
      scrollDownNextFrame(true),
      waitingMessage(-1),
      secondsWaiting(0.0f),
      lastSentText(""),
      lastSentWasPhoto(false)
{
    messageBox.setMaxLength(300);
    photoButton.setIcon(Icons::PLUS);
    photoButton.setTooltip("Send a photo");
    sendButton.setIcon(Icons::SEND);
    sendButton.setTooltip("Send");
    SampleContent::markChatRead(chat);
}

std::string ChatScreen::getTitle() const
{
    return SampleContent::getPersonName(SampleContent::getChatPartner(chat));
}

bool ChatScreen::isBotChat() const
{
    return SampleContent::getPersonType(SampleContent::getChatPartner(chat)) == "Bot";
}

void ChatScreen::send(const std::string& text, bool photo)
{
    waitingMessage = SampleContent::addMessage(chat, text, true, photo);
    secondsWaiting = 0.0f;
    lastSentText = text;
    lastSentWasPhoto = photo;
    scrollDownNextFrame = true;
}

// Moves the waiting message through its states over time. The state of a
// message only ever moves forward (sent -> delivered -> seen).
void ChatScreen::updateDelivery()
{
    if (waitingMessage == -1)
    {
        return;
    }
    secondsWaiting += GetFrameTime();

    if (secondsWaiting >= DELIVERED_AFTER)
    {
        SampleContent::setMessageStatus(waitingMessage, SampleContent::STATUS_DELIVERED);
    }

    if (!isBotChat())
    {
        // Other people only "see" it when they open the chat themselves,
        // which in Stage 2 does not happen; it stays Delivered.
        if (secondsWaiting >= DELIVERED_AFTER)
        {
            waitingMessage = -1;
        }
        return;
    }

    // Feature M6: the practice partner reads the message and replies.
    if (secondsWaiting >= SEEN_AFTER)
    {
        SampleContent::setMessageStatus(waitingMessage, SampleContent::STATUS_SEEN);
    }
    if (secondsWaiting >= BOT_REPLY_AFTER)
    {
        std::string reply = "You said: \"" + lastSentText + "\". I'm the practice partner, so I always answer!";
        if (lastSentWasPhoto)
        {
            reply = "Nice photo! Thanks for sharing it with me.";
        }
        int answer = SampleContent::addMessage(chat, reply, false, false);
        SampleContent::setMessageStatus(answer, SampleContent::STATUS_SEEN);
        waitingMessage = -1;
        scrollDownNextFrame = true;
    }
}

void ChatScreen::update(Rectangle area)
{
    updateDelivery();
    SampleContent::markChatRead(chat);

    Rectangle listArea = { area.x, area.y, area.width, area.height - COMPOSER_HEIGHT };
    scroll.setBounds(listArea);
    scroll.update();

    // Layout: one bubble per message, mine on the right, theirs on the left.
    messages = SampleContent::getMessagesOfChat(chat);
    bubbles.clear();
    float maxBubbleWidth = area.width * 0.72f;
    float y = scroll.getContentTop() + Theme::SPACE_L;
    int lastMine = -1;
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        int message = messages[i];
        float width = PHOTO_SIZE + BUBBLE_PADDING;
        float height = PHOTO_SIZE + BUBBLE_PADDING;
        if (!SampleContent::isMessagePhoto(message))
        {
            std::vector<std::string> lines = Fonts::wrapText(SampleContent::getMessageText(message),
                                                             maxBubbleWidth - BUBBLE_PADDING * 2.0f, MESSAGE_FONT);
            float widest = 0.0f;
            for (std::size_t line = 0; line < lines.size(); line++)
            {
                float lineWidth = Fonts::measureWidth(lines[line], MESSAGE_FONT);
                if (lineWidth > widest)
                {
                    widest = lineWidth;
                }
            }
            width = widest + BUBBLE_PADDING * 2.0f;
            height = lines.size() * 20.0f + BUBBLE_PADDING * 2.0f - 4.0f;
        }

        float x = area.x + Theme::SPACE_L;
        if (SampleContent::isMessageMine(message))
        {
            x = area.x + area.width - Theme::SPACE_L - width;
            lastMine = static_cast<int>(i);
        }
        bubbles.push_back({ x, y, width, height });
        y += height + Theme::SPACE_S;
    }

    // Room for the status line under your last message (feature M3).
    statusY = 0.0f;
    if (lastMine != -1)
    {
        Rectangle last = bubbles[lastMine];
        statusY = last.y + last.height + 2.0f;
        if (lastMine == static_cast<int>(messages.size()) - 1)
        {
            y += 16.0f;
        }
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_M);
    if (scrollDownNextFrame)
    {
        scroll.scrollToBottom();
        scrollDownNextFrame = false;
    }

    // Composer.
    float composerTop = area.y + area.height - COMPOSER_HEIGHT;
    photoButton.setBounds({ area.x + 8.0f, composerTop + 12.0f, 40.0f, 40.0f });
    messageBox.setBounds({ area.x + 52.0f, composerTop + 10.0f, area.width - 52.0f - 56.0f, 44.0f });
    sendButton.setBounds({ area.x + area.width - 50.0f, composerTop + 12.0f, 40.0f, 40.0f });
    photoButton.update();
    messageBox.update();
    sendButton.update();

    if ((sendButton.wasClicked() || messageBox.wasSubmitted()) && !messageBox.getText().empty())
    {
        send(messageBox.getText(), false);
        messageBox.setText("");
    }
    if (photoButton.wasClicked())
    {
        // Stage 2 sends a sample picture; Stage 3 picks one from the ImageStore.
        send("Photo", true);
    }
}

void ChatScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    scroll.beginDraw();

    int lastMine = -1;
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        int message = messages[i];
        bool mine = SampleContent::isMessageMine(message);
        Rectangle bubble = bubbles[i];
        if (mine)
        {
            lastMine = static_cast<int>(i);
        }

        // Each kind of message draws itself in its own way (feature M2).
        if (SampleContent::isMessagePhoto(message))
        {
            Widget::drawRoundedRect(bubble, 16.0f, Widget::toRaylib(theme.getBorder()));
            Rectangle picture = { bubble.x + BUBBLE_PADDING / 2.0f, bubble.y + BUBBLE_PADDING / 2.0f,
                                  PHOTO_SIZE, PHOTO_SIZE };
            PostCard::drawPicture(picture, message, PostCard::FILTER_NONE, 0.0f);
        }
        else
        {
            Color fill = Widget::toRaylib(theme.getSurface());
            Color text = Widget::toRaylib(theme.getTextMain());
            if (mine)
            {
                fill = Widget::toRaylib(theme.getPrimary());
                text = Widget::toRaylib(theme.getOnPrimary());
            }
            Widget::drawRoundedRect(bubble, 16.0f, fill);
            std::vector<std::string> lines = Fonts::wrapText(SampleContent::getMessageText(message),
                                                             bubble.width - BUBBLE_PADDING * 2.0f + 1.0f, MESSAGE_FONT);
            for (std::size_t line = 0; line < lines.size(); line++)
            {
                Fonts::drawText(lines[line], bubble.x + BUBBLE_PADDING, bubble.y + BUBBLE_PADDING - 2.0f + line * 20.0f,
                                MESSAGE_FONT, text);
            }
        }
    }

    // Delivery status under your last message (feature M3).
    if (lastMine != -1)
    {
        int status = SampleContent::getMessageStatus(messages[lastMine]);
        std::string label = "Sent";
        if (status == SampleContent::STATUS_DELIVERED)
        {
            label = "Delivered";
        }
        else if (status == SampleContent::STATUS_SEEN)
        {
            label = "Seen";
        }
        Rectangle last = bubbles[lastMine];
        float width = Fonts::measureWidth(label, Theme::FONT_CAPTION);
        Fonts::drawText(label, last.x + last.width - width - 4.0f, statusY, Theme::FONT_CAPTION,
                        Widget::toRaylib(theme.getTextMuted()));
    }

    scroll.endDraw();
    scroll.draw();

    // Composer bar.
    Rectangle composer = { area.x, area.y + area.height - COMPOSER_HEIGHT, area.width, COMPOSER_HEIGHT };
    DrawRectangleRec(composer, Widget::toRaylib(theme.getSurface()));
    drawDivider(composer.x, composer.y, composer.width);
    photoButton.draw();
    messageBox.draw();
    sendButton.draw();
}
