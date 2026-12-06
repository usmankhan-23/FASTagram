#include "ui/screens/LostFoundScreen.h"

#include "core/Theme.h"
#include "core/Time.h"
#include "models/Claim.h"
#include "models/ItemInfo.h"
#include "models/LostFoundPost.h"
#include "ui/screens/LostFoundDetailScreen.h"
#include "ui/screens/LostFoundFormScreen.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/TopBar.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 78.0f;
static const int VIEW_MY_CLAIMS = 3;   // the fourth "kind" chip

LostFoundScreen::LostFoundScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      searchBox("Search items, places, colours"),
      lastSearch(""),
      listTop(0.0f)
{
    kindChips.addOption("All");
    kindChips.addOption("Lost");
    kindChips.addOption("Found");
    kindChips.addOption("My claims");
    categoryChips.addOption("Any");
    for (int i = 0; i < ItemInfo::CATEGORY_COUNT; i++)
    {
        categoryChips.addOption(ItemInfo::getCategoryName(i));
    }
    statusChips.addOption("Still open");
    statusChips.addOption("Everything");
    refresh();
}

std::string LostFoundScreen::getTitle() const
{
    return "Lost and Found";
}

void LostFoundScreen::addTopBarActions(TopBar& bar) const
{
    bar.setTextAction(0, "Report");
}

void LostFoundScreen::onTopBarAction(int slot)
{
    if (slot == 0)
    {
        manager.push(new LostFoundFormScreen(manager));
    }
}

void LostFoundScreen::onShow()
{
    refresh();
}

void LostFoundScreen::refresh()
{
    AppServices& app = services();
    postIds.clear();
    claimIds.clear();
    rows.clear();
    lastSearch = searchBox.getText();
    if (kindChips.getSelected() == VIEW_MY_CLAIMS)
    {
        DynamicArray<Claim*> mine = app.lostFound.getClaimsBy(app.me());
        for (std::size_t i = 0; i < mine.size(); i++)
        {
            if (app.lostFound.findItem(mine[i]->getPostId()) == nullptr)
            {
                continue;
            }
            postIds.push_back(mine[i]->getPostId());
            claimIds.push_back(mine[i]->getId());
            rows.push_back(Button("", Button::TEXT));
        }
        return;
    }
    // Chip 1 = Lost, chip 2 = Found (the manager's filter numbers differ).
    int kind = LostFoundManager::ANY_KIND;
    if (kindChips.getSelected() == 1)
    {
        kind = LostFoundManager::LOST_ONLY;
    }
    else if (kindChips.getSelected() == 2)
    {
        kind = LostFoundManager::FOUND_ONLY;
    }
    int category = categoryChips.getSelected() - 1;   // chip 0 = any
    bool openOnly = statusChips.getSelected() == 0;
    DynamicArray<LostFoundPost*> list = app.lostFound.browse(app.me(), kind, category, openOnly, searchBox.getText());
    for (std::size_t i = 0; i < list.size(); i++)
    {
        postIds.push_back(list[i]->getId());
        rows.push_back(Button("", Button::TEXT));
    }
}

void LostFoundScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;
    bool claimsView = kindChips.getSelected() == VIEW_MY_CLAIMS;
    searchBox.setVisible(!claimsView);
    categoryChips.setVisible(!claimsView);
    statusChips.setVisible(!claimsView);
    y += kindChips.layoutChips(x, y, width) + Theme::SPACE_S;
    if (!claimsView)
    {
        searchBox.setBounds({ x, y, width, 42.0f });
        y += 42.0f + Theme::SPACE_S;
        y += categoryChips.layoutChips(x, y, width) + Theme::SPACE_S;
        y += statusChips.layoutChips(x, y, width) + Theme::SPACE_M;
    }
    listTop = y;
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].setBounds({ x - 8.0f, y, width + 16.0f, ROW_HEIGHT });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    kindChips.update();
    if (!claimsView)
    {
        searchBox.update();
        categoryChips.update();
        statusChips.update();
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        rows[i].update();
    }
    scroll.endInput();

    if (kindChips.wasChanged() || categoryChips.wasChanged() || statusChips.wasChanged() ||
        searchBox.getText() != lastSearch)
    {
        refresh();
        return;
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        if (rows[i].wasClicked())
        {
            manager.push(new LostFoundDetailScreen(manager, postIds[i]));
            return;
        }
    }
}

void LostFoundScreen::drawKindPill(float x, float y, bool lost, bool claimed)
{
    const Theme& theme = Theme::current();
    std::string text = claimed ? "Returned" : (lost ? "Lost" : "Found");
    float width = Fonts::measureWidth(text, Theme::FONT_CAPTION, true) + 16.0f;
    Color fill = Widget::toRaylib(claimed ? theme.getPrimarySoft() : (lost ? theme.getDanger() : theme.getPrimary()));
    Color ink = claimed ? Widget::toRaylib(theme.getTextMain()) : Widget::toRaylib(theme.getBackground());
    Rectangle pill = { x, y, width, 20.0f };
    Widget::drawRoundedRect(pill, 10.0f, fill);
    Fonts::drawTextCentred(text, pill, Theme::FONT_CAPTION, ink, true);
}

void LostFoundScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    Time now = Time::now();
    scroll.beginDraw();
    kindChips.draw();
    if (searchBox.isVisible())
    {
        searchBox.draw();
        categoryChips.draw();
        statusChips.draw();
    }
    for (std::size_t i = 0; i < rows.size(); i++)
    {
        Rectangle row = rows[i].getBounds();
        if (row.y > area.y + area.height || row.y + row.height < area.y)
        {
            continue;
        }
        LostFoundPost* item = app.lostFound.findItem(postIds[i]);
        if (item == nullptr)
        {
            continue;
        }
        rows[i].draw();
        ItemInfo info = app.lostFound.getInfo(postIds[i], app.me());
        // A round icon tile with the category's first letters.
        Rectangle tile = { row.x + 10.0f, row.y + 12.0f, 50.0f, 50.0f };
        Widget::drawRoundedRect(tile, 25.0f, Widget::toRaylib(theme.getPrimarySoft()));
        Icons::draw(item->isLost() ? Icons::SEARCH : Icons::PIN, { tile.x + 25.0f, tile.y + 25.0f }, 22.0f,
                    Widget::toRaylib(theme.getPrimary()), false);

        float textX = row.x + 72.0f;
        float textWidth = row.width - 82.0f - 80.0f;
        Fonts::drawText(Fonts::fitText(item->getItemName(), textWidth, Theme::FONT_BODY, true), textX, row.y + 12.0f,
                        Theme::FONT_BODY, textMain, true);
        std::string line = ItemInfo::getCategoryName(info.getCategory());
        if (!info.getColour().empty())
        {
            line += ", " + info.getColour();
        }
        line += "  -  " + item->getPlace();
        Fonts::drawText(Fonts::fitText(line, row.width - 82.0f, Theme::FONT_META), textX, row.y + 34.0f,
                        Theme::FONT_META, textMuted);
        std::string meta;
        if (!claimIds.empty())
        {
            Claim* claim = app.lostFound.findClaim(claimIds[i]);
            meta = claim == nullptr ? "" : "Your claim: " + Claim::getStatusName(claim->getStatus());
        }
        else
        {
            meta = app.users.getDisplayName(item->getAuthorId()) + "  -  " + item->getCreatedAt().labelSince(now);
            int pending = app.lostFound.countPendingClaimsFor(postIds[i]);
            if (item->getAuthorId() == app.me() && pending > 0)
            {
                meta += "  -  " + std::to_string(pending) + " claim" + (pending == 1 ? "" : "s") + " waiting";
            }
        }
        Fonts::drawText(Fonts::fitText(meta, row.width - 82.0f, Theme::FONT_CAPTION), textX, row.y + 54.0f,
                        Theme::FONT_CAPTION, textMuted);
        float pillWidth = Fonts::measureWidth(item->isClaimed() ? "Returned" : (item->isLost() ? "Lost" : "Found"),
                                              Theme::FONT_CAPTION, true) + 16.0f;
        drawKindPill(row.x + row.width - pillWidth - 10.0f, row.y + 12.0f, item->isLost(), item->isClaimed());
        UiDraw::hairline(row.x + 8.0f, row.y + row.height - 1.0f, row.width - 16.0f);
    }
    scroll.endDraw();
    scroll.draw();
    if (rows.empty())
    {
        bool claimsView = !searchBox.isVisible();
        drawEmptyState({ area.x, listTop, area.width, area.y + area.height - listTop }, Icons::SEARCH,
                       claimsView ? "No claims yet" : "Nothing matches",
                       claimsView ? "When you claim an item it shows up here."
                                  : "Try other filters, or report an item with \"Report\".");
    }
}
