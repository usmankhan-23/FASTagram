#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include "core/Time.h"
#include "core/VideoClip.h"
#include "models/ReactionSet.h"

// Story is one picture - or (B1) one short video - shared for 24 hours
// (features S1-S4). A video story keeps its thumbnail as imageName, so the
// story row, rings and replies show it like any picture story.
//
// EXPIRY (S3): a story stores two real timestamps, createdAt and expiresAt
// (= createdAt + exactly 24 hours). Whether it is still shown is decided by
// comparing expiresAt with the clock - never by a countdown in memory - so a
// restart, a date change or a long time with the program closed cannot
// bring an expired story back.
//
// It keeps who has VIEWED it (each account once, S4) and the REACTIONS
// (a ReactionSet, one per account). The picture is only a NAME in the
// ImageStore (records never hold pixels or pointers).
//
// A Highlight never points at a Story: it copies what it needs into a
// HighlightItem, so a story can expire and be deleted while its highlight
// lives on (R5).
class Story : public Serializable
{
public:
    static const std::uint8_t TAG_STORY = 1;   // record tag in stories.dat
    static const std::int64_t LIFETIME_SECONDS = Time::SECONDS_PER_DAY;   // exactly 24 hours
    static const int MAX_VIEWERS = 100000;     // a record with more is damaged

    // A new story, created now ("createdAt"; tests pass their own time).
    // Reports a validation error (ErrorState) without a picture or owner.
    Story(int ownerId, const std::string& imageName, const Time& createdAt);
    // B1: a video story; the clip's thumbnail becomes the story's picture.
    Story(int ownerId, const VideoClip& video, const Time& createdAt);
    Story();   // for loading

    // Stories are owned through Story* by the StoryManager; copying one
    // would duplicate its Id, so it is not allowed.
    Story(const Story&) = delete;
    Story& operator=(const Story&) = delete;

    int getId() const;
    int getOwnerId() const;
    std::string getImageName() const;
    Time getCreatedAt() const;
    Time getExpiresAt() const;
    const VideoClip& getVideo() const;   // empty for a picture story
    bool hasVideo() const;
    bool usesFile(const std::string& fileName) const;   // its picture or its video

    // S3: expired once the clock reaches expiresAt.
    bool isExpiredAt(const Time& now) const;
    std::int64_t getSecondsLeft(const Time& now) const;   // 0 once expired
    std::string getTimeLeftLabel(const Time& now) const;  // e.g. "23h left", "12m left"

    // S4: viewers (the owner is never counted). True if this was a new view.
    bool addViewer(int accountId);
    bool hasViewed(int accountId) const;
    const DynamicArray<int>& getViewerIds() const;
    int getViewCount() const;

    // S2: one reaction per account (see ReactionSet).
    ReactionSet::Change react(int accountId, ReactionSet::Kind kind);
    const ReactionSet& getReactions() const;

    // Takes away an account's view and reaction (when that account is deleted).
    void removeEverythingBy(int accountId);

    // --- Serializable (D1) ---
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

    // stories.dat record layout: version 1 = picture stories only; version 2
    // adds a VideoClip at the end of every story (and highlight item). The
    // StoryManager sets the version of the file being loaded, then sets it back.
    static const int RECORD_VERSION = 2;
    static void setLoadingVersion(int version);
    static int getLoadingVersion();

private:
    static int nextId;
    static int loadingVersion;

    int id;
    int ownerId;
    std::string imageName;
    Time createdAt;
    Time expiresAt;
    DynamicArray<int> viewerIds;
    ReactionSet reactions;
    VideoClip video;   // B1 (empty = a picture story)
};
