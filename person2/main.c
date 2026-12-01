#include <stdio.h>
#include "tokenizer.h"

int main(void) {
    char text[] = "Renewable Energy is IMPORTANT!";
    char clean[MAX_TEXT];

    printf("Original text: %s\n", text);

    normalizeText(text, clean);
    printf("Lowercase text: %s\n", clean);

    removePunctuation(clean);
    printf("Without punctuation: %s\n", clean);

    return 0;
}
