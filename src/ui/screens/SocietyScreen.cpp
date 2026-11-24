#include "ui/screens/SocietyScreen.h"

#include "core/Theme.h"
#include "ui/screens/PeopleListScreen.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

// The committee (people are SampleContent indexes) and their roles.
static const int COMMITTEE_PEOPLE[3] = { 2, 1, 3 };
static const char* COMMITTEE_ROLES[3] = { "President", "General Secretary", "Faculty advisor" };
static const float COMMITTEE_ROW = 52.0f;

SocietyScreen::SocietyScreen(ScreenManager& screenManager, int societyPerson)
    : Screen(screenManager),
      society(societyPerson),
      joinButton("Join society", Button::PRIMARY),
      membersButton("Members", Button::SECONDARY),
      headerY(0.0f), committeeTitleY(0.0f), postsTitleY(0.0f)
{
    avatar.setName(SampleContent::getPersonName(society));
    std::string name = SampleContent::getPersonName(society);
    for (int i = 0; i < SampleContent::POST_COUNT; i++)
    {
        PostCard card;
        SampleContent::loadPost(i, card);
        if (card.getAuthorName() == name)
        {
            card.setShowCommentLink(false);
            posts.push_back(card);
        }
    }
}

std::string SocietyScreen::getTitle() const
{
    return "Society";
}

void SocietyScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_L;

    headerY = y;
    avatar.setBounds({ area.x + (area.width - 88.0f) / 2.0f, y, 88.0f, 88.0f });
    y += 88.0f + 12.0f + 28.0f + 22.0f + Theme::SPACE_M;   // avatar, name, member count

    // Join/Leave shows the current state.
    bool member = SampleContent::isSocietyMember(SampleContent::getCurrentUser());
    if (member)
    {
        joinButton.setText("Leave society");
        joinButton.setStyle(Button::SECONDARY);
    }
    else
    {
        joinButton.setText("Join society");
        joinButton.setStyle(Button::PRIMARY);
    }
    float half = (width - Theme::SPACE_M) / 2.0f;
    joinButton.setBounds({ x, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    membersButton.setBounds({ x + half + Theme::SPACE_M, y, half, static_cast<float>(Theme::BUTTON_HEIGHT) });
    y += Theme::BUTTON_HEIGHT + Theme::SPACE_XL;

    committeeTitleY = y;
    y += 24.0f + COMMITTEE_SIZE * COMMITTEE_ROW + Theme::SPACE_L;

    postsTitleY = y;
    y += 26.0f;
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        y += posts[i].layoutCard(area.x, y, area.width) + 8.0f;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    joinButton.update();
    membersButton.update();
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        posts[i].update();
    }
    scroll.endInput();

    if (joinButton.wasClicked())
    {
        // Feature X5: only the member ID list changes.
        SampleContent::setSocietyMember(SampleContent::getCurrentUser(), !member);
        if (member)
        {
            manager.showToast("You left " + SampleContent::getPersonName(society));
        }
        else
        {
            manager.showToast("Welcome to " + SampleContent::getPersonName(society) + "!");
        }
    }
    if (membersButton.wasClicked())
    {
        manager.push(new PeopleListScreen(manager, "Members", SampleContent::getSocietyMembers()));
    }
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        openLink(posts[i].getClickedLink());
    }
}

void SocietyScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;

    scroll.beginDraw();

    avatar.draw();
    float y = headerY + 88.0f + 12.0f;
    Fonts::drawTextCentred(SampleContent::getPersonName(society), { area.x, y, area.width, 26.0f },
                           Theme::FONT_TITLE + 2, textMain, true);
    y += 30.0f;
    std::string members = "Society account  -  " + std::to_string(SampleContent::getSocietyMemberCount()) + " members";
    Fonts::drawTextCentred(members, { area.x, y, area.width, 18.0f }, Theme::FONT_CAPTION + 1, textMuted);

    joinButton.draw();
    membersButton.draw();

    drawSectionTitle("COMMITTEE", x, committeeTitleY);
    for (int i = 0; i < COMMITTEE_SIZE; i++)
    {
        float rowY = committeeTitleY + 24.0f + i * COMMITTEE_ROW;
        Avatar person(SampleContent::getPersonName(COMMITTEE_PEOPLE[i]));
        person.setBounds({ x, rowY + 6.0f, 40.0f, 40.0f });
        person.draw();
        Fonts::drawText(SampleContent::getPersonName(COMMITTEE_PEOPLE[i]), x + 52.0f, rowY + 8.0f,
                        Theme::FONT_BODY, textMain, true);
        Fonts::drawText(COMMITTEE_ROLES[i], x + 52.0f, rowY + 29.0f, Theme::FONT_CAPTION, textMuted);
    }

    drawSectionTitle("POSTS", x, postsTitleY);
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        posts[i].draw();
    }

    scroll.endDraw();
    scroll.draw();
}
