#pragma once

#include <cstdint>
#include <string>

#include "core/DynamicArray.h"
#include "core/Serializable.h"
#include "models/HighlightItem.h"

// Highlight is a named collection of an account's stories that stays on
// the profile after the stories expire (feature R5, needs S1).
//
// COMPOSITION: a highlight OWNS its items (HighlightItem values in a
// DynamicArray - each a snapshot of a story, see HighlightItem). The items
// keep the order in which they were added. The cover is one of the items'
// pictures (by name).
//
// RULES kept by the class itself: a title of 1 to MAX_TITLE characters, at
// least one item, no story twice, at most MAX_ITEMS items, and the cover is
// always the picture of an item in the highlight.
class Highlight : public Serializable
{
public:
    static const std::uint8_t TAG_HIGHLIGHT = 2;   // record tag in stories.dat
    static const int MAX_TITLE = 20;
    static const int MAX_ITEMS = 100;

    // A new highlight with its first item; the cover is that item's picture.
    // Reports a validation error (ErrorState) for a bad title.
    Highlight(int ownerId, const std::string& title, const HighlightItem& firstItem);
    Highlight();   // for loading

    // Owned through Highlight* by the StoryManager (Ids must stay unique).
    Highlight(const Highlight&) = delete;
    Highlight& operator=(const Highlight&) = delete;

    int getId() const;
    int getOwnerId() const;
    std::string getTitle() const;
    std::string getCoverImageName() const;
    const DynamicArray<HighlightItem>& getItems() const;
    int getItemCount() const;
    bool containsStory(int storyId) const;
    bool usesImage(const std::string& imageName) const;

    // Validated changes (each reports a validation error on a broken rule).
    void rename(const std::string& newTitle);
    void setCover(const std::string& imageName);   // must be an item's picture
    void addItem(const HighlightItem& item);       // refuses a story that is already in it

    // Removes a story's item. If the cover was that picture, the first
    // remaining item becomes the cover. Returns false if the story was not in
    // the highlight. The owner deletes the highlight when it becomes empty.
    bool removeItem(int storyId);

    static void checkTitle(const std::string& title);   // reports a validation error

    // --- Serializable (D1) ---
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

private:
    static int nextId;

    int id;
    int ownerId;
    std::string title;
    std::string coverImageName;
    DynamicArray<HighlightItem> items;
};
