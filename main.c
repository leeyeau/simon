#include <stdio.h>
#include "search.h"

int main(void)
{
    int frequencies[] = {3, 2};
    int score = calculateScore(frequencies, 2);
    printf("Document Score: %d\n", score);

    int scores[] = {3, 5, 5};
    int docIDs[] = {1, 3, 2};

    sortResults(scores, docIDs, 3);

    for (int i = 0; i < 3; i++)
    {
        printf("Doc %d - Score: %d\n", docIDs[i], scores[i]);
    }

    return 0;
}
