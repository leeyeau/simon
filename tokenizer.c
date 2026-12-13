#include "tokenizer.h"
#include <ctype.h>
#include <string.h>

void normalizeText(char input[], char output[]) {
    int i = 0;
    while (input[i] != '\0') {
        output[i] = tolower((unsigned char)input[i]);
        i++;
    }
    output[i] = '\0';
}

void removePunctuation(char *str) {
    int i = 0;
    while (str[i] != '\0') {
        if (ispunct((unsigned char)str[i])) {
            str[i] = ' ';
        }
        i++;
    }
}

/* Copies str into copy (at most MAX_TEXT - 1 characters), so the
   original text is never changed by the cleaning steps. */
void copyText(char *str, char *copy) {
    int i = 0;
    while (str[i] != '\0' && i < MAX_TEXT - 1) {
        copy[i] = str[i];
        i++;
    }
    copy[i] = '\0';
}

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

int countTerms(char *str) {
    char copy[MAX_TEXT];
    char *word;
    int count = 0;

    copyText(str, copy);
    normalizeText(copy, copy);
    removePunctuation(copy);

    word = strtok(copy, " \t\n\r");
    while (word != NULL) {
        count++;
        word = strtok(NULL, " \t\n\r");
    }
    return count;
}

int wordFrequency(char *str, char words[][WORD_LEN], int counts[]) {
    char copy[MAX_TEXT];
    char *word;
    int unique = 0;
    int i;

    copyText(str, copy);
    normalizeText(copy, copy);
    removePunctuation(copy);

    word = strtok(copy, " \t\n\r");
    while (word != NULL && unique < MAX_WORDS) {
        int found = -1;

        for (i = 0; i < unique; i++) {
            if (strcmp(words[i], word) == 0) {
                found = i;
                break;
            }
        }

        if (found == -1) {
            strncpy(words[unique], word, WORD_LEN - 1);
            words[unique][WORD_LEN - 1] = '\0';
            counts[unique] = 1;
            unique++;
        } else {
            counts[found]++;
        }

        word = strtok(NULL, " \t\n\r");
    }
    return unique;
}
