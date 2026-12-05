#pragma once

#include "core/DynamicArray.h"

#include "core/Filter.h"
#include "core/Picture.h"

// PictureEditor works on ONE picture at a time (features C3 and C4).
//
// It keeps the ORIGINAL picture untouched and makes the result from a copy:
//   1. crop a square from a copy of the original (C3)
//   2. run every chosen filter on it, in order (C4 - filters can be stacked)
//
// "this" AND METHOD CHAINING: setCrop() and addFilter() return *this (a
// reference to the editor itself), so calls can be chained:
//     editor.setCrop(1.5f, 0, 0).addFilter(new GrayscaleFilter(1)).addFilter(new BlurFilter(0.3f));
//
// OWNERSHIP: the editor owns the Filter objects given to addFilter() (made
// with "new") and deletes them in clearFilters() and in its destructor.
// Copying an editor is not allowed (two editors would delete the same filters).
class PictureEditor
{
public:
    PictureEditor();
    ~PictureEditor();

    PictureEditor(const PictureEditor&) = delete;
    PictureEditor& operator=(const PictureEditor&) = delete;

    // Starts editing a new picture (a deep copy is kept as the original).
    void setPicture(const Picture& picture);
    bool hasPicture() const;
    const Picture& getOriginal() const;

    PictureEditor& setCrop(float zoom, float offsetX, float offsetY);
    PictureEditor& addFilter(Filter* filter);   // takes ownership
    PictureEditor& clearFilters();

    int countFilters() const;
    const Filter* getFilter(int index) const;

    // The finished picture: crop + all filters (the original is not changed).
    Picture makeResult() const;

    // Forgets the picture and the filters (Cancel).
    void reset();

private:
    Picture original;
    float cropZoom;
    float cropOffsetX;
    float cropOffsetY;
    DynamicArray<Filter*> filters;
};
