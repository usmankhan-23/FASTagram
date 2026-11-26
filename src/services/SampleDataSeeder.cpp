#include "services/SampleDataSeeder.h"

#include "core/Time.h"
#include "models/EventPost.h"
#include "models/Post.h"
#include "services/PostDraft.h"

const char* SampleDataSeeder::SAMPLE_PASSWORD = "fast1234";

// Small helpers so the sample list below stays easy to read.
static Post* addPost(AppServices& services, int author, PostDraft& draft, int hoursAgo)
{
    Post* post = services.posts.createPost(author, draft);
    post->setCreatedAt(Time::now().minus(static_cast<std::int64_t>(hoursAgo) * Time::SECONDS_PER_HOUR));
    return post;
}

static PostDraft photo(const std::string& caption, const std::string& picture)
{
    PostDraft draft;
    draft.kind = PostDraft::PHOTO;
    draft.caption = caption;
    draft.imageNames.push_back(picture);
    return draft;
}

static PostDraft text(const std::string& caption)
{
    PostDraft draft;
    draft.kind = PostDraft::TEXT;
    draft.caption = caption;
    return draft;
}

void SampleDataSeeder::seed(AppServices& services)
{
    UserManager& users = services.users;
    std::string password = SAMPLE_PASSWORD;

    // --- Accounts (A3: every kind, X1: roll numbers in the campus format) ---
    Account* ali = users.signUp(Account::TAG_STUDENT, "ali", "Ali Raza", password, "i26-1001");
    Account* sara = users.signUp(Account::TAG_STUDENT, "sara", "Sara Ahmed", password, "i25-2045");
    Account* hamza = users.signUp(Account::TAG_STUDENT, "hamza", "Hamza Tariq", password, "i24-3310");
    Account* zainab = users.signUp(Account::TAG_STUDENT, "zainab", "Zainab Ali", password, "i26-1042");
    Account* nadia = users.signUp(Account::TAG_FACULTY, "drnadia", "Dr. Nadia Khan", password, "");
    Account* acm = users.signUp(Account::TAG_SOCIETY, "acm", "FAST ACM Chapter", password, "");
    Account* admin = users.signUp(Account::TAG_ADMIN, "admin", "Campus Admin", password, "");
    Account* bot = users.signUp(Account::TAG_BOT, "buddy", "Practice Buddy", password, "");

    users.updateProfile(ali->getId(), "Ali Raza", "ali", "CS student. Coffee, code and cricket.");
    users.updateProfile(sara->getId(), "Sara Ahmed", "sara", "Photography club | SE batch 25");
    users.updateProfile(hamza->getId(), "Hamza Tariq", "hamza", "Night owl programmer.");
    users.updateProfile(zainab->getId(), "Zainab Ali", "zainab", "First year. Say hi!");
    users.updateProfile(nadia->getId(), "Dr. Nadia Khan", "drnadia", "Assistant Professor, Computer Science.");
    users.updateProfile(acm->getId(), "FAST ACM Chapter", "acm", "Workshops, contests and robotics.");
    users.updateProfile(admin->getId(), "Campus Admin", "admin", "Official campus announcements.");
    users.updateProfile(bot->getId(), "Practice Buddy", "buddy", "I reply to every message - try me!");

    users.setAvatar(ali->getId(), "avatars/avatar_1.png");
    users.setAvatar(sara->getId(), "avatars/avatar_4.png");
    users.setAvatar(hamza->getId(), "avatars/avatar_3.png");
    users.setAvatar(zainab->getId(), "avatars/avatar_2.png");
    users.setAvatar(nadia->getId(), "avatars/avatar_6.png");
    users.setAvatar(bot->getId(), "avatars/avatar_5.png");
    users.setPrivate(hamza->getId(), true);   // A5: a private account

    // --- Follows (R2) and requests (R6) ---
    users.follow(ali->getId(), sara->getId());
    users.follow(ali->getId(), nadia->getId());
    users.follow(ali->getId(), acm->getId());
    users.follow(ali->getId(), bot->getId());
    users.follow(sara->getId(), ali->getId());
    users.follow(sara->getId(), acm->getId());
    users.follow(zainab->getId(), ali->getId());
    users.follow(zainab->getId(), sara->getId());
    users.follow(hamza->getId(), ali->getId());
    users.follow(ali->getId(), hamza->getId());              // a request (hamza is private) ...
    users.acceptRequest(hamza->getId(), ali->getId());       // ... that hamza accepted
    users.follow(zainab->getId(), hamza->getId());           // still pending
    users.follow(sara->getId(), hamza->getId());             // still pending

    // --- Posts (several days, so time labels and Ali's streak are real) ---
    PostDraft draft = photo("First week back on campus! #fastlife", "art/campus_gate.png");
    addPost(services, ali->getId(), draft, 72);
    draft = text("Does anyone have the OOP lab manual? @sara #oop");
    addPost(services, ali->getId(), draft, 48);
    draft = photo("Library at golden hour #library #fastlife", "art/library.png");
    Post* library = addPost(services, sara->getId(), draft, 30);
    draft = photo("Evening match at the ground #cricket", "art/cricket.png");
    addPost(services, ali->getId(), draft, 26);
    draft = photo("Chai break between classes #cafe", "art/cafe.png");
    addPost(services, zainab->getId(), draft, 20);
    draft = photo("Late night debugging session #code", "art/code_night.png");
    addPost(services, hamza->getId(), draft, 12);

    draft = PostDraft();
    draft.kind = PostDraft::CAROUSEL;
    draft.caption = "Highlights from our robotics workshop #robotics #acm";
    draft.imageNames.push_back("art/robotics.png");
    draft.imageNames.push_back("art/code_night.png");
    draft.imageNames.push_back("art/study_notes.png");
    addPost(services, acm->getId(), draft, 6);

    draft = PostDraft();
    draft.kind = PostDraft::POLL;
    draft.caption = "Best place to study for midterms?";
    draft.pollOptions.push_back("Library");
    draft.pollOptions.push_back("Cafe");
    draft.pollOptions.push_back("Lab");
    Post* poll = addPost(services, ali->getId(), draft, 2);
    services.posts.vote(poll->getId(), sara->getId(), 0);
    services.posts.vote(poll->getId(), zainab->getId(), 0);
    services.posts.vote(poll->getId(), hamza->getId(), 2);

    // --- An event (X3): five days from now, so it is always upcoming on a fresh start ---
    draft = PostDraft();
    draft.kind = PostDraft::EVENT;
    draft.title = "Line-follower robot workshop";
    draft.when = Time(Time::now().getSeconds() + 5 * Time::SECONDS_PER_DAY).toInputText();
    draft.place = "CS Lab 3";
    draft.caption = "Bring a laptop; kits are provided. #robotics #acm";
    Post* event = addPost(services, acm->getId(), draft, 3);
    services.posts.vote(event->getId(), sara->getId(), EventPost::GOING);
    services.posts.vote(event->getId(), ali->getId(), EventPost::MAYBE);

    draft = photo("Sunset over the ground #fastlife", "art/sunset_ground.png");
    addPost(services, sara->getId(), draft, 1);

    // --- Notices (X2) and lost and found (X4) ---
    draft = PostDraft();
    draft.kind = PostDraft::NOTICE;
    draft.title = "Midterm schedule published";
    draft.caption = "The midterm timetable is on the notice board. Check your rooms carefully. #midterms";
    addPost(services, nadia->getId(), draft, 5);
    draft.title = "Library hours extended";
    draft.caption = "During exam week the library stays open until 10 pm.";
    addPost(services, admin->getId(), draft, 50);

    draft = PostDraft();
    draft.kind = PostDraft::LOST_FOUND;
    draft.title = "Black umbrella";
    draft.place = "Cafeteria";
    draft.lost = true;
    draft.caption = "Lost it near the cafeteria on Monday.";
    addPost(services, zainab->getId(), draft, 28);
    draft.title = "Student card";
    draft.place = "Lab 3";
    draft.lost = false;
    draft.caption = "Found a student card in Lab 3. Message me.";
    addPost(services, sara->getId(), draft, 10);

    // --- Likes and comments (I1, I2, I3) ---
    services.posts.toggleLike(library->getId(), ali->getId());
    services.posts.toggleLike(library->getId(), zainab->getId());
    services.posts.toggleLike(library->getId(), nadia->getId());
    Comment* comment = services.posts.addComment(library->getId(), ali->getId(), "Beautiful shot!", -1);
    Comment* reply = services.posts.addComment(library->getId(), sara->getId(), "Thanks Ali!", comment->getId());
    services.posts.toggleCommentLike(library->getId(), reply->getId(), ali->getId());
    services.posts.addComment(library->getId(), zainab->getId(), "Which camera? #photography", -1);

    // --- Society members (X5) and a study group (X6) ---
    services.groups.joinSociety(acm->getId(), ali->getId());
    services.groups.joinSociety(acm->getId(), sara->getId());
    Group* group = services.groups.createStudyGroup("OOP Study Circle", "Weekly OOP revision", sara->getId());
    services.groups.addStudyMember(group->getId(), sara->getId(), ali->getId());
    services.groups.addStudyMember(group->getId(), sara->getId(), zainab->getId());
    services.groups.changeStudyRole(group->getId(), sara->getId(), ali->getId(), GroupRole(GroupRole::MODERATOR));
    draft = text("Revision on Thursday at 3 pm in Lab 2. Bring your questions!");
    draft.groupId = group->getId();
    addPost(services, sara->getId(), draft, 4);

    // --- Chats (M1-M3) ---
    Chat* chat = services.chats.openChat(ali->getId(), sara->getId());
    services.chats.sendText(chat->getId(), sara->getId(), "Are you coming to the study circle?");
    services.chats.sendText(chat->getId(), ali->getId(), "Yes, see you at 3!");
    services.chats.markDeliveredFor(sara->getId());
}
