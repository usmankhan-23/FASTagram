#include "models/CampusNotification.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"

CampusNotification::CampusNotification(int recipientId, int actorId, int postId, Area notificationArea,
                                       const std::string& sentence)
    : Notification(recipientId, actorId, postId),
      area(notificationArea),
      text(sentence.size() > static_cast<std::size_t>(MAX_TEXT_LENGTH) ? sentence.substr(0, MAX_TEXT_LENGTH) : sentence)
{
}

CampusNotification::CampusNotification()
    : Notification(),
      area(EVENT),
      text("")
{
}

std::uint8_t CampusNotification::getTypeTag() const
{
    return TAG_CAMPUS;
}

std::string CampusNotification::getText() const
{
    return text;
}

std::string CampusNotification::getIconName() const
{
    switch (area)
    {
    case EVENT:      return "calendar";
    case MARKET:     return "bookmark";
    case STUDY_ROOM: return "users";
    case LOST_FOUND: return "pin";
    default:         return "megaphone";
    }
}

CampusNotification::Area CampusNotification::getArea() const
{
    return area;
}

void CampusNotification::onClick(NotificationNavigator& navigator) const
{
    switch (area)
    {
    case EVENT:
    case LOST_FOUND:
        if (getPostId() != -1)
        {
            navigator.openPost(getPostId());
        }
        break;
    case MARKET:
        navigator.openChatWith(getActorId());   // the conversation about the listing
        break;
    case STUDY_ROOM:
        navigator.openStudyRooms();
        break;
    default:
        navigator.openPost(getPostId());          // moderation: the post, if it still exists
        break;
    }
}

void CampusNotification::write(std::ostream& out) const
{
    Notification::write(out);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(area));
    BinaryIO::writeString(out, text);
}

void CampusNotification::read(std::istream& in)
{
    Notification::read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    std::uint8_t areaNumber = BinaryIO::readUInt8(in);
    text = BinaryIO::readString(in);
    if (ErrorState::hasError())
    {
        return;
    }
    if (areaNumber > MODERATION || static_cast<int>(text.size()) > MAX_TEXT_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "notifications.dat: a campus notification is damaged.");
        return;
    }
    area = static_cast<Area>(areaNumber);
}
