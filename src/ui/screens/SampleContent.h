#pragma once

#include <string>
#include <vector>

#include "ui/widgets/PostCard.h"

// TEMPORARY (Stage 2 only): sample posts, people and a little shared state
// for the UI skeleton.
//
// Stage 2 builds the screens before the model and service classes exist.
// Instead of copying the same sample data into many screens, they all read
// it from this one small class. It also keeps the few things that several
// screens must agree on - who is signed in, who follows whom, which
// accounts are private - so following someone on a profile really changes
// the Home feed.
//
// In Stage 3 this class is deleted: the Session, UserManager, PostManager
// and the Account/Post models take over.
//
// Everything is static: there is no SampleContent object.
class SampleContent
{
public:
    static const int POST_COUNT = 9;
    static const int PERSON_COUNT = 8;
    static const int TAG_COUNT = 6;

    // --- Posts ---
    // Fills a PostCard with sample post number "index" (0 to POST_COUNT - 1).
    static void loadPost(int index, PostCard& card);
    static std::string getTag(int index);    // e.g. "#fastlife"

    // --- People ---
    static std::string getPersonName(int index);
    static void setPersonName(int index, const std::string& name);
    static std::string getPersonUsername(int index);
    static std::string getPersonType(int index);       // Student, Faculty, Society, Admin or Bot
    static std::string getPersonBio(int index);
    static void setPersonBio(int index, const std::string& bio);
    static int findPersonByName(const std::string& name);          // -1 if not found
    static int findPersonByUsername(const std::string& username);  // without '@'; -1 if not found

    // Private accounts (feature A5).
    static bool isPrivate(int index);
    static void setPrivate(int index, bool isPrivateAccount);

    // Following (feature R2): one call updates BOTH sides' counts.
    static bool isFollowed(const std::string& personName);
    static bool isFollowedIndex(int index);
    static void setFollowed(int index, bool follow);
    static int getFollowerCount(int index);
    static int getFollowingCount(int index);

    // Follow requests to the signed-in user (feature R6). A request moves
    // from pending to accepted or declined, and only in that order.
    static const int REQUEST_PENDING = 0;
    static const int REQUEST_ACCEPTED = 1;
    static const int REQUEST_DECLINED = 2;
    static int getRequestCount();
    static int getPendingRequestCount();
    static int getRequestFrom(int request);
    static int getRequestState(int request);
    static void answerRequest(int request, bool accept);

    // Days in a row with at least one post (feature X8).
    static int getStreakDays(int index);

    // --- Chats (features M1, M2, M3, M6) ---
    // Every message belongs to one chat. Messages are kept in parallel
    // lists: entry i of each list belongs to message i.
    static const int STATUS_SENT = 0;
    static const int STATUS_DELIVERED = 1;
    static const int STATUS_SEEN = 2;
    static int getChatCount();
    static int getChatPartner(int chat);
    static int findOrCreateChat(int person);
    static std::vector<int> getMessagesOfChat(int chat);   // message numbers, oldest first
    static std::string getMessageText(int message);
    static bool isMessageMine(int message);
    static bool isMessagePhoto(int message);
    static std::string getMessageTime(int message);
    static int getMessageStatus(int message);
    static void setMessageStatus(int message, int status);
    static int addMessage(int chat, const std::string& text, bool mine, bool photo);
    static int getUnreadCount(int chat);
    static void markChatRead(int chat);

    // --- Society membership (feature X5) ---
    // The society holds member Ids, not copies of the members (aggregation).
    static int getSocietyMemberCount();
    static std::vector<int> getSocietyMembers();
    static bool isSocietyMember(int person);
    static void setSocietyMember(int person, bool member);

    // --- Signed-in account (features A2, A7) ---
    static int getCurrentUser();
    static std::string getCurrentUserName();
    static void setCurrentUser(int index);
    static int getOpenAccountCount();
    static int getOpenAccount(int position);
    static void addOpenAccount(int index);

private:
    static std::string names[PERSON_COUNT];
    static std::string bios[PERSON_COUNT];
    static bool privateAccounts[PERSON_COUNT];
    static bool followedByMe[PERSON_COUNT];
    static int followerCounts[PERSON_COUNT];
    static int followingCounts[PERSON_COUNT];
    static int currentUser;
    static std::vector<int> openAccounts;
    static int requestFrom[2];
    static int requestStates[2];

    static void createSampleChats();
    static bool chatsCreated;
    static std::vector<int> chatPartners;
    static std::vector<int> chatUnread;
    static std::vector<int> messageChat;
    static std::vector<std::string> messageText;
    static std::vector<bool> messageMine;
    static std::vector<bool> messagePhoto;
    static std::vector<std::string> messageTime;
    static std::vector<int> messageStatus;
    static std::vector<int> societyMembers;
};
