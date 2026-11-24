#pragma once

#include <string>
#include <vector>

#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/Widget.h"

// PostCard is the VIEW CLASS that draws one post in a feed, grid or detail
// screen (handbook section 4, "Where drawing code lives": a matching view
// class built from the post, so model classes never contain drawing code).
//
// It shows every Core kind of post: photo (P1), text (P2), carousel (P3),
// poll (P4), notice (X2) and lost-and-found (X4), with:
//   - the author, account badge (A3) and time label (P7),
//   - a heart to like/unlike; double-clicking a picture also likes it (I1),
//   - #tags and @names drawn as links that can be clicked (P6),
//   - carousel arrows and position dots (P3), poll voting, one vote (P4).
//
// Stage 2: the screens fill the card with sample content. In Stage 3 the
// card is built from the real Post objects, and liking or voting is passed
// on to the PostManager, which keeps the counts correct.
//
// Usage each frame:
//   float height = card.layoutCard(x, y, width);   // positions everything
//   card.update();                                  // mouse input
//   card.draw();
class PostCard : public Widget
{
public:
    enum Kind { PHOTO, TEXT, CAROUSEL, POLL, NOTICE, LOST_FOUND };

    // Picture filters for the preview in the New post screen (feature C4).
    enum Filter { FILTER_NONE, FILTER_GRAYSCALE, FILTER_BRIGHTNESS, FILTER_CONTRAST, FILTER_BLUR };

    static const int MAX_PICTURES = 5;
    static const int MAX_POLL_OPTIONS = 4;

    PostCard();

    // --- Content ---
    void setKind(Kind newKind);
    Kind getKind() const;
    void setAuthor(const std::string& name, const std::string& accountType);
    std::string getAuthorName() const;
    std::string getAccountType() const;
    void setTimeLabel(const std::string& label);   // e.g. "2 min ago" (feature P7)
    void setAgeMinutes(int minutes);                // used to sort by "newest"
    int getAgeMinutes() const;
    void setCaption(const std::string& text);
    std::string getCaption() const;
    void setTitle(const std::string& text);         // notice title / lost-and-found item
    std::string getTitle() const;
    void setPlace(const std::string& text);         // lost-and-found place
    void setStatus(const std::string& text);        // "Open" or "Claimed"
    void setLostOrFound(const std::string& text);   // "Lost" or "Found"
    void setLikes(int count, bool likedByMe);
    int getLikeCount() const;
    bool isLiked() const;
    void setCommentCount(int count);
    int getCommentCount() const;
    void setPictures(int count, int firstPictureSeed);
    int getPictureCount() const;
    int getPictureSeed() const;
    void addPollOption(const std::string& text, int votes);
    void setShowCommentLink(bool show);

    // --- Layout and input ---
    // Positions the card and everything inside it; returns its height.
    float layoutCard(float x, float y, float width);
    void update() override;
    void draw() const override;

    // --- What happened this frame ---
    bool wasOpenRequested() const;      // comment icon or "View all comments"
    bool wasAuthorClicked() const;
    bool wasBodyClicked() const;        // e.g. the pinned notice opens the campus board
    bool wasLikeChanged() const;
    std::string getClickedLink() const; // "#tag" or "@name", or "" if none

    // Draws a picture placeholder (pictures arrive with the ImageStore in
    // Stage 3). The same seed always gives the same picture. Public and
    // static so other screens (Explore grid, New post preview) can reuse it.
    static void drawPicture(Rectangle area, int seed, Filter filter, float strength);

    // Draws a small square preview of a post, used by grids (Explore and
    // Profile). Each kind of post gets a simple preview.
    static void drawTile(Rectangle tile, const PostCard& post, bool hovered);

protected:
    int getHoverCursor() const override;   // the card itself is not a button

private:
    void toggleLike();
    float layoutCaption(float x, float y, float width, int fontSize);
    void drawCaption() const;
    void drawHeader() const;
    void drawBody() const;

    // Content
    Kind kind;
    std::string authorName;
    std::string accountType;
    std::string timeLabel;
    int ageMinutes;
    std::string caption;
    std::string title;
    std::string place;
    std::string status;
    std::string lostOrFound;
    int likeCount;
    bool liked;
    int commentCount;
    int pictureCount;
    int pictureSeed;
    int currentPicture;
    std::vector<std::string> pollOptions;
    std::vector<int> pollVotes;
    int myVote;               // -1 = not voted yet
    bool showCommentLink;

    // Widgets inside the card (composition)
    Avatar avatar;
    Button likeButton;
    Button commentButton;
    Button previousButton;
    Button nextButton;
    Button pollButtons[MAX_POLL_OPTIONS];

    // Layout results (worked out in layoutCard, used by update and draw)
    Rectangle avatarArea;
    Rectangle authorNameArea;
    Rectangle pictureArea;
    Rectangle bodyArea;
    Rectangle commentLinkArea;
    float actionsY;
    std::vector<std::string> captionWords;
    std::vector<Rectangle> captionWordAreas;
    int captionFontSize;

    // Results of this frame
    bool openRequested;
    bool authorClicked;
    bool bodyClicked;
    bool likeChanged;
    std::string clickedLink;

    // Double-click detection and the little "pop" when liking
    float secondsSincePictureClick;
    float likePopSeconds;
};
