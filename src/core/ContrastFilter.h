#pragma once

#include "core/Filter.h"

// C4: pushes colours away from the middle grey (up to twice the contrast).
class ContrastFilter : public Filter
{
public:
    explicit ContrastFilter(float strength);
    void operator()(Picture& picture) const override;
    std::string getName() const override;
};
