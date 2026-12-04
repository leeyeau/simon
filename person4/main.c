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

    displayResults(scores, docIDs, 3, 2);

    return 0;
}
