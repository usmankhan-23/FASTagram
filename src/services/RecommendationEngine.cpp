#include "services/RecommendationEngine.h"

#include "core/TextParser.h"
#include "models/Account.h"
#include "models/Comment.h"
#include "models/EventPost.h"
#include "models/Group.h"
#include "models/Listing.h"
#include "models/Post.h"
#include "models/StudyRoomInfo.h"
#include "models/StudySession.h"
#include "services/NewestFirstOrder.h"

static const std::int64_t SECONDS_PER_DAY = 24 * 60 * 60;

// How much each action tells about an interest (see the header).
static const int WEIGHT_SAVED = 4;
static const int WEIGHT_LIKED = 3;
static const int WEIGHT_COMMENTED = 3;
static const int WEIGHT_WROTE = 2;
static const int WEIGHT_VIEWED = 1;
static const int WEIGHT_EVENT_JOINED = 3;
static const int WEIGHT_LISTING_ASKED = 3;
static const int MOST_VIEWED_POSTS_USED = 50;   // the newest viewed posts that count

static int smaller(int a, int b)
{
    return a < b ? a : b;
}

static bool contains(const DynamicArray<int>& list, int id)
{
    for (std::size_t i = 0; i < list.size(); i++)
    {
        if (list[i] == id)
        {
            return true;
        }
    }
    return false;
}

RecommendationEngine::RecommendationEngine(const PostManager& postManager, const UserManager& userManager,
                                           const VisibilityRule& visibilityRule, const SavedManager& savedManager,
                                           const EventManager& eventManager,
                                           const MarketplaceManager& marketplaceManager,
                                           const StudyRoomManager& roomManager,
                                           const AnalyticsManager& analyticsManager)
    : posts(postManager),
      users(userManager),
      visibility(visibilityRule),
      saved(savedManager),
      campusEvents(eventManager),
      market(marketplaceManager),
      rooms(roomManager),
      analytics(analyticsManager)
{
}

std::string RecommendationEngine::nameOf(int accountId) const
{
    Account* account = users.findAccount(accountId);
    return account == nullptr ? "someone" : account->getDisplayName();
}

std::string RecommendationEngine::namesText(const DynamicArray<int>& accountIds) const
{
    if (accountIds.empty())
    {
        return "";
    }
    std::string text = nameOf(accountIds[0]);
    if (accountIds.size() == 2)
    {
        text += " and 1 other";
    }
    else if (accountIds.size() > 2)
    {
        text += " and " + std::to_string(accountIds.size() - 1) + " others";
    }
    return text;
}

// ---------------------------------------------------------------------------
// The interest profile
// ---------------------------------------------------------------------------

InterestProfile RecommendationEngine::buildProfile(int viewerId) const
{
    InterestProfile profile;
    addPostInterests(viewerId, profile);
    addCampusInterests(viewerId, profile);
    return profile;
}

// Adds every hashtag of "post" with "weight", and its author.
static void addPostSignal(InterestProfile& profile, const Post& post, int viewerId, int weight)
{
    DynamicArray<std::string> tags = TextParser::findTags(post.getSearchText());
    for (std::size_t t = 0; t < tags.size(); t++)
    {
        profile.addTag(tags[t], weight);
    }
    // Anonymous posts never tell who wrote them - not even to the engine's
    // "creators you engage with".
    if (post.getAuthorId() != viewerId && !post.isAnonymous())
    {
        profile.addAuthor(post.getAuthorId(), weight);
    }
}

// True if the account wrote a comment (or reply) anywhere in the list.
static bool hasCommentBy(const DynamicArray<Comment*>& comments, int accountId)
{
    for (std::size_t i = 0; i < comments.size(); i++)
    {
        if (comments[i]->getAuthorId() == accountId || hasCommentBy(comments[i]->getReplies(), accountId))
        {
            return true;
        }
    }
    return false;
}

void RecommendationEngine::addPostInterests(int viewerId, InterestProfile& profile) const
{
    const DynamicArray<Post*>& all = posts.getAllPosts();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        const Post& post = *all[i];
        if (post.getAuthorId() == viewerId)
        {
            addPostSignal(profile, post, viewerId, WEIGHT_WROTE);
            continue;
        }
        if (post.isLikedBy(viewerId))
        {
            addPostSignal(profile, post, viewerId, WEIGHT_LIKED);
        }
        if (hasCommentBy(post.getComments(), viewerId))
        {
            addPostSignal(profile, post, viewerId, WEIGHT_COMMENTED);
        }
    }

    DynamicArray<Post*> savedPosts = saved.getSavedPosts(viewerId, SavedManager::ALL_SAVED);
    for (std::size_t i = 0; i < savedPosts.size(); i++)
    {
        addPostSignal(profile, *savedPosts[i], viewerId, WEIGHT_SAVED);
    }

    DynamicArray<int> viewed = analytics.getViewedPostIds(viewerId);
    for (std::size_t i = 0; i < viewed.size() && static_cast<int>(i) < MOST_VIEWED_POSTS_USED; i++)
    {
        Post* post = posts.findPost(viewed[i]);
        if (post != nullptr)
        {
            addPostSignal(profile, *post, viewerId, WEIGHT_VIEWED);
        }
    }
}

void RecommendationEngine::addCampusInterests(int viewerId, InterestProfile& profile) const
{
    // Events the viewer said Going or Maybe to.
    DynamicArray<EventPost*> events = posts.getEvents(viewerId);
    for (std::size_t i = 0; i < events.size(); i++)
    {
        int answer = events[i]->getAnswerOf(viewerId);
        if (answer == EventPost::GOING || answer == EventPost::MAYBE)
        {
            profile.addEventCategory(campusEvents.getInfo(events[i]->getId()).getCategory(), WEIGHT_EVENT_JOINED);
        }
    }

    // Listings the viewer asked a seller about.
    DynamicArray<Listing*> asked = market.getInterestedListings(viewerId);
    for (std::size_t i = 0; i < asked.size(); i++)
    {
        profile.addListingCategory(asked[i]->getCategory(), WEIGHT_LISTING_ASKED);
    }

    // The courses and subjects of the viewer's study rooms.
    DynamicArray<Group*> myRooms = rooms.getRoomsOf(viewerId);
    for (std::size_t i = 0; i < myRooms.size(); i++)
    {
        StudyRoomInfo* info = rooms.findRoomInfo(myRooms[i]->getId());
        if (info != nullptr)
        {
            profile.addWord(info->getCourseCode());
            profile.addWord(info->getSubject());
        }
    }
}

// ---------------------------------------------------------------------------
// Posts
// ---------------------------------------------------------------------------

bool RecommendationEngine::isRecommendablePost(int viewerId, const Post& post) const
{
    std::uint8_t tag = post.getTypeTag();
    bool ordinaryKind = tag == Post::TAG_PHOTO || tag == Post::TAG_TEXT || tag == Post::TAG_CAROUSEL ||
                        tag == Post::TAG_POLL || tag == Post::TAG_VIDEO;
    return ordinaryKind && post.getAuthorId() != viewerId && !post.isAnonymous() && !post.isArchived() &&
           !post.isLikedBy(viewerId) && !saved.isSaved(viewerId, post.getId()) &&
           visibility.canSeePost(viewerId, post) && !users.hasMuted(viewerId, post.getAuthorId());
}

DynamicArray<Recommendation> RecommendationEngine::recommendPosts(int viewerId, int maxCount, const Time& now) const
{
    InterestProfile profile = buildProfile(viewerId);

    // Candidates: public posts (Explore) and posts of people the viewer
    // follows (Home), each once.
    DynamicArray<Post*> candidates = posts.getExplorePosts(viewerId);
    DynamicArray<Post*> home = posts.getHomeFeed(viewerId, NewestFirstOrder());
    for (std::size_t i = 0; i < home.size(); i++)
    {
        bool listed = false;
        for (std::size_t j = 0; j < candidates.size(); j++)
        {
            if (candidates[j] == home[i])
            {
                listed = true;
            }
        }
        if (!listed)
        {
            candidates.push_back(home[i]);
        }
    }

    DynamicArray<Recommendation> result;
    for (std::size_t i = 0; i < candidates.size(); i++)
    {
        const Post& post = *candidates[i];
        if (!isRecommendablePost(viewerId, post))
        {
            continue;
        }

        // Signal 1: hashtags the viewer cares about.
        DynamicArray<std::string> tags = TextParser::findTags(post.getSearchText());
        int tagPoints = 0;
        for (std::size_t t = 0; t < tags.size(); t++)
        {
            tagPoints += smaller(profile.getTagWeight(tags[t]), 10);
        }
        tagPoints *= 3;

        // Signal 2: liked by people the viewer follows.
        DynamicArray<int> friendLikers;
        const DynamicArray<int>& likers = post.getLikerIds();
        for (std::size_t l = 0; l < likers.size(); l++)
        {
            if (users.isFollowing(viewerId, likers[l]) && visibility.canSeeAccount(viewerId, likers[l]))
            {
                friendLikers.push_back(likers[l]);
            }
        }
        int friendPoints = static_cast<int>(friendLikers.size()) * 4;

        // Signal 3: a creator the viewer engages with.
        int authorPoints = smaller(profile.getAuthorWeight(post.getAuthorId()), 10) * 2;

        // Signal 4: popular, and signal 5: new.
        int popularity = smaller(post.getLikeCount() + post.countComments() * 2, 20) / 2;
        std::int64_t ageDays = (now - post.getCreatedAt()) / SECONDS_PER_DAY;
        int freshness = ageDays < 7 ? static_cast<int>(7 - ageDays) : 0;

        int score = tagPoints + friendPoints + authorPoints + popularity + freshness;
        if (tagPoints + friendPoints + authorPoints + popularity == 0)
        {
            continue;   // newness alone is not a reason to recommend
        }
        if (analytics.hasViewed(viewerId, post.getId()))
        {
            score /= 2;   // seen before: still possible, but lower
        }

        // The reason names the strongest signal.
        std::string reason = "Popular on campus";
        int strongest = popularity;
        if (authorPoints > strongest)
        {
            strongest = authorPoints;
            reason = "You often engage with " + nameOf(post.getAuthorId());
        }
        if (friendPoints > strongest)
        {
            strongest = friendPoints;
            reason = "Liked by " + namesText(friendLikers) + " you follow";
        }
        if (tagPoints > strongest)
        {
            reason = "Because you like #" + profile.findStrongestTag(tags);
        }
        result.push_back(Recommendation(Recommendation::POST, post.getId(), score, reason));
    }
    Recommendation::keepBest(result, maxCount);
    return result;
}

// ---------------------------------------------------------------------------
// People
// ---------------------------------------------------------------------------

DynamicArray<Recommendation> RecommendationEngine::recommendPeople(int viewerId, int maxCount) const
{
    InterestProfile profile = buildProfile(viewerId);
    DynamicArray<int> following = users.getFollowingIds(viewerId);
    DynamicArray<Group*> myRooms = rooms.getRoomsOf(viewerId);

    DynamicArray<Recommendation> result;
    const DynamicArray<Account*>& accounts = users.getAccounts();
    for (std::size_t i = 0; i < accounts.size(); i++)
    {
        int id = accounts[i]->getId();
        if (id == viewerId || accounts[i]->getTypeTag() == Account::TAG_BOT || contains(following, id) ||
            users.hasRequested(viewerId, id) || users.isBlockedEitherWay(viewerId, id) ||
            !visibility.canSeeAccount(viewerId, id))
        {
            continue;
        }

        // Followed by people the viewer follows.
        DynamicArray<int> mutuals;
        for (std::size_t f = 0; f < following.size(); f++)
        {
            if (users.isFollowing(following[f], id))
            {
                mutuals.push_back(following[f]);
            }
        }
        int mutualPoints = static_cast<int>(mutuals.size()) * 4;
        int followsYouPoints = users.isFollowing(id, viewerId) ? 6 : 0;

        std::string sharedRoom = "";
        int roomPoints = 0;
        for (std::size_t r = 0; r < myRooms.size(); r++)
        {
            if (myRooms[r]->isMember(id))
            {
                roomPoints += 3;
                sharedRoom = myRooms[r]->getName();
            }
        }
        int engagesYouPoints = smaller(analytics.countEngagementsWith(id, viewerId), 5) * 2;
        int youEngagePoints = smaller(profile.getAuthorWeight(id), 10);

        // Do they post about what the viewer likes?
        std::string sharedTag = "";
        int tagPoints = 0;
        const DynamicArray<Post*>& all = posts.getAllPosts();
        for (std::size_t p = 0; p < all.size(); p++)
        {
            if (all[p]->getAuthorId() != id || all[p]->isAnonymous() || !visibility.canSeePost(viewerId, *all[p]))
            {
                continue;
            }
            DynamicArray<std::string> tags = TextParser::findTags(all[p]->getSearchText());
            std::string tag = profile.findStrongestTag(tags);
            if (!tag.empty() && profile.getTagWeight(tag) > tagPoints)
            {
                tagPoints = profile.getTagWeight(tag);
                sharedTag = tag;
            }
        }
        tagPoints = smaller(tagPoints, 6);

        int score = mutualPoints + followsYouPoints + roomPoints + engagesYouPoints + youEngagePoints + tagPoints;
        if (score == 0)
        {
            continue;
        }
        std::string reason = "Posts about #" + sharedTag;
        int strongest = tagPoints;
        if (youEngagePoints > strongest)
        {
            strongest = youEngagePoints;
            reason = "You liked their posts";
        }
        if (engagesYouPoints > strongest)
        {
            strongest = engagesYouPoints;
            reason = "Engages with your posts";
        }
        if (roomPoints > strongest)
        {
            strongest = roomPoints;
            reason = "In your study room " + sharedRoom;
        }
        if (followsYouPoints > strongest)
        {
            strongest = followsYouPoints;
            reason = "Follows you";
        }
        if (mutualPoints > strongest)
        {
            reason = "Followed by " + namesText(mutuals) + " you follow";
        }
        result.push_back(Recommendation(Recommendation::PERSON, id, score, reason));
    }
    Recommendation::keepBest(result, maxCount);
    return result;
}

// ---------------------------------------------------------------------------
// Events
// ---------------------------------------------------------------------------

DynamicArray<Recommendation> RecommendationEngine::recommendEvents(int viewerId, int maxCount, const Time& now) const
{
    InterestProfile profile = buildProfile(viewerId);
    DynamicArray<EventPost*> upcoming = campusEvents.discover(viewerId, EventManager::ANY_CATEGORY,
                                                              EventManager::UPCOMING, "", now);
    DynamicArray<Recommendation> result;
    for (std::size_t i = 0; i < upcoming.size(); i++)
    {
        const EventPost& event = *upcoming[i];
        int id = event.getId();
        if (event.getAuthorId() == viewerId || event.getAnswerOf(viewerId) != -1 || campusEvents.isFull(id))
        {
            continue;
        }
        int category = campusEvents.getInfo(id).getCategory();
        int categoryPoints = smaller(profile.getEventCategoryWeight(category), 9) * 3;

        DynamicArray<int> friendsGoing = campusEvents.getAttendees(id, viewerId);
        int friendPoints = static_cast<int>(friendsGoing.size()) * 4;
        int organiserPoints = users.isFollowing(viewerId, event.getAuthorId()) ? 3 : 0;

        std::string text = event.getTitle() + " " + event.getCaption();
        std::string word = profile.findWordIn(text);
        DynamicArray<std::string> tags = TextParser::findTags(text);
        std::string tag = profile.findStrongestTag(tags);
        int matchPoints = (word.empty() ? 0 : 5) + (tag.empty() ? 0 : smaller(profile.getTagWeight(tag), 6));

        std::int64_t secondsAway = event.getStartsAt() - now;
        int soonPoints = secondsAway <= 3 * SECONDS_PER_DAY ? 2 : 0;
        int popularity = smaller(event.countAnswers(EventPost::GOING), 10) / 2;

        int score = categoryPoints + friendPoints + organiserPoints + matchPoints + soonPoints + popularity;
        if (score == 0)
        {
            continue;
        }
        std::string reason = popularity > 0 ? "Popular on campus" : "Happening soon";
        int strongest = popularity > soonPoints ? popularity : soonPoints;
        if (organiserPoints > strongest)
        {
            strongest = organiserPoints;
            reason = "By " + nameOf(event.getAuthorId()) + ", whom you follow";
        }
        if (matchPoints > strongest)
        {
            strongest = matchPoints;
            reason = !word.empty() ? "About " + word : "Because you like #" + tag;
        }
        if (categoryPoints > strongest)
        {
            strongest = categoryPoints;
            reason = "Like the " + EventInfo::getCategoryName(category) + " events you joined";
        }
        if (friendPoints > strongest)
        {
            reason = namesText(friendsGoing) + (friendsGoing.size() == 1 ? " is going" : " are going");
        }
        result.push_back(Recommendation(Recommendation::EVENT, id, score, reason));
    }
    Recommendation::keepBest(result, maxCount);
    return result;
}

// ---------------------------------------------------------------------------
// Marketplace listings
// ---------------------------------------------------------------------------

DynamicArray<Recommendation> RecommendationEngine::recommendListings(int viewerId, int maxCount,
                                                                     const Time& now) const
{
    InterestProfile profile = buildProfile(viewerId);
    DynamicArray<Listing*> forSale = market.browse(viewerId, MarketplaceManager::ANY_CATEGORY, "", -1,
                                                   MarketplaceManager::NEWEST);
    DynamicArray<Recommendation> result;
    for (std::size_t i = 0; i < forSale.size(); i++)
    {
        const Listing& listing = *forSale[i];
        if (listing.getSellerId() == viewerId || contains(listing.getInterestedIds(), viewerId))
        {
            continue;
        }
        int categoryPoints = smaller(profile.getListingCategoryWeight(listing.getCategory()), 9) * 3;
        std::string text = listing.getTitle() + " " + listing.getDescription();
        std::string word = profile.findWordIn(text);
        int wordPoints = word.empty() ? 0 : 5;
        int sellerPoints = users.isFollowing(viewerId, listing.getSellerId()) ? 3 : 0;
        int freshness = (now - listing.getCreatedAt()) < 3 * SECONDS_PER_DAY ? 1 : 0;

        if (categoryPoints + wordPoints + sellerPoints == 0)
        {
            continue;   // "new" alone is not a reason
        }
        int score = categoryPoints + wordPoints + sellerPoints + freshness;
        std::string reason = "Sold by " + nameOf(listing.getSellerId()) + ", whom you follow";
        int strongest = sellerPoints;
        if (wordPoints > strongest)
        {
            strongest = wordPoints;
            reason = "Matches " + word;
        }
        if (categoryPoints > strongest)
        {
            reason = "Like the " + TextParser::toLowercase(Listing::getCategoryName(listing.getCategory())) + " you asked about";
        }
        result.push_back(Recommendation(Recommendation::LISTING, listing.getId(), score, reason));
    }
    Recommendation::keepBest(result, maxCount);
    return result;
}

// ---------------------------------------------------------------------------
// Study rooms
// ---------------------------------------------------------------------------

DynamicArray<Recommendation> RecommendationEngine::recommendRooms(int viewerId, int maxCount, const Time& now) const
{
    InterestProfile profile = buildProfile(viewerId);
    DynamicArray<Group*> open = rooms.discoverRooms(viewerId, "");
    DynamicArray<Recommendation> result;
    for (std::size_t i = 0; i < open.size(); i++)
    {
        const Group& room = *open[i];
        DynamicArray<int> friends;
        const DynamicArray<int>& members = room.getMemberIds();
        for (std::size_t m = 0; m < members.size(); m++)
        {
            if (members[m] != viewerId && users.isFollowing(viewerId, members[m]))
            {
                friends.push_back(members[m]);
            }
        }
        int friendPoints = static_cast<int>(friends.size()) * 4;

        StudyRoomInfo* info = rooms.findRoomInfo(room.getId());
        std::string text = room.getName();
        if (info != nullptr)
        {
            text += " " + info->getCourseCode() + " " + info->getSubject();
        }
        std::string word = profile.findWordIn(text);
        int wordPoints = word.empty() ? 0 : 5;
        int sessionPoints = rooms.getSessions(room.getId(), viewerId, now, false).empty() ? 0 : 2;

        if (friendPoints + wordPoints == 0)
        {
            continue;   // a session alone is not a reason
        }
        int score = friendPoints + wordPoints + sessionPoints;
        std::string reason = "Studies " + word;
        if (friendPoints > wordPoints)
        {
            reason = namesText(friends) + (friends.size() == 1 ? " is a member" : " are members");
        }
        result.push_back(Recommendation(Recommendation::ROOM, room.getId(), score, reason));
    }
    Recommendation::keepBest(result, maxCount);
    return result;
}
