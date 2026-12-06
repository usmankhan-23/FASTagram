#pragma once

#include <string>

#include "services/PostStats.h"
#include "core/DynamicArray.h"

#include "services/DeletePostAction.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/AnimatedValue.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/LinkText.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"
#include "ui/widgets/VideoPlayer.h"

// PostDetailScreen (screen 05) - one post with its comments.
//   - Comments and replies (feature I2): add a comment, reply to any
//     comment, show/hide replies, delete your own (or any on your post).
//     A Comment holds its replies, so deleting a comment deletes its replies.
//   - Comment likes (feature I3): each comment has its own heart and count.
//   - #tags and @names in comments are links (P6), drawn with LinkText.
//   - Edit and delete (feature P5): the "..." menu shows "Edit caption" if
//     the POST says this account may edit it, and "Delete post" if the
//     account may delete it (Admins may delete any post).
//   - Undo delete (feature I7): deleting creates a DeletePostAction; an
//     "Undo" toast is shown for five seconds. Undo -> the action puts the
//     post back; otherwise the action is finished and the screen closes.
//
//   - B1: a video post plays right here, in place of its thumbnail (the
//     VideoPlayer is created empty and loads the video on the first click).
//
// The screen shows COPIES of the data (rows rebuilt by refresh()) and refers
// to the post and its comments only by Id.
//
// LOOK AND MOTION (drawing only): Threads-style comment rows with a thin
// thread line beside replies, quiet "Reply / Delete" labels, a pink comment
// heart that pops when liked, a page-coloured composer whose send arrow turns
// blue when there is text, and a raised "..." menu. The comment rows are
// rebuilt after every change, so the comment heart's pop is kept by the
// SCREEN (poppedCommentId + commentHeartPop), not by the rebuilt buttons.
//
// OWNERSHIP: "pendingDelete" (created by the PostManager with "new") is
// owned by this screen while the undo time runs; the destructor deletes it,
// which makes the delete final if Undo was not used.
class PostDetailScreen : public Screen
{
public:
    PostDetailScreen(ScreenManager& screenManager, int postId);
    ~PostDetailScreen() override;

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onToastAction(int actionId) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    std::string commenterName(int accountId) const;
    static const int DELETE_REQUEST = 1;
    static const int UNDO_ACTION = 1;

    bool canEdit() const;
    bool canDelete() const;
    void refresh();                                  // rebuilds the card and the comment rows
    void addRows(const Comment& comment, int depth); // one comment + (if open) its replies
    bool isOpen(int commentId) const;
    void toggleOpen(int commentId);
    float layoutAll(Rectangle area);
    // The list and the composer for the current window size; no scrolling
    // when allowScrolling is false (the owner menu is open).
    void layoutScreen(Rectangle area, bool allowScrolling);
    void sendComment();
    void drawRow(int row) const;
    void drawSmallAction(const Button& button, bool danger) const;   // "Reply", "Delete", "View replies"
    void drawCommentHeart(int row) const;
    void drawSendButton() const;

    int postId;
    bool postMissing;
    PostCard card;
    ScrollView scroll;
    VideoPlayer player;   // B1: plays a video post (empty for other kinds)
    void startVideo();

    // One row per comment shown (parallel lists: entry i belongs to row i).
    DynamicArray<int> rowCommentIds;
    DynamicArray<int> rowDepth;            // 0 = comment, 1 = reply, 2 = reply to a reply...
    DynamicArray<int> rowAuthorIds;
    DynamicArray<std::string> rowTimes;
    DynamicArray<int> rowLikes;
    DynamicArray<int> rowReplyCount;
    DynamicArray<bool> rowCanDelete;
    DynamicArray<LinkText> rowTexts;
    DynamicArray<Button> likeButtons;
    DynamicArray<Button> replyButtons;
    DynamicArray<Button> deleteButtons;
    DynamicArray<Button> toggleButtons;
    DynamicArray<float> rowY;
    DynamicArray<int> openCommentIds;      // comments whose replies are shown
    int commentTotal;
    float commentsTitleY;

    // Creator analytics: the author sees their own post's numbers under it.
    bool showStats;
    PostStats postStats;
    float statsY;

    // Writing a comment
    TextBox commentBox;
    Button sendButton;
    Button cancelReplyButton;
    int replyingTo;                       // comment Id, -1 = a normal comment
    std::string replyingToName;

    // Owner menu and editing (feature P5)
    bool menuOpen;
    Button editMenuButton;
    Button deleteMenuButton;
    Button pinMenuButton;       // P9: "Pin to profile" / "Unpin from profile"
    Button archiveMenuButton;   // P9: "Archive" / "Restore from archive"
    bool editing;
    TextBox captionEditBox;
    Button saveEditButton;
    Button cancelEditButton;
    float editPanelY;

    // Deleted, waiting for a possible Undo (feature I7)
    DeletePostAction* pendingDelete;
    float undoSecondsLeft;

    // Motion: the comment heart that was just liked (-1 = none) and its pop.
    int poppedCommentId;
    AnimatedValue commentHeartPop;
};
