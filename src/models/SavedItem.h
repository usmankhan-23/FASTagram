#pragma once

#include <cstdint>

#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include "core/Time.h"

// SavedItem (P8): "account A saved post P", plus the collections A put it
// in. Records refer to the post and the collections BY ID, never by
// pointer (handbook section 5), so a post that is deleted later simply
// stops being found - the SavedManager then removes the item.
class SavedItem : public Serializable
{
public:
    static const std::uint8_t TAG_SAVED = 1;   // record tag in saved.dat

    SavedItem(int ownerId, int postId);   // saved now, in no collection yet
    SavedItem();                          // for loading

    int getOwnerId() const;
    int getPostId() const;
    Time getSavedAt() const;

    // The collections this saved post is in (a post can be in several).
    const DynamicArray<int>& getCollectionIds() const;
    bool isInCollection(int collectionId) const;
    void addToCollection(int collectionId);       // nothing happens if already in it
    void removeFromCollection(int collectionId);  // nothing happens if not in it

    // Layout: owner Id, post Id, saved time, collection count, each Id.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    int ownerId;
    int postId;
    Time savedAt;
    DynamicArray<int> collectionIds;
};
