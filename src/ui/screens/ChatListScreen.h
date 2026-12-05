#pragma once

#include "core/DynamicArray.h"

#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// ChatListScreen - one row per chat with the last message and an unread
// count (feature M1). Opened with the paper-plane icon on Home. The practice
// partner bot (feature M6) appears here like any other account.
//
// The ChatManager owns the chats. Each Chat owns its messages and computes
// its own summary line and unread count, so every row is drawn from the
// chat object instead of being put together by this screen. Chats with
// blocked people are left out (R4). Start a new chat with "Message" on a
// profile.
class ChatListScreen : public Screen
{
public:
    explicit ChatListScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void onShow() override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    void refresh();

    ScrollView scroll;
    DynamicArray<int> chatIds;
    DynamicArray<Button> rows;
};
