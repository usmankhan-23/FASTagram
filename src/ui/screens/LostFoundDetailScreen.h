#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"
#include "ui/widgets/TextBox.h"

// LostFoundDetailScreen - one lost or found item:
//   - everyone: the facts, "Message" the poster, the comments (opens the
//     post), and POSSIBLE MATCHES (items of the other kind scored by the
//     LostFoundManager - same category, shared words, place, colour, date);
//   - other people, while the item is open: make a claim with a message
//     ("This is mine" / "I found it"), or withdraw your waiting claim;
//   - the poster: the private detail, and every claim with Accept / Reject.
//     Accepting resolves the item (a defined step) and turns the others down.
class LostFoundDetailScreen : public Screen
{
public:
    LostFoundDetailScreen(ScreenManager& screenManager, int postId);

    std::string getTitle() const override;
    void onConfirmResult(int requestId, bool confirmed) override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();
    bool isPoster() const;
    bool showProblem();

    int postId;
    ScrollView scroll;
    Button messageButton;
    Button commentsButton;

    // Claiming (other people)
    int myPendingClaimId;   // -1 = none
    TextBox claimBox;
    Button claimButton;
    Button withdrawButton;

    // Poster: claims (entry i belongs together)
    DynamicArray<int> claimIds;
    DynamicArray<Button> acceptButtons;
    DynamicArray<Button> rejectButtons;
    int acceptingClaimId;   // waiting for the confirm dialog

    // Matches
    DynamicArray<int> matchIds;
    DynamicArray<int> matchScores;
    DynamicArray<Button> matchRows;

    float claimAreaY;
    float claimsTitleY;
    float matchesTitleY;
};
