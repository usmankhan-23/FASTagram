#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/EventInfo.h"
#include "models/EventPost.h"
#include "services/FileManager.h"
#include "services/PostDraft.h"
#include "services/PostManager.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// EventManager - Campus Events: create, discover, manage and join.
//
// An event IS an EventPost (X3), so it appears in feeds, search and
// notifications like every post, and its Going / Maybe / Can't go answers
// live on the post. This manager adds what a real campus event needs and
// stores it in events.dat (one EventInfo per event, linked by post Id):
//   - a CATEGORY (Academic, Social, Sports, ...),
//   - an END time and a CAPACITY ("Going" is refused when the event is full),
//   - CANCELLING and changing the time or venue (attendees are notified),
//   - CHECK-IN at the event (attendance), and the organiser's attendee list.
//
// OWNERSHIP: every EventInfo* is created with "new" and deleted by this
// manager. Copying is not allowed.
//
// TIME: functions that depend on the clock take "now", so tests can use
// made-up times. LISTENS for POST_DELETED (its EventInfo goes) and
// ACCOUNT_DELETED (that account's check-ins go; the post removes answers).
class EventManager : public InteractionListener
{
public:
    static const std::int32_t EVENTS_FILE_VERSION = 1;
    static const std::int64_t DEFAULT_LENGTH_SECONDS = 3 * 60 * 60;   // no end time given: 3 hours
    static const std::int64_t CHECK_IN_EARLY_SECONDS = 60 * 60;       // check-in opens 1 hour before

    // Which events discover() returns.
    enum When { ALL = 0, UPCOMING = 1, THIS_WEEK = 2, JOINED = 3, MINE = 4, PAST = 5 };
    static const int ANY_CATEGORY = -1;

    EventManager(EventHub& eventHub, PostManager& postManager, const UserManager& userManager,
                 const VisibilityRule& visibilityRule);
    ~EventManager() override;
    EventManager(const EventManager&) = delete;
    EventManager& operator=(const EventManager&) = delete;

    // --- Files ---
    bool loadEvents(const FileManager& files);   // false (no error) if there is no events.dat
    void saveEvents(const FileManager& files);
    bool haveEventsChanged() const;

    // --- Creating and managing (organiser) ---
    // draft.kind must be EVENT (title, place, when, caption = details).
    // endsText: "" for no end time, or "YYYY-MM-DD HH:MM". capacity 0 = no limit.
    EventPost* createEvent(int organiserId, const PostDraft& draft, int category, const std::string& endsText,
                           int capacity);
    void updateEvent(int postId, int byAccountId, const std::string& title, const std::string& venue,
                     const std::string& startsText, const std::string& endsText, int category, int capacity);
    void cancelEvent(int postId, int byAccountId);

    // --- Joining (everyone who may see the event) ---
    // answer = EventPost::GOING / MAYBE / CANNOT_GO. "Going" is refused when
    // the event is full; nothing can be answered once it is cancelled or over.
    bool answer(int postId, int accountId, int answer, const Time& now);
    void leave(int postId, int accountId);
    // Attendance: someone who is Going checks in from an hour before the
    // start until the end.
    void checkIn(int postId, int accountId, const Time& now);

    // --- Questions ---
    EventPost* findEvent(int postId) const;          // nullptr if not an event
    EventInfo getInfo(int postId) const;             // a copy; defaults for an older event
    Time getEndsAt(int postId) const;                // the given end, or start + 3 hours
    bool hasEnded(int postId, const Time& now) const;
    bool isFull(int postId) const;
    int getSpotsLeft(int postId) const;              // -1 = no limit
    int countCheckedIn(int postId) const;
    // The organiser gets everyone who is Going; anyone else gets the people
    // THEY follow who are going ("friends going"), never the full list.
    DynamicArray<int> getAttendees(int postId, int viewerId) const;
    // Discover: visible events matching the filters. Upcoming ones soonest
    // first; PAST newest first. text is matched against title, venue, details.
    DynamicArray<EventPost*> discover(int viewerId, int category, int when, const std::string& text,
                                      const Time& now) const;

    void onEvent(const InteractionEvent& event) override;

private:
    EventInfo* findInfo(int postId) const;
    EventInfo* findOrMakeInfo(int postId);
    EventPost* findOwnEvent(int postId, int byAccountId) const;   // reports why if not allowed
    static bool parseEnd(const std::string& endsText, const Time& startsAt, Time& endsAt);
    static void checkCapacity(int capacity);
    void notifyAttendees(EventPost& event, int actorId, const std::string& detail);

    EventHub& events;
    PostManager& posts;
    const UserManager& users;
    const VisibilityRule& visibility;
    DynamicArray<EventInfo*> infos;
    bool eventsChanged;
};
