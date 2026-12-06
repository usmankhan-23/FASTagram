#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "core/Time.h"
#include "models/Highlight.h"
#include "models/Story.h"
#include "services/FileManager.h"
#include "services/ImageStore.h"
#include "services/ImageUser.h"
#include "services/UserManager.h"
#include "services/VisibilityRule.h"

// StoryManager owns every story and every highlight (features S1-S4, R5).
//
// OWNERSHIP: every Story* and Highlight* was created with "new" and is
// deleted by this manager (in its destructor, when a story expires or is
// deleted, and when a highlight is deleted). Copying the manager is not
// allowed. Both are stored in stories.dat (story records with tag 1,
// highlight records with tag 2).
//
// TIME: every function that depends on the clock takes "now" as a
// parameter. The Application passes Time::now(); the tests pass made-up
// times, so 24-hour expiry can be tested without waiting a day.
//
// EXPIRY (S3): removeExpired(now) deletes every story whose expiresAt has
// passed. It runs right after loading (so an expired story never comes back
// after a restart) and on every frame through update(now). A story's picture
// file is deleted only if nothing else (a post, a message or a HIGHLIGHT)
// still uses it - this manager is an ImageUser, so highlights keep their
// pictures alive after the story is gone.
//
// PRIVACY (S1, A5, R4): every query for another person's stories asks the
// VisibilityRule; a story looked up by Id is only returned to someone who
// may see it, so guessing an Id shows nothing.
//
// It LISTENS for ACCOUNT_DELETED (that account's stories, highlights, views
// and reactions go) and publishes STORY_POSTED, STORY_DELETED, STORY_REACTED
// and HIGHLIGHT_CHANGED (notifications and activity.log hear them).
class StoryManager : public InteractionListener, public ImageUser
{
public:
    // Version 2 (B1) adds video stories; version 1 files still load.
    static const std::int32_t STORIES_FILE_VERSION = Story::RECORD_VERSION;
    static const int MAX_ACTIVE_STORIES = 30;   // per account at one time

    StoryManager(EventHub& eventHub, const UserManager& userManager,
                 const VisibilityRule& visibilityRule, ImageStore& imageStore);
    ~StoryManager() override;
    StoryManager(const StoryManager&) = delete;
    StoryManager& operator=(const StoryManager&) = delete;

    // --- Files (D1) ---
    // A missing stories.dat is fine (older data had none): false, no error.
    bool loadStories(const FileManager& files);
    void saveStories(const FileManager& files);
    bool haveStoriesChanged() const;

    // --- Expiry (S3) ---
    // Deletes the expired stories and returns how many there were.
    int removeExpired(const Time& now);
    void update(const Time& now);   // called every frame by the Application

    // --- Stories (S1) ---
    // Publishes a story with an already saved picture. Reports a validation
    // error (ErrorState) and returns nullptr if a rule is broken.
    Story* createStory(int ownerId, const std::string& imageName, const Time& now);
    // B1: the same for an imported video (ImageStore::importVideo, at most
    // ImageStore::MAX_STORY_VIDEO_SECONDS long).
    Story* createVideoStory(int ownerId, const VideoClip& video, const Time& now);

    // Only the owner may delete. Returns false (and reports why) otherwise.
    bool deleteStory(int storyId, int byAccountId);

    // The owner's active stories, oldest first - EMPTY if the viewer may not
    // see them (private, blocked) or there are none.
    DynamicArray<Story*> getActiveStoriesOf(int ownerId, int viewerId, const Time& now) const;

    // A story by Id, but ONLY if it is active and the viewer may see it.
    Story* findVisibleStory(int storyId, int viewerId, const Time& now) const;

    // S1 story row: the viewer first (if they have an active story), then
    // the people they follow who have active stories they may see (muted
    // people left out) - unseen ones first, newest first.
    DynamicArray<int> getStoryRowOwners(int viewerId, const Time& now) const;
    bool hasActiveStory(int ownerId, const Time& now) const;
    bool hasUnseenStories(int ownerId, int viewerId, const Time& now) const;

    // S4: the viewer looked at the story (no record for the owner or twice).
    void recordView(int storyId, int viewerId, const Time& now);

    // S4: only the owner gets the viewer list; anyone else gets an empty one.
    DynamicArray<int> getViewersFor(int storyId, int requesterId, const Time& now) const;

    // S2: one reaction per viewer (same again = taken back). The owner is
    // notified when a reaction is added or changed. Reports a validation
    // error if the story is gone or not visible, or the owner reacts.
    ReactionSet::Change react(int storyId, int accountId, ReactionSet::Kind kind, const Time& now);

    // --- Highlights (R5) ---
    // A new highlight from one of the owner's active stories.
    Highlight* createHighlight(int ownerId, const std::string& title, int firstStoryId, const Time& now);
    void renameHighlight(int highlightId, int byAccountId, const std::string& newTitle);
    void setHighlightCover(int highlightId, int byAccountId, const std::string& imageName);
    // Adds one of the owner's ACTIVE stories (a snapshot is copied in).
    void addToHighlight(int highlightId, int byAccountId, int storyId, const Time& now);
    // Removes a story; the highlight is deleted when its last story goes
    // (returns true then).
    bool removeFromHighlight(int highlightId, int byAccountId, int storyId);
    void deleteHighlight(int highlightId, int byAccountId);

    // The account's highlights, oldest first - empty if the viewer may not
    // see them.
    DynamicArray<Highlight*> getHighlightsOf(int ownerId, int viewerId) const;
    // A highlight by Id, only if the viewer may see it.
    Highlight* findVisibleHighlight(int highlightId, int viewerId) const;

    // --- ImageUser and InteractionListener ---
    bool usesImage(const std::string& imageName) const override;
    void onEvent(const InteractionEvent& event) override;

private:
    bool readStoryRecords(const FileManager& files, std::istream& in, int count);
    bool checkCanAddStory(int ownerId, const Time& now) const;   // reports why not
    Story* keepNewStory(Story* story, int ownerId);              // after the constructor's checks
    Story* findStory(int storyId) const;
    Highlight* findHighlight(int highlightId) const;
    // The highlight if "byAccountId" owns it; otherwise reports why and returns nullptr.
    Highlight* findOwnHighlight(int highlightId, int byAccountId) const;
    // Deletes story number "index" and its picture file if nothing uses it.
    void eraseStoryAt(std::size_t index);
    void eraseHighlightAt(std::size_t index);
    void markChanged();

    EventHub& events;
    const UserManager& users;
    const VisibilityRule& visibility;
    ImageStore& images;
    DynamicArray<Story*> stories;
    DynamicArray<Highlight*> highlights;
    bool storiesChanged;
};
