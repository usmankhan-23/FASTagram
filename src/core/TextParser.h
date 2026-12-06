#pragma once

#include <string>
#include "core/DynamicArray.h"

// TextParser finds #tags and @names inside a piece of text (feature P6).
//
// It is the ONE parser for the whole program: captions, comments and
// search all use it, so the rules for what counts as a tag are the same
// everywhere.
//
// Rules: a tag starts with '#', a mention with '@'; it continues with
// letters, digits, '_' or '.', and is stored in lowercase without its
// first character. "Hello #FASTLife!" -> tag "fastlife".
//
// All functions are STATIC.
class TextParser
{
public:
    static DynamicArray<std::string> findTags(const std::string& text);
    static DynamicArray<std::string> findMentions(const std::string& text);

    // Lowercase copy of a text (used to compare without caring about case).
    static std::string toLowercase(const std::string& text);

    // True if "text" contains "part", ignoring upper/lower case.
    static bool containsIgnoringCase(const std::string& text, const std::string& part);

    // True for the characters allowed inside a tag, mention or username.
    static bool isNameCharacter(char c);

    // Reads a whole number typed by a person ("2500", " 40 "). Returns false
    // for anything else (letters, a minus sign, more than 9 digits), so no
    // exception can ever be thrown (std::stoi would throw).
    static bool parseWholeNumber(const std::string& text, int& value);

    // The text without spaces and tabs at the start and end.
    static std::string trim(const std::string& text);

private:
    // Shared code of findTags and findMentions; "marker" is '#' or '@'.
    // Each word is returned only once.
    static DynamicArray<std::string> findWordsAfter(const std::string& text, char marker);
};
