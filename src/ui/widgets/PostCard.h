#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "core/PostPainter.h"
#include "models/Post.h"
#include "ui/widgets/AnimatedValue.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ParticleBurst.h"
#include "ui/widgets/Widget.h"

// PostCard is the VIEW that draws one post in a feed, grid or detail screen.
//
// HOW A POST DRAWS ITSELF (handbook section 4, "Where drawing code lives"):
// PostCard implements the PostPainter interface. showPost() fills in the
// common parts (author, time, caption, likes) and then calls the post's own
// virtual paint(*this). Each kind of post answers by calling one of the
// painter functions below (showPicture, showPollOption, ...). So:
//   - the post decides what its body looks like (POLYMORPHISM),
//   - the model never includes raylib or any ui header,
//   - feeds hold Post* and draw every kind in one loop, without type checks.
//
// MULTIPLE INHERITANCE: PostCard IS a Widget (it is drawn and clicked) and
// IS a PostPainter (posts paint through it). PostPainter is a pure
// interface, so this is the simple, safe kind of multiple inheritance.
//
// Interaction: the card reports what happened (like, vote, link, open);
// the SCREEN passes it on to the PostManager, which changes the post.
//
// Usage each frame:
//   card.showPost(post, ...);                       // when the data changed
//   float height = card.layoutCard(x, y, width);    // positions everything
//   card.update();                                   // mouse input
//   card.draw();
//
// MOTION (drawing only - the like logic is unchanged):
//   - the heart turns pink and "pops" (springs past full size and back),
//   - a double-click on the picture shows a big heart with a small burst,
//   - the like count slides to its new number.
// Screens rebuild their cards after a change; copyMotionFrom() lets a new
// card continue the animations of the old card for the same post.
class PostCard : public Widget, public PostPainter
{
public:
    static const int MAX_POLL_OPTIONS = 4;
    static const int RSVP_COUNT = 3;   // X3: Going, Maybe, Can't go

    PostCard();

    // Fills the card from a post. authorName/accountType/avatarImage come
    // from the post's author account (the screen looks them up by Id).
    void showPost(const Post& post, const std::string& authorName, const std::string& accountType,
                  const std::string& avatarImage, int commentCount, int viewerId);

    int getPostId() const;
    int getAuthorId() const;

    // Continues the running animations of an older card of the SAME post
    // (used after a screen rebuilds its cards). Changes nothing else.
    void copyMotionFrom(const PostCard& older);
    bool isOpenItem() const;   // a lost-and-found item that is not claimed yet (X4)
    void setShowCommentLink(bool show);

    // P8: whether the viewer has saved this post (the bookmark is filled).
    void setSaved(bool isSaved);
    bool wasSaveRequested() const;      // the bookmark was clicked (the screen asks the SavedManager)

    // --- PostPainter: called by the post's paint() ---
    int getViewerId() const override;
    void showPicture(const std::string& imageName) override;
    void showPictures(const DynamicArray<std::string>& imageNames) override;
    void showVideo(const VideoClip& clip) override;
    void showLargeText() override;
    void showPollOption(const std::string& text, int votes, bool isMyVote) override;
    void showNotice(const std::string& title) override;
    void showLostFound(const std::string& itemName, const std::string& place,
                       bool lost, bool claimed) override;
    void showEvent(const std::string& title, const std::string& when, const std::string& venue,
                   int going, int maybe, int cannotGo, int myAnswer, bool started) override;

    // --- Layout and input ---
    float layoutCard(float x, float y, float width);
    void update() override;
    void draw() const override;

    // --- What happened this frame ---
    bool wasOpenRequested() const;      // comment icon or "View all comments"
    bool wasShareRequested() const;     // I4: the paper plane (send the post in a chat)
    bool wasAuthorClicked() const;
    bool wasBodyClicked() const;        // e.g. the pinned notice opens the campus board
    bool wasPlayRequested() const;      // B1: the video's picture was clicked (play it)
    bool isVideo() const;
    Rectangle getPictureArea() const;   // where the picture / video is (after layoutCard)
    bool wasLikeChanged() const;        // the screen calls PostManager::toggleLike
    int getVoteRequested() const;       // poll option or event answer (X3) clicked, or -1
    std::string getClickedLink() const; // "#tag" or "@name", or "" if none

    // Draws a small square preview of a post, used by grids (Explore and
    // Profile). The card must have been filled with showPost() first.
    static void drawTile(Rectangle tile, const PostCard& post, bool hovered);

    // A small square version for lists (search results): the picture of a
    // photo post, otherwise a soft square with an icon for the post's kind
    // (text, poll, notice, lost-and-found, event) - no words, so it fits.
    static void drawThumb(Rectangle square, const PostCard& post);

protected:
    int getHoverCursor() const override;   // the card itself is not a button

private:
    enum Kind { PHOTO, TEXT, CAROUSEL, POLL, NOTICE, LOST_FOUND, EVENT, VIDEO };

    void toggleLike();
    float layoutCaption(float x, float y, float width, int fontSize);
    void drawCaption() const;
    void drawHeader() const;
    void drawBody() const;

    // Content
    int postId;
    int authorId;
    int viewerId;
    Kind kind;
    std::string authorName;
    std::string accountType;
    std::string timeLabel;
    std::string caption;
    std::string title;
    std::string place;
    bool lostItem;
    bool claimed;
    int likeCount;
    bool liked;
    int commentCount;
    DynamicArray<std::string> pictures;
    int currentPicture;
    DynamicArray<std::string> pollOptions;
    DynamicArray<int> pollVotes;
    int myVote;               // -1 = not voted yet (also the viewer's event answer, X3)
    std::string eventWhen;    // X3
    int eventCounts[RSVP_COUNT];
    bool eventStarted;
    bool profilePinned;       // P9: shown with a pin on the profile grid
    bool showCommentLink;
    std::string videoLength;  // B1: "0:12" on a video's thumbnail

    // Widgets inside the card (composition)
    Avatar avatar;
    Button likeButton;
    Button commentButton;
    Button shareButton;               // I4
    Button previousButton;
    Button nextButton;
    Button pollButtons[MAX_POLL_OPTIONS];
    Button rsvpButtons[RSVP_COUNT];   // X3

    // Layout results (worked out in layoutCard, used by update and draw)
    Rectangle avatarArea;
    Rectangle authorNameArea;
    Rectangle pictureArea;
    Rectangle bodyArea;
    Rectangle commentLinkArea;
    float actionsY;
    DynamicArray<std::string> captionWords;
    DynamicArray<Rectangle> captionWordAreas;
    int captionFontSize;

    // Results of this frame
    bool openRequested;
    bool shareRequested;
    bool authorClicked;
    bool bodyClicked;
    bool playRequested;
    bool likeChanged;
    int voteRequested;
    std::string clickedLink;

    // Double-click detection and the big heart after a double-click like
    float secondsSincePictureClick;
    float likePopSeconds;      // counts DOWN from BIG_HEART_SECONDS while the big heart shows

    // Motion
    AnimatedValue heartScale;  // the small heart's pop
    AnimatedValue countTick;   // 0 -> 1 while the like count slides to its new number
    int tickFromCount;         // the number shown before the change
    ParticleBurst burst;       // around the big heart

    void drawHeart() const;
    void drawLikeCount(float x, float y) const;

    // P8 save (bookmark) button, on the right of the action row.
    Button saveButton;
    bool saved;
    bool saveRequested;
};
