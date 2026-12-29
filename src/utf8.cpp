#include "utf8.h"

// Quantos bytes a letra ocupa, pelo primeiro deles. Zero se ele não puder ser o
// primeiro.
static size_t LetterSize(unsigned char first)
{
    if (first < 0x80)
    {
        return 1; // ASCII
    }
    if (first >= 0xC2 && first < 0xE0)
    {
        return 2;
    }
    if (first >= 0xE0 && first < 0xF0)
    {
        return 3;
    }
    if (first >= 0xF0 && first < 0xF5)
    {
        return 4;
    }
    return 0;
}

std::vector<uint32_t> DecodeUtf8(const std::string& text)
{
    std::vector<uint32_t> letters;
    letters.reserve(text.size());
    for (size_t i = 0; i < text.size(); )
    {
        const unsigned char first = text[i];
        const size_t size = LetterSize(first);
        bool valid = size > 0 && i + size <= text.size();

        // O primeiro byte guarda o começo do código, e cada um dos outros, da
        // forma 10xxxxxx, mais seis bits
        uint32_t letter = size <= 1 ? first : first & (0x7F >> size);
        for (size_t k = 1; valid && k < size; ++k)
        {
            const unsigned char next = text[i + k];
            valid = (next & 0xC0) == 0x80;
            letter = (letter << 6) | (next & 0x3F);
        }

        letters.push_back(valid ? letter : INVALID_LETTER);
        i += valid ? size : 1;
    }
    return letters;
}
