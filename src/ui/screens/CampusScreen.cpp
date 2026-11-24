#include "ui/screens/CampusScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/screens/StudyGroupScreen.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

CampusScreen::CampusScreen(ScreenManager& screenManager)
    : Screen(screenManager),
      section(0),
      studyGroupsRow("", Button::TEXT),
      chipsY(0.0f)
{
    sectionChips[0] = Button("Notices", Button::CHIP);
    sectionChips[1] = Button("Lost & Found", Button::CHIP);
    sectionChips[0].setSelected(true);

    // Notices: the sample notice, plus one more from a faculty member.
    PostCard examNotice;
    SampleContent::loadPost(5, examNotice);
    notices.push_back(examNotice);

    PostCard labNotice;
    labNotice.setKind(PostCard::NOTICE);
    labNotice.setAuthor(SampleContent::getPersonName(3), "Faculty");
    labNotice.setTimeLabel("Yesterday");
    labNotice.setTitle("Lab 3 timings changed");
    labNotice.setCaption("From next week the evening batch starts at 5 pm instead of 4 pm.");
    labNotice.setLikes(18, false);
    labNotice.setCommentCount(2);
    notices.push_back(labNotice);
    for (std::size_t i = 0; i < notices.size(); i++)
    {
        notices[i].setShowCommentLink(false);
    }

    // Lost & Found items (people are SampleContent indexes).
    addLostFoundItem("Blue water bottle", "Library, 2nd floor", "Lost", "Open", 1, "5 h ago");
    addLostFoundItem("Scientific calculator", "Room C-204", "Found", "Open", 0, "Yesterday");
    addLostFoundItem("Black umbrella", "Cafeteria", "Found", "Claimed", 2, "3 days ago");
}

void CampusScreen::addLostFoundItem(const std::string& item, const std::string& place, const std::string& lostOrFound,
                                    const std::string& status, int owner, const std::string& time)
{
    PostCard card;
    card.setKind(PostCard::LOST_FOUND);
    card.setAuthor(SampleContent::getPersonName(owner), SampleContent::getPersonType(owner));
    card.setTimeLabel(time);
    card.setTitle(item);
    card.setPlace(place);
    card.setLostOrFound(lostOrFound);
    card.setStatus(status);
    card.setShowCommentLink(false);
    items.push_back(card);
    itemOwners.push_back(owner);
    itemStatus.push_back(status);
    claimButtons.push_back(Button("Mark claimed", Button::SECONDARY));
}

std::string CampusScreen::getTitle() const
{
    return "Campus board";
}

void CampusScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;

    // Study groups link (feature X6), then the two section chips.
    studyGroupsRow.setBounds({ x - 8.0f, y, width + 16.0f, 48.0f });
    y += 48.0f + Theme::SPACE_S;
    chipsY = y;
    float chipX = x;
    for (int i = 0; i < 2; i++)
    {
        float chipWidth = Fonts::measureWidth(sectionChips[i].getText(), Theme::FONT_CAPTION + 1) + 32.0f;
        sectionChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;

    if (section == 0)
    {
        for (std::size_t i = 0; i < notices.size(); i++)
        {
            y += notices[i].layoutCard(area.x, y, area.width) + 8.0f;
        }
    }
    else
    {
        for (std::size_t i = 0; i < items.size(); i++)
        {
            y += items[i].layoutCard(area.x, y, area.width);
            // Only the person who posted an open item may mark it as claimed.
            bool canClaim = itemOwners[i] == SampleContent::getCurrentUser() && itemStatus[i] == "Open";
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

    scroll.beginInput();
    studyGroupsRow.update();
    sectionChips[0].update();
    sectionChips[1].update();
    if (section == 0)
    {
        for (std::size_t i = 0; i < notices.size(); i++)
        {
            notices[i].update();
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
        manager.push(new StudyGroupScreen(manager, 0));
    }
    for (int i = 0; i < 2; i++)
    {
        if (sectionChips[i].wasClicked())
        {
            section = i;
            sectionChips[0].setSelected(i == 0);
            sectionChips[1].setSelected(i == 1);
            scroll.scrollToTop();
        }
    }
    for (std::size_t i = 0; i < items.size(); i++)
    {
        // Feature X4: the status changes through this one defined step only.
        if (section == 1 && claimButtons[i].isVisible() && claimButtons[i].wasClicked() && itemStatus[i] == "Open")
        {
            itemStatus[i] = "Claimed";
            items[i].setStatus("Claimed");
            manager.showToast(items[i].getTitle() + " is marked as claimed.");
        }
    }
    for (std::size_t i = 0; i < notices.size(); i++)
    {
        if (notices[i].wasAuthorClicked())
        {
            openAuthor(notices[i].getAuthorName());
        }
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

    sectionChips[0].draw();
    sectionChips[1].draw();

    if (section == 0)
    {
        for (std::size_t i = 0; i < notices.size(); i++)
        {
            notices[i].draw();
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
    }

    scroll.endDraw();
    scroll.draw();
    (void)area;
}
