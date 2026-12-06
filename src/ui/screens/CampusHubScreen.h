#pragma once

#include <string>

#include "core/DynamicArray.h"
#include "ui/screens/Screen.h"
#include "ui/widgets/Button.h"
#include "ui/widgets/ScrollView.h"

// CampusHubScreen - one place for every campus feature, opened from the
// campus icon in Home's top bar. Each tile shows a live number from its
// manager (upcoming events, listings for sale, ...) and opens its screen.
class CampusHubScreen : public Screen
{
public:
    explicit CampusHubScreen(ScreenManager& screenManager);

    std::string getTitle() const override;
    void update(Rectangle area) override;
    void draw(Rectangle area) const override;

private:
    enum TileKind { FOR_YOU = 0, EVENTS, MARKET, ROOMS, LOST_FOUND, ANONYMOUS, REELS, BOARD, TILE_COUNT };
    std::string getSubtitle(int tile) const;

    ScrollView scroll;
    Button tiles[TILE_COUNT];
    float introY;
};
