#pragma once

#include "core/SortedMap.h"
#include <string>
#include "core/DynamicArray.h"

#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "models/Comment.h"
#include "models/EventPost.h"
#include "models/Post.h"
#include "models/PostHistory.h"
#include "services/DeletePostAction.h"
#include "services/FeedOrder.h"
#include "services/FileManager.h"
#include "services/GroupManager.h"
#include "services/ImageStore.h"
#include "services/ImageUser.h"
#include "services/PostDraft.h"
#include "services/TextStore.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// PostManager owns every post and (through the posts) every comment.
//
// Features: P1-P7 posts, F1 home feed, F2 explore, F4 sorting, C1 creating,
// I1 likes, I2 comments, I3 comment likes, I7 undo delete, Q2 tag lookup,
// X2 notices, X4 lost and found, X6 group feeds, X8 post history.
//
// OWNERSHIP: every Post* in "posts" was created with "new" (by the
// PostFactory) and belongs to this manager. A post owns its comments.
// While a delete can still be undone, the post belongs to its
// DeletePostAction instead (see there). Copying the manager is forbidden.
//
// FILES: posts.dat (the manager writes each post's type tag, the post
// writes the rest), comments.dat (every comment and reply, each with its
// post Id and parent Id) and tags.txt (through the TextStore).
//
// It LISTENS for ACCOUNT_DELETED (to remove that account's posts, comments,
// likes and votes) and is an ImageUser (so pictures in use are not deleted).
class PostManager : public InteractionListener, public ImageUser
{
public:
    PostManager(EventHub& eventHub, const UserManager& userManager,
                GroupManager& groupManager, const VisibilityRule& visibilityRule,
                ImageStore& imageStore);
    ~PostManager() override;

    PostManager(const PostManager&) = delete;
    PostManager& operator=(const PostManager&) = delete;

    // --- Files ---
    // posts.dat is at version 2 (P9 added the archive and pin states). A
    // version-1 file is still read, and saved again as version 2.
    static const std::int32_t POSTS_FILE_VERSION = 2;
    bool loadPosts(const FileManager& files);
    bool loadComments(const FileManager& files);   // after loadPosts
    void savePosts(const FileManager& files);
    void saveComments(const FileManager& files);
    // tags.txt: loaded if present and valid, otherwise rebuilt from the posts.
    // Returns false if it had to be rebuilt.
    bool loadTags(const TextStore& textStore);   // P9: archived posts are left out of the index
    void saveTags(const TextStore& textStore);
    bool havePostsChanged() const;
    // For a service that changed a post through the post's own steps (e.g.
    // moderation hiding an anonymous post): posts.dat must be saved.
    void markPostsChanged();
    bool haveCommentsChanged() const;
    bool haveTagsChanged() const;

    // --- Creating and finding ---
    // C1: the factory decides the class. Reports a validation error (ErrorState) (also
    // when the account may not post a notice, or not post in the group).
    Post* createPost(int authorId, const PostDraft& draft);
    Post* findPost(int postId) const;
    const DynamicArray<Post*>& getAllPosts() const;

    // --- Lists for the screens (each asks the VisibilityRule) ---
    // F1 + F4: posts of followed accounts and your own, in the given order.
    DynamicArray<Post*> getHomeFeed(int viewerId, const FeedOrder& order) const;
    Post* getPinnedNotice(int viewerId) const;       // newest notice (X2), or nullptr
    DynamicArray<Post*> getNotices(int viewerId) const;
    // X3: every event the viewer may see, upcoming first (soonest first),
    // then the ones that have started (most recent first).
    DynamicArray<EventPost*> getEvents(int viewerId) const;
    // X3: the next event one account (a society) has posted, or nullptr.
    EventPost* getNextEventBy(int authorId, int viewerId) const;
    DynamicArray<Post*> getLostAndFound(int viewerId) const;
    DynamicArray<Post*> getExplorePosts(int viewerId) const;   // F2: public posts
    // B1 Reels: every VIDEO post this viewer may discover (the same rule as
    // Explore: visible, not archived, author not muted), newest first. Unlike
    // Explore it also includes followed private accounts and group videos the
    // viewer can see, because VisibilityRule decides each one.
    DynamicArray<Post*> getReels(int viewerId) const;
    DynamicArray<Post*> getPostsBy(int authorId, int viewerId) const;   // R1
    DynamicArray<Post*> getGroupPosts(int groupId, int viewerId) const; // X6
    DynamicArray<Post*> getPostsWithTag(const std::string& tag, int viewerId) const;   // Q2
    DynamicArray<Post*> searchPosts(const std::string& text, int viewerId) const;      // Q2
    // Q2: tags containing "text" that have at least one post THIS viewer may
    // discover (the visibility rule decides: a private study group's tags are
    // only for its members, a private account's for approved followers, ...).
    DynamicArray<std::string> findTags(const std::string& text, int viewerId) const;
    // How many posts with this tag the viewer may discover (popular tags).
    int countPostsWithTag(const std::string& tag, int viewerId) const;
    DynamicArray<Comment*> getVisibleComments(const Post& post, int viewerId) const;   // top level

    // F4: sorts a list with any FeedOrder functor (newest, most liked, ...).
    static void sortPosts(DynamicArray<Post*>& list, const FeedOrder& order);

    // --- Interaction (each publishes an event for notifications and the log) ---
    bool toggleLike(int postId, int accountId);                  // I1: true = liked now
    bool vote(int postId, int accountId, int option);            // P4: false = refused
    Comment* addComment(int postId, int authorId, const std::string& text, int parentId);   // I2
    bool deleteComment(int postId, int commentId, int byAccountId);
    bool toggleCommentLike(int postId, int commentId, int accountId);                       // I3
    void editCaption(int postId, int byAccountId, const std::string& newCaption);           // P5
    bool claimItem(int postId, int byAccountId);                 // X4

    // Campus events (used by the EventManager, which checks its own rules
    // first): an answer taken back, and the organiser's new title, venue
    // and time. Both mark posts.dat as changed.
    bool withdrawEventAnswer(int postId, int accountId);
    void rescheduleEvent(int postId, int byAccountId, const std::string& title, const std::string& venue,
                         const Time& startsAt);

    // --- P9: archive and pin to the profile ---
    // The RULES live here, once for every screen: only the author, never a
    // study-group post or a notice, and at most MAX_PROFILE_PINS pinned posts
    // per author. A broken rule reports a validation error (ErrorState) with the reason.
    static const int MAX_PROFILE_PINS = 3;
    void archivePost(int postId, int byAccountId);
    void unarchivePost(int postId, int byAccountId);
    void pinToProfile(int postId, int byAccountId);
    void unpinFromProfile(int postId, int byAccountId);
    int countProfilePins(int authorId) const;
    // The owner's Archived view: only the owner gets anything back.
    DynamicArray<Post*> getArchivedPosts(int ownerId, int viewerId) const;

    // --- Deleting (P5, I7) ---
    // Takes the post out and returns an action that can undo it. The caller
    // OWNS the returned action. nullptr if not allowed.
    DeletePostAction* deletePost(int postId, int byAccountId);
    void restorePost(Post* post);          // called by DeletePostAction::undo
    void finishDeletingPost(Post* post, int byAccountId);   // called by DeletePostAction::finish

    // --- Numbers ---
    int countPostsBy(int authorId) const;
    PostHistory getHistory(int accountId) const;   // X8

    // ImageUser
    bool usesImage(const std::string& imageName) const override;

    // InteractionListener
    void onEvent(const InteractionEvent& event) override;

private:
    void rebuildTagIndex();
    void removeArchivedFromTagIndex();   // P9
    void publishMentions(const std::string& text, int authorId, int postId);
    void removeEverythingOf(int accountId);

    EventHub& events;
    const UserManager& users;
    GroupManager& groups;
    const VisibilityRule& visibility;
    ImageStore& images;

    DynamicArray<Post*> posts;
    SortedMap<std::string, DynamicArray<int>> tagIndex;   // tag -> post Ids
    bool postsChanged;
    bool commentsChanged;
    bool tagsChanged;
};
