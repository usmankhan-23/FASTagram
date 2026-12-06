#include "services/LostFoundManager.h"

#include <fstream>

#include "core/ErrorState.h"
#include "core/TextParser.h"

LostFoundManager::LostFoundManager(EventHub& eventHub, PostManager& postManager, const UserManager& userManager,
                                   const VisibilityRule& visibilityRule)
    : events(eventHub),
      posts(postManager),
      users(userManager),
      visibility(visibilityRule),
      itemsChanged(false)
{
}

LostFoundManager::~LostFoundManager()
{
    for (std::size_t i = 0; i < infos.size(); i++)
    {
        delete infos[i];
    }
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        delete claims[i];
    }
}

// ---------------------------------------------------------------------------
// Files
// ---------------------------------------------------------------------------

bool LostFoundManager::loadItems(const FileManager& files)
{
    bool fileFound = files.fileExists("lostfound.dat");
    if (ErrorState::hasError() || !fileFound)
    {
        return false;
    }
    std::ifstream in(files.getFilePath("lostfound.dat"), std::ios::binary);
    if (!in)
    {
        ErrorState::report(ErrorState::FILE, "Could not open lostfound.dat.");
        return false;
    }
    std::int32_t version = 0;
    int count = files.readHeader(in, LOSTFOUND_FILE_VERSION, version);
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
        if (tag == ItemInfo::TAG_ITEM)
        {
            ItemInfo* info = new ItemInfo();
            files.readRecordInto(bytes, *info, "lostfound.dat");
            if (ErrorState::hasError())
            {
                delete info;
                return false;
            }
            if (findItem(info->getPostId()) == nullptr)
            {
                delete info;
                itemsChanged = true;
                continue;
            }
            infos.push_back(info);
        }
        else if (tag == Claim::TAG_CLAIM)
        {
            Claim* claim = new Claim();
            files.readRecordInto(bytes, *claim, "lostfound.dat");
            if (ErrorState::hasError())
            {
                delete claim;
                return false;
            }
            if (findItem(claim->getPostId()) == nullptr || users.findAccount(claim->getClaimantId()) == nullptr)
            {
                delete claim;
                itemsChanged = true;
                continue;
            }
            claims.push_back(claim);
        }
        else
        {
            ErrorState::report(ErrorState::FILE, "lostfound.dat: unknown record tag " + std::to_string(tag) + ".");
            return false;
        }
    }
    return true;
}

void LostFoundManager::saveItems(const FileManager& files)
{
    std::ofstream out(files.getTempFilePath("lostfound.dat"), std::ios::binary);
    files.writeHeader(out, static_cast<std::int32_t>(infos.size() + claims.size()), LOSTFOUND_FILE_VERSION);
    for (std::size_t i = 0; i < infos.size(); i++)
    {
        files.writeRecord(out, ItemInfo::TAG_ITEM, *infos[i]);
    }
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        files.writeRecord(out, Claim::TAG_CLAIM, *claims[i]);
    }
    out.close();
    if (!out)
    {
        ErrorState::report(ErrorState::FILE, "Could not write lostfound.dat.");
        return;
    }
    if (ErrorState::hasError())
    {
        return;
    }
    files.replaceWithTempFile("lostfound.dat");
    if (!ErrorState::hasError())
    {
        itemsChanged = false;
    }
}

bool LostFoundManager::haveItemsChanged() const
{
    return itemsChanged;
}

// ---------------------------------------------------------------------------
// Items
// ---------------------------------------------------------------------------

LostFoundPost* LostFoundManager::findItem(int postId) const
{
    Post* post = posts.findPost(postId);
    if (post == nullptr || post->getTypeTag() != Post::TAG_LOST_FOUND)
    {
        return nullptr;
    }
    return static_cast<LostFoundPost*>(post);   // safe: the tag says so
}

ItemInfo* LostFoundManager::findInfo(int postId) const
{
    for (std::size_t i = 0; i < infos.size(); i++)
    {
        if (infos[i]->getPostId() == postId)
        {
            return infos[i];
        }
    }
    return nullptr;
}

LostFoundPost* LostFoundManager::reportItem(int posterId, bool lost, const std::string& itemName,
                                            const std::string& place, const std::string& details, int category,
                                            const std::string& colour, const std::string& happenedText,
                                            const std::string& privateDetail)
{
    if (category < 0 || category >= ItemInfo::CATEGORY_COUNT)
    {
        ErrorState::report(ErrorState::VALIDATION, "Choose a category.");
        return nullptr;
    }
    Time happenedAt = Time::now();
    if (!happenedText.empty())
    {
        if (!Time::parseDateTime(happenedText, happenedAt))
        {
            ErrorState::report(ErrorState::VALIDATION, "Write the date like 2026-12-01 15:00.");
            return nullptr;
        }
        if (Time::now() < happenedAt)
        {
            ErrorState::report(ErrorState::VALIDATION, "The date cannot be in the future.");
            return nullptr;
        }
    }
    // Check the extra facts BEFORE the post is made.
    ItemInfo check(0, static_cast<ItemInfo::Category>(category), colour, happenedAt, privateDetail);
    if (ErrorState::hasError())
    {
        return nullptr;
    }
    PostDraft draft;
    draft.kind = PostDraft::LOST_FOUND;
    draft.title = itemName;
    draft.place = place;
    draft.caption = details;
    draft.lost = lost;
    Post* post = posts.createPost(posterId, draft);   // the post checks name and place
    if (post == nullptr)
    {
        return nullptr;
    }
    infos.push_back(new ItemInfo(post->getId(), static_cast<ItemInfo::Category>(category), colour, happenedAt,
                                 privateDetail));
    itemsChanged = true;
    return static_cast<LostFoundPost*>(post);
}

ItemInfo LostFoundManager::getInfo(int postId, int viewerId) const
{
    ItemInfo* info = findInfo(postId);
    LostFoundPost* item = findItem(postId);
    if (info == nullptr)
    {
        Time when = item == nullptr ? Time(0) : item->getCreatedAt();
        return ItemInfo(postId, ItemInfo::OTHER, "", when, "");
    }
    if (item != nullptr && item->getAuthorId() == viewerId)
    {
        return *info;
    }
    // Everyone else gets the same facts WITHOUT the private detail.
    return ItemInfo(postId, info->getCategory(), info->getColour(), info->getHappenedAt(), "");
}

// ---------------------------------------------------------------------------
// Claims
// ---------------------------------------------------------------------------

Claim* LostFoundManager::findClaim(int claimId) const
{
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        if (claims[i]->getId() == claimId)
        {
            return claims[i];
        }
    }
    return nullptr;
}

Claim* LostFoundManager::submitClaim(int postId, int claimantId, const std::string& message)
{
    LostFoundPost* item = findItem(postId);
    if (item == nullptr || !visibility.canSeePost(claimantId, *item))
    {
        ErrorState::report(ErrorState::VALIDATION, "This item is not available.");
        return nullptr;
    }
    if (item->getAuthorId() == claimantId)
    {
        ErrorState::report(ErrorState::VALIDATION, "This is your own report.");
        return nullptr;
    }
    if (item->isClaimed())
    {
        ErrorState::report(ErrorState::VALIDATION, "This item has already been resolved.");
        return nullptr;
    }
    int pendingByClaimant = 0;
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        if (claims[i]->getClaimantId() != claimantId || claims[i]->getStatus() != Claim::PENDING)
        {
            continue;
        }
        if (claims[i]->getPostId() == postId)
        {
            ErrorState::report(ErrorState::VALIDATION, "You already have a claim waiting on this item.");
            return nullptr;
        }
        pendingByClaimant++;
    }
    if (pendingByClaimant >= MAX_PENDING_CLAIMS)
    {
        ErrorState::report(ErrorState::VALIDATION, "You have too many claims waiting. Wait for an answer first.");
        return nullptr;
    }
    Claim* claim = new Claim(postId, claimantId, message);
    if (ErrorState::hasError())
    {
        delete claim;
        return nullptr;
    }
    claims.push_back(claim);
    itemsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::CLAIM_REQUESTED, claimantId, item->getAuthorId(), postId,
                                    item->getItemName()));
    return claim;
}

void LostFoundManager::withdrawClaim(int claimId, int claimantId)
{
    Claim* claim = findClaim(claimId);
    if (claim == nullptr || claim->getClaimantId() != claimantId)
    {
        ErrorState::report(ErrorState::VALIDATION, "This claim was not found.");
        return;
    }
    claim->withdraw();
    if (!ErrorState::hasError())
    {
        itemsChanged = true;
    }
}

void LostFoundManager::acceptClaim(int claimId, int posterId)
{
    Claim* claim = findClaim(claimId);
    LostFoundPost* item = claim == nullptr ? nullptr : findItem(claim->getPostId());
    if (claim == nullptr || item == nullptr || item->getAuthorId() != posterId)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only the person who posted the item can answer claims.");
        return;
    }
    if (claim->getStatus() != Claim::PENDING)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only a pending claim can be accepted.");
        return;
    }
    // The post's own defined step resolves the item (X4).
    if (!posts.claimItem(item->getId(), posterId))
    {
        ErrorState::report(ErrorState::VALIDATION, "This item has already been resolved.");
        return;
    }
    claim->accept();
    itemsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::CLAIM_RESOLVED, posterId, claim->getClaimantId(),
                                    item->getId(), "accepted"));
    // Every other waiting claim on the item is closed, and told so.
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        if (claims[i] != claim && claims[i]->getPostId() == item->getId() && claims[i]->getStatus() == Claim::PENDING)
        {
            claims[i]->reject();
            events.publish(InteractionEvent(InteractionEvent::CLAIM_RESOLVED, posterId, claims[i]->getClaimantId(),
                                            item->getId(), "rejected"));
        }
    }
}

void LostFoundManager::rejectClaim(int claimId, int posterId)
{
    Claim* claim = findClaim(claimId);
    LostFoundPost* item = claim == nullptr ? nullptr : findItem(claim->getPostId());
    if (claim == nullptr || item == nullptr || item->getAuthorId() != posterId)
    {
        ErrorState::report(ErrorState::VALIDATION, "Only the person who posted the item can answer claims.");
        return;
    }
    claim->reject();
    if (ErrorState::hasError())
    {
        return;
    }
    itemsChanged = true;
    events.publish(InteractionEvent(InteractionEvent::CLAIM_RESOLVED, posterId, claim->getClaimantId(),
                                    item->getId(), "rejected"));
}

DynamicArray<Claim*> LostFoundManager::getClaimsFor(int postId, int viewerId) const
{
    DynamicArray<Claim*> result;
    LostFoundPost* item = findItem(postId);
    if (item == nullptr)
    {
        return result;
    }
    bool poster = item->getAuthorId() == viewerId;
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        if (claims[i]->getPostId() == postId && (poster || claims[i]->getClaimantId() == viewerId) &&
            !users.isBlockedEitherWay(viewerId, claims[i]->getClaimantId()))
        {
            result.push_back(claims[i]);
        }
    }
    return result;
}

DynamicArray<Claim*> LostFoundManager::getClaimsBy(int claimantId) const
{
    DynamicArray<Claim*> result;
    for (std::size_t i = claims.size(); i > 0; i--)
    {
        if (claims[i - 1]->getClaimantId() == claimantId)
        {
            result.push_back(claims[i - 1]);
        }
    }
    return result;
}

int LostFoundManager::countPendingClaimsFor(int postId) const
{
    int count = 0;
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        if (claims[i]->getPostId() == postId && claims[i]->getStatus() == Claim::PENDING)
        {
            count++;
        }
    }
    return count;
}

// ---------------------------------------------------------------------------
// Browsing and matching
// ---------------------------------------------------------------------------

DynamicArray<LostFoundPost*> LostFoundManager::browse(int viewerId, int kind, int category, bool openOnly,
                                                      const std::string& text) const
{
    DynamicArray<LostFoundPost*> result;
    DynamicArray<Post*> all = posts.getLostAndFound(viewerId);   // visible, newest first
    for (std::size_t i = 0; i < all.size(); i++)
    {
        LostFoundPost* item = static_cast<LostFoundPost*>(all[i]);   // the list only holds items
        if (kind == LOST_ONLY && !item->isLost())
        {
            continue;
        }
        if (kind == FOUND_ONLY && item->isLost())
        {
            continue;
        }
        if (openOnly && item->isClaimed())
        {
            continue;
        }
        ItemInfo info = getInfo(item->getId(), viewerId);
        if (category != ANY_CATEGORY && info.getCategory() != category)
        {
            continue;
        }
        std::string searchText = item->getSearchText() + " " + info.getColour() + " " +
                                 ItemInfo::getCategoryName(info.getCategory());
        if (!text.empty() && !TextParser::containsIgnoringCase(searchText, text))
        {
            continue;
        }
        result.push_back(item);
    }
    return result;
}

// Words of at least 3 letters that appear in both texts (case ignored).
int LostFoundManager::countSharedWords(const std::string& first, const std::string& second)
{
    DynamicArray<std::string> firstWords;
    std::string word = "";
    std::string lower = TextParser::toLowercase(first) + " ";
    for (std::size_t i = 0; i < lower.size(); i++)
    {
        char c = lower[i];
        if ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))
        {
            word += c;
        }
        else
        {
            if (word.size() >= 3)
            {
                bool seen = false;
                for (std::size_t j = 0; j < firstWords.size(); j++)
                {
                    if (firstWords[j] == word)
                    {
                        seen = true;
                    }
                }
                if (!seen)
                {
                    firstWords.push_back(word);
                }
            }
            word = "";
        }
    }
    std::string secondLower = " " + TextParser::toLowercase(second) + " ";
    int shared = 0;
    for (std::size_t i = 0; i < firstWords.size(); i++)
    {
        // A whole-word check: the word with a non-letter on both sides.
        std::size_t at = secondLower.find(firstWords[i]);
        while (at != std::string::npos)
        {
            char before = secondLower[at - 1];
            char after = at + firstWords[i].size() < secondLower.size() ? secondLower[at + firstWords[i].size()] : ' ';
            bool letterBefore = (before >= 'a' && before <= 'z') || (before >= '0' && before <= '9');
            bool letterAfter = (after >= 'a' && after <= 'z') || (after >= '0' && after <= '9');
            if (!letterBefore && !letterAfter)
            {
                shared++;
                break;
            }
            at = secondLower.find(firstWords[i], at + 1);
        }
    }
    return shared;
}

int LostFoundManager::matchScore(const LostFoundPost& first, const LostFoundPost& second) const
{
    if (first.isLost() == second.isLost() || first.getId() == second.getId())
    {
        return 0;   // a lost item only matches a found one
    }
    ItemInfo a = getInfo(first.getId(), first.getAuthorId());
    ItemInfo b = getInfo(second.getId(), second.getAuthorId());
    int score = 0;
    // 1. Same category: the strongest single signal.
    if (a.getCategory() == b.getCategory() && a.getCategory() != ItemInfo::OTHER)
    {
        score += 35;
    }
    // 2. Shared words in the item names (strong) and in the details (weaker).
    int nameWords = countSharedWords(first.getItemName(), second.getItemName());
    score += nameWords * 15 > 30 ? 30 : nameWords * 15;
    // Checked in BOTH directions (and the larger kept), so A matches B
    // exactly as well as B matches A.
    int detailWords = countSharedWords(first.getCaption(), second.getCaption() + " " + second.getItemName());
    int otherWay = countSharedWords(second.getCaption(), first.getCaption() + " " + first.getItemName());
    if (otherWay > detailWords)
    {
        detailWords = otherWay;
    }
    score += detailWords * 4 > 12 ? 12 : detailWords * 4;
    // 3. The same place (either name inside the other).
    if (!first.getPlace().empty() && !second.getPlace().empty() &&
        (TextParser::containsIgnoringCase(first.getPlace(), second.getPlace()) ||
         TextParser::containsIgnoringCase(second.getPlace(), first.getPlace())))
    {
        score += 12;
    }
    // 4. The same colour.
    if (!a.getColour().empty() && TextParser::toLowercase(a.getColour()) == TextParser::toLowercase(b.getColour()))
    {
        score += 8;
    }
    // 5. Close in time: found AFTER (or near) the loss.
    std::int64_t apart = a.getHappenedAt().getSeconds() - b.getHappenedAt().getSeconds();
    if (apart < 0)
    {
        apart = -apart;
    }
    if (apart <= 3 * 24 * 60 * 60)
    {
        score += 8;
    }
    else if (apart <= 14 * 24 * 60 * 60)
    {
        score += 4;
    }
    return score > 100 ? 100 : score;
}

void LostFoundManager::findMatches(int postId, int viewerId, int limit, DynamicArray<LostFoundPost*>& matches,
                                   DynamicArray<int>& scores) const
{
    matches.clear();
    scores.clear();
    LostFoundPost* item = findItem(postId);
    if (item == nullptr || item->isClaimed() || !visibility.canSeePost(viewerId, *item))
    {
        return;
    }
    DynamicArray<Post*> all = posts.getLostAndFound(viewerId);
    for (std::size_t i = 0; i < all.size(); i++)
    {
        LostFoundPost* other = static_cast<LostFoundPost*>(all[i]);
        if (other->isClaimed() || other->getAuthorId() == item->getAuthorId())
        {
            continue;
        }
        int score = matchScore(*item, *other);
        if (score < MIN_MATCH_SCORE)
        {
            continue;
        }
        // Insert in order: best first.
        std::size_t place = 0;
        while (place < scores.size() && scores[place] >= score)
        {
            place++;
        }
        matches.insert(matches.begin() + place, other);
        scores.insert(scores.begin() + place, score);
    }
    while (limit >= 0 && static_cast<int>(matches.size()) > limit)
    {
        matches.pop_back();
        scores.pop_back();
    }
}

void LostFoundManager::onEvent(const InteractionEvent& event)
{
    if (event.getKind() == InteractionEvent::POST_DELETED)
    {
        int postId = event.getPostId();
        for (std::size_t i = 0; i < infos.size();)
        {
            if (infos[i]->getPostId() == postId)
            {
                delete infos[i];
                infos.erase(infos.begin() + i);
                itemsChanged = true;
            }
            else
            {
                i++;
            }
        }
        for (std::size_t i = 0; i < claims.size();)
        {
            if (claims[i]->getPostId() == postId)
            {
                delete claims[i];
                claims.erase(claims.begin() + i);
                itemsChanged = true;
            }
            else
            {
                i++;
            }
        }
    }
    else if (event.getKind() == InteractionEvent::ACCOUNT_DELETED)
    {
        int gone = event.getActorId();
        for (std::size_t i = 0; i < claims.size();)
        {
            if (claims[i]->getClaimantId() == gone || findItem(claims[i]->getPostId()) == nullptr)
            {
                delete claims[i];
                claims.erase(claims.begin() + i);
                itemsChanged = true;
            }
            else
            {
                i++;
            }
        }
        for (std::size_t i = 0; i < infos.size();)
        {
            if (findItem(infos[i]->getPostId()) == nullptr)
            {
                delete infos[i];
                infos.erase(infos.begin() + i);
                itemsChanged = true;
            }
            else
            {
                i++;
            }
        }
    }
}
