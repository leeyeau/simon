#include <stdio.h>
#include "index.h"

int main(void)
{
    char words[5][20] = {"finley", "wan", "finley", "wan", "finley"};
    int docIDs[5] = {1, 1, 2, 3, 1};
    int i;

    for (i = 0; i < 5; i++)
    {
        if (addWord(words[i], docIDs[i]) == 0)
        {
            printf("Failed to add word.\n");
            freeIndex();
            return 1;
        }
    }

    printf("Search: finley\n");
    displayPostings(searchIndex(words[0]));

    printf("\nSearch: wan\n");
    displayPostings(searchIndex(words[1]));

    freeIndex();
    return 0;
}
