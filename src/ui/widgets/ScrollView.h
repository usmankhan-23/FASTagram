#pragma once

#include "ui/widgets/Widget.h"

// ScrollView is a window into content that is taller than the space on screen
// (a feed, a comment list, a settings page...).
//
// The ScrollView does not own the content. It only:
//   - remembers how far down the user has scrolled (the "offset"),
//   - reacts to the mouse wheel (smoothly) and to dragging its scrollbar,
//   - hides anything drawn outside its area (raylib "scissor mode"),
//   - stops hidden content from being clicked.
//
// How a screen uses it each frame:
//   scroll.setBounds(area);
//   scroll.setContentHeight(totalHeightOfContent);
//   scroll.update();
//   float top = scroll.getContentTop();   // place content starting here
//
//   scroll.beginInput();   ...update the widgets inside...   scroll.endInput();
//   scroll.beginDraw();    ...draw the content...             scroll.endDraw();
//   scroll.draw();         // the scrollbar, drawn last
class ScrollView : public Widget
{
public:
    ScrollView();

    void setContentHeight(float height);

    // Where the content's top edge is on screen right now
    // (moves up as the user scrolls down).
    float getContentTop() const;

    float getOffset() const;
    void scrollToTop();
    void scrollToBottom();   // e.g. to show the newest chat message

    void beginInput() const;
    void endInput() const;
    void beginDraw() const;
    void endDraw() const;

    void update() override;
    void draw() const override;   // draws only the scrollbar

protected:
    // Scrolling areas keep the normal arrow cursor.
    int getHoverCursor() const override;

private:
    float getMaxOffset() const;
    Rectangle getThumbRect() const;   // the draggable part of the scrollbar
    void limitOffset();               // keeps offset between 0 and the maximum

    float contentHeight;
    float offset;          // where the content is drawn now
    float targetOffset;    // where the wheel wants it to be (offset glides there)
    bool draggingThumb;
    float dragStartMouseY;
    float dragStartOffset;
};
