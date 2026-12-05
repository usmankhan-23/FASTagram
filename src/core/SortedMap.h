#pragma once

#include "core/DynamicArray.h"

// SortedMap<K, V> stores values found by a KEY (for example a tag name ->
// the Ids of its posts). It replaces std::map (STL containers are not used
// in this project).
//
// HOW IT WORKS: two DynamicArrays side by side - keys[i] belongs to
// values[i]. The keys are kept in ascending order (compared with <), so
// going through i = 0, 1, 2, ... visits them sorted, exactly like std::map
// did. That keeps files such as tags.txt and config.txt written in the same
// order as before.
//
// Finding a key is a simple search from the front; the program keeps only
// small maps, so this is quick enough and easy to follow.
//
// OWNERSHIP: the map owns its two arrays (and so copies, moves and frees
// them correctly without any extra code). Like DynamicArray, it does not
// own what stored pointers point to.
//
// K needs operator< and operator==; K and V need default constructors.
template <typename K, typename V>
class SortedMap
{
public:
    std::size_t size() const
    {
        return keys.size();
    }

    bool empty() const
    {
        return keys.empty();
    }

    // The place of a key, or -1 if it is not in the map.
    int indexOf(const K& key) const
    {
        for (std::size_t i = 0; i < keys.size(); i++)
        {
            if (keys[i] == key)
            {
                return static_cast<int>(i);
            }
        }
        return -1;
    }

    bool contains(const K& key) const
    {
        return indexOf(key) != -1;
    }

    // The value of a key; a missing key is added first (with an empty
    // value) in its sorted place - the same as std::map's operator[].
    V& operator[](const K& key)
    {
        int found = indexOf(key);
        if (found != -1)
        {
            return values[static_cast<std::size_t>(found)];
        }
        std::size_t place = 0;
        while (place < keys.size() && keys[place] < key)
        {
            place++;
        }
        keys.insert(keys.begin() + place, key);
        values.insert(values.begin() + place, V());
        return values[place];
    }

    // Entry i in key order (i must be < size()).
    const K& keyAt(std::size_t index) const
    {
        return keys[index];
    }

    V& valueAt(std::size_t index)
    {
        return values[index];
    }

    const V& valueAt(std::size_t index) const
    {
        return values[index];
    }

    void removeAt(std::size_t index)
    {
        keys.erase(keys.begin() + index);
        values.erase(values.begin() + index);
    }

    // Removes a key and its value (nothing happens if it is missing).
    void remove(const K& key)
    {
        int found = indexOf(key);
        if (found != -1)
        {
            removeAt(static_cast<std::size_t>(found));
        }
    }

    void clear()
    {
        keys.clear();
        values.clear();
    }

private:
    DynamicArray<K> keys;     // ascending order
    DynamicArray<V> values;   // values[i] belongs to keys[i]
};
