#include "services/StoryManager.h"

#include <fstream>

#include "core/ErrorState.h"

StoryManager::StoryManager(EventHub& eventHub, const UserManager& userManager,
                           const VisibilityRule& visibilityRule, ImageStore& imageStore)
    : events(eventHub),
      users(userManager),
      visibility(visibilityRule),
      images(imageStore),
      storiesChanged(false)
{
}

StoryManager::~StoryManager()
{
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        delete stories[i];
    }
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        delete highlights[i];
    }
}

void StoryManager::markChanged()
{
    storiesChanged = true;
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool StoryManager::loadStories(const FileManager& files)
{
    bool fileFound = files.fileExists("stories.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;   // data from before stories existed: start with none
    }
    std::ifstream in(files.getFilePath("stories.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open stories.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, STORIES_FILE_VERSION, version);
    if (ErrorState::hasError())
    {
        return false;
    }
    // Every story and highlight item reads its record in this file's layout
    // (version 1 has no videos); afterwards the current layout is set back.
    Story::setLoadingVersion(version);
    bool loaded = readStoryRecords(files, in, count);
    Story::setLoadingVersion(STORIES_FILE_VERSION);
    return loaded;
}

bool StoryManager::readStoryRecords(const FileManager& files, std::istream& in, int count)
{
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        // The tag decides which class reads the record (a small factory).
        if (tag == Story::TAG_STORY)
        {
            Story* story = new Story();
            files.readRecordInto(bytes, *story, "stories.dat");
            if (ErrorState::hasError())
            {
                delete story;   // do not leak the half-read object
                return false;
            }
            if (users.findAccount(story->getOwnerId()) == nullptr)
            {
                delete story;   // its owner is gone: no dangling owner Id
                storiesChanged = true;
                continue;
            }
            stories.push_back(story);
        }
        else if (tag == Highlight::TAG_HIGHLIGHT)
        {
            Highlight* highlight = new Highlight();
            files.readRecordInto(bytes, *highlight, "stories.dat");
            if (ErrorState::hasError())
            {
                delete highlight;
                return false;
            }
            if (users.findAccount(highlight->getOwnerId()) == nullptr)
            {
                delete highlight;
                storiesChanged = true;
                continue;
            }
            highlights.push_back(highlight);
        }
        else
        {
            ErrorState::report(ErrorState::FILE, "stories.dat: unknown record tag " + std::to_string(tag) + ".");
            return false;
        }
    }
    return true;
}

void StoryManager::saveStories(const FileManager& files)
{
    std::int32_t count = static_cast<std::int32_t>(stories.size() + highlights.size());
    std::ofstream out(files.getTempFilePath("stories.dat"), std::ios::binary);
    files.writeHeader(out, count, STORIES_FILE_VERSION);
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        files.writeRecord(out, Story::TAG_STORY, *stories[i]);
    }
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        files.writeRecord(out, Highlight::TAG_HIGHLIGHT, *highlights[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write stories.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;   // a record could not be written: keep the old file
    }
    files.replaceWithTempFile("stories.dat");   // safe save: temp file, then swap
    if (ErrorState::hasError())
    {
        return;
    }
    storiesChanged = false;
}

bool StoryManager::haveStoriesChanged() const
{
    return storiesChanged;
}

// ---------------------------------------------------------------------------
// Expiry
// ---------------------------------------------------------------------------

void StoryManager::eraseStoryAt(std::size_t index)
{
    std::string picture = stories[index]->getImageName();
    std::string video = stories[index]->getVideo().getVideoName();   // "" for a picture story
    delete stories[index];
    stories.erase(stories.begin() + index);
    markChanged();
    // The files go only if no post, message, story or highlight uses them.
    images.deleteIfUnused(picture);
    if (!video.empty())
    {
        images.deleteIfUnused(video);
    }
}

void StoryManager::eraseHighlightAt(std::size_t index)
{
    DynamicArray<std::string> pictures;
    const DynamicArray<HighlightItem>& items = highlights[index]->getItems();
    for (std::size_t i = 0; i < items.size(); i++)
    {
        pictures.push_back(items[i].getImageName());
        if (!items[i].getVideo().isEmpty())
        {
            pictures.push_back(items[i].getVideo().getVideoName());   // B1
        }
    }
    delete highlights[index];
    highlights.erase(highlights.begin() + index);
    markChanged();
    for (std::size_t i = 0; i < pictures.size(); i++)
    {
        images.deleteIfUnused(pictures[i]);
    }
}

int StoryManager::removeExpired(const Time& now)
{
    int removed = 0;
    for (std::size_t i = 0; i < stories.size();)
    {
        if (stories[i]->isExpiredAt(now))
        {
            eraseStoryAt(i);
            removed++;
        }
        else
        {
            i++;
        }
    }
    return removed;
}

void StoryManager::update(const Time& now)
{
    removeExpired(now);
}

// ---------------------------------------------------------------------------
// Stories
// ---------------------------------------------------------------------------

Story* StoryManager::findStory(int storyId) const
{
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        if (stories[i]->getId() == storyId)
        {
            return stories[i];
        }
    }
    return nullptr;
}

Story* StoryManager::createStory(int ownerId, const std::string& imageName, const Time& now)
{
    if (!checkCanAddStory(ownerId, now))
    {
        return nullptr;
    }
    return keepNewStory(new Story(ownerId, imageName, now), ownerId);   // the Story checks the rest
}

Story* StoryManager::createVideoStory(int ownerId, const VideoClip& video, const Time& now)
{
    if (!checkCanAddStory(ownerId, now))
    {
        return nullptr;
    }
    if (video.getDurationSeconds() > ImageStore::MAX_STORY_VIDEO_SECONDS + 0.5)
    {
        ErrorState::report(ErrorState::VALIDATION, "A story video can be at most " +
                           std::to_string(ImageStore::MAX_STORY_VIDEO_SECONDS) + " seconds long.");
        return nullptr;
    }
    return keepNewStory(new Story(ownerId, video, now), ownerId);
}

// The checks shared by picture and video stories (before an Id is used).
bool StoryManager::checkCanAddStory(int ownerId, const Time& now) const
{
    if (users.findAccount(ownerId) == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "Sign in to share a story.");
        return false;
    }
    int active = 0;
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        if (stories[i]->getOwnerId() == ownerId && !stories[i]->isExpiredAt(now))
        {
            active++;
        }
    }
    if (active >= MAX_ACTIVE_STORIES)
    {
        ErrorState::report(ErrorState::VALIDATION, "You already have 30 active stories.");
        return false;
    }
    return true;
}

// Keeps a story the constructor accepted; deletes one it refused.
Story* StoryManager::keepNewStory(Story* story, int ownerId)
{
    if (ErrorState::hasError())
    {
        delete story;
        return nullptr;
    }
    stories.push_back(story);
    markChanged();
    events.publish(InteractionEvent(InteractionEvent::STORY_POSTED, ownerId, -1, -1,
                                    "story " + std::to_string(story->getId())));
    return story;
}

bool StoryManager::deleteStory(int storyId, int byAccountId)
{
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        if (stories[i]->getId() != storyId)
        {
            continue;
        }
        if (stories[i]->getOwnerId() != byAccountId)
        {
            ErrorState::report(ErrorState::VALIDATION, "You can only delete your own stories.");
            return false;
        }
        eraseStoryAt(i);
        events.publish(InteractionEvent(InteractionEvent::STORY_DELETED, byAccountId, -1, -1,
                                        "story " + std::to_string(storyId)));
        return true;
    }
    ErrorState::report(ErrorState::VALIDATION, "This story no longer exists.");
    return false;
}

DynamicArray<Story*> StoryManager::getActiveStoriesOf(int ownerId, int viewerId, const Time& now) const
{
    DynamicArray<Story*> list;
    if (!visibility.canSeeStoriesOf(viewerId, ownerId))
    {
        return list;
    }
    // Stories are kept in the order they were made, so this is oldest first.
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        if (stories[i]->getOwnerId() == ownerId && !stories[i]->isExpiredAt(now))
        {
            list.push_back(stories[i]);
        }
    }
    return list;
}

Story* StoryManager::findVisibleStory(int storyId, int viewerId, const Time& now) const
{
    Story* story = findStory(storyId);
    if (story == nullptr || story->isExpiredAt(now) ||
        !visibility.canSeeStoriesOf(viewerId, story->getOwnerId()))
    {
        return nullptr;   // gone, expired or not allowed: all look the same
    }
    return story;
}

bool StoryManager::hasActiveStory(int ownerId, const Time& now) const
{
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        if (stories[i]->getOwnerId() == ownerId && !stories[i]->isExpiredAt(now))
        {
            return true;
        }
    }
    return false;
}

bool StoryManager::hasUnseenStories(int ownerId, int viewerId, const Time& now) const
{
    DynamicArray<Story*> list = getActiveStoriesOf(ownerId, viewerId, now);
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (ownerId != viewerId && !list[i]->hasViewed(viewerId))
        {
            return true;
        }
    }
    return false;
}

DynamicArray<int> StoryManager::getStoryRowOwners(int viewerId, const Time& now) const
{
    DynamicArray<int> others;
    DynamicArray<std::int64_t> newest;   // newest story time of each, for sorting
    const DynamicArray<Account*>& accounts = users.getAccounts();
    for (std::size_t a = 0; a < accounts.size(); a++)
    {
        int ownerId = accounts[a]->getId();
        if (ownerId == viewerId || !users.isFollowing(viewerId, ownerId) ||
            users.hasMuted(viewerId, ownerId))
        {
            continue;
        }
        DynamicArray<Story*> list = getActiveStoriesOf(ownerId, viewerId, now);
        if (list.empty())
        {
            continue;   // none, or not allowed (visibility asked inside)
        }
        others.push_back(ownerId);
        newest.push_back(list[list.size() - 1]->getCreatedAt().getSeconds());
    }

    // Insertion sort: unseen before seen, then the newest story first.
    for (std::size_t i = 1; i < others.size(); i++)
    {
        int owner = others[i];
        std::int64_t time = newest[i];
        bool unseen = hasUnseenStories(owner, viewerId, now);
        std::size_t j = i;
        while (j > 0)
        {
            bool beforeUnseen = hasUnseenStories(others[j - 1], viewerId, now);
            bool goesFirst = (unseen && !beforeUnseen) || (unseen == beforeUnseen && time > newest[j - 1]);
            if (!goesFirst)
            {
                break;
            }
            others[j] = others[j - 1];
            newest[j] = newest[j - 1];
            j--;
        }
        others[j] = owner;
        newest[j] = time;
    }

    DynamicArray<int> row;
    if (hasActiveStory(viewerId, now))
    {
        row.push_back(viewerId);   // "Your story" first
    }
    for (std::size_t i = 0; i < others.size(); i++)
    {
        row.push_back(others[i]);
    }
    return row;
}

void StoryManager::recordView(int storyId, int viewerId, const Time& now)
{
    Story* story = findVisibleStory(storyId, viewerId, now);
    if (story != nullptr && story->addViewer(viewerId))
    {
        markChanged();   // no notification: a view is not worth a ping
    }
}

DynamicArray<int> StoryManager::getViewersFor(int storyId, int requesterId, const Time& now) const
{
    Story* story = findVisibleStory(storyId, requesterId, now);
    if (story == nullptr || story->getOwnerId() != requesterId)
    {
        return DynamicArray<int>();   // only the owner sees who viewed
    }
    // Leave out viewers who have been deleted or are blocked now.
    DynamicArray<int> viewers;
    const DynamicArray<int>& all = story->getViewerIds();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        if (users.findAccount(all[i]) != nullptr && !users.isBlockedEitherWay(requesterId, all[i]))
        {
            viewers.push_back(all[i]);
        }
    }
    return viewers;
}

ReactionSet::Change StoryManager::react(int storyId, int accountId, ReactionSet::Kind kind, const Time& now)
{
    Story* story = findVisibleStory(storyId, accountId, now);
    if (story == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This story is no longer available.");
        return ReactionSet::REMOVED;
    }
    if (story->getOwnerId() == accountId)
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot react to your own story.");
        return ReactionSet::REMOVED;
    }
    if (!ReactionSet::isValidKind(kind))
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a reaction.");
        return ReactionSet::REMOVED;
    }
    story->addViewer(accountId);   // reacting means it was seen
    ReactionSet::Change change = story->react(accountId, kind);
    markChanged();
    // A notification only for a new or changed reaction, never for taking
    // one back (no spam when someone taps twice).
    if (change != ReactionSet::REMOVED)
    {
        events.publish(InteractionEvent(InteractionEvent::STORY_REACTED, accountId, story->getOwnerId(), -1,
                                        ReactionSet::getName(kind)));
    }
    return change;
}

// ---------------------------------------------------------------------------
// Highlights
// ---------------------------------------------------------------------------

Highlight* StoryManager::findHighlight(int highlightId) const
{
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        if (highlights[i]->getId() == highlightId)
        {
            return highlights[i];
        }
    }
    return nullptr;
}

Highlight* StoryManager::findOwnHighlight(int highlightId, int byAccountId) const
{
    Highlight* highlight = findHighlight(highlightId);
    if (highlight == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This highlight no longer exists.");
        return nullptr;
    }
    if (highlight->getOwnerId() != byAccountId)
    {
        ErrorState::report(ErrorState::VALIDATION, "You can only change your own highlights.");
        return nullptr;
    }
    return highlight;
}

Highlight* StoryManager::createHighlight(int ownerId, const std::string& title, int firstStoryId, const Time& now)
{
    Story* story = findVisibleStory(firstStoryId, ownerId, now);
    if (story == nullptr || story->getOwnerId() != ownerId)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose one of your active stories.");
        return nullptr;
    }
    HighlightItem item(story->getId(), story->getImageName(), story->getCreatedAt(),
                       story->getVideo());   // B1: a video story stays a video
    Highlight* highlight = new Highlight(ownerId, title, item);   // may report a broken rule
    if (ErrorState::hasError())
    {
        delete highlight;
        return nullptr;
    }
    highlights.push_back(highlight);
    markChanged();
    events.publish(InteractionEvent(InteractionEvent::HIGHLIGHT_CHANGED, ownerId, -1, -1,
                                    "created \"" + title + "\""));
    return highlight;
}

void StoryManager::renameHighlight(int highlightId, int byAccountId, const std::string& newTitle)
{
    Highlight* highlight = findOwnHighlight(highlightId, byAccountId);
    if (highlight == nullptr)
    {
        return;
    }
    highlight->rename(newTitle);
    if (!ErrorState::hasError())
    {
        markChanged();
    }
}

void StoryManager::setHighlightCover(int highlightId, int byAccountId, const std::string& imageName)
{
    Highlight* highlight = findOwnHighlight(highlightId, byAccountId);
    if (highlight == nullptr)
    {
        return;
    }
    highlight->setCover(imageName);
    if (!ErrorState::hasError())
    {
        markChanged();
    }
}

void StoryManager::addToHighlight(int highlightId, int byAccountId, int storyId, const Time& now)
{
    Highlight* highlight = findOwnHighlight(highlightId, byAccountId);
    if (highlight == nullptr)
    {
        return;
    }
    Story* story = findVisibleStory(storyId, byAccountId, now);
    if (story == nullptr || story->getOwnerId() != byAccountId)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose one of your active stories.");
        return;
    }
    highlight->addItem(HighlightItem(story->getId(), story->getImageName(), story->getCreatedAt(),
                                     story->getVideo()));   // B1: a video story stays a video
    if (!ErrorState::hasError())
    {
        markChanged();
    }
}

bool StoryManager::removeFromHighlight(int highlightId, int byAccountId, int storyId)
{
    Highlight* highlight = findOwnHighlight(highlightId, byAccountId);
    if (highlight == nullptr)
    {
        return false;
    }
    std::string picture;
    std::string video;
    const DynamicArray<HighlightItem>& items = highlight->getItems();
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i].getStoryId() == storyId)
        {
            picture = items[i].getImageName();
            video = items[i].getVideo().getVideoName();
        }
    }
    if (!highlight->removeItem(storyId))
    {
        ErrorState::report(ErrorState::VALIDATION, "That story is not in this highlight.");
        return false;
    }
    markChanged();
    if (highlight->getItemCount() == 0)
    {
        // An empty highlight would show nothing: it is deleted.
        for (std::size_t i = 0; i < highlights.size(); i++)
        {
            if (highlights[i] == highlight)
            {
                eraseHighlightAt(i);
                break;
            }
        }
        images.deleteIfUnused(picture);
        if (!video.empty())
        {
            images.deleteIfUnused(video);
        }
        return true;
    }
    images.deleteIfUnused(picture);   // e.g. the story itself expired earlier
    if (!video.empty())
    {
        images.deleteIfUnused(video);
    }
    return false;
}

void StoryManager::deleteHighlight(int highlightId, int byAccountId)
{
    Highlight* highlight = findOwnHighlight(highlightId, byAccountId);
    if (highlight == nullptr)
    {
        return;
    }
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        if (highlights[i] == highlight)
        {
            eraseHighlightAt(i);
            break;
        }
    }
    events.publish(InteractionEvent(InteractionEvent::HIGHLIGHT_CHANGED, byAccountId, -1, -1, "deleted"));
}

DynamicArray<Highlight*> StoryManager::getHighlightsOf(int ownerId, int viewerId) const
{
    DynamicArray<Highlight*> list;
    if (!visibility.canSeeStoriesOf(viewerId, ownerId))
    {
        return list;
    }
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        if (highlights[i]->getOwnerId() == ownerId)
        {
            list.push_back(highlights[i]);
        }
    }
    return list;
}

Highlight* StoryManager::findVisibleHighlight(int highlightId, int viewerId) const
{
    Highlight* highlight = findHighlight(highlightId);
    if (highlight == nullptr || !visibility.canSeeStoriesOf(viewerId, highlight->getOwnerId()))
    {
        return nullptr;
    }
    return highlight;
}

// ---------------------------------------------------------------------------
// ImageUser and InteractionListener
// ---------------------------------------------------------------------------

bool StoryManager::usesImage(const std::string& imageName) const
{
    for (std::size_t i = 0; i < stories.size(); i++)
    {
        if (stories[i]->usesFile(imageName))   // its picture or (B1) its video
        {
            return true;
        }
    }
    for (std::size_t i = 0; i < highlights.size(); i++)
    {
        if (highlights[i]->usesImage(imageName))
        {
            return true;
        }
    }
    return false;
}

void StoryManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() != InteractionEvent::ACCOUNT_DELETED)
    {
        return;
    }
    // Handbook section 7: an account's stories go with it (and its
    // highlights); its views and reactions on other stories are removed.
    int accountId = event.getActorId();
    for (std::size_t i = 0; i < stories.size();)
    {
        if (stories[i]->getOwnerId() == accountId)
        {
            eraseStoryAt(i);
        }
        else
        {
            stories[i]->removeEverythingBy(accountId);
            i++;
        }
    }
    for (std::size_t i = 0; i < highlights.size();)
    {
        if (highlights[i]->getOwnerId() == accountId)
        {
            eraseHighlightAt(i);
        }
        else
        {
            i++;
        }
    }
    markChanged();
}
