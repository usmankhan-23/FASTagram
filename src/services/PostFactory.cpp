#include "services/PostFactory.h"

#include "core/FileException.h"
#include "core/Time.h"
#include "core/ValidationException.h"
#include "models/CarouselPost.h"
#include "models/EventPost.h"
#include "models/LostFoundPost.h"
#include "models/NoticePost.h"
#include "models/PhotoPost.h"
#include "models/PollPost.h"
#include "models/TextPost.h"

Post* PostFactory::createFromDraft(const PostDraft& draft, int authorId)
{
    switch (draft.kind)
    {
    case PostDraft::PHOTO:
        if (draft.imageNames.empty())
        {
            throw ValidationException("Pick a picture first.");
        }
        return new PhotoPost(authorId, draft.groupId, draft.caption, draft.imageNames[0]);
    case PostDraft::TEXT:
        return new TextPost(authorId, draft.groupId, draft.caption);
    case PostDraft::CAROUSEL:
        return new CarouselPost(authorId, draft.groupId, draft.caption, draft.imageNames);
    case PostDraft::POLL:
        return new PollPost(authorId, draft.groupId, draft.caption, draft.pollOptions);
    case PostDraft::NOTICE:
        return new NoticePost(authorId, draft.title, draft.caption);
    case PostDraft::LOST_FOUND:
        return new LostFoundPost(authorId, draft.title, draft.place, draft.lost, draft.caption);
    case PostDraft::EVENT:
    {
        // The Time value class checks the typed date; the EventPost checks
        // the rest (title, venue, a time in the future).
        Time startsAt;
        if (!Time::parseDateTime(draft.when, startsAt))
        {
            throw ValidationException("Write the date and time like 2026-12-01 15:00.");
        }
        return new EventPost(authorId, draft.groupId, draft.title, startsAt, draft.place, draft.caption);
    }
    }
    throw ValidationException("Choose the kind of post.");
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
    }
    throw FileException("posts.dat: unknown post type tag " + std::to_string(typeTag) + ".");
}
