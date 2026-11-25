#pragma once

#include "core/Filter.h"

// C4: softens the picture by averaging each pixel with its neighbours.
// The strength sets how far it looks (radius 1 to 4 pixels).
class BlurFilter : public Filter
{
public:
    explicit BlurFilter(float strength);
    void operator()(Picture& picture) const override;
    std::string getName() const override;
};
