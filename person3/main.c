#include <stdio.h>
#include "index.h"
#include "index.c"

int main(void)
{
    char word[] = "finley";

    if (addWord(word, 1) == 0)
    {
        printf("Failed to add word.\n");
        return 1;
    }

    printf("Added finley to Doc 1.\n");
    return 0;
}
