#include "ui/screens/StudyGroupScreen.h"

#include "core/Theme.h"
#include "core/ErrorState.h"
#include "services/PostDraft.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/UiDraw.h"
#include "ui/widgets/Widget.h"

static const float MEMBER_ROW = 50.0f;
static const float POST_TEXT_MARGIN = 32.0f;

StudyGroupScreen::StudyGroupScreen(ScreenManager& screenManager, int firstGroupId)
    : Screen(screenManager),
      groupId(firstGroupId),
      newGroupButton("+ New group", Button::CHIP),
      creating(false),
      newGroupBox("Group name"),
      createButton("Create", Button::PRIMARY),
      addMemberBox("Add a member by username"),
      addMemberButton("Add", Button::SECONDARY),
      leaveButton("Leave group", Button::TEXT),
      postBox("Share something with the group"),
      postButton("Post", Button::PRIMARY),
      headerY(0.0f), membersTitleY(0.0f), feedTitleY(0.0f)
{
    newGroupBox.setMaxLength(Group::MAX_NAME_LENGTH);
    addMemberBox.setMaxLength(Account::MAX_USERNAME_LENGTH + 1);
    postBox.setMaxLength(200);
    refresh();
}

std::string StudyGroupScreen::getTitle() const
{
    return "Study groups";
}

void StudyGroupScreen::onShow()
{
    refresh();
}

void StudyGroupScreen::refresh()
{
    AppServices& app = services();

    // My groups (chips).
    DynamicArray<Group*> mine = app.groups.getStudyGroupsOf(app.me());
    myGroupIds.clear();
    groupChips.clear();
    bool currentStillMine = false;
    for (std::size_t i = 0; i < mine.size(); i++)
    {
        myGroupIds.push_back(mine[i]->getId());
        groupChips.push_back(Button(mine[i]->getName(), Button::CHIP));
        if (mine[i]->getId() == groupId)
        {
            currentStillMine = true;
        }
    }
    if (!currentStillMine)
    {
        groupId = -1;
        if (!myGroupIds.empty())
        {
            groupId = myGroupIds[0];
        }
    }

    // Members of the current group.
    memberIds.clear();
    roleButtons.clear();
    removeMemberButtons.clear();
    postIds.clear();
    removePostButtons.clear();
    postY.clear();
    Group* group = app.groups.findGroup(groupId);
    if (group == nullptr)
    {
        return;
    }
    GroupRole myRole = group->getRoleOf(app.me());
    for (std::size_t i = 0; i < group->getMemberIds().size(); i++)
    {
        int member = group->getMemberIds()[i];
        memberIds.push_back(member);
        GroupRole role = group->getRoleOf(member);

        Button roleButton(role.getName(), Button::CHIP);
        bool canChange = myRole.canChangeRoles() && member != group->getOwnerId();
        roleButton.setEnabled(canChange);
        if (canChange)
        {
            roleButton.setTooltip("Click to switch between Member and Moderator");
        }
        roleButtons.push_back(roleButton);

        Button removeButton("Remove", Button::TEXT);
        removeButton.setVisible(myRole.canRemoveMembers() && member != app.me() && member != group->getOwnerId());
        removeMemberButtons.push_back(removeButton);
    }

    // The group feed (the PostManager asks the VisibilityRule: members only).
    DynamicArray<Post*> posts = app.posts.getGroupPosts(groupId, app.me());
    for (std::size_t i = 0; i < posts.size(); i++)
    {
        postIds.push_back(posts[i]->getId());
        Button removeButton("Remove", Button::TEXT);
        // Your own post, or any post if your role allows it.
        removeButton.setVisible(posts[i]->getAuthorId() == app.me() || myRole.canDeleteAnyPost());
        removePostButtons.push_back(removeButton);
        postY.push_back(0.0f);
    }
}

void StudyGroupScreen::layoutAll(Rectangle area)
{
    AppServices& app = services();
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    float y = scroll.getContentTop() + Theme::SPACE_M;

    // "My groups" chips and "+ New group" (wrapping when narrow).
    float chipX = x;
    for (std::size_t i = 0; i <= groupChips.size(); i++)
    {
        Button* chip = &newGroupButton;
        if (i < groupChips.size())
        {
            chip = &groupChips[i];
            chip->setSelected(myGroupIds[i] == groupId);
        }
        float chipWidth = Fonts::measureWidth(chip->getText(), Theme::FONT_CAPTION + 1) + 26.0f;
        if (chipX + chipWidth > x + width && chipX > x)
        {
            chipX = x;
            y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_S;
        }
        chip->setBounds({ chipX, y, chipWidth, static_cast<float>(Theme::BUTTON_HEIGHT_SMALL) });
        chipX += chipWidth + Theme::SPACE_S;
    }
    y += Theme::BUTTON_HEIGHT_SMALL + Theme::SPACE_M;

    if (creating)
    {
        newGroupBox.setBounds({ x, y, width - 96.0f, 44.0f });
        createButton.setBounds({ x + width - 88.0f, y + 2.0f, 88.0f, 40.0f });
        y += 44.0f + Theme::SPACE_L;
    }

    headerY = y;
    Group* group = app.groups.findGroup(groupId);
    if (group == nullptr)
    {
        scroll.setContentHeight(y + 200.0f - scroll.getContentTop());
        return;
    }
    GroupRole myRole = group->getRoleOf(app.me());
    leaveButton.setBounds({ x + width - 110.0f, y, 110.0f, 28.0f });
    y += 30.0f + 20.0f + 30.0f + Theme::SPACE_M;   // name, member count, role chip

    membersTitleY = y;
    y += 24.0f;
    for (std::size_t i = 0; i < memberIds.size(); i++)
    {
        float roleWidth = Fonts::measureWidth(roleButtons[i].getText(), Theme::FONT_CAPTION + 1) + 24.0f;
        roleButtons[i].setBounds({ x + width - roleWidth, y + 10.0f, roleWidth, 28.0f });
        removeMemberButtons[i].setBounds({ x + width - roleWidth - 80.0f, y + 10.0f, 74.0f, 28.0f });
        y += MEMBER_ROW;
    }
    if (myRole.canRemoveMembers())
    {
        addMemberBox.setBounds({ x, y + 4.0f, width - 84.0f, 40.0f });
        addMemberButton.setBounds({ x + width - 76.0f, y + 4.0f, 76.0f, 40.0f });
        y += 48.0f;
    }
    y += Theme::SPACE_L;

    feedTitleY = y;
    y += 24.0f;
    if (myRole.canPost())
    {
        postBox.setBounds({ x, y, width - 84.0f, 44.0f });
        postButton.setBounds({ x + width - 76.0f, y + 2.0f, 76.0f, 40.0f });
        y += 44.0f + Theme::SPACE_M;
    }
    for (std::size_t i = 0; i < postIds.size(); i++)
    {
        Post* post = app.posts.findPost(postIds[i]);
        if (post == nullptr)
        {
            continue;
        }
        postY[i] = y;
        DynamicArray<std::string> lines = Fonts::wrapText(post->getCaption(), width - POST_TEXT_MARGIN, Theme::FONT_BODY);
        float height = 16.0f + 20.0f + lines.size() * 21.0f + 14.0f;
        removePostButtons[i].setBounds({ x + width - 86.0f, y + 8.0f, 78.0f, 28.0f });
        y += height + Theme::SPACE_S;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);
}

void StudyGroupScreen::update(Rectangle area)
{
    AppServices& app = services();
    scroll.setBounds(area);
    scroll.update();
    layoutAll(area);

    Group* group = app.groups.findGroup(groupId);
    GroupRole myRole;
    if (group != nullptr)
    {
        myRole = group->getRoleOf(app.me());
    }

    scroll.beginInput();
    for (std::size_t i = 0; i < groupChips.size(); i++)
    {
        groupChips[i].update();
    }
    newGroupButton.update();
    if (creating)
    {
        newGroupBox.update();
        createButton.update();
    }
    if (group != nullptr)
    {
        leaveButton.update();
        for (std::size_t i = 0; i < memberIds.size(); i++)
        {
            roleButtons[i].update();
            removeMemberButtons[i].update();
        }
        if (myRole.canRemoveMembers())
        {
            addMemberBox.update();
            addMemberButton.update();
        }
        if (myRole.canPost())
        {
            postBox.update();
            postButton.update();
        }
        for (std::size_t i = 0; i < postIds.size(); i++)
        {
            removePostButtons[i].update();
        }
    }
    scroll.endInput();

    bool changed = false;
    for (std::size_t i = 0; i < groupChips.size(); i++)
    {
        if (groupChips[i].wasClicked())
        {
            groupId = myGroupIds[i];
            scroll.scrollToTop();
            changed = true;
        }
    }
    if (newGroupButton.wasClicked())
    {
        creating = !creating;
        newGroupBox.setFocused(creating);
    }
    if (creating && (createButton.wasClicked() || newGroupBox.wasSubmitted()))
    {
        Group* created = app.groups.createStudyGroup(newGroupBox.getText(), "", app.me());
        if (ErrorState::hasError() || created == nullptr)
        {
            newGroupBox.setError(ErrorState::getMessage());
            ErrorState::clear();
        }
        else
        {
            groupId = created->getId();
            creating = false;
            newGroupBox.setText("");
            manager.showToast("Group created. You are its owner.");
            changed = true;
        }
    }

    if (group != nullptr)
    {
        if (leaveButton.wasClicked())
        {
            app.groups.removeStudyMember(groupId, app.me(), app.me());
            manager.showToast("You left " + group->getName());
            groupId = -1;
            changed = true;
        }
        for (std::size_t i = 0; i < memberIds.size() && !changed; i++)
        {
            // X6: the owner's role allows changing roles (the Group checks again).
            if (roleButtons[i].wasClicked())
            {
                GroupRole current = group->getRoleOf(memberIds[i]);
                GroupRole next(GroupRole::MODERATOR);
                if (current.getKind() == GroupRole::MODERATOR)
                {
                    next = GroupRole(GroupRole::MEMBER);
                }
                app.groups.changeStudyRole(groupId, app.me(), memberIds[i], next);
                changed = true;
            }
            if (removeMemberButtons[i].isVisible() && removeMemberButtons[i].wasClicked())
            {
                app.groups.removeStudyMember(groupId, app.me(), memberIds[i]);
                changed = true;
            }
        }
        if (myRole.canRemoveMembers() && (addMemberButton.wasClicked() || addMemberBox.wasSubmitted()))
        {
            Account* person = app.users.findByUsername(addMemberBox.getText());
            if (person == nullptr || !app.visibility.canSeeAccount(app.me(), person->getId()))
            {
                addMemberBox.setError("No account has this username.");
            }
            else if (!app.groups.addStudyMember(groupId, app.me(), person->getId()))
            {
                addMemberBox.setError("This person is already a member.");
            }
            else
            {
                addMemberBox.setText("");
                manager.showToast(person->getDisplayName() + " was added to the group.");
                changed = true;
            }
        }
        if (myRole.canPost() && (postButton.wasClicked() || postBox.wasSubmitted()) && !postBox.getText().empty())
        {
            PostDraft draft;
            draft.kind = PostDraft::TEXT;
            draft.caption = postBox.getText();
            draft.groupId = groupId;
            app.posts.createPost(app.me(), draft);   // the factory makes a TextPost
            if (ErrorState::hasError())
            {
                postBox.setError(ErrorState::getMessage());
                ErrorState::clear();
            }
            else
            {
                postBox.setText("");
                manager.showToast("Posted to " + group->getName());
                changed = true;
            }
        }
        for (std::size_t i = 0; i < postIds.size() && !changed; i++)
        {
            if (removePostButtons[i].isVisible() && removePostButtons[i].wasClicked())
            {
                // Removed at once (no undo here): the action is finished
                // straight away by deleting it.
                DeletePostAction* action = app.posts.deletePost(postIds[i], app.me());
                if (action != nullptr)
                {
                    action->finish();
                    delete action;
                    manager.showToast("Post removed from the group");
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

void StudyGroupScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    Color textMain = Widget::toRaylib(theme.getTextMain());
    Color textMuted = Widget::toRaylib(theme.getTextMuted());
    float x = area.x + Theme::SPACE_L;
    float width = area.width - Theme::SPACE_L * 2.0f;
    AppServices& app = services();

    scroll.beginDraw();

    for (std::size_t i = 0; i < groupChips.size(); i++)
    {
        groupChips[i].draw();
    }
    newGroupButton.draw();
    if (creating)
    {
        newGroupBox.draw();
        createButton.draw();
    }

    Group* group = app.groups.findGroup(groupId);
    if (group == nullptr)
    {
        Icons::draw(Icons::USERS, { x + 11.0f, headerY + 19.0f }, 20.0f, Widget::toRaylib(theme.getTextFaint()));
        Fonts::drawText("You are not in a study group yet.", x + 30.0f, headerY + 10.0f, Theme::FONT_BODY, textMain, true);
        Fonts::drawText("Press \"+ New group\" to start one.", x + 30.0f, headerY + 36.0f, Theme::FONT_BODY, textMuted);
        scroll.endDraw();
        scroll.draw();
        return;
    }

    // Group name, member count and your role.
    // The group name in Inter Bold (shortened with "..." if it is too long).
    std::string groupName = group->getName();
    if (Fonts::measureTitleWidth(groupName, Theme::FONT_TITLE) > width - 120.0f)
    {
        while (!groupName.empty() && Fonts::measureTitleWidth(groupName + "...", Theme::FONT_TITLE) > width - 120.0f)
        {
            groupName.pop_back();
        }
        groupName += "...";
    }
    Fonts::drawTitle(groupName, x, headerY, Theme::FONT_TITLE, textMain);
    leaveButton.draw();
    Fonts::drawText("Private group  -  " + std::to_string(group->countMembers()) + " members", x, headerY + 28.0f,
                    Theme::FONT_META, textMuted);
    std::string roleText = "Your role: " + group->getRoleOf(app.me()).getName();
    Rectangle roleChip = { x, headerY + 52.0f, Fonts::measureWidth(roleText, Theme::FONT_CAPTION, true) + 20.0f, 24.0f };
    Widget::drawRoundedRect(roleChip, 12.0f, Widget::toRaylib(theme.getPrimarySoft()));
    Fonts::drawTextCentred(roleText, roleChip, Theme::FONT_CAPTION, textMuted, true);

    // Members with their roles.
    drawSectionTitle("MEMBERS", x, membersTitleY);
    float rowY = membersTitleY + 24.0f;
    for (std::size_t i = 0; i < memberIds.size(); i++)
    {
        Account* person = app.users.findAccount(memberIds[i]);
        std::string name = app.users.getDisplayName(memberIds[i]);
        Avatar avatar(name);
        if (person != nullptr)
        {
            avatar.setImage(person->getAvatarName());
        }
        avatar.setBounds({ x, rowY + 5.0f, 38.0f, 38.0f });
        avatar.draw();
        Fonts::drawText(Fonts::fitText(name, width - 220.0f, Theme::FONT_BODY, true), x + 50.0f, rowY + 14.0f,
                        Theme::FONT_BODY, textMain, true);
        if (roleButtons[i].isEnabled())
        {
            roleButtons[i].draw();   // a role you may change: a normal chip
        }
        else
        {
            // A role you cannot change: a quiet outlined label with readable
            // muted text (instead of the disabled chip at 40% opacity).
            Rectangle chip = roleButtons[i].getBounds();
            Widget::drawRoundedOutline(chip, chip.height / 2.0f, 1.0f, Widget::toRaylib(theme.getHairline()));
            Fonts::drawTextCentred(roleButtons[i].getText(), chip, Theme::FONT_META, textMuted);
        }
        removeMemberButtons[i].draw();
        rowY += MEMBER_ROW;
    }
    if (group->getRoleOf(app.me()).canRemoveMembers())
    {
        addMemberBox.draw();
        addMemberButton.draw();
    }

    // Group feed (members only).
    drawSectionTitle("GROUP FEED", x, feedTitleY);
    if (group->getRoleOf(app.me()).canPost())
    {
        postBox.draw();
        postButton.draw();
    }
    for (std::size_t i = 0; i < postIds.size(); i++)
    {
        Post* post = app.posts.findPost(postIds[i]);
        if (post == nullptr)
        {
            continue;
        }
        float y = postY[i];
        DynamicArray<std::string> lines = Fonts::wrapText(post->getCaption(), width - POST_TEXT_MARGIN, Theme::FONT_BODY);
        float height = 16.0f + 20.0f + lines.size() * 21.0f + 14.0f;
        UiDraw::card({ x, y, width, height }, static_cast<float>(Theme::RADIUS_CARD));
        std::string author = app.users.getDisplayName(post->getAuthorId());
        Fonts::drawText(author, x + 16.0f, y + 14.0f, Theme::FONT_CAPTION + 1, textMain, true);
        Fonts::drawText(post->getCreatedAt().labelSince(Time::now()),
                        x + 16.0f + Fonts::measureWidth(author, Theme::FONT_CAPTION + 1, true) + 8.0f, y + 14.0f,
                        Theme::FONT_META, textMuted);
        for (std::size_t line = 0; line < lines.size(); line++)
        {
            Fonts::drawText(lines[line], x + 16.0f, y + 36.0f + line * 21.0f, Theme::FONT_BODY, textMain);
        }
        removePostButtons[i].draw();
    }
    if (postIds.empty())
    {
        Icons::draw(Icons::COMMENT, { x + 9.0f, feedTitleY + 88.0f }, 18.0f, Widget::toRaylib(theme.getTextFaint()));
        Fonts::drawText("No posts in this group yet.", x + 26.0f, feedTitleY + 80.0f, Theme::FONT_BODY, textMuted);
    }

    scroll.endDraw();
    scroll.draw();
}
