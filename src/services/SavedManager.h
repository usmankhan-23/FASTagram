#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/EventHub.h"
#include "core/InteractionListener.h"
#include "models/Collection.h"
#include "models/Post.h"
#include "models/SavedItem.h"
#include "services/FileManager.h"
#include "services/PostManager.h"
#include "services/VisibilityRule.h"

// SavedManager owns every saved post and every collection (feature P8,
// "Save and collect").
//
// OWNERSHIP: every SavedItem* and Collection* was created with "new" and is
// deleted by this manager (destructor, unsave, collection delete, account
// delete). Copying the manager is not allowed. Both are stored in saved.dat
// (tag 1 = saved post, tag 2 = collection). A missing saved.dat is fine:
// older data simply has no saved posts.
//
// PRIVACY: saved posts and collections are PRIVATE - every function takes
// the account that asks and only ever answers about that account's own
// items. Only countSavesOf() gives a number to a post's author (Creator
// analytics), never who saved it.
//
// AVAILABILITY (handbook section 7): a saved post is shown only while the
// owner may still see it (the one VisibilityRule decides). A post that
// becomes private or blocked stays saved but is "unavailable"; a post that
// is DELETED is removed from every saved list (it LISTENS for POST_DELETED).
class SavedManager : public InteractionListener
{
public:
    static const std::int32_t SAVED_FILE_VERSION = 1;
    static const int MAX_COLLECTIONS = 50;   // per account
    static const int ALL_SAVED = -1;         // "collection" Id meaning every saved post

    SavedManager(EventHub& eventHub, const PostManager& postManager, const VisibilityRule& visibilityRule);
    ~SavedManager() override;
    SavedManager(const SavedManager&) = delete;
    SavedManager& operator=(const SavedManager&) = delete;

    // --- Files (D1) ---
    bool loadSaved(const FileManager& files);   // false (no error) if there is no saved.dat
    void saveSaved(const FileManager& files);
    bool haveSavedChanged() const;

    // --- Saving ---
    // Saves or unsaves; returns true if the post is saved now. Reports a
    // validation error (and changes nothing) if the post cannot be seen.
    bool toggleSave(int accountId, int postId);
    bool isSaved(int accountId, int postId) const;
    void unsave(int accountId, int postId);

    // The account's saved posts that are still AVAILABLE, newest save first.
    // collectionId = ALL_SAVED for every saved post.
    DynamicArray<Post*> getSavedPosts(int accountId, int collectionId) const;
    // How many saved posts in the list can not be shown right now.
    int countUnavailable(int accountId, int collectionId) const;
    int countSaved(int accountId) const;

    // --- Collections ---
    Collection* createCollection(int ownerId, const std::string& name);
    void renameCollection(int collectionId, int byAccountId, const std::string& newName);
    // The posts stay saved (in "All saved"); only the folder goes.
    void deleteCollection(int collectionId, int byAccountId);
    DynamicArray<Collection*> getCollectionsOf(int ownerId) const;   // oldest first
    // Only the owner gets the collection; anyone else gets nullptr.
    Collection* findOwnCollection(int collectionId, int accountId) const;

    // Puts a post in a collection (saving it first if needed) / takes it out.
    void addToCollection(int accountId, int postId, int collectionId);
    void removeFromCollection(int accountId, int postId, int collectionId);
    bool isInCollection(int accountId, int postId, int collectionId) const;
    // The newest available post of a collection (for its cover), or nullptr.
    Post* getCoverPost(int accountId, int collectionId) const;

    // Creator analytics: how many accounts saved this post (a count only).
    int countSavesOf(int postId) const;

    // InteractionListener: POST_DELETED and ACCOUNT_DELETED clean up.
    void onEvent(const InteractionEvent& event) override;

private:
    SavedItem* findItem(int accountId, int postId) const;
    bool isAvailable(int accountId, int postId) const;
    static std::string trim(const std::string& text);
    void removeItemsForPost(int postId);
    void removeEverythingOf(int accountId);

    EventHub& events;
    const PostManager& posts;
    const VisibilityRule& visibility;
    DynamicArray<SavedItem*> items;           // oldest save first
    DynamicArray<Collection*> collections;    // oldest first
    bool savedChanged;
};
