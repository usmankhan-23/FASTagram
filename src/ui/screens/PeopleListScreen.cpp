#include "ui/screens/PeopleListScreen.h"

#include "core/Theme.h"
#include "ui/screens/ProfileScreen.h"
#include "core/ErrorState.h"
#include "ui/screens/ScreenManager.h"
#include "ui/widgets/Avatar.h"
#include "ui/widgets/Fonts.h"
#include "ui/widgets/Widget.h"

static const float ROW_HEIGHT = 60.0f;
static const float SEARCH_HEIGHT = 68.0f;

PeopleListScreen::PeopleListScreen(ScreenManager& screenManager, const std::string& listTitle,
                                   const DynamicArray<int>& peopleToShow)
    : Screen(screenManager),
      title(listTitle),
      people(peopleToShow),
      searchBox("Search " + listTitle)
{
    for (std::size_t i = 0; i < people.size(); i++)
    {
        rows.push_back(Button("", Button::TEXT));
        followButtons.push_back(Button("Follow", Button::PRIMARY));
    }
}

std::string PeopleListScreen::getTitle() const
{
    return title;
}

bool PeopleListScreen::matchesSearch(int accountId) const
{
    AppServices& app = services();
    Account* account = app.users.findAccount(accountId);
    if (account == nullptr || !app.visibility.canSeeAccount(app.me(), accountId))
    {
        return false;   // deleted, or blocked (R4)
    }
    return app.search.matchesPerson(*account, searchBox.getText());
}

void PeopleListScreen::update(Rectangle area)
{
    searchBox.setBounds({ area.x + Theme::SPACE_L, area.y + Theme::SPACE_M, area.width - Theme::SPACE_L * 2.0f, 44.0f });
    searchBox.update();

    Rectangle listArea = { area.x, area.y + SEARCH_HEIGHT, area.width, area.height - SEARCH_HEIGHT };
    scroll.setBounds(listArea);
    scroll.update();

    // Layout: one row per person that matches the search.
    AppServices& app = services();
    shown.clear();
    float y = scroll.getContentTop();
    for (std::size_t i = 0; i < people.size(); i++)
    {
        int person = people[i];
        rows[i].setVisible(matchesSearch(person));
        followButtons[i].setVisible(matchesSearch(person) && person != app.me());
        if (!rows[i].isVisible())
        {
            continue;
        }
        shown.push_back(static_cast<int>(i));
        rows[i].setBounds({ area.x + 8.0f, y, area.width - 16.0f, ROW_HEIGHT });

        // The button shows the current state: Follow, Requested or Following.
        if (app.users.isFollowing(app.me(), person))
        {
            followButtons[i].setText("Following");
            followButtons[i].setStyle(Button::SECONDARY);
        }
        else if (app.users.hasRequested(app.me(), person))
        {
            followButtons[i].setText("Requested");
            followButtons[i].setStyle(Button::SECONDARY);
        }
        else
        {
            followButtons[i].setText("Follow");
            followButtons[i].setStyle(Button::PRIMARY);
        }
        followButtons[i].setBounds({ area.x + area.width - Theme::SPACE_L - 104.0f, y + 14.0f, 104.0f, 32.0f });
        y += ROW_HEIGHT;
    }
    scroll.setContentHeight(y - scroll.getContentTop() + Theme::SPACE_L);

    scroll.beginInput();
    for (std::size_t k = 0; k < shown.size(); k++)
    {
        followButtons[shown[k]].update();
        rows[shown[k]].update();
    }
    scroll.endInput();

    for (std::size_t k = 0; k < shown.size(); k++)
    {
        int i = shown[k];
        int person = people[i];
        if (followButtons[i].wasClicked())
        {
            // Feature R2: one call updates both sides and the counts.
            if (app.users.isFollowing(app.me(), person) || app.users.hasRequested(app.me(), person))
            {
                app.users.unfollow(app.me(), person);
            }
            else
            {
                bool following = app.users.follow(app.me(), person);
                if (ErrorState::hasError())
                {
                    manager.showToast(ErrorState::getMessage());
                    ErrorState::clear();
                }
                else if (!following)
                {
                    manager.showToast("Follow request sent.");
                }
            }
        }
        else if (rows[i].wasClicked() && !followButtons[i].isHovered())
        {
            // The Follow button sits on top of the row, so a click on the
            // button must not also count as a click on the row.
            openProfile(person);
        }
    }
}

void PeopleListScreen::draw(Rectangle area) const
{
    const Theme& theme = Theme::current();
    AppServices& app = services();

    scroll.beginDraw();
    for (std::size_t k = 0; k < shown.size(); k++)
    {
        int i = shown[k];
        int person = people[i];
        rows[i].draw();
        Rectangle row = rows[i].getBounds();

        Account* account = app.users.findAccount(person);
        if (account == nullptr)
        {
            continue;
        }
        Avatar avatar(account->getDisplayName());
        avatar.setImage(account->getAvatarName());
        avatar.setBounds({ row.x + 8.0f, row.y + 10.0f, 40.0f, 40.0f });
        avatar.draw();
        Fonts::drawText(account->getDisplayName(), row.x + 60.0f, row.y + 12.0f, Theme::FONT_BODY,
                        Widget::toRaylib(theme.getTextMain()), true);
        Fonts::drawText("@" + account->getUsername() + "  -  " + account->getTypeName(), row.x + 60.0f, row.y + 33.0f,
                        Theme::FONT_META, Widget::toRaylib(theme.getTextMuted()));
        followButtons[i].draw();
    }
    scroll.endDraw();
    scroll.draw();

    searchBox.draw();

    if (shown.empty())
    {
        drawEmptyState({ area.x, area.y + SEARCH_HEIGHT, area.width, area.height - SEARCH_HEIGHT },
                       Icons::USERS, "Nobody here", "No one matches your search.");
    }
}
