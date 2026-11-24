#pragma once

#include <vector>

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// ChatListScreen - one row per chat with the last message and an unread
// count (feature M1). Opened with the paper-plane icon on Home. The practice
// partner bot (feature M6) appears here like any other account.
//
// Stage 2 reads the chats from SampleContent. In Stage 3 each chat owns its
// messages and computes its own summary line; the ChatManager owns the chats.
class ChatListScreen : public Screen
{
public:
    explicit ChatListScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    ScrollView scroll;
    std::vector<Button> rows;
};
