#include "ui/screens/SampleContent.h"

// ---------------------------------------------------------------------------
// Sample posts
// ---------------------------------------------------------------------------

void SampleContent::loadPost(int index, PostCard& card)
{
    // Every post kind of the Core features appears at least once.
    if (index == 0)
    {
        card.setKind(PostCard::PHOTO);
        card.setAuthor(names[0], "Student");
        card.setTimeLabel("2 min ago");
        card.setAgeMinutes(2);
        card.setCaption("Golden hour over the main block after the last lab. #fastlife #campus");
        card.setPictures(1, 0);
        card.setLikes(24, false);
        card.setCommentCount(5);
    }
    else if (index == 1)
    {
        card.setKind(PostCard::TEXT);
        card.setAuthor(names[1], "Student");
        card.setTimeLabel("18 min ago");
        card.setAgeMinutes(18);
        card.setCaption("Does anyone have the notes for OOP lecture 12? @ayesha.r said she wrote them down. #oop");
        card.setLikes(9, false);
        card.setCommentCount(5);
    }
    else if (index == 2)
    {
        card.setKind(PostCard::POLL);
        card.setAuthor(names[4], "Society");
        card.setTimeLabel("1 h ago");
        card.setAgeMinutes(60);
        card.setCaption("Which day works best for the robotics workshop?");
        card.addPollOption("Monday", 12);
        card.addPollOption("Wednesday", 30);
        card.addPollOption("Saturday", 18);
        card.setLikes(31, false);
        card.setCommentCount(5);
    }
    else if (index == 3)
    {
        card.setKind(PostCard::CAROUSEL);
        card.setAuthor(names[2], "Student");
        card.setTimeLabel("3 h ago");
        card.setAgeMinutes(180);
        card.setCaption("Highlights from Procom day! #procom #fastlife");
        card.setPictures(5, 1);
        card.setLikes(57, true);
        card.setCommentCount(5);
    }
    else if (index == 4)
    {
        card.setKind(PostCard::PHOTO);
        card.setAuthor(names[3], "Faculty");
        card.setTimeLabel("Yesterday");
        card.setAgeMinutes(1500);
        card.setCaption("Lab 3 is open for the evening batch this week. #labs");
        card.setPictures(1, 3);
        card.setLikes(15, false);
        card.setCommentCount(5);
    }
    else if (index == 5)
    {
        card.setKind(PostCard::NOTICE);
        card.setAuthor(names[6], "Admin");
        card.setTimeLabel("2 h ago");
        card.setAgeMinutes(120);
        card.setTitle("Mid-term exams start on Monday");
        card.setCaption("Seating plans are on the notice board outside the library.");
        card.setLikes(40, false);
        card.setCommentCount(5);
    }
    else if (index == 6)
    {
        card.setKind(PostCard::LOST_FOUND);
        card.setAuthor(names[1], "Student");
        card.setTimeLabel("5 h ago");
        card.setAgeMinutes(300);
        card.setLostOrFound("Lost");
        card.setStatus("Open");
        card.setTitle("Blue water bottle");
        card.setPlace("Library, 2nd floor");
        card.setCaption("It has a FAST sticker on it. Please message me if you find it.");
        card.setLikes(3, false);
        card.setCommentCount(5);
    }
    else if (index == 7)
    {
        card.setKind(PostCard::TEXT);
        card.setAuthor(names[2], "Student");
        card.setTimeLabel("2 days ago");
        card.setAgeMinutes(2880);
        card.setCaption("Study group for Linear Algebra this Thursday at 4 pm. Everyone is welcome! #study");
        card.setLikes(12, false);
        card.setCommentCount(5);
    }
    else
    {
        card.setKind(PostCard::PHOTO);
        card.setAuthor(names[4], "Society");
        card.setTimeLabel("3 days ago");
        card.setAgeMinutes(4320);
        card.setCaption("Our line-follower robot finally works! #robotics #procom");
        card.setPictures(1, 2);
        card.setLikes(88, false);
        card.setCommentCount(5);
    }
}

// ---------------------------------------------------------------------------
// Sample people and shared state (static members)
// ---------------------------------------------------------------------------

std::string SampleContent::names[PERSON_COUNT] = {
    "Ayesha Rehman", "Hamza Khan", "Sara Ahmed", "Dr. Imran Ali",
    "Robotics Society", "FAST Buddy", "Admin Office", "Zainab Malik"
};
std::string SampleContent::bios[PERSON_COUNT] = {
    "CS student. Coffee, code and campus photos.",
    "Robotics and late-night labs.",
    "Procom volunteer.",
    "Assistant Professor, Computer Science.",
    "Building robots on campus since 2009.",
    "Your practice partner. I reply to every message.",
    "Official campus notices.",
    "Photography club."
};
bool SampleContent::privateAccounts[PERSON_COUNT] = { false, false, false, false, false, false, false, true };
bool SampleContent::followedByMe[PERSON_COUNT] = { false, true, true, true, true, false, false, false };
int SampleContent::followerCounts[PERSON_COUNT] = { 128, 96, 210, 340, 512, 1, 980, 75 };
int SampleContent::followingCounts[PERSON_COUNT] = { 180, 140, 160, 40, 20, 0, 5, 90 };
int SampleContent::currentUser = 0;
std::vector<int> SampleContent::openAccounts = { 0 };
int SampleContent::requestFrom[2] = { 7, 1 };   // Zainab Malik and Hamza Khan
int SampleContent::requestStates[2] = { REQUEST_PENDING, REQUEST_PENDING };

bool SampleContent::chatsCreated = false;
std::vector<int> SampleContent::chatPartners;
std::vector<int> SampleContent::chatUnread;
std::vector<int> SampleContent::messageChat;
std::vector<std::string> SampleContent::messageText;
std::vector<bool> SampleContent::messageMine;
std::vector<bool> SampleContent::messagePhoto;
std::vector<std::string> SampleContent::messageTime;
std::vector<int> SampleContent::messageStatus;
std::vector<int> SampleContent::societyMembers = { 1, 2, 7 };   // Hamza, Sara, Zainab

static bool isValidPerson(int index)
{
    return index >= 0 && index < SampleContent::PERSON_COUNT;
}

std::string SampleContent::getPersonName(int index)
{
    if (!isValidPerson(index))
    {
        return "";
    }
    return names[index];
}

void SampleContent::setPersonName(int index, const std::string& name)
{
    if (isValidPerson(index))
    {
        names[index] = name;
    }
}

std::string SampleContent::getPersonUsername(int index)
{
    const char* usernames[PERSON_COUNT] = { "ayesha.r", "hamza.k", "sara.a", "imran.ali",
                                            "robotics", "fast.buddy", "admin", "zainab.m" };
    if (!isValidPerson(index))
    {
        return "";
    }
    return usernames[index];
}

std::string SampleContent::getPersonType(int index)
{
    // "Bot" is the practice-partner account (feature M6).
    const char* types[PERSON_COUNT] = { "Student", "Student", "Student", "Faculty",
                                        "Society", "Bot", "Admin", "Student" };
    if (!isValidPerson(index))
    {
        return "";
    }
    return types[index];
}

std::string SampleContent::getPersonBio(int index)
{
    if (!isValidPerson(index))
    {
        return "";
    }
    return bios[index];
}

void SampleContent::setPersonBio(int index, const std::string& bio)
{
    if (isValidPerson(index))
    {
        bios[index] = bio;
    }
}

int SampleContent::findPersonByName(const std::string& name)
{
    for (int i = 0; i < PERSON_COUNT; i++)
    {
        if (names[i] == name)
        {
            return i;
        }
    }
    return -1;
}

int SampleContent::findPersonByUsername(const std::string& username)
{
    for (int i = 0; i < PERSON_COUNT; i++)
    {
        if (getPersonUsername(i) == username)
        {
            return i;
        }
    }
    return -1;
}

bool SampleContent::isPrivate(int index)
{
    return isValidPerson(index) && privateAccounts[index];
}

void SampleContent::setPrivate(int index, bool isPrivateAccount)
{
    if (isValidPerson(index))
    {
        privateAccounts[index] = isPrivateAccount;
    }
}

bool SampleContent::isFollowed(const std::string& personName)
{
    return isFollowedIndex(findPersonByName(personName));
}

bool SampleContent::isFollowedIndex(int index)
{
    return isValidPerson(index) && followedByMe[index];
}

// One call keeps both sides consistent (feature R2): the other person's
// follower count and the current user's following count change together.
void SampleContent::setFollowed(int index, bool follow)
{
    if (!isValidPerson(index) || followedByMe[index] == follow)
    {
        return;
    }
    followedByMe[index] = follow;
    if (follow)
    {
        followerCounts[index]++;
        followingCounts[currentUser]++;
    }
    else
    {
        followerCounts[index]--;
        followingCounts[currentUser]--;
    }
}

int SampleContent::getFollowerCount(int index)
{
    if (!isValidPerson(index))
    {
        return 0;
    }
    return followerCounts[index];
}

int SampleContent::getFollowingCount(int index)
{
    if (!isValidPerson(index))
    {
        return 0;
    }
    return followingCounts[index];
}

int SampleContent::getRequestCount()
{
    return 2;
}

int SampleContent::getPendingRequestCount()
{
    int count = 0;
    for (int i = 0; i < getRequestCount(); i++)
    {
        if (requestStates[i] == REQUEST_PENDING)
        {
            count++;
        }
    }
    return count;
}

int SampleContent::getRequestFrom(int request)
{
    return requestFrom[request];
}

int SampleContent::getRequestState(int request)
{
    return requestStates[request];
}

// The state only changes through this one method, and only from pending.
// Accepting changes the counts of both people together.
void SampleContent::answerRequest(int request, bool accept)
{
    if (requestStates[request] != REQUEST_PENDING)
    {
        return;
    }
    if (accept)
    {
        requestStates[request] = REQUEST_ACCEPTED;
        followerCounts[currentUser]++;
        followingCounts[requestFrom[request]]++;
    }
    else
    {
        requestStates[request] = REQUEST_DECLINED;
    }
}

int SampleContent::getStreakDays(int index)
{
    const int streaks[PERSON_COUNT] = { 6, 2, 0, 1, 9, 0, 0, 3 };
    if (!isValidPerson(index))
    {
        return 0;
    }
    return streaks[index];
}

// ---------------------------------------------------------------------------
// Chats
// ---------------------------------------------------------------------------

// The sample chats are created the first time any chat function is used.
void SampleContent::createSampleChats()
{
    // The flag is set first, so the calls below do not start this again.
    if (chatsCreated)
    {
        return;
    }
    chatsCreated = true;

    int hamza = findOrCreateChat(1);
    addMessage(hamza, "Are you coming to the lab today?", false, false);
    addMessage(hamza, "Yes, after the 2 pm lecture.", true, false);
    addMessage(hamza, "Great, see you there!", false, false);
    chatUnread[hamza] = 1;

    int sara = findOrCreateChat(2);
    addMessage(sara, "Here is the Procom photo I promised.", false, true);
    addMessage(sara, "It looks amazing, thanks!", true, false);

    int buddy = findOrCreateChat(5);
    addMessage(buddy, "Hi! I'm FAST Buddy, your practice partner. Send me anything and I will reply.", false, false);
    chatUnread[buddy] = 1;

    // The messages above were all read by the other person already.
    for (std::size_t i = 0; i < messageStatus.size(); i++)
    {
        messageStatus[i] = STATUS_SEEN;
    }
}

int SampleContent::getChatCount()
{
    createSampleChats();
    return static_cast<int>(chatPartners.size());
}

int SampleContent::getChatPartner(int chat)
{
    return chatPartners[chat];
}

int SampleContent::findOrCreateChat(int person)
{
    createSampleChats();
    for (std::size_t i = 0; i < chatPartners.size(); i++)
    {
        if (chatPartners[i] == person)
        {
            return static_cast<int>(i);
        }
    }
    chatPartners.push_back(person);
    chatUnread.push_back(0);
    return static_cast<int>(chatPartners.size()) - 1;
}

std::vector<int> SampleContent::getMessagesOfChat(int chat)
{
    createSampleChats();
    std::vector<int> result;
    for (std::size_t i = 0; i < messageChat.size(); i++)
    {
        if (messageChat[i] == chat)
        {
            result.push_back(static_cast<int>(i));
        }
    }
    return result;
}

std::string SampleContent::getMessageText(int message) { return messageText[message]; }
bool SampleContent::isMessageMine(int message) { return messageMine[message]; }
bool SampleContent::isMessagePhoto(int message) { return messagePhoto[message]; }
std::string SampleContent::getMessageTime(int message) { return messageTime[message]; }
int SampleContent::getMessageStatus(int message) { return messageStatus[message]; }

// A message only moves forward: sent -> delivered -> seen (feature M3).
void SampleContent::setMessageStatus(int message, int status)
{
    if (status > messageStatus[message])
    {
        messageStatus[message] = status;
    }
}

int SampleContent::addMessage(int chat, const std::string& text, bool mine, bool photo)
{
    messageChat.push_back(chat);
    messageText.push_back(text);
    messageMine.push_back(mine);
    messagePhoto.push_back(photo);
    messageTime.push_back("now");
    messageStatus.push_back(STATUS_SENT);
    return static_cast<int>(messageChat.size()) - 1;
}

int SampleContent::getUnreadCount(int chat)
{
    createSampleChats();
    return chatUnread[chat];
}

void SampleContent::markChatRead(int chat)
{
    chatUnread[chat] = 0;
}

// ---------------------------------------------------------------------------
// Society membership
// ---------------------------------------------------------------------------

int SampleContent::getSocietyMemberCount()
{
    // 211 members who are not in the sample data, plus the sample members.
    return 211 + static_cast<int>(societyMembers.size());
}

std::vector<int> SampleContent::getSocietyMembers()
{
    return societyMembers;
}

bool SampleContent::isSocietyMember(int person)
{
    for (std::size_t i = 0; i < societyMembers.size(); i++)
    {
        if (societyMembers[i] == person)
        {
            return true;
        }
    }
    return false;
}

void SampleContent::setSocietyMember(int person, bool member)
{
    if (member && !isSocietyMember(person))
    {
        societyMembers.push_back(person);
    }
    if (!member)
    {
        for (std::size_t i = 0; i < societyMembers.size(); i++)
        {
            if (societyMembers[i] == person)
            {
                societyMembers.erase(societyMembers.begin() + i);
                break;
            }
        }
    }
}

int SampleContent::getCurrentUser()
{
    return currentUser;
}

std::string SampleContent::getCurrentUserName()
{
    return names[currentUser];
}

void SampleContent::setCurrentUser(int index)
{
    if (isValidPerson(index))
    {
        currentUser = index;
        addOpenAccount(index);
    }
}

int SampleContent::getOpenAccountCount()
{
    return static_cast<int>(openAccounts.size());
}

int SampleContent::getOpenAccount(int position)
{
    return openAccounts[position];
}

void SampleContent::addOpenAccount(int index)
{
    for (std::size_t i = 0; i < openAccounts.size(); i++)
    {
        if (openAccounts[i] == index)
        {
            return;   // already open
        }
    }
    openAccounts.push_back(index);
}

std::string SampleContent::getTag(int index)
{
    const char* tags[TAG_COUNT] = { "#fastlife", "#procom", "#oop", "#labs", "#exams", "#study" };
    if (index < 0 || index >= TAG_COUNT)
    {
        return "";
    }
    return tags[index];
}
