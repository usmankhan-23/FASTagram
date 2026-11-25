#pragma once

#include <string>

#include "core/Picture.h"

// Filter is the abstract base of the picture filters (feature C4).
//
// FUNCTOR: every filter is a small object that can be CALLED like a
// function, because it has an operator():
//     GrayscaleFilter grey(0.8f);
//     grey(picture);          // runs the filter on the picture
// All filters answer the same call, so the editor holds them as Filter*
// and does not care which one it has.
//
// "strength" goes from 0.0 (no change) to 1.0 (full effect).
class Filter
{
public:
    explicit Filter(float strength);
    virtual ~Filter();

    virtual void operator()(Picture& picture) const = 0;
    virtual std::string getName() const = 0;

    float getStrength() const;

protected:
    // Helper for derived filters: keeps a number inside 0..255.
    static unsigned char clampToByte(float value);

    float strength;
};
