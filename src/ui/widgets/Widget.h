#pragma once

#include <string>
#include "core/DynamicArray.h"

#include "raylib.h"
#include "core/ThemeColour.h"

// Widget is the base class of every control (Button, TextBox, Toggle, ...).
//
// OOP concepts:
// - ABSTRACT CLASS: draw() is pure virtual ("= 0"), so a plain Widget can
//   never be created - only real controls that know how to draw themselves.
// - INHERITANCE: every control gets the shared behaviour below for free:
//   a position and size, enabled/visible flags, hover and click detection,
//   the mouse cursor (hand / text cursor) and tooltips (feature T2).
// - POLYMORPHISM: update(), draw(), hitTest() and getHoverCursor() are
//   virtual, so each control can change them for its own needs.
// - VIRTUAL DESTRUCTOR: needed whenever objects may be deleted through a
//   Widget pointer.
//
// How a screen uses a widget, every frame:
//   1. setBounds(...)  - where it is this frame
//   2. update()        - reads the mouse/keyboard
//   3. draw()          - draws it with the current theme colours
//   4. ask questions such as wasClicked()
class Widget
{
public:
    Widget();
    virtual ~Widget();

    void setBounds(Rectangle newBounds);
    Rectangle getBounds() const;

    void setEnabled(bool isEnabled);
    bool isEnabled() const;

    void setVisible(bool isVisible);
    bool isVisible() const;

    // Text shown in a small box when the mouse rests on the widget.
    void setTooltip(const std::string& text);

    // Reads the mouse: updates hovered / pressed / clicked.
    // Derived classes call Widget::update() first and then add their own work.
    virtual void update();

    virtual void draw() const = 0;

    // True if a point (usually the mouse) is over this widget.
    virtual bool hitTest(Vector2 point) const;

    bool isHovered() const;
    bool isPressed() const;     // mouse button is being held down on it
    bool wasClicked() const;    // pressed AND released on it during this frame

    // ----- Shared static helpers (used by widgets and screens) -----

    // Converts our Core colour into a raylib Color for drawing.
    static Color toRaylib(const ThemeColour& colour);

    // Same, but with the opacity multiplied by "opacity" (0.0 to 1.0).
    static Color toRaylib(const ThemeColour& colour, float opacity);

    // Rounded rectangle whose corner radius is given in pixels
    // (raylib itself wants a 0..1 "roundness" value, worked out here).
    static void drawRoundedRect(Rectangle area, float radius, Color colour);
    static void drawRoundedOutline(Rectangle area, float radius, float thickness, Color colour);

    // Call once at the start of every frame, before any widget is updated.
    static void beginFrame();

    // Call once at the end of every frame, after everything else is drawn:
    // draws the tooltip on top and applies the mouse cursor.
    static void endFrame();

    // While an input clip is set, widgets only react to the mouse inside it.
    // ScrollView uses this so hidden (scrolled-away) widgets cannot be clicked.
    static void setInputClip(Rectangle area);
    static void clearInputClip();

    // Layout overlay (feature T3, F1 key): when switched on, endFrame() draws
    // the outline of every widget that was updated this frame.
    static void setLayoutOverlay(bool showOverlay);
    static bool isLayoutOverlayOn();

protected:
    // The mouse cursor shown while hovering. Buttons show a hand; TextBox
    // changes this to the text cursor (I-beam).
    virtual int getHoverCursor() const;

    // Lets a widget ask for a cursor for a part of itself that is not a
    // separate widget (for example a #tag link inside a caption).
    static void requestCursor(int cursor);

    Rectangle bounds;
    bool enabled;
    bool visible;
    bool hovered;
    bool pressed;
    bool clicked;
    std::string tooltip;
    float hoverSeconds;     // how long the mouse has rested on the widget

private:
    // Shared by all widgets: one cursor and one tooltip per frame.
    static int wantedCursor;
    static int currentCursor;
    static std::string tooltipText;
    static Vector2 tooltipPosition;
    static bool clipActive;
    static Rectangle clipArea;
    static bool layoutOverlayOn;
    static DynamicArray<Rectangle> frameWidgetBounds;   // collected for the overlay
};
