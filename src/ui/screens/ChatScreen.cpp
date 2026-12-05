#include "ui/screens/ChatScreen.h"

#include "core/ErrorState.h"
#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/BubblePainter.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Icons.h"
#include "ui/widgets/NativeFilePicker.h"
#include "ui/widgets/TextureCache.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float COMPOSER_HEIGHT = 64.0f;
static const float PICKER_HEIGHT = 84.0f;
static const float THUMB_SIZE = 64.0f;
static const int MAX_PICTURES = 6;
static const float TIME_LABEL_HEIGHT = 26.0f;   // room for a centred time label between messages

ChatScreen::ChatScreen(ScreenManager& screenManager, int shownChatId)
    : Screen(screenManager),
      chatId(shownChatId),
      messageBox("Message..."),
      photoButton("", Button::ICON),
      sendButton("", Button::ICON),
      pickerOpen(false),
      browseButton("", Button::TEXT),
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

void ChatScreen::update(Rectangle area)
{
    AppServices& app = services();
    Chat* chat = app.chats.findChat(chatId);
    if (chat == nullptr)
    {
        bubbles.clear();
        return;
    }

    // M3: looking at the chat means the partner's messages are seen.
    app.chats.markChatSeen(chatId, app.me());

    float bottomHeight = COMPOSER_HEIGHT;
    if (pickerOpen)
    {
        bottomHeight += PICKER_HEIGHT;
    }
    Rectangle listArea = { area.x, area.y, area.width, area.height - bottomHeight };
    scroll.setBounds(listArea);
    scroll.update();

    // Layout: each message measures its own bubble (pass 1 of the painter).
    const DynamicArray<Message*>& messages = chat->getMessages();
    bubbles.clear();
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
        BubblePainter painter(maxBubbleWidth, isMine);
        messages[i]->paint(painter);

        float x = area.x + Theme::SPACE_L;
        if (isMine)
        {
            x = area.x + area.width - Theme::SPACE_L - painter.getWidth();
            lastMineIndex = static_cast<int>(i);
        }
        bubbles.push_back({ x, y, painter.getWidth(), painter.getHeight() });
        mine.push_back(isMine);
        y += painter.getHeight() + Theme::SPACE_S;
    }

    // Room for the status line under your last message (feature M3).
    statusY = 0.0f;
    if (lastMineIndex != -1)
    {
        Rectangle last = bubbles[lastMineIndex];
        statusY = last.y + last.height + 2.0f;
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
    int pickedPicture = -1;              // index into pictureNames, -1 = none
    if (pickerOpen)
    {
        browseButton.update();
        browseClicked = browseButton.wasClicked();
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

    scroll.beginDraw();
    for (std::size_t i = 0; i < timeLabels.size(); i++)
    {
        Fonts::drawTextCentred(timeLabels[i], { area.x, timeLabelY[i] + 4.0f, area.width, 14.0f }, Theme::FONT_FINE,
                               Widget::toRaylib(theme.getTextFaint()));
    }
    for (std::size_t i = 0; i < messages.size() && i < bubbles.size(); i++)
    {
        // Pass 2: each kind of message draws itself (feature M2).
        BubblePainter painter(area.width * 0.72f, mine[i]);
        painter.startDrawing(bubbles[i]);
        messages[i]->paint(painter);
    }

    // Delivery status under your last message (feature M3): the status
    // object decides the ticks, the colour and the word.
    if (lastMineIndex != -1 && lastMineIndex < static_cast<int>(messages.size()))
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

    // Picture strip.
    float composerTop = area.y + area.height - COMPOSER_HEIGHT;
    if (pickerOpen)
    {
        Rectangle strip = { area.x, composerTop - PICKER_HEIGHT, area.width, PICKER_HEIGHT };
        DrawRectangleRec(strip, Widget::toRaylib(theme.getBackground()));
        UiDraw::hairline(strip.x, strip.y, strip.width);
        drawBrowseTile();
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

    // Composer bar.
    Rectangle composer = { area.x, composerTop, area.width, COMPOSER_HEIGHT };
    DrawRectangleRec(composer, Widget::toRaylib(theme.getBackground()));
    UiDraw::hairline(composer.x, composer.y, composer.width);
    photoButton.draw();
    messageBox.draw();
    drawSendButton();
}

// B10 in chat: the Windows "Open" dialog (the same NativeFilePicker as New
// post), then the SAME checks as there. The ImageStore saves a private copy
// in images/chat and only that name is sent; the path is never stored.
void ChatScreen::browseForPhoto()
{
    std::string path;
    if (!NativeFilePicker::choosePicture(GetWindowHandle(), path))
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
