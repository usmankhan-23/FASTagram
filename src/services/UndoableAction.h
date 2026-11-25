#pragma once

#include <string>

// UndoableAction is an action that can be TAKEN BACK (feature I7).
//
// Instead of erasing something at once, the program creates an action
// object. For a few seconds the user may call undo(); otherwise finish()
// makes the action final. The action itself knows how to undo itself, so
// the screen showing the "Undo" toast does not need to know any details.
//
// ABSTRACT BASE CLASS: DeletePostAction is the kind used in this project.
class UndoableAction
{
public:
    virtual ~UndoableAction() = default;

    virtual std::string getDescription() const = 0;   // e.g. "Post deleted"
    virtual void undo() = 0;                           // take the action back
    virtual void finish() = 0;                         // make it final
};
