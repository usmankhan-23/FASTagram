#include "core/PictureEditor.h"

PictureEditor::PictureEditor()
    : cropZoom(1.0f),
      cropOffsetX(0.0f),
      cropOffsetY(0.0f)
{
}

PictureEditor::~PictureEditor()
{
    clearFilters();
}

void PictureEditor::setPicture(const Picture& picture)
{
    original = picture;   // copy assignment = deep copy
    cropZoom = 1.0f;
    cropOffsetX = 0.0f;
    cropOffsetY = 0.0f;
}

bool PictureEditor::hasPicture() const
{
    return !original.isEmpty();
}

const Picture& PictureEditor::getOriginal() const
{
    return original;
}

PictureEditor& PictureEditor::setCrop(float zoom, float offsetX, float offsetY)
{
    cropZoom = zoom;
    cropOffsetX = offsetX;
    cropOffsetY = offsetY;
    return *this;   // "this" points to this editor; *this is the editor itself
}

PictureEditor& PictureEditor::addFilter(Filter* filter)
{
    filters.push_back(filter);
    return *this;
}

PictureEditor& PictureEditor::clearFilters()
{
    for (std::size_t i = 0; i < filters.size(); i++)
    {
        delete filters[i];
    }
    filters.clear();
    return *this;
}

int PictureEditor::countFilters() const
{
    return static_cast<int>(filters.size());
}

const Filter* PictureEditor::getFilter(int index) const
{
    if (index < 0 || index >= countFilters())
    {
        return nullptr;
    }
    return filters[index];
}

Picture PictureEditor::makeResult() const
{
    // The crop makes a NEW picture, so "original" is never changed.
    Picture result = original.cropSquare(cropZoom, cropOffsetX, cropOffsetY);
    for (std::size_t i = 0; i < filters.size(); i++)
    {
        // Calling the functor: the same call for every kind of filter.
        (*filters[i])(result);
    }
    return result;
}

void PictureEditor::reset()
{
    original = Picture();
    clearFilters();
    cropZoom = 1.0f;
    cropOffsetX = 0.0f;
    cropOffsetY = 0.0f;
}
