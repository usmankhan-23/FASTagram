#include "models/AnonymousPost.h"

#include "core/BinaryIO.h"
#include "core/ErrorState.h"
#include "core/PostPainter.h"

AnonymousPost::AnonymousPost(int authorId, const std::string& text, int newTopic)
    : Post(authorId, NO_GROUP, text),
      topic(GENERAL),
      moderation(VISIBLE)
{
    checkText(text);
    if (ErrorState::hasError())
    {
        return;
    }
    if (newTopic < 0 || newTopic >= TOPIC_COUNT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a topic.");
        return;
    }
    topic = static_cast<Topic>(newTopic);
    takeNextId();   // all checks passed
}

AnonymousPost::AnonymousPost()
    : Post(),
      topic(GENERAL),
      moderation(VISIBLE)
{
}

void AnonymousPost::checkText(const std::string& text)
{
    if (static_cast<int>(text.size()) < MIN_TEXT_LENGTH)
    {
        ErrorState::report(ErrorState::VALIDATION, "Write at least a few words.");
        return;
    }
    checkTextLength(text, MAX_TEXT_LENGTH, "An anonymous post");
}

std::uint8_t AnonymousPost::getTypeTag() const
{
    return TAG_ANONYMOUS;
}

std::string AnonymousPost::getKindName() const
{
    return "Anonymous";
}

void AnonymousPost::paint(PostPainter& painter) const
{
    painter.showLargeText();
}

bool AnonymousPost::isAnonymous() const
{
    return true;
}

bool AnonymousPost::isHiddenByModeration() const
{
    return moderation == HIDDEN;
}

void AnonymousPost::setCaption(const std::string& newText)
{
    checkText(newText);
    if (ErrorState::hasError())
    {
        return;
    }
    Post::setCaption(newText);
}

AnonymousPost::Topic AnonymousPost::getTopic() const
{
    return topic;
}

AnonymousPost::ModerationState AnonymousPost::getModerationState() const
{
    return moderation;
}

std::string AnonymousPost::getTopicName(int topicNumber)
{
    switch (topicNumber)
    {
    case GENERAL:     return "General";
    case ACADEMICS:   return "Academics";
    case CAMPUS_LIFE: return "Campus life";
    case QUESTION:    return "Question";
    case SUPPORT:     return "Support";
    }
    return "General";
}

bool AnonymousPost::hideForReview()
{
    if (moderation != VISIBLE)
    {
        return false;   // already hidden, or an admin approved it
    }
    moderation = HIDDEN;
    return true;
}

bool AnonymousPost::approve()
{
    if (moderation == APPROVED)
    {
        return false;
    }
    moderation = APPROVED;
    return true;
}

// The base record, then the topic and the moderation state (one byte each).
void AnonymousPost::write(std::ostream& out) const
{
    Post::write(out);
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(topic));
    BinaryIO::writeUInt8(out, static_cast<std::uint8_t>(moderation));
}

void AnonymousPost::read(std::istream& in)
{
    Post::read(in);
    if (ErrorState::hasError())
    {
        return;
    }
    std::uint8_t topicByte = BinaryIO::readUInt8(in);
    std::uint8_t stateByte = BinaryIO::readUInt8(in);
    if (topicByte >= TOPIC_COUNT || stateByte > APPROVED || static_cast<int>(getCaption().size()) < MIN_TEXT_LENGTH ||
        static_cast<int>(getCaption().size()) > MAX_TEXT_LENGTH)
    {
        ErrorState::report(ErrorState::FILE, "posts.dat: an anonymous post is damaged.");
        return;
    }
    topic = static_cast<Topic>(topicByte);
    moderation = static_cast<ModerationState>(stateByte);
}
