#include <stdio.h>
#include "index.h"

int main(void)
{
    char word[] = "finley";

    if (addWord(word, 1) == 0)
    {
        printf("Failed to add word.\n");
        freeIndex();
        return 1;
    }

    printf("Added finley to Doc 1.\n");
    displayPostings(searchIndex(word));
    freeIndex();
    return 0;
}
