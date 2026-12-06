#pragma once

#include <cstdint>
#include <string>

#include "core/MessagePainter.h"
#include "core/Serializable.h"
#include "core/Time.h"
#include "models/DeliveryStatus.h"
#include "models/ReactionSet.h"

// Message is the ABSTRACT BASE of chat messages (features M2, M3, M4).
//
// Family (each in its own files): TextMessage, PhotoMessage,
// SharedPostMessage (I4), StoryReplyMessage (S4) and VideoMessage (B1).
//
// POLYMORPHISM (M2): each kind paints itself through a MessagePainter, so
// the chat screen draws every bubble the same way and never asks which kind
// of message it holds.
//
// TEMPLATE METHOD (M4): paint() and getPreviewText() are written once here.
// They first check whether the message was UNSENT (then every kind looks
// the same: "Message unsent"); otherwise they call the kind's own
// paintContent() / getContentPreview().
//
// Every message also has a ReactionSet (M4: one emoji reaction per person).
//
// A Chat owns its messages. In messages.dat each message is a record with
// its chat Id (an Id, never a pointer).
class Message : public Serializable
{
public:
    static const std::uint8_t TAG_TEXT = 1;
    static const std::uint8_t TAG_PHOTO = 2;
    static const std::uint8_t TAG_SHARED_POST = 3;   // I4
    static const std::uint8_t TAG_STORY_REPLY = 4;   // S4
    static const std::uint8_t TAG_VIDEO = 5;         // B1

    // messages.dat record layout: 1 = before M4, 2 = with the unsent flag
    // and the reactions after the delivery status.
    static const int RECORD_VERSION = 2;

    ~Message() override;

    Message(const Message&) = delete;
    Message& operator=(const Message&) = delete;

    virtual std::uint8_t getTypeTag() const = 0;

    // Draws the message; an unsent one as "Message unsent" (template method).
    void paint(MessagePainter& painter) const;
    std::string getPreviewText() const;                  // one line for the chat list

    virtual bool usesImage(const std::string& imageName) const;
    virtual std::string getImageName() const;            // "" if it has no picture
    virtual std::string getVideoName() const;            // B1: "" if it has no video

    int getId() const;
    int getChatId() const;
    int getSenderId() const;
    Time getSentAt() const;

    // M3: the status object decides what is drawn; it only moves forward.
    const DeliveryStatus& getStatus() const;
    void markDelivered();
    void markSeen();

    // M4 unsend: the content is removed for BOTH people (the chat keeps a
    // "Message unsent" line in its place) and its reactions go. Only the
    // ChatManager calls this, after checking that the sender asked.
    void unsend();
    bool isUnsent() const;

    // M4 reactions: one per account (the same again = taken back).
    ReactionSet::Change react(int accountId, ReactionSet::Kind kind);
    const ReactionSet& getReactions() const;
    void removeReactionOf(int accountId);

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

    // The ChatManager tells every message which layout the file being
    // loaded uses (see RECORD_VERSION), then sets it back.
    static void setLoadingVersion(int version);

protected:
    Message(int chatId, int senderId);   // new message (takes the next Id)
    Message();                           // for loading
    void takeNextId();                   // called LAST in each derived constructor

    // Each kind's own part of paint() and getPreviewText().
    virtual void paintContent(MessagePainter& painter) const = 0;
    virtual std::string getContentPreview() const = 0;

    // Called by unsend(): each kind forgets its content (text, picture, ...).
    virtual void clearContent() = 0;

private:
    static int nextId;
    static int loadingVersion;

    int id;
    int chatId;
    int senderId;
    Time sentAt;
    DeliveryStatus status;
    bool unsent;
    ReactionSet reactions;
};
