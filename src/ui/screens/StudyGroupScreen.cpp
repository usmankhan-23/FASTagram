#include "ui/screens/StudyGroupScreen.h"

#include "core/Theme.h"
#include "ui/screens/SampleContent.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const char* GROUP_NAMES[2] = { "Linear Algebra Study Group", "OOP Project Team" };
static const float MEMBER_ROW = 50.0f;
static const float POST_TEXT_WIDTH_MARGIN = 32.0f;

StudyGroupScreen::StudyGroupScreen(ScreenManager& screenManager, int firstGroup)
    : Screen(screenManager),
      group(firstGroup),
      postBox("Share something with the group"),
      postButton("Post", Button::PRIMARY),
      headerY(0.0f), membersTitleY(0.0f), feedTitleY(0.0f)
{
    for (int i = 0; i < GROUP_COUNT; i++)
    {
        groupChips[i] = Button(GROUP_NAMES[i], Button::CHIP);
    }
    postBox.setMaxLength(200);

    // Sample members and roles (people are SampleContent indexes).
    addMember(0, 2, "Owner");
    addMember(0, 1, "Moderator");
    addMember(0, 0, "Member");
    addMember(0, 7, "Member");
    addMember(1, 0, "Owner");
    addMember(1, 1, "Moderator");
    addMember(1, 3, "Member");

    addPost(0, 2, "Thursday 4 pm in Room C-101. Bring chapter 3 exercises.", "2 h ago");
    addPost(0, 1, "I uploaded my notes on eigenvalues to the drive.", "Yesterday");
    addPost(0, 7, "Can someone explain question 5 from the last quiz?", "2 days ago");
    addPost(1, 0, "Class diagram is ready - please review before Friday.", "3 h ago");
    addPost(1, 3, "Remember: one class per header and source file.", "Yesterday");
}

void StudyGroupScreen::addMember(int groupIndex, int person, const std::string& role)
{
    memberGroups.push_back(groupIndex);
    memberPeople.push_back(person);
    memberRoles.push_back(role);
}

void StudyGroupScreen::addPost(int groupIndex, int author, const std::string& text, const std::string& time)
{
    postGroups.push_back(groupIndex);
    postAuthors.push_back(author);
    postTexts.push_back(text);
    postTimes.push_back(time);
    removeButtons.push_back(Button("Remove", Button::TEXT));
    postY.push_back(0.0f);
}

std::string StudyGroupScreen::getTitle() const
{
    return "Study group";
}

// The signed-in user's role in the current group, or "" if not a member.
std::string StudyGroupScreen::getMyRole() const
{
    for (std::size_t i = 0; i < memberPeople.size(); i++)
    {
        if (memberGroups[i] == group && memberPeople[i] == SampleContent::getCurrentUser())
        {
            return memberRoles[i];
        }
    }
    return "";
}

// Permissions travel with the role (feature X6). In Stage 3 each role is
// asked polymorphically, so the feed never checks who the user is.
bool StudyGroupScreen::canRemove(int post) const
{
    std::string role = getMyRole();
    if (role == "Owner" || role == "Moderator")
    {
        return true;
    }
    return role == "Member" && postAuthors[post] == SampleContent::getCurrentUser();
}

int StudyGroupScreen::countMembers() const
{
    int count = 0;
    for (std::size_t i = 0; i < memberGroups.size(); i++)
    {
        if (memberGroups[i] == group)
        {
            count++;
        }
    }
    return count;
}

void StudyGroupScreen::update(Rectangle area)
{
    scroll.setBounds(area);
    scroll.update();

    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;

    // "My groups" chips (wrapping when narrow).
    float chipX = x;
    for (int i = 0; i < GROUP_COUNT; i++)
    {
        float chipWidth = Fonts::measureWidth(groupChips[i].getText(), Theme::FONT_CAPTION + 1) + 26.0f;
        if (chipX + chipWidth > x + width)
        {
            chipX = x;
            y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_S;
        }
        groupChips[i].setSelected(i == group);
        groupChips[i].setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_L;

    headerY = y;
    y += 30.0f + 20.0f + 30.0f + Theme::SPACE_M;   // name, member count, role chip

    membersTitleY = y;
    y += 24.0f + countMembers() * MEMBER_ROW + Theme::SPACE_L;

    feedTitleY = y;
    y += 24.0f;
    bool member = !getMyRole().empty();
    if (member)
    {
        postBox.setBounds({ x, y, width - 84.0f, 44.0f });
        postButton.setBounds({ x + width - 76.0f, y + 2.0f, 76.0f, 40.0f });
        y += 44.0f + Theme::SPACE_M;
    }

    shownPosts.clear();
    if (member)
    {
        for (std::size_t i = 0; i < postTexts.size(); i++)
        {
            if (postGroups[i] != group)
            {
                continue;
            }
            shownPosts.push_back(static_cast<int>(i));
            postY[i] = y;
            std::vector<std::string> lines = Fonts::wrapText(postTexts[i], width - POST_TEXT_WIDTH_MARGIN, Theme::FONT_BODY);
            float height = 16.0f + 20.0f + lines.size() * 21.0f + 14.0f;
            removeButtons[i].setVisible(canRemove(static_cast<int>(i)));
            removeButtons[i].setBounds({ x + width - 86.0f, y + 8.0f, 78.0f, 28.0f });
            y += height + Theme::SPACE_S;
        }
    }
    else
    {
        y += 120.0f;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    for (int i = 0; i < GROUP_COUNT; i++)
    {
        groupChips[i].update();
    }
    if (member)
    {
        postBox.update();
        postButton.update();
    }
    for (std::size_t k = 0; k < shownPosts.size(); k++)
    {
        removeButtons[shownPosts[k]].update();
    }
    scroll.endInput();

    for (int i = 0; i < GROUP_COUNT; i++)
    {
        if (groupChips[i].wasClicked())
        {
            group = i;
            scroll.scrollToTop();
        }
    }
    if (member && (postButton.wasClicked() || postBox.wasSubmitted()) && !postBox.getText().empty())
    {
        addPost(group, SampleContent::getCurrentUser(), postBox.getText(), "now");
        postBox.setText("");
        manager.showToast("Posted to " + std::string(GROUP_NAMES[group]));
    }

    // Removing changes the lists, so find the post first and remove it afterwards.
    int toRemove = -1;
    for (std::size_t k = 0; k < shownPosts.size(); k++)
    {
        int post = shownPosts[k];
        if (removeButtons[post].isVisible() && removeButtons[post].wasClicked())
        {
            toRemove = post;
        }
    }
    if (toRemove != -1)
    {
        postGroups.erase(postGroups.begin() + toRemove);
        postAuthors.erase(postAuthors.begin() + toRemove);
        postTexts.erase(postTexts.begin() + toRemove);
        postTimes.erase(postTimes.begin() + toRemove);
        removeButtons.erase(removeButtons.begin() + toRemove);
        postY.erase(postY.begin() + toRemove);
        shownPosts.clear();   // positions are worked out again next frame
        manager.showToast("Post removed from the group");
    }
}

void StudyGroupScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;

    scroll.beginDraw();

    for (int i = 0; i < GROUP_COUNT; i++)
    {
        groupChips[i].draw();
    }

    // Group name, member count and your role.
    Fonts::drawText(Fonts::fitText(GROUP_NAMES[group], width, Theme::FONT_TITLE, true), x, headerY,
                    Theme::FONT_TITLE, textMain, true);
    Fonts::drawText("Private group  -  " + std::to_string(countMembers()) + " members", x, headerY + 28.0f,
                    Theme::FONT_CAPTION + 1, textMuted);
    std::string role = getMyRole();
    std::string roleText = "You are not a member";
    if (!role.empty())
    {
        roleText = "Your role: " + role;
    }
    Rectangle roleChip = { x, headerY + 52.0f, Fonts::measureWidth(roleText, Theme::FONT_CAPTION, true) + 20.0f, 24.0f };
    Widget::drawRoundedRect(roleChip, 12.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Fonts::drawTextCentred(roleText, roleChip, Theme::FONT_CAPTION, Widget::toRaylib(theme.getPrimary()), true);

    // Members with their roles.
    drawSectionTitle("MEMBERS", x, membersTitleY);
    float rowY = membersTitleY + 24.0f;
    for (std::size_t i = 0; i < memberPeople.size(); i++)
    {
        if (memberGroups[i] != group)
        {
            continue;
        }
        Avatar person(SampleContent::getPersonName(memberPeople[i]));
        person.setBounds({ x, rowY + 5.0f, 38.0f, 38.0f });
        person.draw();
        Fonts::drawText(SampleContent::getPersonName(memberPeople[i]), x + 50.0f, rowY + 14.0f,
                        Theme::FONT_BODY, textMain, true);
        float roleWidth = Fonts::measureWidth(memberRoles[i], Theme::FONT_CAPTION, true) + 18.0f;
        Rectangle chip = { x + width - roleWidth, rowY + 13.0f, roleWidth, 22.0f };
        Widget::drawRoundedOutline(chip, 11.0f, 1.0f, Widget::toRaylib(theme.getBorder()));
        Fonts::drawTextCentred(memberRoles[i], chip, Theme::FONT_CAPTION, textMuted, true);
        rowY += MEMBER_ROW;
    }

    // Group feed (only for members).
    drawSectionTitle("GROUP FEED", x, feedTitleY);
    if (role.empty())
    {
        Fonts::drawText("Only members can see and write posts in this group.", x, feedTitleY + 30.0f,
                        Theme::FONT_BODY, textMuted);
    }
    else
    {
        postBox.draw();
        postButton.draw();
        for (std::size_t k = 0; k < shownPosts.size(); k++)
        {
            int post = shownPosts[k];
            float y = postY[post];
            std::vector<std::string> lines = Fonts::wrapText(postTexts[post], width - POST_TEXT_WIDTH_MARGIN, Theme::FONT_BODY);
            float height = 16.0f + 20.0f + lines.size() * 21.0f + 14.0f;
            Widget::drawRoundedRect({ x, y, width, height }, static_cast<float>(Theme::RADIUS_CARD),
                                    Widget::toRaylib(theme.getSurface()));
            Fonts::drawText(SampleContent::getPersonName(postAuthors[post]), x + 16.0f, y + 14.0f,
                            Theme::FONT_CAPTION + 1, textMain, true);
            Fonts::drawText(postTimes[post], x + 16.0f + Fonts::measureWidth(SampleContent::getPersonName(postAuthors[post]),
                            Theme::FONT_CAPTION + 1, true) + 8.0f, y + 14.0f, Theme::FONT_CAPTION, textMuted);
            for (std::size_t line = 0; line < lines.size(); line++)
            {
                Fonts::drawText(lines[line], x + 16.0f, y + 36.0f + line * 21.0f, Theme::FONT_BODY, textMain);
            }
            if (removeButtons[post].isVisible())
            {
                removeButtons[post].draw();
            }
        }
    }

    scroll.endDraw();
    scroll.draw();
}
