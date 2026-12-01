#include "tokenizer.h"
#include <ctype.h>
#include <string.h>

void normalizeText(char input[], char output[]) {
    int i = 0;
    while (input[i] != '\0') {
        output[i] = tolower(input[i]);
        i++;
    }
    output[i] = '\0';
}

void removePunctuation(char *str) {
    int i = 0;
    while (str[i] != '\0') {
        if (ispunct(str[i])) {
            str[i] = ' ';
        }
        i++;
    }
}
