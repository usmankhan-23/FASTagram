#pragma once

#include "models/Post.h"

// X2: a campus notice with a title. Only Faculty, Society and Admin
// accounts may publish one (the PostManager asks Account::canPostNotice()).
// A notice is pinned above every feed. It is just one more kind of post:
// it inherits likes, comments, saving and drawing from Post.
class NoticePost : public Post
{
public:
    static const int MAX_TITLE_LENGTH = 60;

    NoticePost(int authorId, const std::string& title, const std::string& body);
    NoticePost();

    std::uint8_t getTypeTag() const override;
    std::string getKindName() const override;
    void paint(PostPainter& painter) const override;
    bool isPinned() const override;
    std::string getSearchText() const override;
    std::string getShortText() const override;

    std::string getTitle() const;

    void write(std::ostream& out) const override;
    void read(std::istream& in) override;

private:
    std::string title;
};
