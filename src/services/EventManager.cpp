#include "services/EventManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "core/TextParser.h"

EventManager::EventManager(EventHub& eventHub, PostManager& postManager, const UserManager& userManager,
                           const VisibilityRule& visibilityRule)
    : events(eventHub),
      posts(postManager),
      users(userManager),
      visibility(visibilityRule),
      eventsChanged(false)
{
}

EventManager::~EventManager()
{
    for (std::size_t i = 0; i < infos.size(); i++)
    {
        delete infos[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool EventManager::loadEvents(const FileManager& files)
{
    bool fileFound = files.fileExists("events.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("events.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open events.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, EVENTS_FILE_VERSION, version);
    if (ErrorState::hasError())
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        if (tag != EventInfo::TAG_EVENT_INFO)
        {
            ErrorState::report(ErrorState::FILE, "events.dat: unknown record tag " + std::to_string(tag) + ".");
            return false;
        }
        EventInfo* info = new EventInfo();
        files.readRecordInto(bytes, *info, "events.dat");
        if (ErrorState::hasError())
        {
            delete info;
            return false;
        }
        if (findEvent(info->getPostId()) == nullptr)
        {
            delete info;   // the event post is gone: no dangling record
            eventsChanged = true;
            continue;
        }
        infos.push_back(info);
    }
    return true;
}

void EventManager::saveEvents(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("events.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(infos.size()), EVENTS_FILE_VERSION);
    for (std::size_t i = 0; i < infos.size(); i++)
    {
        files.writeRecord(out, EventInfo::TAG_EVENT_INFO, *infos[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write events.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("events.dat");
    if (!ErrorState::hasError())
    {
        eventsChanged = false;
    }
}

bool EventManager::haveEventsChanged() const
{
    return eventsChanged;
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

EventPost* EventManager::findEvent(int postId) const
{
    Post* post = posts.findPost(postId);
    if (post == nullptr || post->getTypeTag() != Post::TAG_EVENT)
    {
        return nullptr;
    }
    return static_cast<EventPost*>(post);   // safe: the tag says it is an event
}

EventInfo* EventManager::findInfo(int postId) const
{
    for (std::size_t i = 0; i < infos.size(); i++)
    {
        if (infos[i]->getPostId() == postId)
        {
            return infos[i];
        }
    }
    return nullptr;
}

EventInfo* EventManager::findOrMakeInfo(int postId)
{
    EventInfo* info = findInfo(postId);
    if (info == nullptr)
    {
        // An event from before categories existed gets its record now.
        info = new EventInfo(postId, EventInfo::OTHER, Time(0), 0);
        infos.push_back(info);
    }
    return info;
}

EventPost* EventManager::findOwnEvent(int postId, int byAccountId) const
{
    EventPost* event = findEvent(postId);
    if (event == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This event no longer exists.");
        return nullptr;
    }
    if (event->getAuthorId() != byAccountId)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only the organiser can change the event.");
        return nullptr;
    }
    return event;
}

bool EventManager::parseEnd(const std::string& endsText, const Time& startsAt, Time& endsAt)
{
    if (endsText.empty())
    {
        endsAt = Time(0);
        return true;
    }
    if (!Time::parseDateTime(endsText, endsAt))
    {
        ErrorState::report(ErrorState::VALIDATION, "Write the end time like 2026-12-01 17:00.");
        return false;
    }
    if (!(startsAt < endsAt))
    {
        ErrorState::report(ErrorState::VALIDATION, "The event must end after it starts.");
        return false;
    }
    return true;
}

void EventManager::checkCapacity(int capacity)
{
    if (capacity < 0 || capacity > EventInfo::MAX_CAPACITY)
    {
        ErrorState::report(ErrorState::VALIDATION, "The number of places must be between 0 (no limit) and " +
                                                       std::to_string(EventInfo::MAX_CAPACITY) + ".");
    }
}

// One notification per person who is going or maybe going.
void EventManager::notifyAttendees(EventPost& event, int actorId, const std::string& detail)
{
    for (int answer = EventPost::GOING; answer <= EventPost::MAYBE; answer++)
    {
        DynamicArray<int> people = event.getAccountsWithAnswer(answer);
        for (std::size_t i = 0; i < people.size(); i++)
        {
            events.publish(InteractionEvent(InteractionEvent::EVENT_UPDATED, actorId, people[i], event.getId(), detail));
        }
    }
}

// ---------------------------------------------------------------------------
// Creating and managing
// ---------------------------------------------------------------------------

EventPost* EventManager::createEvent(int organiserId, const PostDraft& draft, int category,
                                     const std::string& endsText, int capacity)
{
    if (draft.kind != PostDraft::EVENT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose the kind of post.");
        return nullptr;
    }
    if (category < 0 || category >= EventInfo::CATEGORY_COUNT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a category.");
        return nullptr;
    }
    checkCapacity(capacity);
    if (ErrorState::hasError())
    {
        return nullptr;
    }
    // Check the end time BEFORE the post is made, so a wrong end time does
    // not leave a half-finished event behind.
    Time startsAt;
    Time endsAt;
    if (Time::parseDateTime(draft.when, startsAt) && !parseEnd(endsText, startsAt, endsAt))
    {
        return nullptr;
    }
    Post* post = posts.createPost(organiserId, draft);   // the post checks title, venue, start
    if (post == nullptr)
    {
        return nullptr;
    }
    infos.push_back(new EventInfo(post->getId(), static_cast<EventInfo::Category>(category), endsAt, capacity));
    eventsChanged = true;
    return static_cast<EventPost*>(post);
}

void EventManager::updateEvent(int postId, int byAccountId, const std::string& title, const std::string& venue,
                               const std::string& startsText, const std::string& endsText, int category,
                               int capacity)
{
    EventPost* event = findOwnEvent(postId, byAccountId);
    if (event == nullptr)
    {
        return;
    }
    EventInfo* existing = findInfo(postId);
    if (existing != nullptr && existing->isCancelled())
    {
        ErrorState::report(ErrorState::VALIDATION, "A cancelled event cannot be changed.");
        return;
    }
    if (category < 0 || category >= EventInfo::CATEGORY_COUNT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a category.");
        return;
    }
    checkCapacity(capacity);
    if (ErrorState::hasError())
    {
        return;
    }
    int going = event->countAnswers(EventPost::GOING);
    if (capacity > 0 && capacity < going)
    {
        ErrorState::report(ErrorState::VALIDATION, std::to_string(going) +
                                                       " people are already going: the limit cannot be lower.");
        return;
    }
    Time startsAt;
    if (!Time::parseDateTime(startsText, startsAt))
    {
        ErrorState::report(ErrorState::VALIDATION, "Write the date and time like 2026-12-01 15:00.");
        return;
    }
    Time endsAt;
    if (!parseEnd(endsText, startsAt, endsAt))
    {
        return;
    }
    bool moved = startsAt != event->getStartsAt() || venue != event->getVenue();
    posts.rescheduleEvent(postId, byAccountId, title, venue, startsAt);   // the post checks its own rules
    if (ErrorState::hasError())
    {
        return;
    }
    EventInfo* info = findOrMakeInfo(postId);
    info->setCategory(static_cast<EventInfo::Category>(category));
    info->setEndsAt(endsAt);
    info->setCapacity(capacity);
    eventsChanged = true;
    if (moved)
    {
        notifyAttendees(*event, byAccountId, "changed the time or place of " + event->getTitle());
    }
}

void EventManager::cancelEvent(int postId, int byAccountId)
{
    EventPost* event = findOwnEvent(postId, byAccountId);
    if (event == nullptr)
    {
        return;
    }
    EventInfo* info = findOrMakeInfo(postId);
    if (info->isCancelled())
    {
        ErrorState::report(ErrorState::VALIDATION, "The event is already cancelled.");
        return;
    }
    info->cancel();
    eventsChanged = true;
    notifyAttendees(*event, byAccountId, "cancelled " + event->getTitle());
}

// ---------------------------------------------------------------------------
// Joining
// ---------------------------------------------------------------------------

bool EventManager::answer(int postId, int accountId, int answerNumber, const Time& now)
{
    EventPost* event = findEvent(postId);
    if (event == nullptr || !visibility.canSeePost(accountId, *event))
    {
        ErrorState::report(ErrorState::VALIDATION, "This event is not available.");
        return false;
    }
    EventInfo* info = findInfo(postId);
    if (info != nullptr && info->isCancelled())
    {
        ErrorState::report(ErrorState::VALIDATION, "This event was cancelled.");
        return false;
    }
    if (hasEnded(postId, now))
    {
        ErrorState::report(ErrorState::VALIDATION, "This event is over.");
        return false;
    }
    if (answerNumber == EventPost::GOING && event->getAnswerOf(accountId) != EventPost::GOING && isFull(postId))
    {
        ErrorState::report(ErrorState::VALIDATION, "This event is full.");
        return false;
    }
    bool changed = posts.vote(postId, accountId, answerNumber);   // the post records it (and publishes VOTED)
    if (changed && answerNumber == EventPost::GOING)
    {
        events.publish(InteractionEvent(InteractionEvent::EVENT_JOINED, accountId, event->getAuthorId(), postId,
                                        event->getTitle()));
    }
    return changed;
}

void EventManager::leave(int postId, int accountId)
{
    EventPost* event = findEvent(postId);
    if (event == nullptr)
    {
        return;
    }
    if (posts.withdrawEventAnswer(postId, accountId))
    {
        EventInfo* info = findInfo(postId);
        if (info != nullptr && info->isCheckedIn(accountId))
        {
            info->removeAccount(accountId);
            eventsChanged = true;
        }
        events.publish(InteractionEvent(InteractionEvent::EVENT_LEFT, accountId, event->getAuthorId(), postId, ""));
    }
}

void EventManager::checkIn(int postId, int accountId, const Time& now)
{
    EventPost* event = findEvent(postId);
    if (event == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This event no longer exists.");
        return;
    }
    EventInfo* existing = findInfo(postId);
    if (existing != nullptr && existing->isCancelled())
    {
        ErrorState::report(ErrorState::VALIDATION, "This event was cancelled.");
        return;
    }
    if (event->getAnswerOf(accountId) != EventPost::GOING)
    {
        ErrorState::report(ErrorState::VALIDATION, "Answer \"Going\" before you check in.");
        return;
    }
    if (now < event->getStartsAt().minus(CHECK_IN_EARLY_SECONDS))
    {
        ErrorState::report(ErrorState::VALIDATION, "Check-in opens one hour before the event.");
        return;
    }
    if (hasEnded(postId, now))
    {
        ErrorState::report(ErrorState::VALIDATION, "This event is over.");
        return;
    }
    EventInfo* info = findOrMakeInfo(postId);
    if (info->isCheckedIn(accountId))
    {
        return;   // already checked in: nothing changes
    }
    info->checkIn(accountId);
    eventsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::EVENT_CHECKED_IN, accountId, event->getAuthorId(), postId, ""));
}

// ---------------------------------------------------------------------------
// Questions
// ---------------------------------------------------------------------------

EventInfo EventManager::getInfo(int postId) const
{
    EventInfo* info = findInfo(postId);
    if (info == nullptr)
    {
        return EventInfo(postId, EventInfo::OTHER, Time(0), 0);
    }
    return *info;   // a copy: the screen cannot change the record
}

Time EventManager::getEndsAt(int postId) const
{
    EventPost* event = findEvent(postId);
    if (event == nullptr)
    {
        return Time(0);
    }
    EventInfo* info = findInfo(postId);
    if (info != nullptr && info->hasEndTime())
    {
        return info->getEndsAt();
    }
    return Time(event->getStartsAt().getSeconds() + DEFAULT_LENGTH_SECONDS);
}

bool EventManager::hasEnded(int postId, const Time& now) const
{
    return !(now < getEndsAt(postId));
}

bool EventManager::isFull(int postId) const
{
    return getSpotsLeft(postId) == 0;
}

int EventManager::getSpotsLeft(int postId) const
{
    EventPost* event = findEvent(postId);
    EventInfo* info = findInfo(postId);
    if (event == nullptr || info == nullptr || info->getCapacity() == 0)
    {
        return -1;
    }
    int left = info->getCapacity() - event->countAnswers(EventPost::GOING);
    return left < 0 ? 0 : left;
}

int EventManager::countCheckedIn(int postId) const
{
    EventInfo* info = findInfo(postId);
    return info == nullptr ? 0 : static_cast<int>(info->getCheckedIn().size());
}

DynamicArray<int> EventManager::getAttendees(int postId, int viewerId) const
{
    DynamicArray<int> result;
    EventPost* event = findEvent(postId);
    if (event == nullptr || !visibility.canSeePost(viewerId, *event))
    {
        return result;
    }
    DynamicArray<int> going = event->getAccountsWithAnswer(EventPost::GOING);
    for (std::size_t i = 0; i < going.size(); i++)
    {
        if (users.isBlockedEitherWay(viewerId, going[i]))
        {
            continue;
        }
        if (viewerId == event->getAuthorId() || going[i] == viewerId || users.isFollowing(viewerId, going[i]))
        {
            result.push_back(going[i]);
        }
    }
    return result;
}

DynamicArray<EventPost*> EventManager::discover(int viewerId, int category, int when, const std::string& text,
                                                const Time& now) const
{
    DynamicArray<EventPost*> matches;
    const DynamicArray<Post*>& all = posts.getAllPosts();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        if (all[i]->getTypeTag() != Post::TAG_EVENT || all[i]->isArchived() ||
            !visibility.canSeePost(viewerId, *all[i]))
        {
            continue;
        }
        EventPost* event = static_cast<EventPost*>(all[i]);
        EventInfo info = getInfo(event->getId());
        if (category != ANY_CATEGORY && info.getCategory() != category)
        {
            continue;
        }
        if (!text.empty() && !TextParser::containsIgnoringCase(event->getSearchText(), text) &&
            !TextParser::containsIgnoringCase(EventInfo::getCategoryName(info.getCategory()), text))
        {
            continue;
        }
        bool ended = hasEnded(event->getId(), now);
        bool keep = true;
        switch (when)
        {
        case UPCOMING:  keep = !ended && !info.isCancelled(); break;
        case THIS_WEEK: keep = !ended && !info.isCancelled() &&
                               event->getStartsAt().getSeconds() - now.getSeconds() <= 7 * 24 * 60 * 60; break;
        case JOINED:    keep = event->getAnswerOf(viewerId) == EventPost::GOING ||
                               event->getAnswerOf(viewerId) == EventPost::MAYBE; break;
        case MINE:      keep = event->getAuthorId() == viewerId; break;
        case PAST:      keep = ended; break;
        default:        keep = true; break;
        }
        if (keep)
        {
            matches.push_back(event);
        }
    }
    // Insertion sort by start time: soonest first (PAST: most recent first).
    bool newestFirst = when == PAST;
    for (std::size_t i = 1; i < matches.size(); i++)
    {
        for (std::size_t j = i; j > 0; j--)
        {
            bool earlier = matches[j]->getStartsAt() < matches[j - 1]->getStartsAt();
            bool later = matches[j - 1]->getStartsAt() < matches[j]->getStartsAt();
            if (newestFirst ? !later : !earlier)
            {
                break;
            }
            EventPost* swapEvent = matches[j];
            matches[j] = matches[j - 1];
            matches[j - 1] = swapEvent;
        }
    }
    return matches;
}

void EventManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::POST_DELETED)
    {
        for (std::size_t i = 0; i < infos.size(); i++)
        {
            if (infos[i]->getPostId() == event.getPostId())
            {
                delete infos[i];
                infos.erase(infos.begin() + i);
                eventsChanged = true;
                break;
            }
        }
    }
    else if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        for (std::size_t i = 0; i < infos.size();)
        {
            infos[i]->removeAccount(event.getActorId());
            if (findEvent(infos[i]->getPostId()) == nullptr)
            {
                delete infos[i];   // the organiser's own events went with the account
                infos.erase(infos.begin() + i);
                eventsChanged = true;
            }
            else
            {
                i++;
            }
        }
        eventsChanged = true;
    }
}
