#include "services/MessageFactory.h"

#include "core/ErrorState.h"
#include "models/PhotoMessage.h"
#include "models/VideoMessage.h"
#include "models/SharedPostMessage.h"
#include "models/StoryReplyMessage.h"
#include "models/TextMessage.h"

Message* MessageFactory::createEmpty(std::uint8_t typeTag)
{
    switch (typeTag)
    {
    case Message::TAG_TEXT:        return new TextMessage();
    case Message::TAG_PHOTO:       return new PhotoMessage();
    case Message::TAG_VIDEO:       return new VideoMessage();
    case Message::TAG_SHARED_POST: return new SharedPostMessage();   // I4
    case Message::TAG_STORY_REPLY: return new StoryReplyMessage();   // S4
    }
    ErrorState::report(ErrorState::FILE, "messages.dat: unknown message tag " + std::to_string(typeTag) + ".");
    return nullptr;
}
