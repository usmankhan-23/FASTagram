#include "ui/screens/SampleContent.h"

void SampleContent::loadPost(int index, PostCard& card)
{
    // Every post kind of the Core features appears at least once.
    if (index == 0)
    {
        card.setKind(PostCard::PHOTO);
        card.setAuthor("Ayesha Rehman", "Student");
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
        card.setAuthor("Hamza Khan", "Student");
        card.setTimeLabel("18 min ago");
        card.setAgeMinutes(18);
        card.setCaption("Does anyone have the notes for OOP lecture 12? @ayesha.r said she wrote them down. #oop");
        card.setLikes(9, false);
        card.setCommentCount(5);
    }
    else if (index == 2)
    {
        card.setKind(PostCard::POLL);
        card.setAuthor("Robotics Society", "Society");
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
        card.setAuthor("Sara Ahmed", "Student");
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
        card.setAuthor("Dr. Imran Ali", "Faculty");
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
        card.setAuthor("Admin Office", "Admin");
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
        card.setAuthor("Hamza Khan", "Student");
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
        card.setAuthor("Sara Ahmed", "Student");
        card.setTimeLabel("2 days ago");
        card.setAgeMinutes(2880);
        card.setCaption("Study group for Linear Algebra this Thursday at 4 pm. Everyone is welcome! #study");
        card.setLikes(12, false);
        card.setCommentCount(5);
    }
    else
    {
        card.setKind(PostCard::PHOTO);
        card.setAuthor("Robotics Society", "Society");
        card.setTimeLabel("3 days ago");
        card.setAgeMinutes(4320);
        card.setCaption("Our line-follower robot finally works! #robotics #procom");
        card.setPictures(1, 2);
        card.setLikes(88, false);
        card.setCommentCount(5);
    }
}

std::string SampleContent::getCurrentUserName()
{
    return "Ayesha Rehman";
}

std::string SampleContent::getPersonName(int index)
{
    const char* names[PERSON_COUNT] = { "Ayesha Rehman", "Hamza Khan", "Sara Ahmed", "Dr. Imran Ali",
                                        "Robotics Society", "FAST Buddy", "Admin Office" };
    if (index < 0 || index >= PERSON_COUNT)
    {
        return "";
    }
    return names[index];
}

std::string SampleContent::getPersonUsername(int index)
{
    const char* usernames[PERSON_COUNT] = { "ayesha.r", "hamza.k", "sara.a", "imran.ali",
                                            "robotics", "fast.buddy", "admin" };
    if (index < 0 || index >= PERSON_COUNT)
    {
        return "";
    }
    return usernames[index];
}

std::string SampleContent::getPersonType(int index)
{
    // "Bot" is the practice-partner account (feature M6).
    const char* types[PERSON_COUNT] = { "Student", "Student", "Student", "Faculty",
                                        "Society", "Bot", "Admin" };
    if (index < 0 || index >= PERSON_COUNT)
    {
        return "";
    }
    return types[index];
}

bool SampleContent::isFollowed(const std::string& personName)
{
    return personName == "Hamza Khan" || personName == "Sara Ahmed"
        || personName == "Dr. Imran Ali" || personName == "Robotics Society";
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
