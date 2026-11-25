#pragma once

#include <cstdint>

#include "core/Serializable.h"
#include "core/Time.h"

// Relation is one link from one account to another, stored in follows.dat
// (features R2, R4, R6):
//   FOLLOW   : "from" follows "to"
//   REQUEST  : "from" asked to follow the PRIVATE account "to" (pending)
//   BLOCK    : "from" blocked "to"
//   MUTE     : "from" muted "to" (their posts leave from's feed)
//   RESTRICT : "from" restricted "to" (to's comments on from's posts are
//              only seen by the pair)
//   DECLINED : a follow request from "from" that "to" declined
//
// Relations refer to accounts BY ID, never by pointer (handbook section 5).
// Like every other record, a relation has its own Id, written first in its
// record (handbook section 5: tag, size, Id, numbers and flags, text).
//
// Feature R6: a follow request moves pending -> accepted or declined, and
// only in that order, through DEFINED STEPS: accept() turns a REQUEST into a
// FOLLOW, decline() turns it into DECLINED; both refuse anything else.
class Relation : public Serializable
{
public:
    enum Kind { FOLLOW = 1, REQUEST = 2, BLOCK = 3, MUTE = 4, RESTRICT = 5, DECLINED = 6 };

    static const std::uint8_t TAG_RELATION = 1;

    Relation(Kind kind, int fromAccountId, int toAccountId);   // new: takes the next free Id
    Relation();   // for loading

    int getId() const;
    Kind getKind() const;
    int getFromId() const;
    int getToId() const;
    Time getCreatedAt() const;

    // R6: REQUEST -> FOLLOW. Throws std::logic_error if this is not a request.
    void accept();
    // R6: REQUEST -> DECLINED. Throws std::logic_error if this is not a request.
    void decline();

    // Version 2 layout (current): Id, from Id, to Id, kind, created time.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    // Version 1 layout (older follows.dat files, before relations had an Id):
    // from Id, to Id, kind, created time. The relation gets a NEW Id, so an
    // old file can be loaded and is then saved in the version 2 layout.
    void readVersion1(std::istream& in);

    // --- Next free Id (static, saved in config.txt as next_relation_id) ---
    static int getNextId();
    static void setNextId(int id);

private:
    // Reads and checks the fields that both layouts share.
    void readSharedFields(std::istream& in);

    static int nextId;

    int id;
    Kind kind;
    int fromId;
    int toId;
    Time createdAt;
};
