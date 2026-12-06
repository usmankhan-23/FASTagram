#include "services/SavedManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "core/TextParser.h"

SavedManager::SavedManager(EventHub& eventHub, const PostManager& postManager,
                           const VisibilityRule& visibilityRule)
    : events(eventHub),
      posts(postManager),
      visibility(visibilityRule),
      savedChanged(false)
{
}

SavedManager::~SavedManager()
{
    for (std::size_t i = 0; i < items.size(); i++)
    {
        delete items[i];
    }
    for (std::size_t i = 0; i < collections.size(); i++)
    {
        delete collections[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool SavedManager::loadSaved(const FileManager& files)
{
    bool fileFound = files.fileExists("saved.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;   // data from before saving existed: nothing saved yet
    }
    std::ifstream in(files.getFilePath("saved.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open saved.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, SAVED_FILE_VERSION, version);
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
        // The tag decides which class reads the record (a small factory).
        if (tag == SavedItem::TAG_SAVED)
        {
            SavedItem* item = new SavedItem();
            files.readRecordInto(bytes, *item, "saved.dat");
            if (ErrorState::hasError())
            {
                delete item;
                return false;
            }
            if (posts.findPost(item->getPostId()) == nullptr)
            {
                delete item;            // the post was deleted while it was saved
                savedChanged = true;
                continue;
            }
            items.push_back(item);
        }
        else if (tag == Collection::TAG_COLLECTION)
        {
            Collection* collection = new Collection();
            files.readRecordInto(bytes, *collection, "saved.dat");
            if (ErrorState::hasError())
            {
                delete collection;
                return false;
            }
            collections.push_back(collection);
        }
        else
        {
            ErrorState::report(ErrorState::FILE, "saved.dat: unknown record tag " + std::to_string(tag) + ".");
            return false;
        }
    }
    return true;
}

void SavedManager::saveSaved(const FileManager& files)
{
    std::int32_t count = static_cast<std::int32_t>(items.size() + collections.size());
    std::ofstream out(files.getTempFilePath("saved.dat"), std::ios::binary);
    files.writeHeader(out, count, SAVED_FILE_VERSION);
    // Collections first, so a reader always knows them before the items.
    for (std::size_t i = 0; i < collections.size(); i++)
    {
        files.writeRecord(out, Collection::TAG_COLLECTION, *collections[i]);
    }
    for (std::size_t i = 0; i < items.size(); i++)
    {
        files.writeRecord(out, SavedItem::TAG_SAVED, *items[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write saved.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("saved.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    savedChanged = false;
}

bool SavedManager::haveSavedChanged() const
{
    return savedChanged;
}

// ---------------------------------------------------------------------------
// Saving
// ---------------------------------------------------------------------------

SavedItem* SavedManager::findItem(int accountId, int postId) const
{
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i]->getOwnerId() == accountId && items[i]->getPostId() == postId)
        {
            return items[i];
        }
    }
    return nullptr;
}

bool SavedManager::isAvailable(int accountId, int postId) const
{
    Post* post = posts.findPost(postId);
    return post != nullptr && visibility.canSeePost(accountId, *post);
}

bool SavedManager::toggleSave(int accountId, int postId)
{
    if (findItem(accountId, postId) != nullptr)
    {
        unsave(accountId, postId);
        return false;
    }
    if (!isAvailable(accountId, postId))
    {
        ErrorState::report(ErrorState::VALIDATION, "This post is not available.");
        return false;
    }
    items.push_back(new SavedItem(accountId, postId));
    savedChanged = true;
    Post* post = posts.findPost(postId);
    events.publish(InteractionEvent(InteractionEvent::POST_SAVED, accountId, post->getAuthorId(), postId, ""));
    return true;
}

bool SavedManager::isSaved(int accountId, int postId) const
{
    return findItem(accountId, postId) != nullptr;
}

void SavedManager::unsave(int accountId, int postId)
{
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i]->getOwnerId() == accountId && items[i]->getPostId() == postId)
        {
            delete items[i];
            items.erase(items.begin() + i);
            savedChanged = true;
            events.publish(InteractionEvent(InteractionEvent::POST_UNSAVED, accountId, -1, postId, ""));
            return;
        }
    }
}

DynamicArray<Post*> SavedManager::getSavedPosts(int accountId, int collectionId) const
{
    DynamicArray<Post*> result;
    // Newest save first: walk the list backwards.
    for (std::size_t i = items.size(); i > 0; i--)
    {
        const SavedItem* item = items[i - 1];
        if (item->getOwnerId() != accountId)
        {
            continue;
        }
        if (collectionId != ALL_SAVED && !item->isInCollection(collectionId))
        {
            continue;
        }
        if (isAvailable(accountId, item->getPostId()))
        {
            result.push_back(posts.findPost(item->getPostId()));
        }
    }
    return result;
}

int SavedManager::countUnavailable(int accountId, int collectionId) const
{
    int count = 0;
    for (std::size_t i = 0; i < items.size(); i++)
    {
        const SavedItem* item = items[i];
        if (item->getOwnerId() == accountId &&
            (collectionId == ALL_SAVED || item->isInCollection(collectionId)) &&
            !isAvailable(accountId, item->getPostId()))
        {
            count++;
        }
    }
    return count;
}

int SavedManager::countSaved(int accountId) const
{
    int count = 0;
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i]->getOwnerId() == accountId)
        {
            count++;
        }
    }
    return count;
}

// ---------------------------------------------------------------------------
// Collections
// ---------------------------------------------------------------------------

std::string SavedManager::trim(const std::string& text)
{
    std::size_t start = 0;
    while (start < text.size() && (text[start] == ' ' || text[start] == '\t'))
    {
        start++;
    }
    std::size_t end = text.size();
    while (end > start && (text[end - 1] == ' ' || text[end - 1] == '\t'))
    {
        end--;
    }
    return text.substr(start, end - start);
}

Collection* SavedManager::createCollection(int ownerId, const std::string& name)
{
    std::string cleanName = trim(name);
    DynamicArray<Collection*> own = getCollectionsOf(ownerId);
    if (static_cast<int>(own.size()) >= MAX_COLLECTIONS)
    {
        ErrorState::report(ErrorState::VALIDATION, "You can have at most " + std::to_string(MAX_COLLECTIONS) +
                                                       " collections.");
        return nullptr;
    }
    for (std::size_t i = 0; i < own.size(); i++)
    {
        if (TextParser::toLowercase(own[i]->getName()) == TextParser::toLowercase(cleanName))
        {
            ErrorState::report(ErrorState::VALIDATION, "You already have a collection with this name.");
            return nullptr;
        }
    }
    Collection* collection = new Collection(ownerId, cleanName);
    if (ErrorState::hasError())
    {
        delete collection;   // the constructor refused the name
        return nullptr;
    }
    collections.push_back(collection);
    savedChanged = true;
    events.publish(InteractionEvent(InteractionEvent::COLLECTION_CHANGED, ownerId, -1, -1, "created " + cleanName));
    return collection;
}

Collection* SavedManager::findOwnCollection(int collectionId, int accountId) const
{
    for (std::size_t i = 0; i < collections.size(); i++)
    {
        if (collections[i]->getId() == collectionId && collections[i]->getOwnerId() == accountId)
        {
            return collections[i];
        }
    }
    return nullptr;
}

void SavedManager::renameCollection(int collectionId, int byAccountId, const std::string& newName)
{
    Collection* collection = findOwnCollection(collectionId, byAccountId);
    if (collection == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This collection was not found.");
        return;
    }
    std::string cleanName = trim(newName);
    DynamicArray<Collection*> own = getCollectionsOf(byAccountId);
    for (std::size_t i = 0; i < own.size(); i++)
    {
        if (own[i] != collection && TextParser::toLowercase(own[i]->getName()) == TextParser::toLowercase(cleanName))
        {
            ErrorState::report(ErrorState::VALIDATION, "You already have a collection with this name.");
            return;
        }
    }
    collection->rename(cleanName);
    if (ErrorState::hasError())
    {
        return;
    }
    savedChanged = true;
    events.publish(InteractionEvent(InteractionEvent::COLLECTION_CHANGED, byAccountId, -1, -1, "renamed " + cleanName));
}

void SavedManager::deleteCollection(int collectionId, int byAccountId)
{
    for (std::size_t i = 0; i < collections.size(); i++)
    {
        if (collections[i]->getId() == collectionId && collections[i]->getOwnerId() == byAccountId)
        {
            std::string name = collections[i]->getName();
            delete collections[i];
            collections.erase(collections.begin() + i);
            // The posts stay saved; only their membership of the folder goes.
            for (std::size_t j = 0; j < items.size(); j++)
            {
                items[j]->removeFromCollection(collectionId);
            }
            savedChanged = true;
            events.publish(InteractionEvent(InteractionEvent::COLLECTION_CHANGED, byAccountId, -1, -1, "deleted " + name));
            return;
        }
    }
    ErrorState::report(ErrorState::VALIDATION, "This collection was not found.");
}

DynamicArray<Collection*> SavedManager::getCollectionsOf(int ownerId) const
{
    DynamicArray<Collection*> result;
    for (std::size_t i = 0; i < collections.size(); i++)
    {
        if (collections[i]->getOwnerId() == ownerId)
        {
            result.push_back(collections[i]);
        }
    }
    return result;
}

void SavedManager::addToCollection(int accountId, int postId, int collectionId)
{
    if (findOwnCollection(collectionId, accountId) == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This collection was not found.");
        return;
    }
    SavedItem* item = findItem(accountId, postId);
    if (item == nullptr)
    {
        toggleSave(accountId, postId);   // save it first (checks availability)
        if (ErrorState::hasError())
        {
            return;
        }
        item = findItem(accountId, postId);
    }
    if (!item->isInCollection(collectionId))
    {
        item->addToCollection(collectionId);
        savedChanged = true;
    }
}

void SavedManager::removeFromCollection(int accountId, int postId, int collectionId)
{
    SavedItem* item = findItem(accountId, postId);
    if (item != nullptr && item->isInCollection(collectionId))
    {
        item->removeFromCollection(collectionId);
        savedChanged = true;
    }
}

bool SavedManager::isInCollection(int accountId, int postId, int collectionId) const
{
    SavedItem* item = findItem(accountId, postId);
    return item != nullptr && item->isInCollection(collectionId);
}

Post* SavedManager::getCoverPost(int accountId, int collectionId) const
{
    DynamicArray<Post*> list = getSavedPosts(accountId, collectionId);
    return list.empty() ? nullptr : list[0];
}

int SavedManager::countSavesOf(int postId) const
{
    int count = 0;
    for (std::size_t i = 0; i < items.size(); i++)
    {
        if (items[i]->getPostId() == postId)
        {
            count++;
        }
    }
    return count;
}

// ---------------------------------------------------------------------------
// Listening
// ---------------------------------------------------------------------------

void SavedManager::removeItemsForPost(int postId)
{
    for (std::size_t i = 0; i < items.size();)
    {
        if (items[i]->getPostId() == postId)
        {
            delete items[i];
            items.erase(items.begin() + i);
            savedChanged = true;
        }
        else
        {
            i++;
        }
    }
}

void SavedManager::removeEverythingOf(int accountId)
{
    for (std::size_t i = 0; i < items.size();)
    {
        if (items[i]->getOwnerId() == accountId)
        {
            delete items[i];
            items.erase(items.begin() + i);
            savedChanged = true;
        }
        else
        {
            i++;
        }
    }
    for (std::size_t i = 0; i < collections.size();)
    {
        if (collections[i]->getOwnerId() == accountId)
        {
            delete collections[i];
            collections.erase(collections.begin() + i);
            savedChanged = true;
        }
        else
        {
            i++;
        }
    }
    // The account's posts are deleted by the PostManager; each of those
    // deletions does not publish POST_DELETED, so saved items that point to
    // a post that no longer exists are cleaned up here as well.
    for (std::size_t i = 0; i < items.size();)
    {
        if (posts.findPost(items[i]->getPostId()) == nullptr)
        {
            delete items[i];
            items.erase(items.begin() + i);
            savedChanged = true;
        }
        else
        {
            i++;
        }
    }
}

void SavedManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::POST_DELETED)
    {
        removeItemsForPost(event.getPostId());   // handbook section 7: saved entries go with the post
    }
    else if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        removeEverythingOf(event.getActorId());
    }
}
