#pragma once

#include <string>
#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/PostCard.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// PostDetailScreen (screen 05) - one post with its comments.
//   - Comments and replies (feature I2): add a comment, reply to one,
//     show/hide replies, delete your own. A comment holds its replies, so
//     deleting a comment also deletes its replies.
//   - Comment likes (feature I3): each comment has its own heart and count.
//   - Edit and delete (feature P5): the owner gets a "..." menu with
//     "Edit caption" and "Delete post" (after an "Are you sure?" dialog);
//     an Admin account may delete any post, but only the owner may edit.
//   - Undo delete (feature I7): after deleting, an "Undo" toast is shown for
//     five seconds; if it is not used, the screen closes.
//
// Stage 2 keeps the comments in simple lists inside this screen. In Stage 3
// they become Comment objects owned by the post, and deleting becomes an
// action object that knows how to undo itself.
class PostDetailScreen : public Screen
{
public:
    PostDetailScreen(ScreenManager& screenManager, int samplePostIndex);

    std::string getTitle() const override;
    void addTopBarActions(TopBar& bar) const override;
    void onTopBarAction(int slot) override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onToastAction(int actionId) override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    static const int DELETE_REQUEST = 1;
    static const int UNDO_ACTION = 1;

    bool isOwner() const;
    bool canDelete() const;   // the owner, or any Admin account (feature P5)
    void addComment(const std::string& author, const std::string& text, int likes, int parent);
    void removeComment(int index);
    int countReplies(int parentIndex) const;
    float layoutComments(float x, float y, float width);
    void sendComment();
    void drawComment(int index) const;

    int postIndex;
    PostCard card;
    ScrollView scroll;

    // Comments, stored as parallel lists: entry i of every list belongs to
    // comment i. parent = -1 for a normal comment, otherwise the index of
    // the comment it replies to.
    std::vector<std::string> commentAuthors;
    std::vector<std::string> commentTexts;
    std::vector<int> commentLikes;
    std::vector<bool> commentLiked;
    std::vector<int> commentParents;
    std::vector<bool> repliesOpen;
    std::vector<Button> likeButtons;
    std::vector<Button> replyButtons;
    std::vector<Button> deleteButtons;
    std::vector<Button> toggleButtons;

    // Layout results
    std::vector<int> visibleComments;   // in the order they are shown
    std::vector<float> commentY;        // top of each comment (by index)
    float commentsTitleY;

    // Writing a comment
    TextBox commentBox;
    Button sendButton;
    Button cancelReplyButton;
    int replyingTo;                     // -1 = writing a normal comment

    // Owner menu and editing (feature P5)
    bool menuOpen;
    Button editMenuButton;
    Button deleteMenuButton;
    bool editing;
    TextBox captionEditBox;
    Button saveEditButton;
    Button cancelEditButton;
    float editPanelY;

    // Deleted, waiting for a possible Undo (feature I7)
    bool deleted;
    float undoSecondsLeft;
};
