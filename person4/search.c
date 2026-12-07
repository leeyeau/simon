#include <stdio.h>
#include "search.h"
#include "index.h"

int calculateScore(int frequencies[], int count)
{
    int score = 0;
    for (int i = 0; i < count; i++)
    {
        score += frequencies[i];
    }
    return score;
}

void sortResults(int scores[], int docIDs[], int count)
{
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = 0; j < count - 1 - i; j++)
        {
            if (scores[j] < scores[j + 1] ||
                (scores[j] == scores[j + 1] &&
                 docIDs[j] > docIDs[j + 1]))
            {
                int temp = scores[j];
                scores[j] = scores[j + 1];
                scores[j + 1] = temp;

                temp = docIDs[j];
                docIDs[j] = docIDs[j + 1];
                docIDs[j + 1] = temp;
            }
        }
    }
}

void displayResults(int scores[], int docIDs[], int count, int topN)
{
    if (count <= 0)
    {
        printf("No matching documents found.\n");
        return;
    }

    if (topN <= 0)
    {
        printf("Top N must be greater than 0.\n");
        return;
    }

    if (topN > count)
    {
        topN = count;
    }

    printf("\nTop %d Search Results:\n", topN);

    for (int i = 0; i < topN; i++)
    {
        printf("%d. Doc %d - Score: %d\n",
               i + 1, docIDs[i], scores[i]);
    }
}

int searchDocuments(char words[][32], int termCount,
                    int scores[], int docIDs[], int maxResults)
{
    int resultCount = 0;

    if (termCount <= 0 || termCount > 100 || maxResults <= 0)
    {
        return 0;
    }

    for (int i = 0; i < termCount; i++)
    {
        struct Posting *current = searchIndex(words[i]);

        while (current != NULL)
        {
            int docID = current->docID;
            int found = 0;

            for (int j = 0; j < resultCount; j++)
            {
                if (docIDs[j] == docID)
                {
                    found = 1;
                    break;
                }
            }

            if (!found && resultCount < maxResults)
            {
                int frequencies[100] = {0};

                for (int k = 0; k < termCount; k++)
                {
                    struct Posting *temp = searchIndex(words[k]);

                    while (temp != NULL)
                    {
                        if (temp->docID == docID)
                        {
                            frequencies[k] = temp->frequency;
                            break;
                        }
                        temp = temp->next;
                    }
                }

                scores[resultCount] = calculateScore(frequencies, termCount);
                docIDs[resultCount] = docID;
                resultCount++;
            }
            current = current->next;
        }
    }
    return resultCount;
}
