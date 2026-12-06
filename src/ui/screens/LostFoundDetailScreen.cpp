#include "ui/screens/LostFoundDetailScreen.h"

#include "core/ErrorState.h"
#include "core/TextParser.h"
#include "core/Theme.h"
#include "core/Time.h"
#include "models/Claim.h"
#include "models/ItemInfo.h"
#include "models/LostFoundPost.h"
#include "ui/screens/ChatScreen.h"
#include "ui/screens/LostFoundScreen.h"
#include "ui/screens/PostDetailScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const int ACCEPT_REQUEST = 1;
static const float HEADER_HEIGHT = 150.0f;
static const float CLAIM_ROW_HEIGHT = 92.0f;
static const float MATCH_ROW_HEIGHT = 58.0f;
static const int MATCH_LIMIT = 5;

LostFoundDetailScreen::LostFoundDetailScreen(ScreenManager& screenManager, int itemPostId)
    : Screen(screenManager),
      postId(itemPostId),
      messageButton("Message", Button::SECONDARY),
      commentsButton("Comments", Button::SECONDARY),
      myPendingClaimId(-1),
      claimBox("Describe it so the poster knows it is yours"),
      claimButton("Send claim", Button::PRIMARY),
      withdrawButton("Withdraw my claim", Button::DANGER_TEXT),
      acceptingClaimId(-1),
      claimAreaY(0.0f),
      claimsTitleY(0.0f),
      matchesTitleY(0.0f)
{
    claimBox.setMaxLength(Claim::MAX_MESSAGE_LENGTH);
    refresh();
}

std::string LostFoundDetailScreen::getTitle() const
{
    LostFoundPost* item = services().lostFound.findItem(postId);
    if (item == nullptr)
    {
        return "Item";
    }
    return item->isLost() ? "Lost item" : "Found item";
}

bool LostFoundDetailScreen::isPoster() const
{
    LostFoundPost* item = services().lostFound.findItem(postId);
    return item != nullptr && item->getAuthorId() == services().me();
}

bool LostFoundDetailScreen::showProblem()
{
    if (!ErrorState::hasError())
    {
        return false;
    }
    manager.showToast(ErrorState::getMessage());
    ErrorState::clear();
    return true;
}

void LostFoundDetailScreen::onShow()
{
    refresh();
}

void LostFoundDetailScreen::onConfirmResult(int requestId, bool confirmed)
{
    if (requestId != ACCEPT_REQUEST || !confirmed || acceptingClaimId == -1)
    {
        return;
    }
    AppServices& app = services();
    app.lostFound.acceptClaim(acceptingClaimId, app.me());
    acceptingClaimId = -1;
    if (!showProblem())
    {
        manager.showToast("Marked as returned - the claimer was told");
    }
    refresh();
}

void LostFoundDetailScreen::refresh()
{
    AppServices& app = services();
    myPendingClaimId = -1;
    claimIds.clear();
    acceptButtons.clear();
    rejectButtons.clear();
    matchIds.clear();
    matchScores.clear();
    matchRows.clear();
    if (app.lostFound.findItem(postId) == nullptr)
    {
        return;
    }
    // The poster sees every claim; anyone else only their own.
    DynamicArray<Claim*> claims = app.lostFound.getClaimsFor(postId, app.me());
    for (std::size_t i = 0; i < claims.size(); i++)
    {
        if (claims[i]->getClaimantId() == app.me() && claims[i]->getStatus() == Claim::PENDING)
        {
            myPendingClaimId = claims[i]->getId();
        }
        claimIds.push_back(claims[i]->getId());
        acceptButtons.push_back(Button("Accept", Button::PRIMARY));
        rejectButtons.push_back(Button("Reject", Button::DANGER_TEXT));
    }
    DynamicArray<LostFoundPost*> matches;
    app.lostFound.findMatches(postId, app.me(), MATCH_LIMIT, matches, matchScores);
    for (std::size_t i = 0; i < matches.size(); i++)
    {
        matchIds.push_back(matches[i]->getId());
        matchRows.push_back(Button("", Button::TEXT));
    }
}

void LostFoundDetailScreen::update(Rectangle area)
{
    AppServices& app = services();
    LostFoundPost* item = app.lostFound.findItem(postId);
    if (item == nullptr)
    {
        return;   // deleted; draw() says so
    }
    bool poster = isPoster();
    bool canClaim = !poster && !item->isClaimed();
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M + HEADER_HEIGHT;
    if (poster)
    {
        y += 46.0f;   // the private detail line
    }

    messageButton.setVisible(!poster);
    float half = (width - Theme::SPACE_S) / 2.0f;
    if (poster)
    {
        commentsButton.setBounds({ x, y, width, 38.0f });
    }
    else
    {
        messageButton.setBounds({ x, y, half, 38.0f });
        commentsButton.setBounds({ x + half + Theme::SPACE_S, y, half, 38.0f });
    }
    y += 38.0f + Theme::SPACE_L;

    // Claim area (other people)
    claimAreaY = y;
    claimBox.setVisible(canClaim && myPendingClaimId == -1);
    claimButton.setVisible(claimBox.isVisible());
    withdrawButton.setVisible(canClaim && myPendingClaimId != -1);
    claimButton.setText(item->isLost() ? "I found it" : "This is mine");
    if (claimBox.isVisible())
    {
        y += 24.0f;
        claimBox.setBounds({ x, y, width, 42.0f });
        y += 42.0f + (claimBox.hasError() ? 24.0f : Theme::SPACE_S);   // room for the error line
        claimButton.setBounds({ x, y, width, 40.0f });
        y += 40.0f + Theme::SPACE_L;
    }
    else if (withdrawButton.isVisible())
    {
        y += 50.0f;
        withdrawButton.setBounds({ x, y, 170.0f, 32.0f });
        y += 32.0f + Theme::SPACE_L;
    }

    // Claims (the poster sees all; a claimer sees their own history)
    claimsTitleY = y;
    if (!claimIds.empty())
    {
        y += 28.0f;
        for (std::size_t i = 0; i < claimIds.size(); i++)
        {
            Claim* claim = app.lostFound.findClaim(claimIds[i]);
            bool waiting = poster && claim != nullptr && claim->getStatus() == Claim::PENDING && !item->isClaimed();
            acceptButtons[i].setVisible(waiting);
            rejectButtons[i].setVisible(waiting);
            acceptButtons[i].setBounds({ x + width - 180.0f, y + CLAIM_ROW_HEIGHT - 40.0f, 90.0f, 32.0f });
            rejectButtons[i].setBounds({ x + width - 84.0f, y + CLAIM_ROW_HEIGHT - 40.0f, 84.0f, 32.0f });
            y += CLAIM_ROW_HEIGHT;
        }
        y += Theme::SPACE_M;
    }

    matchesTitleY = y;
    y += 28.0f;
    for (std::size_t i = 0; i < matchRows.size(); i++)
    {
        matchRows[i].setBounds({ x - 8.0f, y, width + 16.0f, MATCH_ROW_HEIGHT });
        y += MATCH_ROW_HEIGHT;
    }
    if (matchRows.empty())
    {
        y += 30.0f;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    messageButton.update();
    commentsButton.update();
    if (claimBox.isVisible())
    {
        claimBox.update();
        claimButton.update();
    }
    withdrawButton.update();
    for (std::size_t i = 0; i < claimIds.size(); i++)
    {
        acceptButtons[i].update();
        rejectButtons[i].update();
    }
    for (std::size_t i = 0; i < matchRows.size(); i++)
    {
        matchRows[i].update();
    }
    scroll.endInput();

    if (messageButton.isVisible() && messageButton.wasClicked())
    {
        Chat* chat = app.chats.openChat(app.me(), item->getAuthorId());
        if (!showProblem() && chat != nullptr)
        {
            manager.push(new ChatScreen(manager, chat->getId()));
        }
        return;
    }
    if (commentsButton.wasClicked())
    {
        manager.push(new PostDetailScreen(manager, postId));
        return;
    }
    if (claimButton.isVisible() && (claimButton.wasClicked() || claimBox.wasSubmitted()))
    {
        app.lostFound.submitClaim(postId, app.me(), TextParser::trim(claimBox.getText()));
        if (ErrorState::hasError())
        {
            claimBox.setError(ErrorState::getMessage());
            ErrorState::clear();
            return;
        }
        claimBox.setText("");
        manager.showToast("Claim sent - the poster will check it");
        refresh();
        return;
    }
    if (withdrawButton.isVisible() && withdrawButton.wasClicked())
    {
        app.lostFound.withdrawClaim(myPendingClaimId, app.me());
        if (!showProblem())
        {
            manager.showToast("Claim withdrawn");
        }
        refresh();
        return;
    }
    for (std::size_t i = 0; i < claimIds.size(); i++)
    {
        if (acceptButtons[i].isVisible() && acceptButtons[i].wasClicked())
        {
            acceptingClaimId = claimIds[i];
            manager.askToConfirm(this, ACCEPT_REQUEST, "Accept this claim?",
                                 "The item is marked as returned and the other claims are turned down.", "Accept",
                                 false);
            return;
        }
        if (rejectButtons[i].isVisible() && rejectButtons[i].wasClicked())
        {
            app.lostFound.rejectClaim(claimIds[i], app.me());
            if (!showProblem())
            {
                manager.showToast("Claim rejected");
            }
            refresh();
            return;
        }
    }
    for (std::size_t i = 0; i < matchRows.size(); i++)
    {
        if (matchRows[i].wasClicked())
        {
            manager.push(new LostFoundDetailScreen(manager, matchIds[i]));
            return;
        }
    }
}

void LostFoundDetailScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    LostFoundPost* item = app.lostFound.findItem(postId);
    if (item == nullptr)
    {
        drawEmptyState(area, Icons::SEARCH, "Item not found", "This report was deleted.");
        return;
    }
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float top = scroll.getContentTop() + Theme::SPACE_M;
    bool poster = isPoster();
    ItemInfo info = app.lostFound.getInfo(postId, app.me());
    Time now = Time::now();
    scroll.beginDraw();

    LostFoundScreen::drawKindPill(x, top, item->isLost(), item->isClaimed());
    Fonts::drawTitle(Fonts::fitText(item->getItemName(), width, Theme::FONT_TITLE, true), x, top + 28.0f,
                     Theme::FONT_TITLE, textMain);
    std::string facts = ItemInfo::getCategoryName(info.getCategory());
    if (!info.getColour().empty())
    {
        facts += "  -  " + info.getColour();
    }
    facts += "  -  " + item->getPlace();
    Fonts::drawText(Fonts::fitText(facts, width, Theme::FONT_META), x, top + 60.0f, Theme::FONT_META, textMuted);
    std::string when = std::string(item->isLost() ? "Lost " : "Found ") + info.getHappenedAt().toDateTimeText() +
                       "  -  posted by " + app.users.getDisplayName(item->getAuthorId()) + ", " +
                       item->getCreatedAt().labelSince(now);
    Fonts::drawText(Fonts::fitText(when, width, Theme::FONT_CAPTION), x, top + 80.0f, Theme::FONT_CAPTION, textMuted);
    DynamicArray<std::string> lines = Fonts::wrapText(item->getCaption(), width, Theme::FONT_BODY);
    for (std::size_t i = 0; i < lines.size() && i < 2; i++)
    {
        Fonts::drawText(lines[i], x, top + 102.0f + i * 20.0f, Theme::FONT_BODY, textMain);
    }
    if (poster)
    {
        Rectangle box = { x, top + HEADER_HEIGHT, width, 38.0f };
        Widget::drawRoundedRect(box, 10.0f, Widget::toRaylib(theme.getPrimarySoft()));
        std::string secret = info.getPrivateDetail().empty() ? "No private detail added."
                                                              : "Only you see: " + info.getPrivateDetail();
        Fonts::drawText(Fonts::fitText(secret, width - 20.0f, Theme::FONT_META), x + 10.0f, box.y + 11.0f,
                        Theme::FONT_META, textMain);
    }
    messageButton.draw();
    commentsButton.draw();

    // Claim area
    if (claimBox.isVisible())
    {
        drawSectionTitle(item->isLost() ? "DID YOU FIND IT?" : "IS IT YOURS?", x, claimAreaY);
        claimBox.draw();
        claimButton.draw();
    }
    else if (withdrawButton.isVisible())
    {
        drawSectionTitle("YOUR CLAIM", x, claimAreaY);
        Fonts::drawText("Waiting for the poster to answer.", x, claimAreaY + 24.0f, Theme::FONT_META, textMuted);
        withdrawButton.draw();
    }

    // Claims
    if (!claimIds.empty())
    {
        drawSectionTitle(poster ? "CLAIMS" : "YOUR CLAIMS", x, claimsTitleY);
        float y = claimsTitleY + 28.0f;
        for (std::size_t i = 0; i < claimIds.size(); i++)
        {
            Claim* claim = app.lostFound.findClaim(claimIds[i]);
            if (claim == nullptr)
            {
                y += CLAIM_ROW_HEIGHT;
                continue;
            }
            Rectangle card = { x, y, width, CLAIM_ROW_HEIGHT - 8.0f };
            UiDraw::card(card, 12.0f);
            std::string who = app.users.getDisplayName(claim->getClaimantId()) + "  -  " +
                              claim->getCreatedAt().labelSince(now);
            Fonts::drawText(Fonts::fitText(who, width - 120.0f, Theme::FONT_META, true), x + 12.0f, y + 10.0f,
                            Theme::FONT_META, textMain, true);
            Fonts::drawText(Claim::getStatusName(claim->getStatus()), x + width - 90.0f, y + 10.0f,
                            Theme::FONT_CAPTION, textMuted, true);
            DynamicArray<std::string> message = Fonts::wrapText(claim->getMessage(),
                                                                acceptButtons[i].isVisible() ? width - 200.0f
                                                                                             : width - 24.0f,
                                                                Theme::FONT_META);
            for (std::size_t j = 0; j < message.size() && j < 3; j++)
            {
                Fonts::drawText(message[j], x + 12.0f, y + 32.0f + j * 16.0f, Theme::FONT_META, textMuted);
            }
            acceptButtons[i].draw();
            rejectButtons[i].draw();
            y += CLAIM_ROW_HEIGHT;
        }
    }

    // Matches
    drawSectionTitle(item->isLost() ? "POSSIBLY FOUND" : "POSSIBLY LOOKING FOR IT", x, matchesTitleY);
    for (std::size_t i = 0; i < matchRows.size(); i++)
    {
        LostFoundPost* match = app.lostFound.findItem(matchIds[i]);
        if (match == nullptr)
        {
            continue;
        }
        matchRows[i].draw();
        Rectangle row = matchRows[i].getBounds();
        Fonts::drawText(Fonts::fitText(match->getItemName(), row.width - 100.0f, Theme::FONT_BODY, true),
                        row.x + 10.0f, row.y + 8.0f, Theme::FONT_BODY, textMain, true);
        std::string line = match->getPlace() + "  -  " + match->getCreatedAt().labelSince(now);
        Fonts::drawText(Fonts::fitText(line, row.width - 100.0f, Theme::FONT_META), row.x + 10.0f, row.y + 30.0f,
                        Theme::FONT_META, textMuted);
        std::string score = std::to_string(matchScores[i]) + "% match";
        Fonts::drawText(score, row.x + row.width - 86.0f, row.y + 18.0f, Theme::FONT_CAPTION,
                        Widget::toRaylib(theme.getPrimary()), true);
        UiDraw::hairline(row.x + 8.0f, row.y + row.height - 1.0f, row.width - 16.0f);
    }
    if (matchRows.empty())
    {
        Fonts::drawText(item->isClaimed() ? "This item is resolved." : "No likely matches yet - we check new reports too.",
                        x, matchesTitleY + 30.0f, Theme::FONT_META, textMuted);
    }
    scroll.endDraw();
    scroll.draw();
}
