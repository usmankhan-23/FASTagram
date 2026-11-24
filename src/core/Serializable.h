#pragma once

#include <istream>
#include <ostream>

// Serializable is the shared interface for every object that is saved to
// and loaded from a binary .dat file (handbook section 5).
//
// OOP concepts:
// - ABSTRACT CLASS: "= 0" makes write() and read() pure virtual functions.
//   Serializable cannot be created on its own; it only describes what
//   every saveable class must be able to do.
// - POLYMORPHISM: a manager can hold many different objects through a
//   Serializable pointer or reference and call write()/read() on each one.
//   The correct derived-class version runs automatically.
// - VIRTUAL DESTRUCTOR: when an object is deleted through a base pointer,
//   the derived class destructor must also run. "virtual" makes sure it does.
//
// Header only: this class has no code of its own, so there is no .cpp file.
//
// Rule from the handbook: the MANAGER writes the one-byte type tag first,
// and then the object's write() writes everything else about itself.
class Serializable
{
public:
    virtual ~Serializable() = default;
    virtual void write(std::ostream& out) const = 0;
    virtual void read(std::istream& in) = 0;
};
