#include "services/DeletePostAction.h"

#include "services/PostManager.h"

DeletePostAction::DeletePostAction(PostManager& postManager, Post* removedPost, int byAccountId)
    : posts(postManager),
      post(removedPost),
      deletedById(byAccountId)
{
}

DeletePostAction::~DeletePostAction()
{
    // Nobody pressed Undo before the action went away: make it final.
    finish();
}

std::string DeletePostAction::getDescription() const
{
    return "Post deleted";
}

void DeletePostAction::undo()
{
    if (post != nullptr)
    {
        posts.restorePost(post);   // the manager owns it again
        post = nullptr;
    }
}

void DeletePostAction::finish()
{
    if (post != nullptr)
    {
        posts.finishDeletingPost(post, deletedById);   // the manager deletes it
        post = nullptr;
    }
}
