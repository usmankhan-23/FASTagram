#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "ui/widgets/Widget.h"

// LinkText draws a piece of text that wraps onto several lines, with every
// #tag and @name drawn as a clickable link (feature P6). It is used for
// comments (captions use the same rule inside PostCard).
//
// Which words are links is decided by the same rule as the one TextParser:
// a word starting with '#' or '@'.
//
// Usage each frame:
//   float height = text.layout(x, y, width);   // returns the height used
//   text.update();
//   if (!text.getClickedLink().empty()) { ... open it ... }
//   text.draw();
class LinkText : public Widget
{
public:
    LinkText();
    LinkText(const std::string& text, int fontSize);

    void setText(const std::string& newText);
    float layout(float x, float y, float width);

    void update() override;
    void draw() const override;

    std::string getClickedLink() const;   // "#tag" / "@name", or "" if none

protected:
    int getHoverCursor() const override;

private:
    static bool isLinkWord(const std::string& word);

    std::string text;
    int fontSize;
    DynamicArray<std::string> words;
    DynamicArray<Rectangle> wordAreas;
    std::string clickedLink;
};
