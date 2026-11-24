#include "ui/screens/PostDetailScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/Widget.h"

static const float COMPOSER_HEIGHT = 64.0f;
static const float REPLY_LABEL_HEIGHT = 28.0f;
static const float REPLY_INDENT = 40.0f;
static const float EDIT_PANEL_HEIGHT = 146.0f;
static const int COMMENT_FONT = 14;
static const float UNDO_SECONDS = 5.0f;

PostDetailScreen::PostDetailScreen(ScreenManager& screenManager, int samplePostIndex)
    : Screen(screenManager),
      postIndex(samplePostIndex),
      commentsTitleY(0.0f),
      commentBox("Add a comment..."),
      sendButton("", Button::ICON),
      cancelReplyButton("", Button::ICON),
      replyingTo(-1),
      menuOpen(false),
      editMenuButton("Edit caption", Button::TEXT),
      deleteMenuButton("Delete post", Button::TEXT),
      editing(false),
      captionEditBox("Caption"),
      saveEditButton("Save", Button::PRIMARY),
      cancelEditButton("Cancel", Button::SECONDARY),
      editPanelY(0.0f),
      deleted(false),
      undoSecondsLeft(0.0f)
{
    SampleContent::loadPost(postIndex, card);
    card.setShowCommentLink(false);

    sendButton.setIcon(Icons::SEND);
    sendButton.setTooltip("Send");
    cancelReplyButton.setIcon(Icons::CLOSE);
    cancelReplyButton.setTooltip("Cancel reply");
    commentBox.setMaxLength(200);
    captionEditBox.setMaxLength(200);

    // Sample comments: two of them have replies.
    addComment("Hamza Khan", "This looks amazing!", 3, -1);
    addComment("Sara Ahmed", "Agreed, great work.", 1, 0);
    addComment("Ayesha Rehman", "Thank you both!", 2, 0);
    addComment("Dr. Imran Ali", "Well done, keep it up. #fastlife", 5, -1);
    addComment("Ayesha Rehman", "I'll share more next week.", 0, -1);
    card.setCommentCount(static_cast<int>(commentTexts.size()));
}

std::string PostDetailScreen::getTitle() const
{
    return "Post";
}

// Only the author may edit or delete the post (feature P5). In Stage 3 this
// is a virtual permission question on the Account (an Admin may delete any post).
bool PostDetailScreen::isOwner() const
{
    return card.getAuthorName() == SampleContent::getCurrentUserName();
}

// Feature P5: an Admin may delete any post (but only the owner may edit it).
// In Stage 3 this is a virtual permission question on the Account.
bool PostDetailScreen::canDelete() const
{
    return isOwner() || SampleContent::getPersonType(SampleContent::getCurrentUser()) == "Admin";
}

void PostDetailScreen::addTopBarActions(TopBar& bar) const
{
    if (canDelete() && !deleted)
    {
        bar.setIconAction(0, Icons::DOTS, "Post options");
    }
}

void PostDetailScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        menuOpen = !menuOpen;
    }
}

// The answer to "Delete post?" (asked through the shared dialog).
void PostDetailScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId == DELETE_REQUEST && confirmed)
    {
        deleted = true;
        undoSecondsLeft = UNDO_SECONDS;
        manager.showToast("Post deleted", "Undo", this, UNDO_ACTION, UNDO_SECONDS);
    }
}

// "Undo" on the toast brings the post back (feature I7).
void PostDetailScreen::onToastAction(int actionId)
{
    if (actionId == UNDO_ACTION && deleted)
    {
        deleted = false;
        manager.showToast("Post restored");
    }
}

// ---------------------------------------------------------------------------
// Comment list
// ---------------------------------------------------------------------------

void PostDetailScreen::addComment(const std::string& author, const std::string& text, int likes, int parent)
{
    commentAuthors.push_back(author);
    commentTexts.push_back(text);
    commentLikes.push_back(likes);
    commentLiked.push_back(false);
    commentParents.push_back(parent);
    repliesOpen.push_back(false);
    commentY.push_back(0.0f);

    Button likeButton("", Button::ICON);
    likeButton.setIcon(Icons::HEART);
    likeButton.setTooltip("Like comment");
    likeButtons.push_back(likeButton);
    replyButtons.push_back(Button("Reply", Button::TEXT));
    deleteButtons.push_back(Button("Delete", Button::TEXT));
    toggleButtons.push_back(Button("", Button::TEXT));
}

// Removes one comment. A comment owns its replies, so they are removed first.
void PostDetailScreen::removeComment(int index)
{
    // Remove replies from the back to the front, so the indexes of the
    // replies not yet removed do not change.
    for (int i = static_cast<int>(commentTexts.size()) - 1; i >= 0; i--)
    {
        if (commentParents[i] == index)
        {
            removeComment(i);
            if (i < index)
            {
                index--;   // our own position moved one place forward
            }
        }
    }

    commentAuthors.erase(commentAuthors.begin() + index);
    commentTexts.erase(commentTexts.begin() + index);
    commentLikes.erase(commentLikes.begin() + index);
    commentLiked.erase(commentLiked.begin() + index);
    commentParents.erase(commentParents.begin() + index);
    repliesOpen.erase(repliesOpen.begin() + index);
    commentY.erase(commentY.begin() + index);
    likeButtons.erase(likeButtons.begin() + index);
    replyButtons.erase(replyButtons.begin() + index);
    deleteButtons.erase(deleteButtons.begin() + index);
    toggleButtons.erase(toggleButtons.begin() + index);

    // Replies after the removed comment point one place further forward now.
    for (std::size_t i = 0; i < commentParents.size(); i++)
    {
        if (commentParents[i] > index)
        {
            commentParents[i]--;
        }
    }
    if (replyingTo == index)
    {
        replyingTo = -1;
    }
    else if (replyingTo > index)
    {
        replyingTo--;
    }
}

int PostDetailScreen::countReplies(int parentIndex) const
{
    int count = 0;
    for (std::size_t i = 0; i < commentParents.size(); i++)
    {
        if (commentParents[i] == parentIndex)
        {
            count++;
        }
    }
    return count;
}

float PostDetailScreen::layoutComments(float x, float y, float width)
{
    visibleComments.clear();

    for (std::size_t top = 0; top < commentTexts.size(); top++)
    {
        if (commentParents[top] != -1)
        {
            continue;   // replies are placed under their comment below
        }

        // The comment, followed by its replies if they are shown.
        std::vector<int> toPlace;
        toPlace.push_back(static_cast<int>(top));
        if (repliesOpen[top])
        {
            for (std::size_t r = 0; r < commentTexts.size(); r++)
            {
                if (commentParents[r] == static_cast<int>(top))
                {
                    toPlace.push_back(static_cast<int>(r));
                }
            }
        }

        for (std::size_t k = 0; k < toPlace.size(); k++)
        {
            int i = toPlace[k];
            float indent = 0.0f;
            if (commentParents[i] != -1)
            {
                indent = REPLY_INDENT;
            }
            float textX = x + 56.0f + indent;
            float textWidth = width - 56.0f - indent - 56.0f;
            std::vector<std::string> lines = Fonts::wrapText(commentTexts[i], textWidth, COMMENT_FONT);

            commentY[i] = y;
            float actionsY = y + 6.0f + 18.0f + lines.size() * 19.0f + 2.0f;
            likeButtons[i].setBounds({ x + width - 48.0f, y + 6.0f, 30.0f, 30.0f });
            replyButtons[i].setBounds({ textX - 8.0f, actionsY, 58.0f, 26.0f });
            deleteButtons[i].setBounds({ textX + 54.0f, actionsY, 64.0f, 26.0f });
            deleteButtons[i].setVisible(commentAuthors[i] == SampleContent::getCurrentUserName());
            visibleComments.push_back(i);
            y = actionsY + 26.0f + 8.0f;
        }

        // "View 2 replies" / "Hide replies" under a comment that has replies.
        int replies = countReplies(static_cast<int>(top));
        toggleButtons[top].setVisible(replies > 0);
        if (replies > 0)
        {
            std::string text = "Hide replies";
            if (!repliesOpen[top])
            {
                text = "View " + std::to_string(replies) + " replies";
                if (replies == 1)
                {
                    text = "View 1 reply";
                }
            }
            toggleButtons[top].setText(text);
            float buttonWidth = Fonts::measureWidth(text, Theme::FONT_BODY, true) + 16.0f;
            toggleButtons[top].setBounds({ x + 56.0f - 8.0f, y - 4.0f, buttonWidth, 26.0f });
            y += 28.0f;
        }
    }
    return y;
}

void PostDetailScreen::sendComment()
{
    std::string text = commentBox.getText();
    if (text.empty())
    {
        return;
    }

    // A reply always belongs to a normal comment (replies are one level deep).
    int parent = -1;
    if (replyingTo != -1)
    {
        parent = replyingTo;
        if (commentParents[replyingTo] != -1)
        {
            parent = commentParents[replyingTo];
        }
        repliesOpen[parent] = true;
    }

    addComment(SampleContent::getCurrentUserName(), text, 0, parent);
    card.setCommentCount(static_cast<int>(commentTexts.size()));
    commentBox.setText("");
    replyingTo = -1;
}

// ---------------------------------------------------------------------------
// Update
// ---------------------------------------------------------------------------

void PostDetailScreen::update(Rectangle area)
{
    // Deleted: only wait for Undo, then close the screen.
    if (deleted)
    {
        undoSecondsLeft -= GetFrameTime();
        if (undoSecondsLeft <= 0.0f)
        {
            manager.goBack();
        }
        return;
    }

    // Owner menu: while it is open, only the menu reacts.
    if (menuOpen)
    {
        Rectangle panel = { area.x + area.width - 188.0f, area.y + 6.0f, 176.0f, 96.0f };
        editMenuButton.setBounds({ panel.x + 8.0f, panel.y + 8.0f, panel.width - 16.0f, 36.0f });
        deleteMenuButton.setBounds({ panel.x + 8.0f, panel.y + 52.0f, panel.width - 16.0f, 36.0f });
        editMenuButton.setEnabled(isOwner());   // only the owner edits the caption
        editMenuButton.setTooltip("Only the author can edit the caption");
        editMenuButton.update();
        deleteMenuButton.update();

        if (editMenuButton.wasClicked())
        {
            menuOpen = false;
            editing = true;
            captionEditBox.setText(card.getCaption());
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

    // Composer area at the bottom (taller while replying).
    float composerHeight = COMPOSER_HEIGHT;
    if (replyingTo != -1)
    {
        composerHeight += REPLY_LABEL_HEIGHT;
    }
    Rectangle listArea = { area.x, area.y, area.width, area.height - composerHeight };
    scroll.setBounds(listArea);
    scroll.update();

    // Layout of the scrolling part: edit panel, the post, the comments.
    float x = area.x;
    float y = scroll.getContentTop();
    if (editing)
    {
        editPanelY = y;
        captionEditBox.setBounds({ x + Theme::SPACE_L, y + 38.0f, area.width - Theme::SPACE_L * 2.0f, 44.0f });
        float buttonWidth = (area.width - Theme::SPACE_L * 2.0f - Theme::SPACE_M) / 2.0f;
        cancelEditButton.setBounds({ x + Theme::SPACE_L, y + 94.0f, buttonWidth, 38.0f });
        saveEditButton.setBounds({ x + Theme::SPACE_L + buttonWidth + Theme::SPACE_M, y + 94.0f, buttonWidth, 38.0f });
        y += EDIT_PANEL_HEIGHT;
    }
    y += card.layoutCard(x, y, area.width) + 8.0f;
    commentsTitleY = y + 8.0f;
    y += 34.0f;
    y = layoutComments(x, y, area.width);
    scroll.setContentHeight(y + Theme::SPACE_L - scroll.getContentTop());

    // Composer widgets (fixed at the bottom, outside the scroll view).
    float composerTop = area.y + area.height - composerHeight;
    float rowY = composerTop;
    if (replyingTo != -1)
    {
        cancelReplyButton.setBounds({ x + area.width - 40.0f, composerTop + 2.0f, 26.0f, 26.0f });
        rowY += REPLY_LABEL_HEIGHT;
    }
    commentBox.setBounds({ x + 12.0f, rowY + 10.0f, area.width - 12.0f - 60.0f, 44.0f });
    sendButton.setBounds({ x + area.width - 52.0f, rowY + 12.0f, 40.0f, 40.0f });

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
            card.setCaption(captionEditBox.getText());
            editing = false;
            manager.showToast("Caption updated");
        }
        else if (cancelEditButton.wasClicked())
        {
            editing = false;
        }
    }

    scroll.beginInput();
    card.update();
    for (std::size_t k = 0; k < visibleComments.size(); k++)
    {
        int i = visibleComments[k];
        likeButtons[i].setSelected(commentLiked[i]);
        likeButtons[i].update();
        replyButtons[i].update();
        deleteButtons[i].update();
    }
    for (std::size_t i = 0; i < toggleButtons.size(); i++)
    {
        if (commentParents[i] == -1)
        {
            toggleButtons[i].update();
        }
    }
    scroll.endInput();

    commentBox.update();
    sendButton.update();
    if (replyingTo != -1)
    {
        cancelReplyButton.update();
    }

    // ----- React -----
    openLink(card.getClickedLink());
    if (card.wasAuthorClicked())
    {
        openAuthor(card.getAuthorName());
    }

    int commentToDelete = -1;
    for (std::size_t k = 0; k < visibleComments.size(); k++)
    {
        int i = visibleComments[k];
        // Comment like (feature I3): one place changes the state and the count together.
        if (likeButtons[i].wasClicked())
        {
            commentLiked[i] = !commentLiked[i];
            if (commentLiked[i])
            {
                commentLikes[i]++;
            }
            else
            {
                commentLikes[i]--;
            }
        }
        if (replyButtons[i].wasClicked())
        {
            replyingTo = i;
            commentBox.setFocused(true);
        }
        if (deleteButtons[i].wasClicked())
        {
            commentToDelete = i;
        }
    }
    for (std::size_t i = 0; i < toggleButtons.size(); i++)
    {
        if (commentParents[i] == -1 && toggleButtons[i].wasClicked())
        {
            repliesOpen[i] = !repliesOpen[i];
        }
    }

    // Deleting changes the lists, so it is done after the loops above.
    if (commentToDelete != -1)
    {
        removeComment(commentToDelete);
        card.setCommentCount(static_cast<int>(commentTexts.size()));
        manager.showToast("Comment deleted");

        // The positions worked out above still include the removed comment.
        // Work them out again now, so draw() never uses an index that no
        // longer exists.
        Rectangle cardArea = card.getBounds();
        float listEnd = layoutComments(cardArea.x, commentsTitleY + 26.0f, cardArea.width);
        scroll.setContentHeight(listEnd + Theme::SPACE_L - scroll.getContentTop());
    }

    if (replyingTo != -1 && cancelReplyButton.wasClicked())
    {
        replyingTo = -1;
    }
    if (sendButton.wasClicked() || commentBox.wasSubmitted())
    {
        sendComment();
    }
}

// ---------------------------------------------------------------------------
// Draw
// ---------------------------------------------------------------------------

void PostDetailScreen::drawComment(int index) const
{
    const Theme& theme = Theme::current();
    Rectangle cardArea = card.getBounds();
    float x = cardArea.x;
    float width = cardArea.width;
    float indent = 0.0f;
    if (commentParents[index] != -1)
    {
        indent = REPLY_INDENT;
    }
    float y = commentY[index];

    Avatar avatar(commentAuthors[index]);
    avatar.setBounds({ x + 16.0f + indent, y + 6.0f, 32.0f, 32.0f });
    avatar.draw();

    float textX = x + 56.0f + indent;
    Fonts::drawText(commentAuthors[index], textX, y + 6.0f, Theme::FONT_CAPTION + 1,
                    Widget::toRaylib(theme.getTextMain()), true);
    std::vector<std::string> lines = Fonts::wrapText(commentTexts[index], width - 56.0f - indent - 56.0f, COMMENT_FONT);
    for (std::size_t i = 0; i < lines.size(); i++)
    {
        Fonts::drawText(lines[i], textX, y + 24.0f + i * 19.0f, COMMENT_FONT, Widget::toRaylib(theme.getTextMain()));
    }

    replyButtons[index].draw();
    deleteButtons[index].draw();

    // Heart with the comment's own like count under it (feature I3).
    likeButtons[index].draw();
    Rectangle heart = likeButtons[index].getBounds();
    std::string count = std::to_string(commentLikes[index]);
    Fonts::drawText(count, heart.x + (heart.width - Fonts::measureWidth(count, 11)) / 2.0f,
                    heart.y + heart.height, 11, Widget::toRaylib(theme.getTextMuted()));
}

void PostDetailScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();

    if (deleted)
    {
        int seconds = static_cast<int>(undoSecondsLeft + 0.99f);
        drawEmptyState(area, Icons::CLOSE, "Post deleted",
                       "Use Undo within " + std::to_string(seconds) + " seconds to bring it back.");
        return;
    }

    scroll.beginDraw();

    if (editing)
    {
        DrawRectangleRec({ area.x, editPanelY, area.width, EDIT_PANEL_HEIGHT - 8.0f },
                         Widget::toRaylib(theme.getSurface()));
        drawSectionTitle("EDIT CAPTION", area.x + Theme::SPACE_L, editPanelY + 14.0f);
        captionEditBox.draw();
        cancelEditButton.draw();
        saveEditButton.draw();
    }

    card.draw();

    drawSectionTitle("COMMENTS (" + std::to_string(commentTexts.size()) + ")", area.x + Theme::SPACE_L, commentsTitleY);
    for (std::size_t k = 0; k < visibleComments.size(); k++)
    {
        drawComment(visibleComments[k]);
    }
    for (std::size_t i = 0; i < toggleButtons.size(); i++)
    {
        if (commentParents[i] == -1)
        {
            toggleButtons[i].draw();
        }
    }
    if (commentTexts.empty())
    {
        Fonts::drawText("No comments yet. Be the first!", area.x + Theme::SPACE_L, commentsTitleY + 30.0f,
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
    DrawRectangleRec(composer, Widget::toRaylib(theme.getSurface()));
    drawDivider(composer.x, composer.y, composer.width);
    if (replyingTo != -1)
    {
        Fonts::drawText("Replying to " + commentAuthors[replyingTo], composer.x + Theme::SPACE_L, composer.y + 8.0f,
                        Theme::FONT_CAPTION + 1, Widget::toRaylib(theme.getPrimary()), true);
        cancelReplyButton.draw();
    }
    commentBox.draw();
    sendButton.draw();

    // Owner menu, drawn on top of everything.
    if (menuOpen)
    {
        Rectangle panel = { area.x + area.width - 188.0f, area.y + 6.0f, 176.0f, 96.0f };
        Widget::drawRoundedRect({ panel.x, panel.y + 2.0f, panel.width, panel.height }, 12.0f,
                                Widget::toRaylib(theme.getOverlay(), 0.5f));
        Widget::drawRoundedRect(panel, 12.0f, Widget::toRaylib(theme.getSurface()));
        Widget::drawRoundedOutline(panel, 12.0f, 1.0f, Widget::toRaylib(theme.getBorder()));
        editMenuButton.draw();
        deleteMenuButton.draw();
    }
}
