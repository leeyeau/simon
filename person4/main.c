#include <stdio.h>
#include "search.h"

int main(void)
{
    int frequencies[] = {3, 2};
    int score = calculateScore(frequencies, 2);
    printf("Document Score: %d\n", score);
    return 0;
}
