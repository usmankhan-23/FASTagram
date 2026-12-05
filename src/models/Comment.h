#pragma once

#include <cstdint>
#include <string>
#include "core/DynamicArray.h"

#include "core/Time.h"
#include "models/Likeable.h"

// Comment is one comment on a post, or a reply to another comment (I2).
//
// COMPOSITION: a comment OWNS its replies (vector<Comment*> created with
// "new"). Deleting a comment deletes its replies through the destructor,
// so nesting works the same way at every level. A Post owns its top-level
// comments in the same way, so deleting a post takes all its comments with it.
//
// It inherits the like behaviour from Likeable (I3).
//
// In comments.dat every comment (top-level or reply) is one record holding
// its post Id and its parent comment Id (-1 for a top-level comment), so
// the tree can be rebuilt when loading. Records point to each other BY ID.
class Comment : public Likeable
{
public:
    static const std::uint8_t TAG_COMMENT = 1;
    static const int MAX_LENGTH = 300;

    // A new comment. Reports a validation error (ErrorState) if the text is empty or too long.
    Comment(int postId, int parentCommentId, int authorId, const std::string& text);
    Comment();   // for loading
    ~Comment() override;

    // Copying is forbidden: two copies would delete the same replies.
    Comment(const Comment&) = delete;
    Comment& operator=(const Comment&) = delete;

    int getId() const;
    int getPostId() const;
    int getParentId() const;
    int getAuthorId() const;
    std::string getText() const;
    Time getCreatedAt() const;

    // --- Replies (owned) ---
    void addReply(Comment* reply);                  // takes ownership
    const DynamicArray<Comment*>& getReplies() const;
    int countAllReplies() const;                    // replies of replies too

    // Finds this comment or one inside it by Id (nullptr if not found).
    Comment* findInTree(int commentId);

    // Deletes the reply with this Id (anywhere below). Returns true if found.
    bool deleteReply(int commentId);

    // Deletes every reply (at any level) written by this account, and
    // removes the account's likes (used when an account is deleted).
    void removeEverythingBy(int accountId);

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

private:
    static int nextId;

    int id;
    int postId;
    int parentId;
    int authorId;
    std::string text;
    Time createdAt;
    DynamicArray<Comment*> replies;
};
