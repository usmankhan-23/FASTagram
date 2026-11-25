#pragma once

#include "core/Filter.h"

// C4: removes colour. At strength 1 the picture is fully grey.
class GrayscaleFilter : public Filter
{
public:
    explicit GrayscaleFilter(float strength);
    void operator()(Picture& picture) const override;
    std::string getName() const override;
};
