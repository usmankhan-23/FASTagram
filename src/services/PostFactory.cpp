#include "services/PostFactory.h"

#include "core/ErrorState.h"
#include "core/Time.h"
#include "models/AnonymousPost.h"
#include "models/CarouselPost.h"
#include "models/EventPost.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/TextPost.h"
#include "models/VideoPost.h"

// A post constructor that found a broken rule has reported it: the
// half-made post is deleted here, so an invalid post never leaves the factory.
static Post* keepIfValid(Post* post)
{
    if (ErrorState::hasError())
    {
        delete post;
        return nullptr;
    }
    return post;
}

Post* PostFactory::createFromDraft(const PostDraft& draft, int authorId)
{
    switch (draft.kind)
    {
    case PostDraft::PHOTO:
        if (draft.imageNames.empty())
        {
            ErrorState::report(ErrorState::VALIDATION, "Pick a picture first.");
            return nullptr;
        }
        return keepIfValid(new PhotoPost(authorId, draft.groupId, draft.caption, draft.imageNames[0]));
    case PostDraft::TEXT:
        return keepIfValid(new TextPost(authorId, draft.groupId, draft.caption));
    case PostDraft::CAROUSEL:
        return keepIfValid(new CarouselPost(authorId, draft.groupId, draft.caption, draft.imageNames));
    case PostDraft::POLL:
        return keepIfValid(new PollPost(authorId, draft.groupId, draft.caption, draft.pollOptions));
    case PostDraft::NOTICE:
        return keepIfValid(new NoticePost(authorId, draft.title, draft.caption));
    case PostDraft::LOST_FOUND:
        return keepIfValid(new LostFoundPost(authorId, draft.title, draft.place, draft.lost, draft.caption));
    case PostDraft::EVENT:
    {
        // The Time value class checks the typed date; the EventPost checks
        // the rest (title, venue, a time in the future).
        Time startsAt;
        if (!Time::parseDateTime(draft.when, startsAt))
        {
            ErrorState::report(ErrorState::VALIDATION, "Write the date and time like 2026-12-01 15:00.");
            return nullptr;
        }
        return keepIfValid(new EventPost(authorId, draft.groupId, draft.title, startsAt, draft.place, draft.caption));
    }
    case PostDraft::ANONYMOUS:
        return keepIfValid(new AnonymousPost(authorId, draft.caption, draft.topic));
    case PostDraft::VIDEO:
        return keepIfValid(new VideoPost(authorId, draft.groupId, draft.caption, draft.video));
    }
    ErrorState::report(ErrorState::VALIDATION, "Choose the kind of post.");
    return nullptr;
}

Post* PostFactory::createEmpty(std::uint8_t typeTag)
{
    switch (typeTag)
    {
    case Post::TAG_PHOTO:      return new PhotoPost();
    case Post::TAG_TEXT:       return new TextPost();
    case Post::TAG_CAROUSEL:   return new CarouselPost();
    case Post::TAG_POLL:       return new PollPost();
    case Post::TAG_NOTICE:     return new NoticePost();
    case Post::TAG_LOST_FOUND: return new LostFoundPost();
    case Post::TAG_EVENT:      return new EventPost();
    case Post::TAG_ANONYMOUS:  return new AnonymousPost();
    case Post::TAG_VIDEO:      return new VideoPost();
    }
    ErrorState::report(ErrorState::FILE, "posts.dat: unknown post type tag " + std::to_string(typeTag) + ".");
    return nullptr;
}
