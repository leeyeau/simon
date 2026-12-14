#include "tokenizer.h"
#include <ctype.h>
#include <stddef.h>

static int isSeparator(unsigned char ch)
{
    return isspace(ch) || ispunct(ch);
}

int nextTextWord(const char **text, char word[WORD_LEN])
{
    const char *current = *text;
    size_t length = 0;

    while (isSeparator((unsigned char)*current)) {
        current++;
    }

    while (*current != '\0' && !isSeparator((unsigned char)*current)) {
        if (length < WORD_LEN - 1) {
            word[length++] = (char)tolower((unsigned char)*current);
        }
        current++;
    }

    word[length] = '\0';
    *text = current;
    return length > 0;
}

int tokenizeText(char *str, char words[][WORD_LEN])
{
    const char *current = str;
    int count = 0;

    while (count < MAX_WORDS && nextTextWord(&current, words[count])) {
        count++;
    }

    return count;
}
