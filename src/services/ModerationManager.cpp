#include "services/ModerationManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "services/DeletePostAction.h"
#include "services/NewestFirstOrder.h"
#include "services/PostDraft.h"

// Words an anonymous post may not contain (whole words, any case). A short
// list on purpose: reports and admins handle everything else.
static const char* BLOCKED_WORDS[] = { "idiot", "stupid", "loser", "retard", "slut", "whore", "kys", "ugly" };
static const int BLOCKED_WORD_COUNT = 8;
static const std::int64_t SECONDS_PER_DAY = 24 * 60 * 60;

ModerationManager::ModerationManager(EventHub& eventHub, PostManager& postManager, const UserManager& userManager,
                                     const VisibilityRule& visibilityRule)
    : events(eventHub),
      posts(postManager),
      users(userManager),
      visibility(visibilityRule),
      moderationChanged(false)
{
}

ModerationManager::~ModerationManager()
{
    for (std::size_t i = 0; i < reports.size(); i++)
    {
        delete reports[i];
    }
    for (std::size_t i = 0; i < standings.size(); i++)
    {
        delete standings[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool ModerationManager::loadModeration(const FileManager& files)
{
    bool fileFound = files.fileExists("moderation.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;   // older data: no reports yet
    }
    std::ifstream in(files.getFilePath("moderation.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open moderation.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, MODERATION_FILE_VERSION, version);
    if (ErrorState::hasError())
    {
        return false;
    }
    for (int i = 0; i < count; i++)
    {
        std::uint8_t tag = 0;
        std::string bytes = files.readRecordBytes(in, tag);
        if (ErrorState::hasError())
        {
            return false;
        }
        if (tag == PostReport::TAG_REPORT)
        {
            PostReport* report = new PostReport();
            files.readRecordInto(bytes, *report, "moderation.dat");
            if (ErrorState::hasError())
            {
                delete report;
                return false;
            }
            if (posts.findPost(report->getPostId()) == nullptr)
            {
                delete report;   // the post is gone: nothing left to review
                moderationChanged = true;
                continue;
            }
            reports.push_back(report);
        }
        else if (tag == ModerationStanding::TAG_STANDING)
        {
            ModerationStanding* standing = new ModerationStanding();
            files.readRecordInto(bytes, *standing, "moderation.dat");
            if (ErrorState::hasError())
            {
                delete standing;
                return false;
            }
            standings.push_back(standing);
        }
        else
        {
            ErrorState::report(ErrorState::FILE, "moderation.dat: unknown record tag " + std::to_string(tag) + ".");
            return false;
        }
    }
    return true;
}

void ModerationManager::saveModeration(const FileManager& files)
{
    std::int32_t count = static_cast<std::int32_t>(reports.size() + standings.size());
    std::ofstream out(files.getTempFilePath("moderation.dat"), std::ios::binary);
    files.writeHeader(out, count, MODERATION_FILE_VERSION);
    for (std::size_t i = 0; i < standings.size(); i++)
    {
        files.writeRecord(out, ModerationStanding::TAG_STANDING, *standings[i]);
    }
    for (std::size_t i = 0; i < reports.size(); i++)
    {
        files.writeRecord(out, PostReport::TAG_REPORT, *reports[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write moderation.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("moderation.dat");
    if (ErrorState::hasError())
    {
        return;
    }
    writeReportsText(files);
    if (ErrorState::hasError())
    {
        return;
    }
    moderationChanged = false;
}

// reports.txt: the admins' queue in readable form, one open report per line
//   post 12 | reported by sara | Harassment or bullying | "note" | 6 Dec 2026 14:05
void ModerationManager::writeReportsText(const FileManager& files) const
{
    std::ofstream out(files.getTempFilePath("reports.txt"));
    out << "# FASTagram moderation queue - open reports (rewritten on every save)\n";
    for (std::size_t i = 0; i < reports.size(); i++)
    {
        const PostReport& report = *reports[i];
        Account* reporter = users.findAccount(report.getReporterId());
        out << "post " << report.getPostId() << " | reported by "
            << (reporter == nullptr ? std::string("deleted account") : reporter->getUsername()) << " | "
            << PostReport::getReasonName(report.getReason()) << " | \"" << report.getNote() << "\" | "
            << report.getCreatedAt().toDateTimeText() << "\n";
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write reports.txt.");
        return;
    }
    files.replaceWithTempFile("reports.txt");
}

bool ModerationManager::haveModerationChanged() const
{
    return moderationChanged;
}

// ---------------------------------------------------------------------------
// Anonymous posts
// ---------------------------------------------------------------------------

// True if "word" appears in the lowercase text with no letter or digit
// right before or after it.
static bool containsWholeWord(const std::string& lowerText, const std::string& word)
{
    std::string padded = " " + lowerText + " ";
    std::size_t at = padded.find(word);
    while (at != std::string::npos)
    {
        char before = padded[at - 1];
        char after = padded[at + word.size()];
        bool letterBefore = (before >= 'a' && before <= 'z') || (before >= '0' && before <= '9');
        bool letterAfter = (after >= 'a' && after <= 'z') || (after >= '0' && after <= '9');
        if (!letterBefore && !letterAfter)
        {
            return true;
        }
        at = padded.find(word, at + 1);
    }
    return false;
}

std::string ModerationManager::findTextProblem(const std::string& text)
{
    if (!TextParser::findMentions(text).empty())
    {
        return "Anonymous posts cannot @mention people.";
    }
    // An e-mail address: an '@' with a '.' somewhere after it.
    std::size_t atSign = text.find('@');
    if (atSign != std::string::npos && text.find('.', atSign) != std::string::npos)
    {
        return "Anonymous posts cannot share e-mail addresses.";
    }
    // A phone number: 10 or more digits close together (spaces and dashes allowed).
    int digitsInRow = 0;
    for (std::size_t i = 0; i < text.size(); i++)
    {
        char c = text[i];
        if (c >= '0' && c <= '9')
        {
            digitsInRow++;
            if (digitsInRow >= 10)
            {
                return "Anonymous posts cannot share phone numbers.";
            }
        }
        else if (c != ' ' && c != '-' && c != '+')
        {
            digitsInRow = 0;
        }
    }
    std::string lower = TextParser::toLowercase(text);
    for (int i = 0; i < BLOCKED_WORD_COUNT; i++)
    {
        if (containsWholeWord(lower, BLOCKED_WORDS[i]))
        {
            return "Please keep it kind - that wording is not allowed here.";
        }
    }
    return "";
}

int ModerationManager::countAnonymousPostsToday(int authorId, const Time& now) const
{
    const DynamicArray<Post*>& all = posts.getAllPosts();
    int count = 0;
    for (std::size_t i = 0; i < all.size(); i++)
    {
        if (all[i]->isAnonymous() && all[i]->getAuthorId() == authorId &&
            now - all[i]->getCreatedAt() < SECONDS_PER_DAY)
        {
            count++;
        }
    }
    return count;
}

AnonymousPost* ModerationManager::postAnonymously(int authorId, const std::string& text, int topic, const Time& now)
{
    if (users.findAccount(authorId) == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "Sign in to post.");
        return nullptr;
    }
    if (isBannedFromAnonymous(authorId))
    {
        ErrorState::report(ErrorState::VALIDATION,
                           "You can no longer post anonymously: moderators removed your posts more than once.");
        return nullptr;
    }
    if (countAnonymousPostsToday(authorId, now) >= MAX_ANONYMOUS_PER_DAY)
    {
        ErrorState::report(ErrorState::VALIDATION, "You can post anonymously " + std::to_string(MAX_ANONYMOUS_PER_DAY) +
                                                   " times a day. Try again tomorrow.");
        return nullptr;
    }
    std::string problem = findTextProblem(text);
    if (!problem.empty())
    {
        ErrorState::report(ErrorState::VALIDATION, problem);
        return nullptr;
    }
    PostDraft draft;
    draft.kind = PostDraft::ANONYMOUS;
    draft.caption = text;
    draft.topic = topic;
    Post* post = posts.createPost(authorId, draft);   // the factory makes the AnonymousPost
    if (post == nullptr)
    {
        return nullptr;
    }
    return static_cast<AnonymousPost*>(post);   // safe: the draft asked for an anonymous post
}

bool ModerationManager::isBannedFromAnonymous(int accountId) const
{
    ModerationStanding* standing = findStanding(accountId);
    return standing != nullptr && standing->isBannedFromAnonymous();
}

int ModerationManager::getStrikes(int accountId) const
{
    ModerationStanding* standing = findStanding(accountId);
    return standing == nullptr ? 0 : standing->getStrikes();
}

DynamicArray<Post*> ModerationManager::getAnonymousBoard(int viewerId, int topic) const
{
    DynamicArray<Post*> board;
    const DynamicArray<Post*>& all = posts.getAllPosts();
    for (std::size_t i = 0; i < all.size(); i++)
    {
        if (!all[i]->isAnonymous() || !visibility.canSeePost(viewerId, *all[i]))
        {
            continue;
        }
        const AnonymousPost* post = static_cast<const AnonymousPost*>(all[i]);   // safe: isAnonymous()
        if (topic == ANY_TOPIC || post->getTopic() == topic)
        {
            board.push_back(all[i]);
        }
    }
    PostManager::sortPosts(board, NewestFirstOrder());
    return board;
}

// ---------------------------------------------------------------------------
// Reports
// ---------------------------------------------------------------------------

bool ModerationManager::hasReported(int postId, int reporterId) const
{
    for (std::size_t i = 0; i < reports.size(); i++)
    {
        if (reports[i]->getPostId() == postId && reports[i]->getReporterId() == reporterId)
        {
            return true;
        }
    }
    return false;
}

int ModerationManager::countReports(int postId) const
{
    int count = 0;
    for (std::size_t i = 0; i < reports.size(); i++)
    {
        if (reports[i]->getPostId() == postId)
        {
            count++;
        }
    }
    return count;
}

bool ModerationManager::reportPost(int postId, int reporterId, int reason, const std::string& note, const Time& now)
{
    Post* post = posts.findPost(postId);
    if (post == nullptr || !visibility.canSeePost(reporterId, *post))
    {
        ErrorState::report(ErrorState::VALIDATION, "This post is not available.");
        return false;
    }
    if (post->getAuthorId() == reporterId)
    {
        ErrorState::report(ErrorState::VALIDATION, "You cannot report your own post.");
        return false;
    }
    if (hasReported(postId, reporterId))
    {
        ErrorState::report(ErrorState::VALIDATION, "You already reported this post. A moderator will look at it.");
        return false;
    }
    PostReport* report = new PostReport(postId, reporterId, reason, TextParser::trim(note), now);
    if (ErrorState::hasError())
    {
        delete report;
        return false;
    }
    reports.push_back(report);
    moderationChanged = true;
    events.publish(InteractionEvent(InteractionEvent::POST_REPORTED, reporterId, -1, postId,
                                    PostReport::getReasonName(reason)));

    // Enough people reported an anonymous post: hide it until a review.
    if (post->isAnonymous() && countReports(postId) >= AUTO_HIDE_REPORTS)
    {
        AnonymousPost* anonymous = static_cast<AnonymousPost*>(post);   // safe: isAnonymous()
        if (anonymous->hideForReview())
        {
            posts.markPostsChanged();
            // Actor 0 = FASTagram itself (no person did this), so no reporter is named.
            events.publish(InteractionEvent(InteractionEvent::POST_MODERATED, 0, post->getAuthorId(), postId,
                                            "hid your anonymous post after several reports. A moderator will "
                                            "review it."));
        }
    }
    return true;
}

// ---------------------------------------------------------------------------
// Review
// ---------------------------------------------------------------------------

bool ModerationManager::isAdmin(int accountId) const
{
    Account* account = users.findAccount(accountId);
    return account != nullptr && account->canDeleteAnyPost();
}

DynamicArray<int> ModerationManager::getReviewQueue(int adminId) const
{
    DynamicArray<int> queue;
    if (!isAdmin(adminId))
    {
        return queue;
    }
    // Every reported post once; then a simple selection order: hidden posts
    // first, then by the number of reports (most first).
    DynamicArray<int> counts;
    DynamicArray<bool> hidden;
    for (std::size_t i = 0; i < reports.size(); i++)
    {
        int postId = reports[i]->getPostId();
        bool seen = false;
        for (std::size_t j = 0; j < queue.size(); j++)
        {
            if (queue[j] == postId)
            {
                seen = true;
            }
        }
        Post* post = posts.findPost(postId);
        if (seen || post == nullptr)
        {
            continue;
        }
        queue.push_back(postId);
        counts.push_back(countReports(postId));
        hidden.push_back(post->isHiddenByModeration());
    }
    for (std::size_t i = 0; i < queue.size(); i++)
    {
        std::size_t best = i;
        for (std::size_t j = i + 1; j < queue.size(); j++)
        {
            bool better = (hidden[j] && !hidden[best]) || (hidden[j] == hidden[best] && counts[j] > counts[best]);
            if (better)
            {
                best = j;
            }
        }
        int postSwap = queue[i];
        queue[i] = queue[best];
        queue[best] = postSwap;
        int countSwap = counts[i];
        counts[i] = counts[best];
        counts[best] = countSwap;
        bool hiddenSwap = hidden[i];
        hidden[i] = hidden[best];
        hidden[best] = hiddenSwap;
    }
    return queue;
}

DynamicArray<PostReport*> ModerationManager::getReportsFor(int postId, int adminId) const
{
    DynamicArray<PostReport*> list;
    if (!isAdmin(adminId))
    {
        return list;
    }
    for (std::size_t i = 0; i < reports.size(); i++)
    {
        if (reports[i]->getPostId() == postId)
        {
            list.push_back(reports[i]);
        }
    }
    return list;
}

void ModerationManager::closeReportsFor(int postId)
{
    for (std::size_t i = 0; i < reports.size();)
    {
        if (reports[i]->getPostId() == postId)
        {
            delete reports[i];
            reports.erase(reports.begin() + i);
            moderationChanged = true;
        }
        else
        {
            i++;
        }
    }
}

void ModerationManager::approvePost(int postId, int adminId)
{
    if (!isAdmin(adminId))
    {
        ErrorState::report(ErrorState::VALIDATION, "Only admins can review reports.");
        return;
    }
    Post* post = posts.findPost(postId);
    if (post == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This post no longer exists.");
        return;
    }
    closeReportsFor(postId);
    if (post->isAnonymous())
    {
        AnonymousPost* anonymous = static_cast<AnonymousPost*>(post);   // safe: isAnonymous()
        bool wasHidden = anonymous->isHiddenByModeration();
        anonymous->approve();
        posts.markPostsChanged();
        if (wasHidden)
        {
            events.publish(InteractionEvent(InteractionEvent::POST_MODERATED, adminId, post->getAuthorId(), postId,
                                            "reviewed your anonymous post: it is visible again."));
        }
    }
}

void ModerationManager::removePost(int postId, int adminId)
{
    if (!isAdmin(adminId))
    {
        ErrorState::report(ErrorState::VALIDATION, "Only admins can review reports.");
        return;
    }
    Post* post = posts.findPost(postId);
    if (post == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This post no longer exists.");
        return;
    }
    int authorId = post->getAuthorId();
    bool wasAnonymous = post->isAnonymous();
    DeletePostAction* action = posts.deletePost(postId, adminId);   // the admin's own delete right (P5)
    if (action == nullptr)
    {
        ErrorState::report(ErrorState::VALIDATION, "This post could not be removed.");
        return;
    }
    action->finish();   // no undo for a moderation removal: comments, likes, tags ... all go
    delete action;
    closeReportsFor(postId);   // (POST_DELETED did this already; harmless twice)

    ModerationStanding* standing = findStanding(authorId);
    if (standing == nullptr)
    {
        standing = new ModerationStanding(authorId);
        standings.push_back(standing);
    }
    standing->addStrike();
    moderationChanged = true;
    // The post is gone, so the notification refers to no post (-1).
    std::string text = wasAnonymous ? "removed your anonymous post after reports." : "removed your post after reports.";
    if (standing->isBannedFromAnonymous())
    {
        text += " You can no longer post anonymously.";
    }
    events.publish(InteractionEvent(InteractionEvent::POST_MODERATED, adminId, authorId, -1, text));
}

void ModerationManager::liftBan(int accountId, int adminId)
{
    if (!isAdmin(adminId))
    {
        ErrorState::report(ErrorState::VALIDATION, "Only admins can lift a ban.");
        return;
    }
    ModerationStanding* standing = findStanding(accountId);
    if (standing != nullptr)
    {
        standing->liftBan();
        moderationChanged = true;
    }
}

ModerationStanding* ModerationManager::findStanding(int accountId) const
{
    for (std::size_t i = 0; i < standings.size(); i++)
    {
        if (standings[i]->getAccountId() == accountId)
        {
            return standings[i];
        }
    }
    return nullptr;
}

void ModerationManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::POST_DELETED)
    {
        closeReportsFor(event.getPostId());
    }
    else if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        int accountId = event.getActorId();
        for (std::size_t i = 0; i < reports.size();)
        {
            if (reports[i]->getReporterId() == accountId)
            {
                delete reports[i];
                reports.erase(reports.begin() + i);
                moderationChanged = true;
            }
            else
            {
                i++;
            }
        }
        for (std::size_t i = 0; i < standings.size(); i++)
        {
            if (standings[i]->getAccountId() == accountId)
            {
                delete standings[i];
                standings.erase(standings.begin() + i);
                moderationChanged = true;
                break;
            }
        }
    }
}
