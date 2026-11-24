#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ChatScreen (screen 08) - one conversation.
//   - M2: bubbles left (the other person) and right (you), for text and
//     photo messages; each kind is drawn in its own way.
//   - M3: delivery status under your last message: Sent, Delivered, Seen.
//     The state only moves forward.
//   - M6: in a chat with the practice-partner bot, the bot "reads" your
//     message and replies after a short delay, so everything that needs a
//     second user can be shown.
//
// Stage 2 keeps the messages in SampleContent. In Stage 3 they are a family
// of Message classes drawn through one base class, delivered by the ChatManager.
class ChatScreen : public Screen
{
public:
    ChatScreen(ScreenManager& screenManager, int chatIndex);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void send(const std::string& text, bool photo);
    void updateDelivery();
    bool isBotChat() const;

    int chat;
    ScrollView scroll;
    TextBox messageBox;
    Button photoButton;
    Button sendButton;

    // Layout results: one rectangle per message of this chat.
    std::vector<int> messages;
    std::vector<Rectangle> bubbles;
    float statusY;
    bool scrollDownNextFrame;

    // Delivery of the last message you sent (-1 = nothing waiting).
    int waitingMessage;
    float secondsWaiting;
    std::string lastSentText;
    bool lastSentWasPhoto;
};
