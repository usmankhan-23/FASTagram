#include "ui/screens/PostDetailScreen.h"

#include "core/Theme.h"
#include "core/ErrorState.h"
#include "ui/screens/ReportPostScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float COMPOSER_HEIGHT = 64.0f;
static const float REPLY_LABEL_HEIGHT = 28.0f;
static const float REPLY_INDENT = 32.0f;
static const int MAX_VISIBLE_DEPTH = 3;          // deeper replies are not indented further
static const float EDIT_PANEL_HEIGHT = 146.0f;
static const int COMMENT_FONT = 14;
static const float UNDO_SECONDS = 5.0f;
static const int SMALL_ACTION_FONT = 13;          // "Reply", "Delete", "View replies"
static const float THREAD_LINE_LENGTH = 24.0f;   // the short line before "View replies"

PostDetailScreen::PostDetailScreen(ScreenManager& screenManager, int shownPostId)
    : Screen(screenManager),
      postId(shownPostId),
      postMissing(false),
      commentTotal(0),
      commentsTitleY(0.0f),
      showStats(false),
      statsY(0.0f),
      commentBox("Add a comment..."),
      sendButton("", Button::ICON),
      cancelReplyButton("", Button::ICON),
      replyingTo(-1),
      menuOpen(false),
      editMenuButton("Edit caption", Button::TEXT),
      deleteMenuButton("Delete post", Button::DANGER_TEXT),
      pinMenuButton("Pin to profile", Button::TEXT),
      archiveMenuButton("Archive", Button::TEXT),
      editing(false),
      captionEditBox("Caption"),
      saveEditButton("Save", Button::PRIMARY),
      cancelEditButton("Cancel", Button::SECONDARY),
      editPanelY(0.0f),
      pendingDelete(nullptr),
      undoSecondsLeft(0.0f),
      poppedCommentId(-1),
      commentHeartPop(1.0f)
{
    card.setShowCommentLink(false);
    sendButton.setIcon(Icons::SEND);
    sendButton.setTooltip("Send");
    cancelReplyButton.setIcon(Icons::CLOSE);
    cancelReplyButton.setTooltip("Cancel reply");
    commentBox.setMaxLength(Comment::MAX_LENGTH);
    captionEditBox.setMaxLength(Post::MAX_CAPTION_LENGTH);
    refresh();
}

PostDetailScreen::~PostDetailScreen()
{
    // Closing the screen while Undo is still possible makes the delete final.
    delete pendingDelete;
}

std::string PostDetailScreen::getTitle() const
{
    return "Post";
}

// P5: the POST and the ACCOUNT answer the permission questions; the screen
// only shows the buttons they allow.
bool PostDetailScreen::canEdit() const
{
    AppServices& app = services();
    Post* post = app.posts.findPost(postId);
    Account* me = app.users.findAccount(app.me());
    return post != nullptr && me != nullptr && post->canBeEditedBy(*me);
}

bool PostDetailScreen::canDelete() const
{
    AppServices& app = services();
    Post* post = app.posts.findPost(postId);
    Account* me = app.users.findAccount(app.me());
    if (post == nullptr || me == nullptr)
    {
        return false;
    }
    if (post->canBeDeletedBy(*me))
    {
        return true;
    }
    // X6: in a study group the role may allow it.
    Group* group = app.groups.findGroup(post->getGroupId());
    return group != nullptr && group->getRoleOf(me->getId()).canDeleteAnyPost();
}

void PostDetailScreen::addTopBarActions(TopBar& bar) const
{
    if (pendingDelete == nullptr && !postMissing && (canEdit() || canDelete()))
    {
        bar.setIconAction(0, Icons::DOTS, "Post options");
    }
    // Anyone but the author can report a post to the moderators.
    Post* post = services().posts.findPost(postId);
    if (pendingDelete == nullptr && !postMissing && post != nullptr && post->getAuthorId() != services().me())
    {
        bar.setTextAction(1, "Report");
    }
}

void PostDetailScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        menuOpen = !menuOpen;
    }
    else if (slot == 1)
    {
        manager.push(new ReportPostScreen(manager, postId));
    }
}

// The answer to "Delete post?" (asked through the shared dialog).
void PostDetailScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId == DELETE_REQUEST && confirmed && pendingDelete == nullptr)
    {
        // I7: the PostManager takes the post out and gives back an action
        // that knows how to undo itself.
        pendingDelete = services().posts.deletePost(postId, services().me());
        if (pendingDelete == nullptr)
        {
            manager.showToast("You cannot delete this post.");
            return;
        }
        undoSecondsLeft = UNDO_SECONDS;
        manager.showToast(pendingDelete->getDescription(), "Undo", this, UNDO_ACTION, UNDO_SECONDS);
    }
}

// "Undo" on the toast brings the post back (feature I7).
void PostDetailScreen::onToastAction(int actionId)
{
    if (actionId == UNDO_ACTION && pendingDelete != nullptr)
    {
        pendingDelete->undo();
        delete pendingDelete;
        pendingDelete = nullptr;
        refresh();
        manager.showToast("Post restored");
        return;
    }
    Screen::onToastAction(actionId);   // e.g. "Add to collection" after a save (P8)
}

void PostDetailScreen::onShow()
{
    refresh();
}

// ---------------------------------------------------------------------------
// Building the rows from the post's comments
// ---------------------------------------------------------------------------

bool PostDetailScreen::isOpen(int commentId) const
{
    for (std::size_t i = 0; i < openCommentIds.size(); i++)
    {
        if (openCommentIds[i] == commentId)
        {
            return true;
        }
    }
    return false;
}

void PostDetailScreen::toggleOpen(int commentId)
{
    for (std::size_t i = 0; i < openCommentIds.size(); i++)
    {
        if (openCommentIds[i] == commentId)
        {
            openCommentIds.erase(openCommentIds.begin() + i);
            return;
        }
    }
    openCommentIds.push_back(commentId);
}

void PostDetailScreen::refresh()
{
    AppServices& app = services();
    rowCommentIds.clear();
    rowDepth.clear();
    rowAuthorIds.clear();
    rowTimes.clear();
    rowLikes.clear();
    rowReplyCount.clear();
    rowCanDelete.clear();
    rowTexts.clear();
    likeButtons.clear();
    replyButtons.clear();
    deleteButtons.clear();
    toggleButtons.clear();
    rowY.clear();
    commentTotal = 0;

    Post* post = app.posts.findPost(postId);
    postMissing = post == nullptr || !app.visibility.canSeePost(app.me(), *post);
    if (postMissing)
    {
        return;
    }
    fillCard(card, *post);

    // Creator analytics: opening the post is a view (counted once per 30
    // minutes per person; the author's own visits never count). The author
    // sees the post's numbers instead.
    showStats = post->getAuthorId() == app.me();
    if (showStats)
    {
        postStats = app.analytics.getPostStats(postId);
    }
    else
    {
        app.analytics.recordView(app.me(), postId, AnalyticsRecord::POST_SCREEN, Time::now());
    }

    // Top-level comments this viewer may see (R4); each adds its replies.
    DynamicArray<Comment*> comments = app.posts.getVisibleComments(*post, app.me());
    for (std::size_t i = 0; i < comments.size(); i++)
    {
        addRows(*comments[i], 0);
    }
}

void PostDetailScreen::addRows(const Comment& comment, int depth)
{
    AppServices& app = services();
    Post* post = app.posts.findPost(postId);
    Account* me = app.users.findAccount(app.me());

    // The replies this viewer may see.
    DynamicArray<const Comment*> replies;
    for (std::size_t i = 0; i < comment.getReplies().size(); i++)
    {
        if (app.visibility.canSeeComment(app.me(), *post, *comment.getReplies()[i]))
        {
            replies.push_back(comment.getReplies()[i]);
        }
    }

    commentTotal++;
    rowCommentIds.push_back(comment.getId());
    rowDepth.push_back(depth);
    rowAuthorIds.push_back(comment.getAuthorId());
    rowTimes.push_back(comment.getCreatedAt().labelSince(Time::now()));
    rowLikes.push_back(comment.getLikeCount());
    rowReplyCount.push_back(static_cast<int>(replies.size()));
    // Your own comment, any comment on your post, or an Admin.
    bool mayDelete = me != nullptr && (comment.getAuthorId() == me->getId() ||
                                       post->getAuthorId() == me->getId() || me->canDeleteAnyPost());
    rowCanDelete.push_back(mayDelete);
    rowTexts.push_back(LinkText(comment.getText(), COMMENT_FONT));

    Button likeButton("", Button::ICON);
    likeButton.setIcon(Icons::HEART);
    likeButton.setTooltip("Like comment");
    likeButton.setSelected(comment.isLikedBy(app.me()));
    likeButtons.push_back(likeButton);
    replyButtons.push_back(Button("Reply", Button::TEXT));
    deleteButtons.push_back(Button("Delete", Button::TEXT));
    toggleButtons.push_back(Button("", Button::TEXT));
    rowY.push_back(0.0f);

    // A comment holds its replies, so the same code works at every level.
    if (isOpen(comment.getId()))
    {
        for (std::size_t i = 0; i < replies.size(); i++)
        {
            addRows(*replies[i], depth + 1);
        }
    }
    else
    {
        // Hidden replies still count in the total.
        commentTotal += comment.countAllReplies();
    }
}

// ---------------------------------------------------------------------------
// Layout
// ---------------------------------------------------------------------------

float PostDetailScreen::layoutAll(Rectangle area)
{
    float x = area.x;
    float width = area.width;
    float y = scroll.getContentTop();

    if (editing)
    {
        editPanelY = y;
        captionEditBox.setBounds({ x + Theme::SPACE_L, y + 38.0f, width - Theme::SPACE_L * 2.0f, 44.0f });
        float buttonWidth = (width - Theme::SPACE_L * 2.0f - Theme::SPACE_M) / 2.0f;
        cancelEditButton.setBounds({ x + Theme::SPACE_L, y + 94.0f, buttonWidth, 38.0f });
        saveEditButton.setBounds({ x + Theme::SPACE_L + buttonWidth + Theme::SPACE_M, y + 94.0f, buttonWidth, 38.0f });
        y += EDIT_PANEL_HEIGHT;
    }
    y += card.layoutCard(x, y, width) + 8.0f;
    statsY = y;
    if (showStats)
    {
        y += 62.0f;
    }
    commentsTitleY = y + 8.0f;
    y += 34.0f;

    for (std::size_t i = 0; i < rowCommentIds.size(); i++)
    {
        int depth = rowDepth[i];
        if (depth > MAX_VISIBLE_DEPTH)
        {
            depth = MAX_VISIBLE_DEPTH;
        }
        float indent = depth * REPLY_INDENT;
        float textX = x + 56.0f + indent;
        float textWidth = width - 56.0f - indent - 56.0f;

        rowY[i] = y;
        float textHeight = rowTexts[i].layout(textX, y + 24.0f, textWidth);
        float actionsY = y + 24.0f + textHeight + 2.0f;
        likeButtons[i].setBounds({ x + width - 48.0f, y + 6.0f, 30.0f, 30.0f });
        replyButtons[i].setBounds({ textX - 8.0f, actionsY, 58.0f, 26.0f });
        deleteButtons[i].setBounds({ textX + 54.0f, actionsY, 64.0f, 26.0f });
        deleteButtons[i].setVisible(rowCanDelete[i]);
        y = actionsY + 26.0f + 4.0f;

        // "View 2 replies" / "Hide replies" under a comment that has replies.
        int replies = rowReplyCount[i];
        toggleButtons[i].setVisible(replies > 0);
        if (replies > 0)
        {
            std::string text = "Hide replies";
            if (!isOpen(rowCommentIds[i]))
            {
                text = "View " + std::to_string(replies) + " replies";
                if (replies == 1)
                {
                    text = "View 1 reply";
                }
            }
            toggleButtons[i].setText(text);
            // Room for the short thread line, the gap and the label.
            float buttonWidth = THREAD_LINE_LENGTH + 12.0f + Fonts::measureWidth(text, SMALL_ACTION_FONT, true) + 16.0f;
            toggleButtons[i].setBounds({ textX - 8.0f, y - 2.0f, buttonWidth, 26.0f });
            y += 28.0f;
        }
        y += 4.0f;
    }
    scroll.setContentHeight(y + Theme::SPACE_L - scroll.getContentTop());
    return y;
}

// Lays out the whole screen for the current window size: the scrolling list
// (post + comments) and the composer fixed at the bottom. "allowScrolling" is
// false while the owner menu is open, so the page keeps its place under it.
void PostDetailScreen::layoutScreen(Rectangle area, bool allowScrolling)
{
    // Composer area at the bottom (taller while replying).
    float composerHeight = COMPOSER_HEIGHT;
    if (replyingTo != -1)
    {
        composerHeight += REPLY_LABEL_HEIGHT;
    }
    Rectangle listArea = { area.x, area.y, area.width, area.height - composerHeight };
    scroll.setBounds(listArea);
    if (allowScrolling)
    {
        scroll.update();
    }
    layoutAll(area);

    // Composer widgets (fixed at the bottom, outside the scroll view).
    float x = area.x;
    float composerTop = area.y + area.height - composerHeight;
    float rowTop = composerTop;
    if (replyingTo != -1)
    {
        cancelReplyButton.setBounds({ x + area.width - 40.0f, composerTop + 2.0f, 26.0f, 26.0f });
        rowTop += REPLY_LABEL_HEIGHT;
    }
    commentBox.setBounds({ x + 12.0f, rowTop + 10.0f, area.width - 12.0f - 60.0f, 44.0f });
    sendButton.setBounds({ x + area.width - 52.0f, rowTop + 12.0f, 40.0f, 40.0f });
}

// B1: loads the post's video into the player and starts it.
void PostDetailScreen::startVideo()
{
    AppServices& app = services();
    Post* post = app.posts.findPost(postId);
    const VideoClip* clip = post == nullptr ? nullptr : post->getVideo();
    if (clip == nullptr || !player.load(app.images.getFilePath(clip->getVideoName())))
    {
        manager.showToast("This video cannot be played.");
        return;
    }
    player.play();
}

void PostDetailScreen::sendComment()
{
    std::string text = commentBox.getText();
    if (text.empty())
    {
        return;
    }
    services().posts.addComment(postId, services().me(), text, replyingTo);
    if (ErrorState::hasError())
    {
        commentBox.setError(ErrorState::getMessage());
        ErrorState::clear();
        return;
    }
    if (replyingTo != -1 && !isOpen(replyingTo))
    {
        openCommentIds.push_back(replyingTo);   // show the new reply
    }
    commentBox.setText("");
    replyingTo = -1;
    refresh();
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void PostDetailScreen::update(Rectangle area)
{
    commentHeartPop.update(GetFrameTime());

    // Deleted: only wait for Undo, then make it final and close the screen.
    if (pendingDelete != nullptr)
    {
        undoSecondsLeft -= GetFrameTime();
        if (undoSecondsLeft <= 0.0f)
        {
            pendingDelete->finish();
            delete pendingDelete;
            pendingDelete = nullptr;
            postMissing = true;
            manager.goBack();
        }
        return;
    }
    if (postMissing)
    {
        return;
    }

    // Owner menu: while it is open, only the menu reacts.
    if (menuOpen)
    {
        // The page under the menu still follows the window size (it may be
        // resized while the menu is open); it just does not scroll or react.
        layoutScreen(area, false);

        // P9: the author of a normal post (not a group post or a notice) also
        // gets Pin and Archive; the PostManager checks the rules again.
        Post* shown = services().posts.findPost(postId);
        bool profileActions = shown != nullptr && shown->getAuthorId() == services().me() &&
                              shown->getGroupId() == Post::NO_GROUP && !shown->isPinned();
        pinMenuButton.setVisible(profileActions && !shown->isArchived());
        archiveMenuButton.setVisible(profileActions);
        if (profileActions)
        {
            if (shown->isPinnedToProfile())
            {
                pinMenuButton.setText("Unpin from profile");
            }
            else
            {
                pinMenuButton.setText("Pin to profile");
            }
            if (shown->isArchived())
            {
                archiveMenuButton.setText("Restore from archive");
            }
            else
            {
                archiveMenuButton.setText("Archive");
            }
        }
        Rectangle panel = { area.x + area.width - 188.0f, area.y + 6.0f, 176.0f, 96.0f };
        float itemY = panel.y + 8.0f;
        editMenuButton.setBounds({ panel.x + 8.0f, itemY, panel.width - 16.0f, 36.0f });
        itemY += 44.0f;
        if (pinMenuButton.isVisible())
        {
            pinMenuButton.setBounds({ panel.x + 8.0f, itemY, panel.width - 16.0f, 36.0f });
            itemY += 44.0f;
        }
        if (archiveMenuButton.isVisible())
        {
            archiveMenuButton.setBounds({ panel.x + 8.0f, itemY, panel.width - 16.0f, 36.0f });
            itemY += 44.0f;
        }
        deleteMenuButton.setBounds({ panel.x + 8.0f, itemY, panel.width - 16.0f, 36.0f });
        panel.height = itemY + 44.0f - panel.y;
        editMenuButton.setEnabled(canEdit());       // only the owner edits the caption
        editMenuButton.setTooltip("Only the author can edit the caption");
        deleteMenuButton.setEnabled(canDelete());
        editMenuButton.update();
        deleteMenuButton.update();
        if (pinMenuButton.isVisible())
        {
            pinMenuButton.update();
        }
        if (archiveMenuButton.isVisible())
        {
            archiveMenuButton.update();
        }

        if (pinMenuButton.isVisible() && pinMenuButton.wasClicked())
        {
            menuOpen = false;
            std::string doneMessage;
            if (shown->isPinnedToProfile())
            {
                services().posts.unpinFromProfile(postId, services().me());
                doneMessage = "Unpinned from your profile.";
            }
            else
            {
                services().posts.pinToProfile(postId, services().me());
                doneMessage = "Pinned to the top of your profile.";
            }
            if (ErrorState::hasError())
            {
                manager.showToast(ErrorState::getMessage());
                ErrorState::clear();
            }
            else
            {
                manager.showToast(doneMessage);
            }
            return;
        }
        if (archiveMenuButton.isVisible() && archiveMenuButton.wasClicked())
        {
            menuOpen = false;
            std::string doneMessage;
            if (shown->isArchived())
            {
                services().posts.unarchivePost(postId, services().me());
                doneMessage = "Restored to your profile.";
            }
            else
            {
                services().posts.archivePost(postId, services().me());
                doneMessage = "Archived. Only you can see it now.";
            }
            if (ErrorState::hasError())
            {
                manager.showToast(ErrorState::getMessage());
                ErrorState::clear();
            }
            else
            {
                manager.showToast(doneMessage);
            }
            return;
        }
        if (editMenuButton.wasClicked())
        {
            menuOpen = false;
            editing = true;
            Post* post = services().posts.findPost(postId);
            if (post != nullptr)
            {
                captionEditBox.setText(post->getCaption());
            }
            captionEditBox.setFocused(true);
            scroll.scrollToTop();
        }
        else if (deleteMenuButton.wasClicked())
        {
            menuOpen = false;
            manager.askToConfirm(this, DELETE_REQUEST, "Delete post?",
                                 "The post and its comments will be removed. You can undo this for a few seconds.",
                                 "Delete", true);
        }
        else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) &&
                 !CheckCollisionPointRec(GetMousePosition(), panel) &&
                 GetMousePosition().y > area.y)
        {
            menuOpen = false;   // clicking anywhere else closes the menu
        }
        return;
    }

    layoutScreen(area, true);

    // ----- Input -----
    if (editing)
    {
        scroll.beginInput();
        captionEditBox.update();
        cancelEditButton.update();
        saveEditButton.update();
        scroll.endInput();
        if (saveEditButton.wasClicked() || captionEditBox.wasSubmitted())
        {
            services().posts.editCaption(postId, services().me(), captionEditBox.getText());
            if (ErrorState::hasError())
            {
                captionEditBox.setError(ErrorState::getMessage());
                ErrorState::clear();
            }
            else
            {
                editing = false;
                manager.showToast("Caption updated");
                refresh();
                layoutAll(area);
            }
        }
        else if (cancelEditButton.wasClicked())
        {
            editing = false;
        }
    }

    scroll.beginInput();
    card.update();
    if (card.isVideo())
    {
        player.setBounds(card.getPictureArea());   // the video covers the thumbnail
        if (player.isLoaded())
        {
            player.update();
        }
    }
    for (std::size_t i = 0; i < rowCommentIds.size(); i++)
    {
        rowTexts[i].update();
        likeButtons[i].update();
        replyButtons[i].update();
        deleteButtons[i].update();
        toggleButtons[i].update();
    }
    scroll.endInput();

    commentBox.update();
    sendButton.update();
    if (replyingTo != -1)
    {
        cancelReplyButton.update();
    }

    // ----- React -----
    bool changed = handleCard(card, "", false);
    if (card.wasPlayRequested() && !player.isLoaded())
    {
        startVideo();
    }
    if (card.wasOpenRequested())
    {
        commentBox.setFocused(true);   // the comment icon here means "write a comment"
    }

    AppServices& app = services();
    for (std::size_t i = 0; i < rowCommentIds.size(); i++)
    {
        int commentId = rowCommentIds[i];
        if (!rowTexts[i].getClickedLink().empty())
        {
            openLink(rowTexts[i].getClickedLink());
        }
        // I3: the comment keeps its own like list and count (Likeable).
        if (likeButtons[i].wasClicked())
        {
            // Liking (not un-liking): this comment's heart pops. The pop is kept
            // here by comment Id, because the rows are rebuilt below.
            if (!likeButtons[i].isSelected())
            {
                poppedCommentId = commentId;
                commentHeartPop.snapTo(0.6f);
                commentHeartPop.springTo(1.0f, 600.0f, 14.0f);
            }
            app.posts.toggleCommentLike(postId, commentId, app.me());
            changed = true;
        }
        if (replyButtons[i].wasClicked())
        {
            replyingTo = commentId;
            replyingToName = commenterName(rowAuthorIds[i]);
            commentBox.setFocused(true);
        }
        if (toggleButtons[i].wasClicked())
        {
            toggleOpen(commentId);
            changed = true;
        }
        if (deleteButtons[i].wasClicked())
        {
            if (app.posts.deleteComment(postId, commentId, app.me()))
            {
                manager.showToast("Comment deleted");
                if (replyingTo == commentId)
                {
                    replyingTo = -1;
                }
            }
            changed = true;
        }
    }

    if (replyingTo != -1 && cancelReplyButton.wasClicked())
    {
        replyingTo = -1;
    }
    if (sendButton.wasClicked() || commentBox.wasSubmitted())
    {
        sendComment();
        changed = true;
    }

    // The lists changed: rebuild the rows and place them again now, so
    // draw() never uses a row that no longer exists.
    if (changed)
    {
        refresh();
        if (!postMissing)
        {
            layoutAll(area);
        }
    }
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

// "Reply", "Delete" and "View replies" are quiet labels (no button shape);
// they brighten while the mouse is on them. The Buttons still do the clicking.
void PostDetailScreen::drawSmallAction(const Button& button, bool danger) const
{
    if (!button.isVisible())
    {
        return;
    }
    const Theme& theme = Theme::current();
    Rectangle area = button.getBounds();
    Color colour = Widget::toRaylib(theme.getTextMuted());
    if (button.isHovered())
    {
        colour = Widget::toRaylib(theme.getTextMain());
        if (danger)
        {
            colour = Widget::toRaylib(theme.getDanger());
        }
    }
    Fonts::drawText(button.getText(), area.x + 8.0f, area.y + (area.height - SMALL_ACTION_FONT) / 2.0f,
                    SMALL_ACTION_FONT, colour, true);
}

// The comment's heart (feature I3): outline, or solid pink when liked, with
// the count under it. The comment that was just liked pops.
void PostDetailScreen::drawCommentHeart(int row) const
{
    const Theme& theme = Theme::current();
    const Button& button = likeButtons[row];
    Rectangle heart = button.getBounds();
    Vector2 centre = { heart.x + heart.width / 2.0f, heart.y + heart.height / 2.0f };
    if (button.isHovered())
    {
        DrawCircleV(centre, heart.width / 2.0f, Widget::toRaylib(theme.getPrimarySoft()));
    }
    float scale = 1.0f;
    if (rowCommentIds[row] == poppedCommentId)
    {
        scale = commentHeartPop.get();
    }
    Color colour = Widget::toRaylib(theme.getTextMuted());
    if (button.isSelected())
    {
        colour = Widget::toRaylib(theme.getLike());
    }
    Icons::draw(Icons::HEART, centre, 16.0f * scale, colour, button.isSelected());

    std::string count = std::to_string(rowLikes[row]);
    Fonts::drawText(count, heart.x + (heart.width - Fonts::measureWidth(count, Theme::FONT_FINE)) / 2.0f,
                    heart.y + heart.height, Theme::FONT_FINE, Widget::toRaylib(theme.getTextMuted()));
}

void PostDetailScreen::drawRow(int row) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Rectangle cardArea = card.getBounds();
    int depth = rowDepth[row];
    if (depth > MAX_VISIBLE_DEPTH)
    {
        depth = MAX_VISIBLE_DEPTH;
    }
    float indent = depth * REPLY_INDENT;
    float x = cardArea.x;
    float y = rowY[row];

    // Replies: a thin thread line down from the parent's avatar column
    // (Threads style), so it is clear which comment they answer.
    if (depth > 0)
    {
        float lineX = x + 16.0f + indent - REPLY_INDENT + 16.0f;
        float rowBottom = y + 44.0f;
        if (row + 1 < static_cast<int>(rowY.size()))
        {
            rowBottom = rowY[row + 1];
        }
        DrawLineEx({ lineX, y - 4.0f }, { lineX, rowBottom - 4.0f }, 1.5f, Widget::toRaylib(theme.getThreadLine()));
    }

    Account* author = app.users.findAccount(rowAuthorIds[row]);
    std::string name = commenterName(rowAuthorIds[row]);
    Avatar avatar(name);
    if (author != nullptr && name == author->getDisplayName())   // no picture for a hidden author
    {
        avatar.setImage(author->getAvatarName());
    }
    avatar.setBounds({ x + 16.0f + indent, y + 6.0f, 32.0f, 32.0f });
    avatar.draw();

    // Name (semi-bold) and time (muted) on one line, then the text.
    float textX = x + 56.0f + indent;
    Fonts::drawText(name, textX, y + 6.0f, COMMENT_FONT, Widget::toRaylib(theme.getTextMain()), true);
    float nameWidth = Fonts::measureWidth(name, COMMENT_FONT, true);
    Fonts::drawText(rowTimes[row], textX + nameWidth + 8.0f, y + 7.0f, Theme::FONT_META,
                    Widget::toRaylib(theme.getTextMuted()));
    rowTexts[row].draw();

    drawSmallAction(replyButtons[row], false);
    drawSmallAction(deleteButtons[row], true);

    // "View 2 replies": a short line, then the label (Instagram style).
    const Button& toggle = toggleButtons[row];
    if (toggle.isVisible())
    {
        Rectangle area = toggle.getBounds();
        float middleY = area.y + area.height / 2.0f;
        DrawLineEx({ area.x + 8.0f, middleY }, { area.x + 8.0f + THREAD_LINE_LENGTH, middleY }, 1.0f,
                   Widget::toRaylib(theme.getThreadLine()));
        Color colour = Widget::toRaylib(theme.getTextMuted());
        if (toggle.isHovered())
        {
            colour = Widget::toRaylib(theme.getTextMain());
        }
        Fonts::drawText(toggle.getText(), area.x + 8.0f + THREAD_LINE_LENGTH + 12.0f,
                        middleY - SMALL_ACTION_FONT / 2.0f, SMALL_ACTION_FONT, colour, true);
    }

    drawCommentHeart(row);
}

// The send arrow turns link-blue when there is something to send.
void PostDetailScreen::drawSendButton() const
{
    const Theme& theme = Theme::current();
    Rectangle area = sendButton.getBounds();
    Vector2 centre = { area.x + area.width / 2.0f, area.y + area.height / 2.0f };
    if (sendButton.isHovered())
    {
        DrawCircleV(centre, area.width / 2.0f, Widget::toRaylib(theme.getPrimarySoft()));
    }
    Color colour = Widget::toRaylib(theme.getTextFaint());
    if (!commentBox.getText().empty())
    {
        colour = Widget::toRaylib(theme.getLink());
    }
    Icons::draw(Icons::SEND, centre, 22.0f, colour);
}
void PostDetailScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();

    if (pendingDelete != nullptr)
    {
        int seconds = static_cast<int>(undoSecondsLeft + 0.99f);
        drawEmptyState(area, Icons::CLOSE, "Post deleted",
                       "Use Undo within " + std::to_string(seconds) + " seconds to bring it back.");
        return;
    }
    if (postMissing)
    {
        drawEmptyState(area, Icons::CLOSE, "Post not available",
                       "It was deleted, or you can no longer see it.");
        return;
    }

    scroll.beginDraw();

    if (editing)
    {
        // The edit panel is a card above the post.
        UiDraw::card({ area.x + 8.0f, editPanelY + 4.0f, area.width - 16.0f, EDIT_PANEL_HEIGHT - 12.0f },
                     static_cast<float>(Theme::RADIUS_CARD));
        Fonts::drawText("Edit caption", area.x + Theme::SPACE_L, editPanelY + 13.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        captionEditBox.draw();
        cancelEditButton.draw();
        saveEditButton.draw();
    }

    card.draw();
    if (player.isLoaded())
    {
        player.draw();
    }

    if (showStats)
    {
        // Only the author sees this: the post's own recorded numbers.
        Rectangle box = { area.x + Theme::SPACE_L, statsY, area.width - Theme::SPACE_L * 2.0f, 54.0f };
        UiDraw::card(box, 12.0f);
        std::string line1 = std::to_string(postStats.views) + (postStats.views == 1 ? " view" : " views") +
                            " - reached " + std::to_string(postStats.uniqueViewers) +
                            (postStats.uniqueViewers == 1 ? " person" : " people");
        std::string line2 = std::to_string(postStats.shares) + (postStats.shares == 1 ? " share - " : " shares - ") +
                            std::to_string(postStats.saves) + (postStats.saves == 1 ? " save" : " saves");
        if (postStats.views > 0)
        {
            line2 += " - " + std::to_string(static_cast<int>(postStats.engagementRate + 0.5f)) + "% engagement";
        }
        Fonts::drawText("Insights", box.x + 12.0f, box.y + 8.0f, Theme::FONT_META,
                        Widget::toRaylib(theme.getTextMuted()), true);
        Fonts::drawText(Fonts::fitText(line1, box.width - 100.0f, Theme::FONT_META), box.x + 84.0f, box.y + 8.0f,
                        Theme::FONT_META, Widget::toRaylib(theme.getTextMain()));
        Fonts::drawText(Fonts::fitText(line2, box.width - 100.0f, Theme::FONT_META), box.x + 84.0f, box.y + 28.0f,
                        Theme::FONT_META, Widget::toRaylib(theme.getTextMain()));
    }

    // "Comments" with the count beside it in a quieter colour.
    Fonts::drawText("Comments", area.x + Theme::SPACE_L, commentsTitleY, Theme::FONT_BODY,
                    Widget::toRaylib(theme.getTextMain()), true);
    Fonts::drawText(std::to_string(commentTotal), area.x + Theme::SPACE_L + Fonts::measureWidth("Comments", Theme::FONT_BODY, true) + 8.0f,
                    commentsTitleY, Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));
    for (std::size_t i = 0; i < rowCommentIds.size(); i++)
    {
        drawRow(static_cast<int>(i));
    }
    if (rowCommentIds.empty())
    {
        Icons::draw(Icons::COMMENT, { area.x + Theme::SPACE_L + 9.0f, commentsTitleY + 40.0f }, 18.0f,
                    Widget::toRaylib(theme.getTextFaint()));
        Fonts::drawText("No comments yet. Be the first!", area.x + Theme::SPACE_L + 26.0f, commentsTitleY + 32.0f,
                        Theme::FONT_BODY, Widget::toRaylib(theme.getTextMuted()));
    }

    scroll.endDraw();
    scroll.draw();

    // Composer bar at the bottom.
    float composerHeight = COMPOSER_HEIGHT;
    if (replyingTo != -1)
    {
        composerHeight += REPLY_LABEL_HEIGHT;
    }
    Rectangle composer = { area.x, area.y + area.height - composerHeight, area.width, composerHeight };
    DrawRectangleRec(composer, Widget::toRaylib(theme.getBackground()));
    UiDraw::hairline(composer.x, composer.y, composer.width);
    if (replyingTo != -1)
    {
        // "Replying to" quietly, the name in semi-bold.
        float labelX = composer.x + Theme::SPACE_L;
        Fonts::drawText("Replying to", labelX, composer.y + 8.0f, Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
        Fonts::drawText(replyingToName, labelX + Fonts::measureWidth("Replying to ", Theme::FONT_META), composer.y + 8.0f,
                        Theme::FONT_META, Widget::toRaylib(theme.getTextMain()), true);
        cancelReplyButton.draw();
    }
    commentBox.draw();
    drawSendButton();

    // Owner menu, drawn on top of everything.
    if (menuOpen)
    {
        Rectangle panel = { area.x + area.width - 188.0f, area.y + 6.0f, 176.0f, 96.0f };
        if (pinMenuButton.isVisible())
        {
            panel.height += 44.0f;   // P9
        }
        if (archiveMenuButton.isVisible())
        {
            panel.height += 44.0f;
        }
        UiDraw::raisedCard(panel, static_cast<float>(Theme::RADIUS_CARD));   // soft shadow + hairline
        editMenuButton.draw();
        if (pinMenuButton.isVisible())
        {
            pinMenuButton.draw();
        }
        if (archiveMenuButton.isVisible())
        {
            archiveMenuButton.draw();
        }
        deleteMenuButton.draw();
    }
}

// The name shown for a commenter. On an ANONYMOUS post the author's own
// comments say "Anonymous (author)", so replying does not reveal them.
std::string PostDetailScreen::commenterName(int accountId) const
{
    AppServices& app = services();
    Post* post = app.posts.findPost(postId);
    if (post != nullptr && post->isAnonymous() && accountId == post->getAuthorId())
    {
        return "Anonymous (author)";
    }
    return app.users.getDisplayName(accountId);
}
