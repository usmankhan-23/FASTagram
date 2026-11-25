#pragma once

#include "models/Post.h"
#include "services/UndoableAction.h"

class PostManager;

// DeletePostAction - deleting a post with a five-second "Undo" (I7, P5).
//
// When a post is deleted, the PostManager takes it out of its list and
// hands it to this action. During the undo time the post (with all its
// comments and likes) is kept here:
//   - undo()   puts the very same post back into the PostManager;
//   - finish() tells the PostManager to delete it for good: comments go
//              with it, its notifications and tag lines are removed and its
//              picture file is deleted if nothing else uses it.
//
// OWNERSHIP: while the action is waiting, IT owns the Post* (it was taken
// out of the manager's list). After undo() or finish() it owns nothing.
// If the action is destroyed while still waiting, the delete is finished.
//
// It also remembers WHO deleted the post (the owner, an Admin or a group
// moderator), so the final "post deleted" event names the right account.
class DeletePostAction : public UndoableAction
{
public:
    DeletePostAction(PostManager& postManager, Post* removedPost, int byAccountId);
    ~DeletePostAction() override;

    DeletePostAction(const DeletePostAction&) = delete;
    DeletePostAction& operator=(const DeletePostAction&) = delete;

    std::string getDescription() const override;
    void undo() override;
    void finish() override;

private:
    PostManager& posts;
    Post* post;        // owned while waiting; nullptr after undo()/finish()
    int deletedById;   // the account that deleted the post
};
