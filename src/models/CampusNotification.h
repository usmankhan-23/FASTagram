#pragma once

#include <string>

#include "models/Notification.h"

// CampusNotification - one notification class for the campus features:
// events (someone is going, an event you joined changed or was cancelled),
// the marketplace (interest in your listing, a reservation or sale), study
// rooms (a new member, a planned session), Lost and Found (a claim, and
// its answer) and moderation (your post was hidden or removed).
//
// Unlike the older kinds, the sentence is stored with the notification
// (it holds the event or item title), and its AREA decides what a click
// opens (POLYMORPHISM still: onClick is this class's own answer).
class CampusNotification : public Notification
{
public:
    enum Area { EVENT = 0, MARKET = 1, STUDY_ROOM = 2, LOST_FOUND = 3, MODERATION = 4 };
    static const int MAX_TEXT_LENGTH = 200;

    CampusNotification(int recipientId, int actorId, int postId, Area area, const std::string& text);
    CampusNotification();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getText() const override;
    std::string getIconName() const override;
    void onClick(NotificationNavigator& navigator) const override;
    Area getArea() const;

    // Base fields first (Notification::write), then the area and the text.
    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    Area area;
    std::string text;
};
