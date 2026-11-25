#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ChatScreen (screen 08) - one conversation from the ChatManager.
//   - M2: bubbles left (the other person) and right (you). Every message
//     PAINTS ITSELF through a BubblePainter (text or photo), so this screen
//     never checks which kind of message it holds.
//   - M3: under your last message its delivery status is shown: Sent (one
//     tick), Delivered or Seen (two ticks). The status OBJECT decides what is
//     drawn, and it only moves forward. Opening the chat marks the partner's
//     messages as seen.
//   - M6: in a chat with the practice-partner bot, the ChatManager lets the
//     bot read your message and reply after a short delay.
//   - "+" opens a strip of pictures from the app image folder; clicking one
//     sends it as a photo message.
class ChatScreen : public Screen
{
public:
    ChatScreen(ScreenManager& screenManager, int chatId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    int chatId;
    ScrollView scroll;
    TextBox messageBox;
    Button photoButton;
    Button sendButton;

    // Picture picker (photo messages)
    bool pickerOpen;
    std::vector<std::string> pictureNames;
    std::vector<Button> pictureButtons;

    // Layout results: one bubble per message (in order), and whose it is.
    std::vector<Rectangle> bubbles;
    std::vector<bool> mine;
    float statusY;
    int lastMineIndex;
    std::size_t messagesSeen;   // to scroll down when a message arrives
};
