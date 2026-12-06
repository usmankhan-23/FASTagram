#include "ui/screens/ChatScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "models/Post.h"
#include "models/SharedPostMessage.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/VideoViewerScreen.h"
#include "services/ImageStore.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/BubblePainter.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/NativeFilePicker.h"
#include "ui/widgets/ReactionIcons.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float COMPOSER_HEIGHT = 64.0f;
static const float REQUEST_BAR_HEIGHT = 104.0f;
static const float REQUEST_NOTE_HEIGHT = 26.0f;
static const float PICKER_HEIGHT = 84.0f;
static const float THUMB_SIZE = 64.0f;
static const int MAX_PICTURES = 6;
static const float TIME_LABEL_HEIGHT = 26.0f;   // room for a centred time label between messages
static const float CHIP_HEIGHT = 24.0f;         // reaction chip under a bubble
static const float PANEL_BUTTON_HEIGHT = 36.0f;

ChatScreen::ChatScreen(ScreenManager& screenManager, int shownChatId)
    : Screen(screenManager),
      chatId(shownChatId),
      messageBox("Message..."),
      photoButton("", Button::ICON),
      sendButton("", Button::ICON),
      pickerOpen(false),
      browseButton("", Button::TEXT),
      videoTileButton("", Button::TEXT),
      selectedMessageId(0),
      panelRect({ 0.0f, 0.0f, 0.0f, 0.0f }),
      openPostButton("Open post", Button::TEXT),
      unsendButton("Unsend", Button::DANGER_TEXT),
      closePanelButton("Cancel", Button::TEXT),
      acceptButton("Accept", Button::PRIMARY),
      declineButton("Decline", Button::SECONDARY),
      statusY(0.0f),
      lastMineIndex(-1),
      messagesSeen(0)
{
    messageBox.setMaxLength(300);
    photoButton.setIcon(Icons::PLUS);
    photoButton.setTooltip("Send a photo");
    sendButton.setIcon(Icons::SEND);
    sendButton.setTooltip("Send");
    browseButton.setTooltip("Browse computer...");
    videoTileButton.setTooltip("Send a video (up to 60 seconds)");
    unsendButton.setTooltip("Remove it for both of you");

    // The pictures that can be sent (from the app image folder).
    DynamicArray<std::string> all = services().images.listAppImages();
    for (std::size_t i = 0; i < all.size() && static_cast<int>(i) < MAX_PICTURES; i++)
    {
        pictureNames.push_back(all[i]);
        Button thumb("", Button::TEXT);
        thumb.setTooltip("Send this picture");
        pictureButtons.push_back(thumb);
    }
}

std::string ChatScreen::getTitle() const
{
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    if (chat == nullptr)
    {
        return "Chat";
    }
    return app.users.getDisplayName(chat->getPartnerOf(app.me()));
}

// Pass 1 of the painter: every message measures its own bubble.
void ChatScreen::layoutMessages(Rectangle area, Rectangle listArea)
{
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    const DynamicArray<Message*>& messages = chat->getMessages();
    bubbles.clear();
    messageIds.clear();
    reactionChips.clear();
    mine.clear();
    timeLabels.clear();
    timeLabelY.clear();
    lastMineIndex = -1;
    Time now = Time::now();
    std::string previousLabel = "";
    float maxBubbleWidth = area.width * 0.72f;
    float y = scroll.getContentTop() + Theme::SPACE_L;
    for (std::size_t i = 0; i < messages.size(); i++)
    {
        // A time label above the first message and wherever it changes
        // (for example from "2 days ago" to "Just now").
        std::string label = messages[i]->getSentAt().labelSince(now);
        if (i == 0 || label != previousLabel)
        {
            timeLabels.push_back(label);
            timeLabelY.push_back(y);
            y += TIME_LABEL_HEIGHT;
            previousLabel = label;
        }

        bool isMine = messages[i]->getSenderId() == app.me();
        BubblePainter painter(app, app.me(), maxBubbleWidth, isMine);
        messages[i]->paint(painter);

        float x = area.x + Theme::SPACE_L;
        if (isMine)
        {
            x = area.x + area.width - Theme::SPACE_L - painter.getWidth();
            lastMineIndex = static_cast<int>(i);
        }
        Rectangle bubble = { x, y, painter.getWidth(), painter.getHeight() };
        bubbles.push_back(bubble);
        messageIds.push_back(messages[i]->getId());
        mine.push_back(isMine);
        y += painter.getHeight();

        // M4: a chip with the reactions, overlapping the bubble's lower edge.
        const ReactionSet& reactions = messages[i]->getReactions();
        Rectangle chip = { 0.0f, 0.0f, 0.0f, 0.0f };
        if (!reactions.isEmpty())
        {
            int shownKinds = static_cast<int>(reactions.getKindsByCount().size());
            if (shownKinds > 3) shownKinds = 3;
            std::string count = std::to_string(reactions.getTotal());
            float chipWidth = 10.0f + shownKinds * 18.0f + Fonts::measureWidth(count, Theme::FONT_FINE) + 8.0f;
            float chipX = isMine ? bubble.x + bubble.width - chipWidth - 8.0f : bubble.x + 8.0f;
            chip = { chipX, y - 6.0f, chipWidth, CHIP_HEIGHT - 2.0f };
            y += CHIP_HEIGHT - 6.0f;
        }
        reactionChips.push_back(chip);
        y += Theme::SPACE_S;
    }

    // Room for the status line under your last message (feature M3).
    statusY = 0.0f;
    if (lastMineIndex != -1)
    {
        Rectangle last = bubbles[lastMineIndex];
        statusY = last.y + last.height + 2.0f;
        if (reactionChips[lastMineIndex].width > 0.0f)
        {
            statusY = reactionChips[lastMineIndex].y + reactionChips[lastMineIndex].height + 2.0f;
        }
        if (lastMineIndex == static_cast<int>(messages.size()) - 1)
        {
            y += 16.0f;
        }
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_M);
    if (messages.size() != messagesSeen)
    {
        scroll.scrollToBottom();   // a new message (also the bot's reply)
        messagesSeen = messages.size();
    }
    (void)listArea;
}

void ChatScreen::update(Rectangle area)
{
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    if (chat == nullptr)
    {
        bubbles.clear();
        selectedMessageId = 0;
        return;
    }
    bool requestToMe = chat->isRequestTo(app.me());
    bool myRequest = chat->isRequest() && !requestToMe;

    // M3: looking at the chat means the partner's messages are seen - but
    // not while it is still a request (M5: the sender is not told it was read).
    if (!requestToMe)
    {
        app.chats.markChatSeen(chatId, app.me());
    }

    float bottomHeight = requestToMe ? REQUEST_BAR_HEIGHT : COMPOSER_HEIGHT;
    if (pickerOpen && !requestToMe)
    {
        bottomHeight += PICKER_HEIGHT;
    }
    if (myRequest)
    {
        bottomHeight += REQUEST_NOTE_HEIGHT;
    }
    Rectangle listArea = { area.x, area.y, area.width, area.height - bottomHeight };
    scroll.setBounds(listArea);
    if (selectedMessageId == 0)
    {
        scroll.update();   // the list does not scroll under the open panel
    }
    layoutMessages(area, listArea);

    // M4: while the action panel is open, only the panel reacts.
    if (selectedMessageId != 0)
    {
        updateActionPanel(listArea);
        return;
    }
    handleBubbleClick(listArea);
    if (selectedMessageId != 0 || app.chats.findChat(chatId) == nullptr)
    {
        return;
    }

    // M5: a request to me is answered first; there is no composer yet.
    if (requestToMe)
    {
        pickerOpen = false;
        updateRequestBar({ area.x, area.y + area.height - REQUEST_BAR_HEIGHT, area.width, REQUEST_BAR_HEIGHT });
        return;
    }

    // Picture strip and composer.
    float composerTop = area.y + area.height - COMPOSER_HEIGHT;
    if (pickerOpen)
    {
        // "Browse computer..." first, then the app pictures. A picture that
        // does not fit into the window's width is hidden (not cut off).
        float thumbX = area.x + Theme::SPACE_L;
        float thumbY = composerTop - PICKER_HEIGHT + 10.0f;
        float stripRight = area.x + area.width - Theme::SPACE_L;
        browseButton.setBounds({ thumbX, thumbY, THUMB_SIZE, THUMB_SIZE });
        thumbX += THUMB_SIZE + Theme::SPACE_S;
        videoTileButton.setBounds({ thumbX, thumbY, THUMB_SIZE, THUMB_SIZE });
        thumbX += THUMB_SIZE + Theme::SPACE_S;
        for (std::size_t i = 0; i < pictureButtons.size(); i++)
        {
            pictureButtons[i].setBounds({ thumbX, thumbY, THUMB_SIZE, THUMB_SIZE });
            pictureButtons[i].setVisible(thumbX + THUMB_SIZE <= stripRight);
            thumbX += THUMB_SIZE + Theme::SPACE_S;
        }
    }
    photoButton.setBounds({ area.x + 8.0f, composerTop + 12.0f, 40.0f, 40.0f });
    messageBox.setBounds({ area.x + 52.0f, composerTop + 10.0f, area.width - 52.0f - 56.0f, 44.0f });
    sendButton.setBounds({ area.x + area.width - 50.0f, composerTop + 12.0f, 40.0f, 40.0f });
    photoButton.update();
    messageBox.update();
    sendButton.update();

    // A widget's "was clicked" is only cleared by its own update(), and the
    // strip's tiles are NOT updated while the strip is closed. So their clicks
    // are read right here, straight after update(), and kept in these
    // variables: an old click can never fire again when the strip reopens.
    bool browseClicked = false;
    bool videoClicked = false;
    int pickedPicture = -1;              // index into pictureNames, -1 = none
    if (pickerOpen)
    {
        browseButton.update();
        browseClicked = browseButton.wasClicked();
        videoTileButton.update();
        videoClicked = videoTileButton.wasClicked();
        for (std::size_t i = 0; i < pictureButtons.size(); i++)
        {
            pictureButtons[i].update();
            if (pictureButtons[i].wasClicked() && pickedPicture == -1)
            {
                pickedPicture = static_cast<int>(i);
            }
        }
    }

    if ((sendButton.wasClicked() || messageBox.wasSubmitted()) && !messageBox.getText().empty())
    {
        app.chats.sendText(chatId, app.me(), messageBox.getText());   // M2
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());   // not sent: the text stays in the box
            ErrorState::clear();
            return;
        }
        messageBox.setText("");
    }
    if (photoButton.wasClicked())
    {
        pickerOpen = !pickerOpen;
    }
    else if (pickerOpen && browseClicked)
    {
        pickerOpen = false;
        browseForPhoto();        // waits here until the Windows dialog is closed
    }
    else if (pickerOpen && videoClicked)
    {
        pickerOpen = false;
        browseForVideo();
    }
    else if (pickerOpen && pickedPicture != -1)
    {
        pickerOpen = false;
        app.chats.sendPhoto(chatId, app.me(), pictureNames[pickedPicture]);
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
        }
    }
}

// A click on a bubble (inside the visible list): a shared post opens, any
// other message opens the action panel. A right-click always opens the panel.
void ChatScreen::handleBubbleClick(Rectangle listArea)
{
    bool leftClick = IsMouseButtonReleased(MOUSE_BUTTON_LEFT);
    bool rightClick = IsMouseButtonReleased(MOUSE_BUTTON_RIGHT);
    Vector2 mouse = GetMousePosition();
    if ((!leftClick && !rightClick) || !CheckCollisionPointRec(mouse, listArea))
    {
        return;
    }
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    for (std::size_t i = 0; i < bubbles.size(); i++)
    {
        if (!CheckCollisionPointRec(mouse, bubbles[i]))
        {
            continue;
        }
        Message* message = chat->findMessage(messageIds[i]);
        if (message == nullptr || message->isUnsent())
        {
            return;   // nothing to do with an unsent message
        }
        if (leftClick && !message->getVideoName().empty())
        {
            // B1: a video message plays full size.
            manager.push(new VideoViewerScreen(manager, message->getVideoName(), "Video"));
            return;
        }
        if (leftClick && message->getTypeTag() == Message::TAG_SHARED_POST)
        {
            // I4: open the shared post - only if this viewer may see it.
            const SharedPostMessage* shared = static_cast<const SharedPostMessage*>(message);
            const Post* post = app.posts.findPost(shared->getPostId());
            if (post == nullptr || !app.visibility.canSeePost(app.me(), *post))
            {
                manager.showToast("This post is no longer available.");
                return;
            }
            openPost(post->getId());
            return;
        }
        selectedMessageId = messageIds[i];
        reactionPicker.setCurrent(message->getReactions().getReactionOf(app.me()));
        return;
    }
}

void ChatScreen::updateActionPanel(Rectangle listArea)
{
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    Message* message = chat == nullptr ? nullptr : chat->findMessage(selectedMessageId);
    if (message == nullptr || message->isUnsent())
    {
        selectedMessageId = 0;   // it changed meanwhile (for example unsent)
        return;
    }
    bool isMine = message->getSenderId() == app.me();
    bool isShared = message->getTypeTag() == Message::TAG_SHARED_POST;
    bool canReact = !chat->isRequest();   // M5: no reactions until the request is accepted

    // Layout: a raised card in the lower part of the list with the picker
    // on top and one row per action below it.
    float pickerWidth = ReactionPicker::getNeededWidth();
    float panelWidth = pickerWidth + 16.0f;
    if (panelWidth > listArea.width - 16.0f) panelWidth = listArea.width - 16.0f;
    int rows = 1 + (isShared ? 1 : 0) + (isMine ? 1 : 0);
    float panelHeight = 8.0f + (canReact ? ReactionPicker::getNeededHeight() + 4.0f : 0.0f) +
                        rows * PANEL_BUTTON_HEIGHT + 8.0f;
    panelRect = { listArea.x + (listArea.width - panelWidth) / 2.0f,
                  listArea.y + listArea.height - panelHeight - Theme::SPACE_L, panelWidth, panelHeight };
    float y = panelRect.y + 8.0f;
    reactionPicker.setVisible(canReact);
    if (canReact)
    {
        reactionPicker.setBounds({ panelRect.x + (panelWidth - pickerWidth) / 2.0f, y, pickerWidth,
                                   ReactionPicker::getNeededHeight() });
        y += ReactionPicker::getNeededHeight() + 4.0f;
    }
    openPostButton.setVisible(isShared);
    unsendButton.setVisible(isMine);
    Button* rowButtons[3] = { &openPostButton, &unsendButton, &closePanelButton };
    for (int i = 0; i < 3; i++)
    {
        if (!rowButtons[i]->isVisible())
        {
            continue;
        }
        rowButtons[i]->setBounds({ panelRect.x + 8.0f, y, panelWidth - 16.0f, PANEL_BUTTON_HEIGHT });
        y += PANEL_BUTTON_HEIGHT;
        rowButtons[i]->update();
    }
    reactionPicker.update();

    ReactionSet::Kind picked = reactionPicker.getPicked();
    if (canReact && picked != ReactionSet::NONE)
    {
        int messageId = selectedMessageId;
        selectedMessageId = 0;
        app.chats.reactToMessage(chatId, messageId, app.me(), picked);   // same again = taken back
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
        }
        return;
    }
    if (isShared && openPostButton.wasClicked())
    {
        int postId = static_cast<const SharedPostMessage*>(message)->getPostId();
        selectedMessageId = 0;
        const Post* post = app.posts.findPost(postId);
        if (post == nullptr || !app.visibility.canSeePost(app.me(), *post))
        {
            manager.showToast("This post is no longer available.");
            return;
        }
        openPost(postId);
        return;
    }
    if (isMine && unsendButton.wasClicked())
    {
        int messageId = selectedMessageId;
        selectedMessageId = 0;
        app.chats.unsendMessage(chatId, messageId, app.me());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast("Message unsent");
        return;
    }
    // Cancel, or a click anywhere outside the panel, closes it.
    bool clickedOutside = (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || IsMouseButtonReleased(MOUSE_BUTTON_RIGHT)) &&
                          !CheckCollisionPointRec(GetMousePosition(), panelRect);
    if (closePanelButton.wasClicked() || clickedOutside)
    {
        selectedMessageId = 0;
    }
}

// M5: "<name> wants to send you a message" with Accept and Decline.
void ChatScreen::updateRequestBar(Rectangle bar)
{
    float buttonWidth = (bar.width - Theme::SPACE_L * 2.0f - Theme::SPACE_S) / 2.0f;
    float buttonY = bar.y + bar.height - 44.0f - Theme::SPACE_M;
    acceptButton.setBounds({ bar.x + Theme::SPACE_L, buttonY, buttonWidth, 44.0f });
    declineButton.setBounds({ bar.x + Theme::SPACE_L + buttonWidth + Theme::SPACE_S, buttonY, buttonWidth, 44.0f });
    acceptButton.update();
    declineButton.update();

    AppServices& app = services();
    if (acceptButton.wasClicked())
    {
        app.chats.acceptRequest(chatId, app.me());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast("Request accepted. You can reply now.");
    }
    else if (declineButton.wasClicked())
    {
        app.chats.declineRequest(chatId, app.me());   // deletes the chat
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        manager.showToast("Request declined");
        manager.goBack();
    }
}

void ChatScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    if (chat == nullptr)
    {
        drawEmptyState(area, Icons::SEND, "Chat not available", "This conversation no longer exists.");
        return;
    }
    const DynamicArray<Message*>& messages = chat->getMessages();
    bool requestToMe = chat->isRequestTo(app.me());
    bool myRequest = chat->isRequest() && !requestToMe;

    scroll.beginDraw();
    for (std::size_t i = 0; i < timeLabels.size(); i++)
    {
        Fonts::drawTextCentred(timeLabels[i], { area.x, timeLabelY[i] + 4.0f, area.width, 14.0f }, Theme::FONT_FINE,
                               Widget::toRaylib(theme.getTextFaint()));
    }
    for (std::size_t i = 0; i < messages.size() && i < bubbles.size(); i++)
    {
        // Pass 2: each kind of message draws itself (feature M2).
        BubblePainter painter(app, app.me(), area.width * 0.72f, mine[i]);
        painter.startDrawing(bubbles[i]);
        messages[i]->paint(painter);
        if (messageIds[i] == selectedMessageId)
        {
            Widget::drawRoundedOutline(bubbles[i], 18.0f, 2.0f, Widget::toRaylib(theme.getTextMuted()));
        }
        drawReactionChip(i);
    }

    // Delivery status under your last message (feature M3): the status
    // object decides the ticks, the colour and the word.
    if (lastMineIndex != -1 && lastMineIndex < static_cast<int>(messages.size()) &&
        !messages[lastMineIndex]->isUnsent())
    {
        const DeliveryStatus& status = messages[lastMineIndex]->getStatus();
        Color colour = Widget::toRaylib(theme.getTextMuted());
        if (status.isHighlighted())
        {
            colour = Widget::toRaylib(theme.getLink());   // e.g. "Seen" in the link blue
        }
        Rectangle last = bubbles[lastMineIndex];
        std::string label = status.getLabel();
        float width = Fonts::measureWidth(label, Theme::FONT_CAPTION);
        float x = last.x + last.width - width - 4.0f;
        Fonts::drawText(label, x, statusY, Theme::FONT_CAPTION, colour);
        for (int tick = 0; tick < status.getTickCount(); tick++)
        {
            Icons::draw(Icons::CHECK, { x - 10.0f - tick * 7.0f, statusY + 7.0f }, 11.0f, colour);
        }
    }
    scroll.endDraw();
    scroll.draw();

    if (messages.empty())
    {
        drawEmptyChat(area);
    }

    if (requestToMe)
    {
        drawRequestBar({ area.x, area.y + area.height - REQUEST_BAR_HEIGHT, area.width, REQUEST_BAR_HEIGHT });
        drawActionPanel();
        return;
    }

    // Picture strip.
    float composerTop = area.y + area.height - COMPOSER_HEIGHT;
    if (pickerOpen)
    {
        Rectangle strip = { area.x, composerTop - PICKER_HEIGHT, area.width, PICKER_HEIGHT };
        DrawRectangleRec(strip, Widget::toRaylib(theme.getBackground()));
        UiDraw::hairline(strip.x, strip.y, strip.width);
        drawBrowseTile();
        // B1: the "Video..." tile, drawn like the browse tile.
        Rectangle videoTile = videoTileButton.getBounds();
        UiDraw::card(videoTile, 6.0f);
        if (videoTileButton.isHovered())
        {
            Widget::drawRoundedOutline(videoTile, 6.0f, 2.0f, Widget::toRaylib(theme.getTextMain()));
        }
        UiDraw::playButton({ videoTile.x + videoTile.width / 2.0f, videoTile.y + 20.0f }, 11.0f);
        Fonts::drawTextCentred("Video", { videoTile.x, videoTile.y + 38.0f, videoTile.width, 14.0f }, Theme::FONT_FINE,
                               Widget::toRaylib(theme.getTextMain()), true);
        for (std::size_t i = 0; i < pictureButtons.size(); i++)
        {
            if (!pictureButtons[i].isVisible())
            {
                continue;   // did not fit into the window's width
            }
            Rectangle thumb = pictureButtons[i].getBounds();
            TextureCache::drawPicture(pictureNames[i], thumb);
            if (pictureButtons[i].isHovered())
            {
                Widget::drawRoundedOutline(thumb, 6.0f, 2.0f, Widget::toRaylib(theme.getTextMain()));
            }
        }
    }

    // M5: a request I sent - a quiet note above the composer.
    if (myRequest)
    {
        float noteTop = composerTop - REQUEST_NOTE_HEIGHT - (pickerOpen ? PICKER_HEIGHT : 0.0f);
        Rectangle note = { area.x, noteTop, area.width, REQUEST_NOTE_HEIGHT };
        DrawRectangleRec(note, Widget::toRaylib(theme.getBackground()));
        Fonts::drawTextCentred("Message request sent. They can reply once they accept.", note, Theme::FONT_FINE,
                               Widget::toRaylib(theme.getTextMuted()));
    }

    // Composer bar.
    Rectangle composer = { area.x, composerTop, area.width, COMPOSER_HEIGHT };
    DrawRectangleRec(composer, Widget::toRaylib(theme.getBackground()));
    UiDraw::hairline(composer.x, composer.y, composer.width);
    photoButton.draw();
    messageBox.draw();
    drawSendButton();

    drawActionPanel();
}

// M4: up to three reaction kinds (most used first) and the total count.
void ChatScreen::drawReactionChip(std::size_t index) const
{
    if (index >= reactionChips.size() || reactionChips[index].width <= 0.0f)
    {
        return;
    }
    Chat* chat = services().chats.findChat(chatId);
    const Message* message = chat == nullptr ? nullptr : chat->findMessage(messageIds[index]);
    if (message == nullptr)
    {
        return;
    }
    const Theme& theme = Theme::current();
    Rectangle chip = reactionChips[index];
    Widget::drawRoundedRect(chip, chip.height / 2.0f, Widget::toRaylib(theme.getElevated()));
    Widget::drawRoundedOutline(chip, chip.height / 2.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
    DynamicArray<ReactionSet::Kind> kinds = message->getReactions().getKindsByCount();
    float x = chip.x + 14.0f;
    for (std::size_t k = 0; k < kinds.size() && k < 3; k++)
    {
        ReactionIcons::draw(kinds[k], { x, chip.y + chip.height / 2.0f }, 15.0f);
        x += 18.0f;
    }
    Fonts::drawText(std::to_string(message->getReactions().getTotal()), x - 4.0f, chip.y + 4.0f, Theme::FONT_FINE,
                    Widget::toRaylib(theme.getTextMuted()));
}

void ChatScreen::drawActionPanel() const
{
    if (selectedMessageId == 0)
    {
        return;
    }
    const Theme& theme = Theme::current();
    Rectangle list = scroll.getBounds();
    DrawRectangleRec(list, Widget::toRaylib(theme.getOverlay(), 0.35f));
    UiDraw::raisedCard(panelRect, 16.0f);
    reactionPicker.draw();
    if (openPostButton.isVisible()) openPostButton.draw();
    if (unsendButton.isVisible()) unsendButton.draw();
    closePanelButton.draw();
}

void ChatScreen::drawRequestBar(Rectangle bar) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    DrawRectangleRec(bar, Widget::toRaylib(theme.getBackground()));
    UiDraw::hairline(bar.x, bar.y, bar.width);
    std::string name = chat == nullptr ? "Someone" : app.users.getDisplayName(chat->getPartnerOf(app.me()));
    std::string line = Fonts::fitText(name + " wants to send you a message.", bar.width - Theme::SPACE_L * 2.0f,
                                      Theme::FONT_BODY);
    Fonts::drawTextCentred(line, { bar.x, bar.y + 10.0f, bar.width, 20.0f }, Theme::FONT_BODY,
                           Widget::toRaylib(theme.getTextMain()));
    Fonts::drawTextCentred("They won't know you've seen it until you accept.",
                           { bar.x, bar.y + 30.0f, bar.width, 16.0f }, Theme::FONT_FINE,
                           Widget::toRaylib(theme.getTextMuted()));
    acceptButton.draw();
    declineButton.draw();
}

// B10 in chat: the Windows "Open" dialog (the same NativeFilePicker as New
// post), then the SAME checks as there. The ImageStore saves a private copy
// in images/chat and only that name is sent; the path is never stored.
void ChatScreen::browseForPhoto()
{
    std::string path;
    if (!NativeFilePicker::choosePicture(GetWindowHandle(), path, "Choose a picture to send"))
    {
        return;   // Cancel: nothing is sent
    }
    if (!IsFileExtension(path.c_str(), ".png;.jpg;.jpeg;.PNG;.JPG;.JPEG"))
    {
        manager.showToast("Only PNG and JPG pictures can be used.");
        return;
    }
    AppServices& app = services();
    Picture picture = app.images.readPictureFile(path);
    if (picture.isEmpty())
    {
        manager.showToast("That picture could not be read.");
        return;
    }

    std::string imageName = app.images.saveChatPicture(picture);
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }

    app.chats.sendPhoto(chatId, app.me(), imageName);
    if (ErrorState::hasError())
    {
        // Not sent: the new file must not stay behind. deleteIfUnused()
        // removes it only if no message or post uses it.
        std::string message = ErrorState::getMessage();
        ErrorState::clear();
        app.images.deleteIfUnused(imageName);
        manager.showToast(message);
    }
}

// B1: the Windows "Open" dialog for videos. The ImageStore checks the video
// and copies it into videos/chat (with a thumbnail in images/chat); only
// the names are sent. If sending fails, the copied files are removed again.
void ChatScreen::browseForVideo()
{
    std::string path;
    if (!NativeFilePicker::chooseVideo(GetWindowHandle(), path, "Choose a video to send"))
    {
        return;   // Cancel: nothing is sent
    }
    AppServices& app = services();
    VideoClip clip = app.images.importVideo(path, "chat", ImageStore::MAX_VIDEO_SECONDS);
    if (ErrorState::hasError())
    {
        manager.showToast(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    app.chats.sendVideo(chatId, app.me(), clip);
    if (ErrorState::hasError())
    {
        std::string message = ErrorState::getMessage();
        ErrorState::clear();
        app.images.deleteIfUnused(clip.getVideoName());
        app.images.deleteIfUnused(clip.getThumbnailName());
        manager.showToast(message);
    }
}

// The first tile of the picture strip: a quiet card with a "+" and
// "Browse computer..." on two lines.
void ChatScreen::drawBrowseTile() const
{
    const Theme& theme = Theme::current();
    Rectangle tile = browseButton.getBounds();
    UiDraw::card(tile, 6.0f);
    if (browseButton.isHovered())
    {
        Widget::drawRoundedOutline(tile, 6.0f, 2.0f, Widget::toRaylib(theme.getTextMain()));
    }
    Icons::draw(Icons::PLUS, { tile.x + tile.width / 2.0f, tile.y + 18.0f }, 18.0f,
                Widget::toRaylib(theme.getTextMain()));
    Fonts::drawTextCentred("Browse", { tile.x, tile.y + 32.0f, tile.width, 14.0f }, Theme::FONT_FINE,
                           Widget::toRaylib(theme.getTextMain()), true);
    Fonts::drawTextCentred("computer...", { tile.x, tile.y + 46.0f, tile.width, 14.0f }, Theme::FONT_FINE,
                           Widget::toRaylib(theme.getTextMuted()));
}

// The send arrow: faint while the box is empty, link-blue when there is
// something to send (the Button still does the clicking).
void ChatScreen::drawSendButton() const
{
    const Theme& theme = Theme::current();
    Rectangle area = sendButton.getBounds();
    Vector2 centre = { area.x + area.width / 2.0f, area.y + area.height / 2.0f };
    if (sendButton.isHovered())
    {
        DrawCircleV(centre, area.width / 2.0f, Widget::toRaylib(theme.getPrimarySoft()));
    }
    Color colour = Widget::toRaylib(theme.getTextFaint());
    if (!messageBox.getText().empty())
    {
        colour = Widget::toRaylib(theme.getLink());
    }
    Icons::draw(Icons::SEND, centre, 22.0f, colour);
}

// A new chat: the partner's picture and name, and an invitation to write.
void ChatScreen::drawEmptyChat(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    if (chat == nullptr)
    {
        return;
    }
    std::string name = app.users.getDisplayName(chat->getPartnerOf(app.me()));
    Account* partner = app.users.findAccount(chat->getPartnerOf(app.me()));
    float centreX = area.x + area.width / 2.0f;
    float y = area.y + area.height * 0.18f;

    Avatar avatar(name);
    if (partner != nullptr)
    {
        avatar.setImage(partner->getAvatarName());
    }
    avatar.setBounds({ centreX - 40.0f, y, 80.0f, 80.0f });
    avatar.draw();
    y += 80.0f + Theme::SPACE_M;
    Fonts::drawTitleCentred(name, { area.x, y, area.width, static_cast<float>(Theme::FONT_TITLE) }, Theme::FONT_TITLE,
                            Widget::toRaylib(theme.getTextMain()));
    y += Theme::FONT_TITLE + Theme::SPACE_S;
    Fonts::drawTextCentred("Say hello!", { area.x, y, area.width, static_cast<float>(Theme::FONT_BODY) }, Theme::FONT_BODY,
                           Widget::toRaylib(theme.getTextMuted()));
}
