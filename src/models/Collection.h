#pragma once

#include <cstdint>
#include <string>

#include "core/Serializable.h"
#include "core/Time.h"

// Collection (P8): a named folder of saved posts, like "Exam notes" or
// "Recipes". It belongs to ONE account and only that account ever sees it.
//
// A collection only holds its own name: WHICH saved posts are in it is
// stored on each SavedItem (a saved post can be in several collections).
// So renaming or deleting a collection never touches a post.
//
// ENCAPSULATION: the name can only change through rename(), which checks
// the same rules as the constructor (not empty, not too long).
class Collection : public Serializable
{
public:
    static const std::uint8_t TAG_COLLECTION = 2;   // record tag in saved.dat
    static const int MAX_NAME_LENGTH = 40;

    // New collection: takes the next free Id. Reports a validation error
    // (ErrorState) if the name breaks a rule.
    Collection(int ownerId, const std::string& name);
    Collection();   // for loading

    int getId() const;
    int getOwnerId() const;
    std::string getName() const;
    Time getCreatedAt() const;

    // Reports a validation error and keeps the old name if the new one is wrong.
    void rename(const std::string& newName);

    // Checks a name (trimmed by the caller). Reports a validation error.
    static void checkName(const std::string& name);

    // Layout: Id, owner Id, created time, name.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    // Next free Id (static, saved in config.txt as next_collection_id).
    static int getNextId();
    static void setNextId(int id);

private:
    static int nextId;
    int id;
    int ownerId;
    std::string name;
    Time createdAt;
};
