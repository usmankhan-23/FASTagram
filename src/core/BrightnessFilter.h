#pragma once

#include "core/Filter.h"

// C4: makes the picture lighter (up to +100 on every channel at strength 1).
class BrightnessFilter : public Filter
{
public:
    explicit BrightnessFilter(float strength);
    void operator()(Picture& picture) const override;
    std::string getName() const override;
};
