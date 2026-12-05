#include "ui/screens/SharePostScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/Post.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 64.0f;
static const float SEARCH_HEIGHT = 60.0f;

SharePostScreen::SharePostScreen(ScreenManager& screenManager, int sharedPostId)
    : Screen(screenManager),
      postId(sharedPostId),
      searchBox("Search people..."),
      lastFilter("-")
{
    searchBox.setMaxLength(40);
    collectPeople();
}

std::string SharePostScreen::getTitle() const
{
    return "Send to";
}

bool SharePostScreen::canStillShare() const
{
    AppServices& app = services();
    const Post* post = app.posts.findPost(postId);
    return post != nullptr && app.visibility.canSeePost(app.me(), *post);
}

static bool containsId(const DynamicArray<int>& list, int id)
{
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (list[i] == id)
        {
            return true;
        }
    }
    return false;
}

// The people you follow, then everyone you already have a chat with.
void SharePostScreen::collectPeople()
{
    AppServices& app = services();
    peopleIds.clear();
    DynamicArray<int> following = app.users.getFollowingIds(app.me());
    for (std::size_t i = 0; i < following.size(); i++)
    {
        int id = following[i];
        if (id != app.me() && app.users.findAccount(id) != nullptr && !app.users.isBlockedEitherWay(app.me(), id) &&
            !containsId(peopleIds, id))
        {
            peopleIds.push_back(id);
        }
    }
    DynamicArray<Chat*> chats = app.chats.getChatsFor(app.me());
    for (std::size_t i = 0; i < chats.size(); i++)
    {
        int id = chats[i]->getPartnerOf(app.me());
        if (!containsId(peopleIds, id) && app.users.findAccount(id) != nullptr)
        {
            peopleIds.push_back(id);
        }
    }
}

void SharePostScreen::update(Rectangle area)
{
    AppServices& app = services();
    if (!canStillShare())
    {
        return;   // draw() explains; nothing can be sent
    }

    searchBox.setBounds({ area.x + Theme::SPACE_L, area.y + 8.0f, area.width - Theme::SPACE_L * 2.0f, 44.0f });
    searchBox.update();

    // Rebuild the shown list when the search text changes.
    std::string filter = TextParser::toLowercase(searchBox.getText());
    if (filter != lastFilter)
    {
        lastFilter = filter;
        shownIds.clear();
        sendButtons.clear();
        for (std::size_t i = 0; i < peopleIds.size(); i++)
        {
            Account* person = app.users.findAccount(peopleIds[i]);
            if (person == nullptr)
            {
                continue;
            }
            std::string name = TextParser::toLowercase(person->getDisplayName());
            std::string user = TextParser::toLowercase(person->getUsername());
            if (filter.empty() || name.find(filter) != std::string::npos || user.find(filter) != std::string::npos)
            {
                shownIds.push_back(peopleIds[i]);
                sendButtons.push_back(Button("Send", Button::PRIMARY));
            }
        }
    }

    Rectangle listArea = { area.x, area.y + SEARCH_HEIGHT, area.width, area.height - SEARCH_HEIGHT };
    scroll.setBounds(listArea);
    scroll.update();
    rowY.clear();
    float y = scroll.getContentTop();
    for (std::size_t i = 0; i < shownIds.size(); i++)
    {
        rowY.push_back(y);
        bool sent = containsId(sentTo, shownIds[i]);
        sendButtons[i].setText(sent ? "Sent" : "Send");
        sendButtons[i].setStyle(sent ? Button::SECONDARY : Button::PRIMARY);
        sendButtons[i].setEnabled(!sent);
        sendButtons[i].setBounds({ area.x + area.width - Theme::SPACE_L - 76.0f, y + 16.0f, 76.0f,
                                   static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    for (std::size_t i = 0; i < sendButtons.size(); i++)
    {
        sendButtons[i].update();
    }
    scroll.endInput();

    for (std::size_t i = 0; i < sendButtons.size(); i++)
    {
        if (!sendButtons[i].wasClicked())
        {
            continue;
        }
        app.chats.sharePost(app.me(), shownIds[i], postId);
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        sentTo.push_back(shownIds[i]);
        manager.showToast("Sent to " + app.users.getDisplayName(shownIds[i]));
        return;
    }
}

void SharePostScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    if (!canStillShare())
    {
        drawEmptyState(area, Icons::SEND, "Post unavailable", "This post was deleted or is no longer visible.");
        return;
    }
    searchBox.draw();
    if (shownIds.empty())
    {
        Rectangle emptyArea = { area.x, area.y + SEARCH_HEIGHT, area.width, area.height - SEARCH_HEIGHT };
        drawEmptyState(emptyArea, Icons::USERS, "Nobody to send to",
                       peopleIds.empty() ? "Follow people or start a chat to share posts with them."
                                         : "No one matches your search.");
        return;
    }

    scroll.beginDraw();
    for (std::size_t i = 0; i < shownIds.size() && i < rowY.size(); i++)
    {
        Account* person = app.users.findAccount(shownIds[i]);
        if (person == nullptr)
        {
            continue;
        }
        float y = rowY[i];
        Avatar avatar(person->getDisplayName());
        avatar.setImage(person->getAvatarName());
        avatar.setBounds({ area.x + Theme::SPACE_L, y + 12.0f, 40.0f, 40.0f });
        avatar.draw();
        float textWidth = area.width - Theme::SPACE_L * 2.0f - 52.0f - 90.0f;
        Fonts::drawText(Fonts::fitText(person->getDisplayName(), textWidth, Theme::FONT_BODY, true),
                        area.x + Theme::SPACE_L + 52.0f, y + 14.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawText(Fonts::fitText("@" + person->getUsername(), textWidth, Theme::FONT_META),
                        area.x + Theme::SPACE_L + 52.0f, y + 34.0f, Theme::FONT_META,
                        Widget::toRaylib(theme.getTextMuted()));
        sendButtons[i].draw();
    }
    scroll.endDraw();
    scroll.draw();
    UiDraw::hairline(area.x, area.y + SEARCH_HEIGHT - 1.0f, area.width);
}
