#pragma once

#include <cstdint>
#include <string>

#include "core/MessagePainter.h"
#include "core/Serializable.h"
#include "core/Time.h"
#include "models/DeliveryStatus.h"

// Message is the ABSTRACT BASE of chat messages (features M2, M3).
//
// Family: TextMessage and PhotoMessage (each in its own files). Shared posts
// would be a third kind, but Share (I4) is an Advanced feature that this
// project did not choose.
//
// POLYMORPHISM (M2): each kind paints itself through a MessagePainter, so
// the chat screen draws every bubble the same way and never asks which kind
// of message it holds.
//
// A Chat owns its messages. In messages.dat each message is a record with
// its chat Id (an Id, never a pointer).
class Message : public Serializable
{
public:
    static const std::uint8_t TAG_TEXT = 1;
    static const std::uint8_t TAG_PHOTO = 2;

    ~Message() override;

    Message(const Message&) = delete;
    Message& operator=(const Message&) = delete;

    virtual std::uint8_t getTypeTag() const = 0;
    virtual void paint(MessagePainter& painter) const = 0;
    virtual std::string getPreviewText() const = 0;     // one line for the chat list
    virtual bool usesImage(const std::string& imageName) const;
    virtual std::string getImageName() const;            // "" if it has no picture

    int getId() const;
    int getChatId() const;
    int getSenderId() const;
    Time getSentAt() const;

    // M3: the status object decides what is drawn; it only moves forward.
    const DeliveryStatus& getStatus() const;
    void markDelivered();
    void markSeen();

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

    static int getNextId();
    static void setNextId(int id);

protected:
    Message(int chatId, int senderId);   // new message (takes the next Id)
    Message();                           // for loading
    void takeNextId();                   // called LAST in each derived constructor

private:
    static int nextId;

    int id;
    int chatId;
    int senderId;
    Time sentAt;
    DeliveryStatus status;
};
