#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ReactionPicker.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// ChatScreen (screen 08) - one conversation from the ChatManager.
//   - M2: bubbles left (the other person) and right (you). Every message
//     PAINTS ITSELF through a BubblePainter (text, photo, shared post, story
//     reply or "Message unsent"), so this screen never checks which kind of
//     message it holds.
//   - M3: under your last message its delivery status is shown: Sent (one
//     tick), Delivered or Seen (two ticks). The status OBJECT decides what is
//     drawn, and it only moves forward. Opening the chat marks the partner's
//     messages as seen.
//   - M4: clicking a bubble opens a small panel: the six reactions (one per
//     person - the same one again takes it back) and, for your own
//     messages, "Unsend" (both people then see "Message unsent"). Reactions
//     show as a small chip under the bubble.
//   - M5: a chat that is a message request TO you shows "Accept" and
//     "Decline" instead of the composer; a request FROM you shows a short note.
//   - I4: clicking a shared post opens it (if it is still available to you).
//   - M6: in a chat with the practice-partner bot, the ChatManager lets the
//     bot read your message and reply after a short delay.
//   - "+" opens a strip of pictures from the app image folder; clicking one
//     sends it as a photo message. The first tile, "Browse computer...",
//     (bonus B10, the same NativeFilePicker as New post) picks a PNG/JPG from
//     anywhere: the ImageStore saves a private copy in images/chat and only
//     that NAME is sent - the original path on the computer is never stored.
class ChatScreen : public Screen
{
public:
    ChatScreen(ScreenManager& screenManager, int chatId);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void layoutMessages(Rectangle area, Rectangle listArea);
    void updateActionPanel(Rectangle listArea);    // M4 panel (reactions, unsend, open post)
    void updateRequestBar(Rectangle bar);          // M5 accept / decline
    void handleBubbleClick(Rectangle listArea);    // opens a post or the action panel
    void browseForPhoto();                      // B10: Windows "Open" dialog, then send the picture
    void browseForVideo();                      // B1: the same for a video (imported, then sent)
    void drawSendButton() const;                // the send arrow turns blue when there is text
    void drawBrowseTile() const;                // the "Browse computer..." tile in the strip
    void drawEmptyChat(Rectangle area) const;   // partner's avatar, name and "Say hello!"
    void drawReactionChip(std::size_t index) const;
    void drawActionPanel() const;
    void drawRequestBar(Rectangle bar) const;

    int chatId;
    ScrollView scroll;
    TextBox messageBox;
    Button photoButton;
    Button sendButton;

    // Picture picker (photo messages)
    bool pickerOpen;
    Button browseButton;                        // first tile of the strip
    Button videoTileButton;                     // B1: second tile, "Video..."
    DynamicArray<std::string> pictureNames;
    DynamicArray<Button> pictureButtons;

    // M4 action panel for one message (0 = closed)
    int selectedMessageId;
    Rectangle panelRect;
    ReactionPicker reactionPicker;
    Button openPostButton;
    Button unsendButton;
    Button closePanelButton;

    // M5 request bar
    Button acceptButton;
    Button declineButton;

    // Layout results: one bubble per message (in order), and whose it is.
    DynamicArray<Rectangle> bubbles;
    DynamicArray<int> messageIds;
    DynamicArray<Rectangle> reactionChips;      // zero size if the message has none
    // Time labels between messages ("2 days ago", "Just now"): shown above the
    // first message and wherever the label changes. Worked out in update().
    DynamicArray<std::string> timeLabels;
    DynamicArray<float> timeLabelY;
    DynamicArray<bool> mine;
    float statusY;
    int lastMineIndex;
    std::size_t messagesSeen;   // to scroll down when a message arrives
};
