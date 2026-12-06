#pragma once

#include "models/Post.h"

// An ANONYMOUS campus post: text only, with a topic. The author's Id is
// stored (moderation, the daily limit and account deletion need it), but
// every screen shows "Anonymous" instead of the name - isAnonymous() says so.
//
// MODERATION STATE changes only through defined steps:
//   VISIBLE --hideForReview()--> HIDDEN --approve()--> APPROVED
// A hidden post is seen only by its author and by admins. An approved post
// was checked by an admin and is not hidden automatically again.
class AnonymousPost : public Post
{
public:
    enum Topic { GENERAL = 0, ACADEMICS = 1, CAMPUS_LIFE = 2, QUESTION = 3, SUPPORT = 4 };
    static const int TOPIC_COUNT = 5;
    enum ModerationState { VISIBLE = 0, HIDDEN = 1, APPROVED = 2 };

    static const int MIN_TEXT_LENGTH = 5;
    static const int MAX_TEXT_LENGTH = 280;

    AnonymousPost(int authorId, const std::string& text, int topic);
    AnonymousPost();   // for loading

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;
    bool isAnonymous() const override;
    bool isHiddenByModeration() const override;
    void setCaption(const std::string& newText) override;

    Topic getTopic() const;
    ModerationState getModerationState() const;
    static std::string getTopicName(int topic);

    // Moderation steps (the ModerationManager decides WHEN).
    bool hideForReview();   // false if already hidden or approved
    bool approve();         // false unless hidden or visible

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    static void checkText(const std::string& text);

    Topic topic;
    ModerationState moderation;
};
