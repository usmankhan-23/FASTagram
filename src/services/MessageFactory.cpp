#include "services/MessageFactory.h"

#include "core/ErrorState.h"
#include "models/PhotoMessage.h"
#include "models/TextMessage.h"

Message* MessageFactory::createEmpty(std::uint8_t typeTag)
{
    switch (typeTag)
    {
    case Message::TAG_TEXT:  return new TextMessage();
    case Message::TAG_PHOTO: return new PhotoMessage();
    }
    ErrorState::report(ErrorState::FILE, "messages.dat: unknown message tag " + std::to_string(typeTag) + ".");
    return nullptr;
}
