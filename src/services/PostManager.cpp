#include "services/PostManager.h"

#include <fstream>

#include "core/FileException.h"
#include "core/TextParser.h"
#include "core/ValidationException.h"
#include "services/NewestFirstOrder.h"
#include "services/PostFactory.h"

PostManager::PostManager(EventHub& eventHub, const UserManager& userManager,
                         GroupManager& groupManager, const VisibilityRule& visibilityRule,
                         ImageStore& imageStore)
    : events(eventHub),
      users(userManager),
      groups(groupManager),
      visibility(visibilityRule),
      images(imageStore),
      postsChanged(false),
      commentsChanged(false),
      tagsChanged(false)
{
}

PostManager::~PostManager()
{
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        delete posts[i];   // each post deletes its own comments
    }
}

// ===========================================================================
// Files
// ===========================================================================

bool PostManager::loadPosts(const FileManager& files)
{
    if (!files.fileExists("posts.dat"))
    {
        return false;
    }
    std::ifstream in(files.getFilePath("posts.dat"), std::ios::binary);
    if (!in)
    {
        throw FileException("Could not open posts.dat.");
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, POSTS_FILE_VERSION, version);
    // P9: every post reads its record in the layout of this file's version.
    Post::setLoadingVersion(version);
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        Post* post = nullptr;
        try
        {
            std::string bytes = files.readRecordBytes(in, tag);
            post = PostFactory::createEmpty(tag);   // the factory resolves the tag
            files.readRecordInto(bytes, *post, "posts.dat");
        }
        catch (const FileException&)
        {
            delete post;
            Post::setLoadingVersion(Post::RECORD_VERSION);
            throw;
        }
        posts.push_back(post);
    }
    Post::setLoadingVersion(Post::RECORD_VERSION);
    if (version < POSTS_FILE_VERSION)
    {
        postsChanged = true;   // an old file: save it again in the new layout
    }
    return true;
}

bool PostManager::loadComments(const FileManager& files)
{
    if (!files.fileExists("comments.dat"))
    {
        return false;
    }
    std::ifstream in(files.getFilePath("comments.dat"), std::ios::binary);
    if (!in)
    {
        throw FileException("Could not open comments.dat.");
    }
    int count = files.readHeader(in);
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (tag != Comment::TAG_COMMENT)
        {
            throw FileException("comments.dat: unknown record tag.");
        }
        Comment* comment = new Comment();
        try
        {
            files.readRecordInto(bytes, *comment, "comments.dat");
        }
        catch (const FileException&)
        {
            delete comment;
            throw;
        }

        // Attach it to its post, or to its parent comment. Comments are
        // saved parents-first, so the parent is always loaded already.
        Post* post = findPost(comment->getPostId());
        Comment* parent = nullptr;
        if (post != nullptr && comment->getParentId() != -1)
        {
            parent = post->findComment(comment->getParentId());
        }
        if (post == nullptr || (comment->getParentId() != -1 && parent == nullptr))
        {
            delete comment;           // its post or parent no longer exists
            commentsChanged = true;
        }
        else if (parent != nullptr)
        {
            parent->addReply(comment);
        }
        else
        {
            post->addComment(comment);
        }
    }
    return true;
}

void PostManager::savePosts(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("posts.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(posts.size()), POSTS_FILE_VERSION);
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        files.writeRecord(out, posts[i]->getTypeTag(), *posts[i]);
    }
    out.close();
    if (!out)
    {
        throw FileException("Could not write posts.dat.");
    }
    files.replaceWithTempFile("posts.dat");
    postsChanged = false;
}

// Puts a comment and then all its replies (parents first) into "list".
static void collectComments(const Comment* comment, std::vector<const Comment*>& list)
{
    list.push_back(comment);
    for (std::size_t i = 0; i < comment->getReplies().size(); i++)
    {
        collectComments(comment->getReplies()[i], list);
    }
}

void PostManager::saveComments(const FileManager& files)
{
    std::vector<const Comment*> all;
    for (std::size_t p = 0; p < posts.size(); p++)
    {
        for (std::size_t c = 0; c < posts[p]->getComments().size(); c++)
        {
            collectComments(posts[p]->getComments()[c], all);
        }
    }

    std::ofstream out(files.getTempFilePath("comments.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(all.size()));
    for (std::size_t i = 0; i < all.size(); i++)
    {
        files.writeRecord(out, Comment::TAG_COMMENT, *all[i]);
    }
    out.close();
    if (!out)
    {
        throw FileException("Could not write comments.dat.");
    }
    files.replaceWithTempFile("comments.dat");
    commentsChanged = false;
}

bool PostManager::loadTags(const TextStore& textStore)
{
    try
    {
        if (textStore.loadTags(tagIndex))
        {
            removeArchivedFromTagIndex();   // P9: an older tags.txt may still list them
            return true;
        }
    }
    catch (const FileException&)
    {
        // A damaged tags.txt is not a disaster: it is rebuilt from the posts.
    }
    rebuildTagIndex();
    return false;
}

// P9: drops the Ids of archived posts from the tag index (and tags that
// are left without posts). Marks tags.txt for saving if anything changed.
void PostManager::removeArchivedFromTagIndex()
{
    std::map<std::string, std::vector<int>> cleaned;
    bool removedSomething = false;
    std::map<std::string, std::vector<int>>::const_iterator item;
    for (item = tagIndex.begin(); item != tagIndex.end(); ++item)
    {
        for (std::size_t i = 0; i < item->second.size(); i++)
        {
            Post* post = findPost(item->second[i]);
            if (post != nullptr && post->isArchived())
            {
                removedSomething = true;
            }
            else
            {
                cleaned[item->first].push_back(item->second[i]);
            }
        }
    }
    if (removedSomething)
    {
        tagIndex = cleaned;
        tagsChanged = true;
    }
}

void PostManager::saveTags(const TextStore& textStore)
{
    textStore.saveTags(tagIndex);
    tagsChanged = false;
}

bool PostManager::havePostsChanged() const
{
    return postsChanged;
}

bool PostManager::haveCommentsChanged() const
{
    return commentsChanged;
}

bool PostManager::haveTagsChanged() const
{
    return tagsChanged;
}

void PostManager::rebuildTagIndex()
{
    tagIndex.clear();
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        // P9: an archived post is hidden everywhere, so its tags are not in
        // the index either (no tag suggestion, no popular-tag count).
        if (posts[i]->isArchived())
        {
            continue;
        }
        // The ONE text parser (P6) finds the tags.
        std::vector<std::string> tags = TextParser::findTags(posts[i]->getSearchText());
        for (std::size_t t = 0; t < tags.size(); t++)
        {
            tagIndex[tags[t]].push_back(posts[i]->getId());
        }
    }
    tagsChanged = true;
}

// ===========================================================================
// Creating and finding
// ===========================================================================

Post* PostManager::createPost(int authorId, const PostDraft& draft)
{
    Account* author = users.findAccount(authorId);
    if (author == nullptr)
    {
        throw ValidationException("Please sign in first.");
    }
    // X2: the ACCOUNT is asked (polymorphism), not checked by type.
    if (draft.kind == PostDraft::NOTICE && !author->canPostNotice())
    {
        throw ValidationException("Only Faculty, Society and Admin accounts can post notices.");
    }
    if (draft.groupId != Post::NO_GROUP)
    {
        Group* group = groups.findGroup(draft.groupId);
        if (group == nullptr || !group->getRoleOf(authorId).canPost())
        {
            throw ValidationException("Only members can post in this group.");
        }
    }

    Post* post = PostFactory::createFromDraft(draft, authorId);   // may throw
    posts.push_back(post);
    postsChanged = true;
    rebuildTagIndex();

    events.publish(InteractionEvent(InteractionEvent::POST_CREATED, authorId, -1, post->getId(),
                                    post->getKindName()));
    if (post->isPinned())
    {
        events.publish(InteractionEvent(InteractionEvent::NOTICE_PUBLISHED, authorId, -1, post->getId(), ""));
    }
    publishMentions(post->getSearchText(), authorId, post->getId());
    return post;
}

void PostManager::publishMentions(const std::string& text, int authorId, int postId)
{
    std::vector<std::string> names = TextParser::findMentions(text);
    for (std::size_t i = 0; i < names.size(); i++)
    {
        Account* mentioned = users.findByUsername(names[i]);
        if (mentioned != nullptr && mentioned->getId() != authorId)
        {
            events.publish(InteractionEvent(InteractionEvent::MENTIONED, authorId, mentioned->getId(), postId, ""));
        }
    }
}

Post* PostManager::findPost(int postId) const
{
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->getId() == postId)
        {
            return posts[i];
        }
    }
    return nullptr;
}

const std::vector<Post*>& PostManager::getAllPosts() const
{
    return posts;
}

void PostManager::sortPosts(std::vector<Post*>& list, const FeedOrder& order)
{
    // Insertion sort: take each post and move it left while the ORDER
    // (a functor) says it should come before its neighbour.
    for (std::size_t i = 1; i < list.size(); i++)
    {
        Post* current = list[i];
        std::size_t j = i;
        while (j > 0 && order(current, list[j - 1]))
        {
            list[j] = list[j - 1];
            j--;
        }
        list[j] = current;
    }
}

std::vector<Post*> PostManager::getHomeFeed(int viewerId, const FeedOrder& order) const
{
    std::vector<Post*> feed;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        Post* post = posts[i];
        if (post->isPinned() || post->getGroupId() != Post::NO_GROUP)
        {
            continue;   // notices are pinned separately; group posts stay in the group
        }
        bool own = post->getAuthorId() == viewerId;
        bool following = users.isFollowing(viewerId, post->getAuthorId());
        if ((own || following) && visibility.showsInDiscovery(viewerId, *post) && order.keeps(following, own))
        {
            feed.push_back(post);
        }
    }
    sortPosts(feed, order);
    return feed;
}

Post* PostManager::getPinnedNotice(int viewerId) const
{
    std::vector<Post*> notices = getNotices(viewerId);
    if (notices.empty())
    {
        return nullptr;
    }
    return notices[0];
}

std::vector<Post*> PostManager::getNotices(int viewerId) const
{
    std::vector<Post*> list;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->isPinned() && visibility.canSeePost(viewerId, *posts[i]))
        {
            list.push_back(posts[i]);
        }
    }
    sortPosts(list, NewestFirstOrder());
    return list;
}

std::vector<EventPost*> PostManager::getEvents(int viewerId) const
{
    Time now = Time::now();
    std::vector<EventPost*> upcoming;
    std::vector<EventPost*> started;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        // Only posts with the event tag are events, so the cast is safe.
        if (posts[i]->getTypeTag() == Post::TAG_EVENT && !posts[i]->isArchived() &&
            visibility.canSeePost(viewerId, *posts[i]))
        {
            EventPost* event = static_cast<EventPost*>(posts[i]);
            if (event->hasStarted(now))
            {
                started.push_back(event);
            }
            else
            {
                upcoming.push_back(event);
            }
        }
    }
    // Insertion sort by start time: upcoming soonest first, started latest first.
    for (std::size_t i = 1; i < upcoming.size(); i++)
    {
        for (std::size_t j = i; j > 0 && upcoming[j]->getStartsAt() < upcoming[j - 1]->getStartsAt(); j--)
        {
            EventPost* swapEvent = upcoming[j];
            upcoming[j] = upcoming[j - 1];
            upcoming[j - 1] = swapEvent;
        }
    }
    for (std::size_t i = 1; i < started.size(); i++)
    {
        for (std::size_t j = i; j > 0 && started[j - 1]->getStartsAt() < started[j]->getStartsAt(); j--)
        {
            EventPost* swapEvent = started[j];
            started[j] = started[j - 1];
            started[j - 1] = swapEvent;
        }
    }
    for (std::size_t i = 0; i < started.size(); i++)
    {
        upcoming.push_back(started[i]);
    }
    return upcoming;
}

EventPost* PostManager::getNextEventBy(int authorId, int viewerId) const
{
    std::vector<EventPost*> list = getEvents(viewerId);
    Time now = Time::now();
    for (std::size_t i = 0; i < list.size(); i++)
    {
        // The list starts with the upcoming events, soonest first.
        if (list[i]->getAuthorId() == authorId && !list[i]->hasStarted(now) &&
            list[i]->getGroupId() == Post::NO_GROUP)
        {
            return list[i];
        }
    }
    return nullptr;
}

std::vector<Post*> PostManager::getLostAndFound(int viewerId) const
{
    std::vector<Post*> list;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->getTypeTag() == Post::TAG_LOST_FOUND && !posts[i]->isArchived() &&
            visibility.canSeePost(viewerId, *posts[i]))
        {
            list.push_back(posts[i]);
        }
    }
    sortPosts(list, NewestFirstOrder());
    return list;
}

std::vector<Post*> PostManager::getExplorePosts(int viewerId) const
{
    std::vector<Post*> list;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        Post* post = posts[i];
        Account* author = users.findAccount(post->getAuthorId());
        // Explore shows PUBLIC posts only (and not group posts or notices).
        if (author == nullptr || author->isPrivate() || post->isPinned() ||
            post->getGroupId() != Post::NO_GROUP)
        {
            continue;
        }
        if (visibility.showsInDiscovery(viewerId, *post))   // also hides muted accounts (R4)
        {
            list.push_back(post);
        }
    }
    sortPosts(list, NewestFirstOrder());
    return list;
}

std::vector<Post*> PostManager::getPostsBy(int authorId, int viewerId) const
{
    std::vector<Post*> list;
    if (!visibility.canSeePostsOf(viewerId, authorId))
    {
        return list;   // private or blocked: nothing
    }
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        // P9: archived posts only appear in the owner's Archived view.
        if (posts[i]->getAuthorId() == authorId && posts[i]->getGroupId() == Post::NO_GROUP &&
            !posts[i]->isArchived())
        {
            list.push_back(posts[i]);
        }
    }
    sortPosts(list, NewestFirstOrder());

    // P9: the posts pinned to the profile come first (each part stays newest first).
    std::vector<Post*> pinnedFirst;
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (list[i]->isPinnedToProfile())
        {
            pinnedFirst.push_back(list[i]);
        }
    }
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (!list[i]->isPinnedToProfile())
        {
            pinnedFirst.push_back(list[i]);
        }
    }
    return pinnedFirst;
}

std::vector<Post*> PostManager::getGroupPosts(int groupId, int viewerId) const
{
    std::vector<Post*> list;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->getGroupId() == groupId && visibility.canSeePost(viewerId, *posts[i]))
        {
            list.push_back(posts[i]);
        }
    }
    sortPosts(list, NewestFirstOrder());
    return list;
}

std::vector<Post*> PostManager::getPostsWithTag(const std::string& tag, int viewerId) const
{
    std::string key = TextParser::toLowercase(tag);
    if (!key.empty() && key[0] == '#')
    {
        key = key.substr(1);
    }

    std::vector<Post*> list;
    std::map<std::string, std::vector<int>>::const_iterator found = tagIndex.find(key);
    if (found == tagIndex.end())
    {
        return list;
    }
    // The tag index (tags.txt) answers the lookup (Q2).
    for (std::size_t i = 0; i < found->second.size(); i++)
    {
        Post* post = findPost(found->second[i]);
        if (post != nullptr && visibility.showsInDiscovery(viewerId, *post))   // also hides muted (R4)
        {
            list.push_back(post);
        }
    }
    sortPosts(list, NewestFirstOrder());
    return list;
}

std::vector<Post*> PostManager::searchPosts(const std::string& text, int viewerId) const
{
    std::vector<Post*> list;
    if (text.empty())
    {
        return list;
    }
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (TextParser::containsIgnoringCase(posts[i]->getSearchText(), text) &&
            visibility.showsInDiscovery(viewerId, *posts[i]))   // also hides muted (R4)
        {
            list.push_back(posts[i]);
        }
    }
    sortPosts(list, NewestFirstOrder());
    return list;
}

std::vector<std::string> PostManager::findTags(const std::string& text, int viewerId) const
{
    std::string wanted = TextParser::toLowercase(text);
    if (!wanted.empty() && wanted[0] == '#')
    {
        wanted = wanted.substr(1);
    }
    std::vector<std::string> result;
    std::map<std::string, std::vector<int>>::const_iterator item;
    for (item = tagIndex.begin(); item != tagIndex.end(); ++item)
    {
        // Only a tag the viewer can see a post of (no hints about hidden posts).
        if (item->first.find(wanted) != std::string::npos && countPostsWithTag(item->first, viewerId) > 0)
        {
            result.push_back(item->first);
        }
    }
    return result;
}

int PostManager::countPostsWithTag(const std::string& tag, int viewerId) const
{
    std::map<std::string, std::vector<int>>::const_iterator found = tagIndex.find(TextParser::toLowercase(tag));
    if (found == tagIndex.end())
    {
        return 0;
    }
    // The same rule as the tag page (getPostsWithTag): only posts this viewer
    // may discover are counted.
    int count = 0;
    for (std::size_t i = 0; i < found->second.size(); i++)
    {
        Post* post = findPost(found->second[i]);
        if (post != nullptr && visibility.showsInDiscovery(viewerId, *post))
        {
            count++;
        }
    }
    return count;
}

std::vector<Comment*> PostManager::getVisibleComments(const Post& post, int viewerId) const
{
    std::vector<Comment*> list;
    for (std::size_t i = 0; i < post.getComments().size(); i++)
    {
        if (visibility.canSeeComment(viewerId, post, *post.getComments()[i]))
        {
            list.push_back(post.getComments()[i]);
        }
    }
    return list;
}

// ===========================================================================
// Interaction
// ===========================================================================

bool PostManager::toggleLike(int postId, int accountId)
{
    Post* post = findPost(postId);
    if (post == nullptr)
    {
        return false;
    }
    bool likedNow = post->toggleLike(accountId);   // list and count change together (I1)
    postsChanged = true;
    if (likedNow)
    {
        events.publish(InteractionEvent(InteractionEvent::LIKED, accountId, post->getAuthorId(), postId, ""));
    }
    return likedNow;
}

bool PostManager::vote(int postId, int accountId, int option)
{
    Post* post = findPost(postId);
    // vote() is virtual: a poll checks and records the vote, every other
    // kind of post refuses. No type check is needed here.
    if (post == nullptr || !post->vote(accountId, option))
    {
        return false;
    }
    postsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::VOTED, accountId, post->getAuthorId(), postId, ""));
    return true;
}

Comment* PostManager::addComment(int postId, int authorId, const std::string& text, int parentId)
{
    Post* post = findPost(postId);
    if (post == nullptr)
    {
        throw ValidationException("This post no longer exists.");
    }
    if (users.isBlockedEitherWay(authorId, post->getAuthorId()))
    {
        throw ValidationException("You cannot comment on this post.");
    }

    Comment* parent = nullptr;
    if (parentId != -1)
    {
        parent = post->findComment(parentId);
        if (parent == nullptr)
        {
            throw ValidationException("That comment was deleted.");
        }
    }

    Comment* comment = new Comment(postId, parentId, authorId, text);   // may throw
    if (parent != nullptr)
    {
        parent->addReply(comment);   // the comment holds its replies
        events.publish(InteractionEvent(InteractionEvent::REPLIED, authorId, parent->getAuthorId(), postId, text));
    }
    else
    {
        post->addComment(comment);
        events.publish(InteractionEvent(InteractionEvent::COMMENTED, authorId, post->getAuthorId(), postId, text));
    }
    commentsChanged = true;
    publishMentions(text, authorId, postId);
    return comment;
}

bool PostManager::deleteComment(int postId, int commentId, int byAccountId)
{
    Post* post = findPost(postId);
    Account* account = users.findAccount(byAccountId);
    if (post == nullptr || account == nullptr)
    {
        return false;
    }
    Comment* comment = post->findComment(commentId);
    if (comment == nullptr)
    {
        return false;
    }
    // Your own comment, any comment on your post, or an Admin.
    bool allowed = comment->getAuthorId() == byAccountId || post->getAuthorId() == byAccountId ||
                   account->canDeleteAnyPost();
    if (!allowed)
    {
        return false;
    }
    post->deleteComment(commentId);   // deletes its replies too
    commentsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::COMMENT_DELETED, byAccountId, -1, postId, ""));
    return true;
}

bool PostManager::toggleCommentLike(int postId, int commentId, int accountId)
{
    Post* post = findPost(postId);
    if (post == nullptr)
    {
        return false;
    }
    Comment* comment = post->findComment(commentId);
    if (comment == nullptr)
    {
        return false;
    }
    bool likedNow = comment->toggleLike(accountId);   // the same Likeable code as posts (I3)
    commentsChanged = true;
    if (likedNow)
    {
        events.publish(InteractionEvent(InteractionEvent::COMMENT_LIKED, accountId, comment->getAuthorId(),
                                        postId, comment->getText()));
    }
    return likedNow;
}

void PostManager::editCaption(int postId, int byAccountId, const std::string& newCaption)
{
    Post* post = findPost(postId);
    Account* account = users.findAccount(byAccountId);
    if (post == nullptr || account == nullptr || !post->canBeEditedBy(*account))
    {
        throw ValidationException("Only the owner can edit this post.");
    }
    post->setCaption(newCaption);   // validated by the post itself
    postsChanged = true;
    rebuildTagIndex();
    events.publish(InteractionEvent(InteractionEvent::POST_EDITED, byAccountId, -1, postId, ""));
}

// ---------------------------------------------------------------------------
// P9: archive and pin to the profile
// ---------------------------------------------------------------------------

// The checks every P9 step shares. Returns the post, or throws.
static Post* checkOwnProfilePost(Post* post, int byAccountId)
{
    if (post == nullptr)
    {
        throw ValidationException("This post no longer exists.");
    }
    if (post->getAuthorId() != byAccountId)
    {
        throw ValidationException("Only the author can archive or pin this post.");
    }
    if (post->getGroupId() != Post::NO_GROUP)
    {
        throw ValidationException("Study-group posts cannot be archived or pinned.");
    }
    if (post->isPinned())
    {
        throw ValidationException("Notices cannot be archived or pinned.");
    }
    return post;
}

void PostManager::archivePost(int postId, int byAccountId)
{
    Post* post = checkOwnProfilePost(findPost(postId), byAccountId);
    post->archive();   // the defined step (also unpins)
    postsChanged = true;
    rebuildTagIndex();
    events.publish(InteractionEvent(InteractionEvent::POST_EDITED, byAccountId, -1, postId, "archived"));
}

void PostManager::unarchivePost(int postId, int byAccountId)
{
    Post* post = checkOwnProfilePost(findPost(postId), byAccountId);
    post->unarchive();
    postsChanged = true;
    rebuildTagIndex();
    events.publish(InteractionEvent(InteractionEvent::POST_EDITED, byAccountId, -1, postId, "restored from the archive"));
}

int PostManager::countProfilePins(int authorId) const
{
    int count = 0;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->getAuthorId() == authorId && posts[i]->isPinnedToProfile())
        {
            count++;
        }
    }
    return count;
}

void PostManager::pinToProfile(int postId, int byAccountId)
{
    Post* post = checkOwnProfilePost(findPost(postId), byAccountId);
    if (post->isPinnedToProfile())
    {
        return;   // already pinned
    }
    if (post->isArchived())
    {
        throw ValidationException("An archived post cannot be pinned.");
    }
    if (countProfilePins(byAccountId) >= MAX_PROFILE_PINS)
    {
        throw ValidationException("You can pin at most " + std::to_string(MAX_PROFILE_PINS) + " posts.");
    }
    post->pinToProfile();   // the defined step
    postsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::POST_EDITED, byAccountId, -1, postId, "pinned to the profile"));
}

void PostManager::unpinFromProfile(int postId, int byAccountId)
{
    Post* post = checkOwnProfilePost(findPost(postId), byAccountId);
    post->unpinFromProfile();
    postsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::POST_EDITED, byAccountId, -1, postId, "unpinned"));
}

std::vector<Post*> PostManager::getArchivedPosts(int ownerId, int viewerId) const
{
    std::vector<Post*> list;
    if (ownerId != viewerId)
    {
        return list;   // nobody else ever sees someone's archive
    }
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->getAuthorId() == ownerId && posts[i]->isArchived())
        {
            list.push_back(posts[i]);
        }
    }
    sortPosts(list, NewestFirstOrder());
    return list;
}

bool PostManager::claimItem(int postId, int byAccountId)
{
    Post* item = findPost(postId);
    if (item == nullptr || !item->claim(byAccountId))   // the defined step (X4), virtual
    {
        return false;
    }
    postsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::ITEM_CLAIMED, byAccountId, -1, postId, item->getShortText()));
    return true;
}

// ===========================================================================
// Deleting (P5 + I7)
// ===========================================================================

DeletePostAction* PostManager::deletePost(int postId, int byAccountId)
{
    Post* post = findPost(postId);
    Account* account = users.findAccount(byAccountId);
    if (post == nullptr || account == nullptr)
    {
        return nullptr;
    }

    bool allowed = post->canBeDeletedBy(*account);   // asks the account (P5)
    // In a study group, owners and moderators may remove any post (X6).
    if (!allowed && post->getGroupId() != Post::NO_GROUP)
    {
        Group* group = groups.findGroup(post->getGroupId());
        allowed = group != nullptr && group->getRoleOf(byAccountId).canDeleteAnyPost();
    }
    if (!allowed)
    {
        return nullptr;
    }

    // Take it out of the list; the action keeps it until undo or finish.
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i] == post)
        {
            posts.erase(posts.begin() + i);
            break;
        }
    }
    postsChanged = true;
    commentsChanged = true;
    rebuildTagIndex();
    return new DeletePostAction(*this, post, byAccountId);
}

void PostManager::restorePost(Post* post)
{
    posts.push_back(post);
    postsChanged = true;
    commentsChanged = true;
    rebuildTagIndex();
}

void PostManager::finishDeletingPost(Post* post, int byAccountId)
{
    // Tell everyone (notifications for this post are removed). The actor is
    // the account that deleted it, so activity.log names the right person.
    events.publish(InteractionEvent(InteractionEvent::POST_DELETED, byAccountId, post->getAuthorId(), post->getId(),
                                    post->getShortText()));

    std::vector<std::string> pictures = post->getImageNames();
    delete post;   // takes its comments (and their replies and likes) with it

    // Its picture files go too, if nothing else uses them. (The post is
    // already gone, so it no longer counts as a user.)
    for (std::size_t i = 0; i < pictures.size(); i++)
    {
        images.deleteIfUnused(pictures[i]);
    }
}

// ===========================================================================
// Numbers
// ===========================================================================

int PostManager::countPostsBy(int authorId) const
{
    int count = 0;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->getAuthorId() == authorId && posts[i]->getGroupId() == Post::NO_GROUP &&
            !posts[i]->isArchived())   // P9: archived posts are not shown, so not counted
        {
            count++;
        }
    }
    return count;
}

PostHistory PostManager::getHistory(int accountId) const
{
    PostHistory history;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        if (posts[i]->getAuthorId() == accountId)
        {
            history.addPost(posts[i]->getCreatedAt().getDayNumber(), posts[i]->getLikeCount());
        }
    }
    return history;
}

bool PostManager::usesImage(const std::string& imageName) const
{
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        std::vector<std::string> pictures = posts[i]->getImageNames();
        for (std::size_t p = 0; p < pictures.size(); p++)
        {
            if (pictures[p] == imageName)
            {
                return true;
            }
        }
    }
    return false;
}

// ===========================================================================
// Listener: account deleted (handbook section 7)
// ===========================================================================

void PostManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        removeEverythingOf(event.getActorId());
    }
}

void PostManager::removeEverythingOf(int accountId)
{
    // 1. Their posts (with all comments on them).
    std::vector<Post*> theirPosts;
    for (std::size_t i = 0; i < posts.size();)
    {
        if (posts[i]->getAuthorId() == accountId)
        {
            theirPosts.push_back(posts[i]);
            posts.erase(posts.begin() + i);
        }
        else
        {
            i++;
        }
    }
    for (std::size_t i = 0; i < theirPosts.size(); i++)
    {
        finishDeletingPost(theirPosts[i], accountId);   // the account being deleted
    }

    // 2. Their comments, likes and votes on everybody else's posts.
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        posts[i]->removeEverythingBy(accountId);   // virtual: a poll also drops the vote
    }
    postsChanged = true;
    commentsChanged = true;
    rebuildTagIndex();
}
