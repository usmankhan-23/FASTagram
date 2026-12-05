#include "core/TextParser.h"

DynamicArray<std::string> TextParser::findTags(const std::string& text)
{
    return findWordsAfter(text, '#');
}

DynamicArray<std::string> TextParser::findMentions(const std::string& text)
{
    return findWordsAfter(text, '@');
}

std::string TextParser::toLowercase(const std::string& text)
{
    std::string result = text;
    for (std::size_t i = 0; i < result.size(); i++)
    {
        if (result[i] >= 'A' && result[i] <= 'Z')
        {
            result[i] = static_cast<char>(result[i] - 'A' + 'a');
        }
    }
    return result;
}

bool TextParser::containsIgnoringCase(const std::string& text, const std::string& part)
{
    return toLowercase(text).find(toLowercase(part)) != std::string::npos;
}

bool TextParser::isNameCharacter(char c)
{
    bool letter = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
    bool digit = c >= '0' && c <= '9';
    return letter || digit || c == '_' || c == '.';
}

DynamicArray<std::string> TextParser::findWordsAfter(const std::string& text, char marker)
{
    DynamicArray<std::string> words;
    std::size_t i = 0;
    while (i < text.size())
    {
        if (text[i] != marker)
        {
            i++;
            continue;
        }

        // Collect the name characters after the marker.
        std::size_t start = i + 1;
        std::size_t end = start;
        while (end < text.size() && isNameCharacter(text[end]))
        {
            end++;
        }

        // A name may not end with '.', so "#fast." gives "fast".
        while (end > start && text[end - 1] == '.')
        {
            end--;
        }

        if (end > start)
        {
            std::string word = toLowercase(text.substr(start, end - start));

            // Add it only if it is not in the list yet.
            bool alreadyFound = false;
            for (std::size_t w = 0; w < words.size(); w++)
            {
                if (words[w] == word)
                {
                    alreadyFound = true;
                }
            }
            if (!alreadyFound)
            {
                words.push_back(word);
            }
        }
        i = end + 1;
    }
    return words;
}
