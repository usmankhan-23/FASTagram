#include "ui/screens/Screen.h"

#include "core/DynamicArray.h"

#include "core/TextParser.h"
#include "core/Theme.h"
#include "models/AnonymousPost.h"
#include "ui/screens/ProfileScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/ReelsScreen.h"
#include "ui/screens/SharePostScreen.h"
#include "ui/screens/TagScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/SaveToCollectionScreen.h"
#include "core/ErrorState.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/Widget.h"

Screen::Screen(ScreenManager& screenManager)
    : manager(screenManager),
      lastSavedPostId(-1)
{
}

Screen::~Screen()
{
}

bool Screen::showsTopBar() const
{
    return true;
}

bool Screen::showsLogo() const
{
    return false;
}

void Screen::addTopBarActions(TopBar& bar) const
{
    // Default: no actions. "(void)" tells the compiler the unused
    // parameter is intentional.
    (void)bar;
}

void Screen::onTopBarAction(int slot)
{
    (void)slot;
}

void Screen::onShow()
{
}

void Screen::onConfirmResult(int requestId, bool confirmed)
{
    (void)requestId;
    (void)confirmed;
}

void Screen::onToastAction(int actionId)
{
    // P8: "Add to collection" on the toast that follows a save.
    if (actionId == SAVE_TOAST_ACTION && lastSavedPostId != -1)
    {
        manager.push(new SaveToCollectionScreen(manager, lastSavedPostId));
    }
}

AppServices& Screen::services() const
{
    return manager.getServices();
}

void Screen::openLink(const std::string& link)
{
    if (link.size() < 2)
    {
        return;
    }
    if (link[0] == '#')
    {
        manager.push(new TagScreen(manager, link));
    }
    else if (link[0] == '@')
    {
        Account* account = services().users.findByUsername(link.substr(1));
        if (account == nullptr || !services().visibility.canSeeAccount(services().me(), account->getId()))
        {
            manager.showToast("No account called " + link);
        }
        else
        {
            openProfile(account->getId());
        }
    }
}

void Screen::openProfile(int accountId)
{
    ProfileScreen::openProfile(manager, accountId);
}

void Screen::openPost(int postId)
{
    if (services().posts.findPost(postId) == nullptr)
    {
        manager.showToast("This post is no longer available.");
        return;
    }
    manager.push(new PostDetailScreen(manager, postId));
}

void Screen::fillCard(PostCard& card, const Post& post) const
{
    AppServices& app = services();
    std::string name = "Deleted account";
    std::string type = "";
    std::string avatar = "";
    Account* author = app.users.findAccount(post.getAuthorId());
    if (post.isAnonymous())
    {
        // Anonymous campus post: no name, no picture, no account type - the
        // chip shows the topic instead.
        const AnonymousPost& anonymous = static_cast<const AnonymousPost&>(post);   // safe: isAnonymous() says so
        name = post.getAuthorId() == app.me() ? "Anonymous (you)" : "Anonymous";
        type = AnonymousPost::getTopicName(anonymous.getTopic());
        if (post.isHiddenByModeration())
        {
            type = "Hidden for review";
        }
    }
    else if (author != nullptr)
    {
        name = author->getDisplayName();
        type = author->getTypeName();
        avatar = author->getAvatarName();
    }

    // Count only the comments (and replies) this viewer may see (R4 restrict/block).
    int comments = 0;
    DynamicArray<Comment*> visible = app.posts.getVisibleComments(post, app.me());
    for (std::size_t i = 0; i < visible.size(); i++)
    {
        comments += 1 + visible[i]->countAllReplies();
    }
    card.showPost(post, name, type, avatar, comments, app.me());
    card.setSaved(app.saved.isSaved(app.me(), post.getId()));   // P8
}

bool Screen::handleCard(PostCard& card, const std::string& ignoredLink, bool openOnRequest)
{
    AppServices& app = services();
    bool changed = false;

    if (card.wasLikeChanged())
    {
        app.posts.toggleLike(card.getPostId(), app.me());   // I1: the post keeps the list and count
        changed = true;
    }
    if (card.getVoteRequested() != -1)
    {
        if (app.campusEvents.findEvent(card.getPostId()) != nullptr)
        {
            // X3 + Campus Events: the EventManager checks capacity, cancelled
            // and finished events before the post records the answer.
            if (!app.campusEvents.answer(card.getPostId(), app.me(), card.getVoteRequested(), Time::now()))
            {
                if (ErrorState::hasError())
                {
                    manager.showToast(ErrorState::getMessage());
                    ErrorState::clear();
                }
                else
                {
                    manager.showToast("Your answer is already counted.");
                }
            }
        }
        else if (!app.posts.vote(card.getPostId(), app.me(), card.getVoteRequested()))
        {
            manager.showToast("Your answer is already counted.");   // poll (P4)
        }
        changed = true;
    }
    if (!card.getClickedLink().empty() &&
        TextParser::toLowercase(card.getClickedLink()) != TextParser::toLowercase(ignoredLink))
    {
        openLink(card.getClickedLink());
    }
    if (card.wasAuthorClicked())
    {
        Post* clicked = app.posts.findPost(card.getPostId());
        if (clicked == nullptr || !clicked->isAnonymous())   // an anonymous author has no profile link
        {
            openProfile(card.getAuthorId());
        }
    }
    if (card.wasOpenRequested() && openOnRequest)
    {
        openPost(card.getPostId());
    }
    if (card.wasPlayRequested() && openOnRequest)
    {
        manager.push(new ReelsScreen(manager, card.getPostId()));   // B1: watch it as a reel
    }
    if (card.wasShareRequested())
    {
        manager.push(new SharePostScreen(manager, card.getPostId()));   // I4
    }
    if (card.wasSaveRequested())
    {
        // P8: the SavedManager decides; the toast offers the collections.
        bool nowSaved = app.saved.toggleSave(app.me(), card.getPostId());
        if (ErrorState::hasError())
        {
            manager.showToast(ErrorState::getMessage());
            ErrorState::clear();
        }
        else if (nowSaved)
        {
            lastSavedPostId = card.getPostId();
            manager.showToast("Saved", "Add to collection", this, SAVE_TOAST_ACTION, 4.0f);
        }
        else
        {
            manager.showToast("Removed from saved");
        }
        card.setSaved(nowSaved);
    }
    return changed;
}

// Used after a screen rebuilds its cards: for every new card, find the old
// card of the same post and let the new one continue its animations.
void Screen::keepCardMotion(DynamicArray<PostCard>& newCards, const DynamicArray<PostCard>& oldCards)
{
    for (std::size_t i = 0; i < newCards.size(); i++)
    {
        for (std::size_t j = 0; j < oldCards.size(); j++)
        {
            if (oldCards[j].getPostId() == newCards[i].getPostId())
            {
                newCards[i].copyMotionFrom(oldCards[j]);
                break;
            }
        }
    }
}
void Screen::drawEmptyState(Rectangle area, Icons::Type icon, const std::string& title,
                            const std::string& message)
{
    const Theme& theme = Theme::current();
    float centreX = area.x + area.width / 2.0f;
    float y = area.y + area.height * 0.28f;

    // A soft circle with a thin outline and the icon, then a title (Inter Bold)
    // and a short wrapped message. Sizes and positions are the same as before.
    DrawCircleV({ centreX, y }, 40.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Widget::drawRoundedOutline({ centreX - 40.0f, y - 40.0f, 80.0f, 80.0f }, 40.0f, 1.0f,
                               Widget::toRaylib(theme.getHairline()));
    Icons::draw(icon, { centreX, y }, 34.0f, Widget::toRaylib(theme.getTextMuted()));
    y += 64.0f;

    float titleWidth = Fonts::measureTitleWidth(title, Theme::FONT_TITLE);
    Fonts::drawTitle(title, centreX - titleWidth / 2.0f, y, Theme::FONT_TITLE,
                     Widget::toRaylib(theme.getTextMain()));
    y += Theme::FONT_TITLE + 10.0f;

    DynamicArray<std::string> lines = Fonts::wrapText(message, area.width - 64.0f, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        float lineWidth = Fonts::measureWidth(lines[i], Theme::FONT_BODY);
        Fonts::drawText(lines[i], centreX - lineWidth / 2.0f, y, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMuted()));
        y += Theme::FONT_BODY + 6.0f;
    }
}

void Screen::drawSectionTitle(const std::string& text, float x, float y)
{
    Fonts::drawText(text, x, y, Theme::FONT_CAPTION + 1,
                    Widget::toRaylib(Theme::current().getTextMuted()), true);
}

void Screen::drawDivider(float x, float y, float width)
{
    // A hairline (the same thin line used under the bars).
    DrawLineEx({ x, y }, { x + width, y }, 1.0f, Widget::toRaylib(Theme::current().getHairline()));
}
