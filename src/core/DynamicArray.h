#pragma once

#include <cstddef>

// DynamicArray<T> is our own growable array: a list of values of type T
// that gets bigger when more values are added. It replaces std::vector
// (STL containers are not used in this project).
//
// HOW IT WORKS: "items" points to an array made with new[]. "count" says how
// many places are in use and "capacity" how many exist. When the array is
// full, push_back() makes a new array twice as big, copies the values over
// and deletes the old one (delete[]).
//
// OWNERSHIP: the array owns its "items" buffer and deletes it in the
// destructor. It does NOT own what pointers stored in it point to: a
// DynamicArray<Post*> only holds the addresses; whoever created the posts
// (for example the PostManager) still deletes them.
//
// RULE OF FIVE: because it owns a buffer, copying must copy the values into
// a NEW buffer (a deep copy), otherwise two arrays would delete the same
// memory. The move constructor and move assignment simply take over the
// buffer of a temporary array (for example one returned from a function),
// which saves copying it.
//
// The member names (push_back, size, empty, erase, ...) are the ones the
// rest of the program already uses, so the code around it reads the same.
// T must have a default constructor and an assignment operator.
//
// It is a TEMPLATE (one class written once for every element type) and,
// like every template, it is written completely in this header.
template <typename T>
class DynamicArray
{
public:
    DynamicArray()
        : items(nullptr), count(0), capacity(0)
    {
    }

    // Copy constructor: a deep copy with its own buffer.
    DynamicArray(const DynamicArray& other)
        : items(nullptr), count(0), capacity(0)
    {
        copyFrom(other);
    }

    // Copy assignment: free our buffer, then deep-copy the other array.
    DynamicArray& operator=(const DynamicArray& other)
    {
        if (this != &other)   // a = a must not delete its own values first
        {
            release();
            copyFrom(other);
        }
        return *this;
    }

    // Move constructor: take over the buffer of a temporary array.
    DynamicArray(DynamicArray&& other)
        : items(other.items), count(other.count), capacity(other.capacity)
    {
        other.items = nullptr;
        other.count = 0;
        other.capacity = 0;
    }

    // Move assignment: free our buffer, then take over the other one.
    DynamicArray& operator=(DynamicArray&& other)
    {
        if (this != &other)
        {
            release();
            items = other.items;
            count = other.count;
            capacity = other.capacity;
            other.items = nullptr;
            other.count = 0;
            other.capacity = 0;
        }
        return *this;
    }

    ~DynamicArray()
    {
        release();
    }

    std::size_t size() const
    {
        return count;
    }

    bool empty() const
    {
        return count == 0;
    }

    // Adds a value at the end (the array grows when it is full).
    void push_back(const T& value)
    {
        // Copy first: "value" may be one of our own items, and growing
        // deletes the old buffer.
        T copy = value;
        if (count == capacity)
        {
            grow();
        }
        items[count] = copy;
        count++;
    }

    // Removes the last value (the array must not be empty).
    void pop_back()
    {
        count--;
        items[count] = T();   // the removed place goes back to an empty value
    }

    // Removes every value and frees the buffer.
    void clear()
    {
        release();
    }

    // Element access, like an ordinary array: values[i]. i must be < size().
    T& operator[](std::size_t index)
    {
        return items[index];
    }

    const T& operator[](std::size_t index) const
    {
        return items[index];
    }

    // The last value (the array must not be empty).
    T& back()
    {
        return items[count - 1];
    }

    const T& back() const
    {
        return items[count - 1];
    }

    // Pointers to the first value and just past the last one. They let a
    // range-based for loop walk the array, and "begin() + i" names place i
    // for erase() and insert().
    T* begin()
    {
        return items;
    }

    T* end()
    {
        return items + count;
    }

    const T* begin() const
    {
        return items;
    }

    const T* end() const
    {
        return items + count;
    }

    // The buffer itself, for functions that want a plain array.
    T* data()
    {
        return items;
    }

    const T* data() const
    {
        return items;
    }

    // Removes the value at "position" (from begin() + i); the values after it
    // move one place forward. Returns the place that now holds the next value.
    T* erase(T* position)
    {
        std::size_t index = static_cast<std::size_t>(position - items);
        for (std::size_t i = index; i + 1 < count; i++)
        {
            items[i] = items[i + 1];
        }
        count--;
        items[count] = T();
        return items + index;
    }

    // Puts a value in front of "position" (from begin() + i); the values from
    // there on move one place back.
    T* insert(T* position, const T& value)
    {
        std::size_t index = static_cast<std::size_t>(position - items);
        T copy = value;
        if (count == capacity)
        {
            grow();   // "position" pointed into the old buffer: use the index
        }
        for (std::size_t i = count; i > index; i--)
        {
            items[i] = items[i - 1];
        }
        items[index] = copy;
        count++;
        return items + index;
    }

    // Makes the array exactly newSize long: extra values are removed, new
    // places get an empty value.
    void resize(std::size_t newSize)
    {
        while (count > newSize)
        {
            pop_back();
        }
        while (count < newSize)
        {
            push_back(T());
        }
    }

private:
    // A new buffer twice as big (at least 4 places); the values are copied over.
    void grow()
    {
        std::size_t newCapacity = capacity * 2;
        if (newCapacity < 4)
        {
            newCapacity = 4;
        }
        T* bigger = new T[newCapacity];
        for (std::size_t i = 0; i < count; i++)
        {
            bigger[i] = items[i];
        }
        delete[] items;
        items = bigger;
        capacity = newCapacity;
    }

    // Deep copy of another array into this (empty) one.
    void copyFrom(const DynamicArray& other)
    {
        if (other.count == 0)
        {
            return;
        }
        items = new T[other.count];
        capacity = other.count;
        for (std::size_t i = 0; i < other.count; i++)
        {
            items[i] = other.items[i];
        }
        count = other.count;
    }

    void release()
    {
        delete[] items;   // deleting nullptr is allowed and does nothing
        items = nullptr;
        count = 0;
        capacity = 0;
    }

    T* items;               // OWNED buffer made with new[]
    std::size_t count;      // places in use
    std::size_t capacity;   // places in the buffer
};
