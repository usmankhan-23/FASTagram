#include "ui/screens/CampusScreen.h"

#include "core/Theme.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyGroupScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

CampusScreen::CampusScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      section(NOTICES),
      studyGroupsRow("", Button::TEXT),
      chipsY(0.0f)
{
    sectionChips[NOTICES] = Button("Notices", Button::CHIP);
    sectionChips[EVENTS] = Button("Events", Button::CHIP);
    sectionChips[LOST_FOUND] = Button("Lost & Found", Button::CHIP);
    sectionChips[NOTICES].setSelected(true);
    refresh();
}

std::string CampusScreen::getTitle() const
{
    return "Campus board";
}

void CampusScreen::onShow()
{
    refresh();
}

void CampusScreen::refresh()
{
    AppServices& app = services();
    notices.clear();
    events.clear();
    items.clear();
    claimButtons.clear();

    std::vector<Post*> noticePosts = app.posts.getNotices(app.me());
    for (std::size_t i = 0; i < noticePosts.size(); i++)
    {
        PostCard card;
        fillCard(card, *noticePosts[i]);
        notices.push_back(card);
    }

    // X3: the PostManager sorts the events (upcoming first).
    std::vector<EventPost*> eventPosts = app.posts.getEvents(app.me());
    for (std::size_t i = 0; i < eventPosts.size(); i++)
    {
        PostCard card;
        fillCard(card, *eventPosts[i]);
        events.push_back(card);
    }

    std::vector<Post*> itemPosts = app.posts.getLostAndFound(app.me());
    for (std::size_t i = 0; i < itemPosts.size(); i++)
    {
        PostCard card;
        fillCard(card, *itemPosts[i]);
        items.push_back(card);
        claimButtons.push_back(Button("Mark claimed", Button::SECONDARY));
    }
}

void CampusScreen::layoutAll(Rectangle area)
{
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;

    // Study groups link (feature X6), then the section chips.
    studyGroupsRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
    y += 48.0f + Theme::SPACE_S;
    chipsY = y;
    float chipX = x;
    for (int i = 0; i < SECTION_COUNT; i++)
    {
        float chipWidth = Fonts::measureWidth(sectionChips[i].getText(), Theme::FONT_CAPTION + 1) + 32.0f;
        sectionChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;

    if (section == NOTICES)
    {
        for (std::size_t i = 0; i < notices.size(); i++)
        {
            y += notices[i].layoutCard(area.x, y, area.width) + 8.0f;
        }
    }
    else if (section == EVENTS)
    {
        for (std::size_t i = 0; i < events.size(); i++)
        {
            y += events[i].layoutCard(area.x, y, area.width) + 8.0f;
        }
    }
    else
    {
        for (std::size_t i = 0; i < items.size(); i++)
        {
            y += items[i].layoutCard(area.x, y, area.width);
            // The button is only offered to the person who posted an open item;
            // the post itself checks this again when it is clicked.
            bool canClaim = items[i].getAuthorId() == services().me() && items[i].isOpenItem();
            claimButtons[i].setVisible(canClaim);
            if (canClaim)
            {
                claimButtons[i].setBounds({ x, y - 6.0f, width, 36.0f });
                y += 36.0f;
            }
            y += 8.0f;
        }
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);
}

void CampusScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();
    layoutAll(area);

    scroll.beginInput();
    studyGroupsRow.update();
    for (int i = 0; i < SECTION_COUNT; i++)
    {
        sectionChips[i].update();
    }
    if (section == NOTICES)
    {
        for (std::size_t i = 0; i < notices.size(); i++)
        {
            notices[i].update();
        }
    }
    else if (section == EVENTS)
    {
        for (std::size_t i = 0; i < events.size(); i++)
        {
            events[i].update();
        }
    }
    else
    {
        for (std::size_t i = 0; i < items.size(); i++)
        {
            items[i].update();
            claimButtons[i].update();
        }
    }
    scroll.endInput();

    if (studyGroupsRow.wasClicked())
    {
        manager.push(new StudyGroupScreen(manager, -1));
    }
    for (int i = 0; i < SECTION_COUNT; i++)
    {
        if (sectionChips[i].wasClicked())
        {
            section = i;
            for (int j = 0; j < SECTION_COUNT; j++)
            {
                sectionChips[j].setSelected(j == i);
            }
            scroll.scrollToTop();
        }
    }

    bool changed = false;
    if (section == NOTICES)
    {
        for (std::size_t i = 0; i < notices.size(); i++)
        {
            if (handleCard(notices[i]))
            {
                changed = true;
            }
        }
    }
    else if (section == EVENTS)
    {
        // X3: an RSVP click goes to PostManager::vote, like a poll vote.
        for (std::size_t i = 0; i < events.size(); i++)
        {
            if (handleCard(events[i]))
            {
                changed = true;
            }
        }
    }
    else
    {
        for (std::size_t i = 0; i < items.size(); i++)
        {
            if (handleCard(items[i]))
            {
                changed = true;
            }
            // Feature X4: the status changes through the post's own step only.
            if (claimButtons[i].isVisible() && claimButtons[i].wasClicked())
            {
                if (services().posts.claimItem(items[i].getPostId(), services().me()))
                {
                    manager.showToast("The item is marked as claimed.");
                }
                changed = true;
            }
        }
    }
    if (changed)
    {
        refresh();
        layoutAll(area);
    }
}

void CampusScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    scroll.beginDraw();

    Rectangle row = studyGroupsRow.getBounds();
    Widget::drawRoundedRect(row, static_cast<float>(Theme::RADIUS_CARD), Widget::toRaylib(theme.getSurface()));
    studyGroupsRow.draw();
    Icons::draw(Icons::USERS, { row.x + 26.0f, row.y + 24.0f }, 22.0f, Widget::toRaylib(theme.getPrimary()));
    Fonts::drawText("Study groups", row.x + 48.0f, row.y + 15.0f, Theme::FONT_BODY,
                    Widget::toRaylib(theme.getTextMain()), true);
    Fonts::drawText(">", row.x + row.width - 22.0f, row.y + 15.0f, Theme::FONT_BODY,
                    Widget::toRaylib(theme.getTextMuted()), true);

    for (int i = 0; i < SECTION_COUNT; i++)
    {
        sectionChips[i].draw();
    }

    float emptyY = chipsY + Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_L;
    if (section == EVENTS)
    {
        for (std::size_t i = 0; i < events.size(); i++)
        {
            events[i].draw();
        }
        if (events.empty())
        {
            Fonts::drawText("No events yet.", area.x + Theme::SPACE_L, emptyY, Theme::FONT_BODY,
                            Widget::toRaylib(theme.getTextMuted()));
        }
    }
    else if (section == NOTICES)
    {
        for (std::size_t i = 0; i < notices.size(); i++)
        {
            notices[i].draw();
        }
        if (notices.empty())
        {
            Fonts::drawText("No notices yet.", area.x + Theme::SPACE_L, emptyY, Theme::FONT_BODY,
                            Widget::toRaylib(theme.getTextMuted()));
        }
    }
    else
    {
        for (std::size_t i = 0; i < items.size(); i++)
        {
            items[i].draw();
            if (claimButtons[i].isVisible())
            {
                claimButtons[i].draw();
            }
        }
        if (items.empty())
        {
            Fonts::drawText("Nothing lost or found yet.", area.x + Theme::SPACE_L, emptyY, Theme::FONT_BODY,
                            Widget::toRaylib(theme.getTextMuted()));
        }
    }

    scroll.endDraw();
    scroll.draw();
}
