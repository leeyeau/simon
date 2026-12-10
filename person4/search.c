#include <stdio.h>
#include "search.h"
#include "index.h"
#include <string.h>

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

int searchDocuments(char words[][WORD_LEN],
                    int termCount,
                    int scores[],
                    int docIDs[],
                    int maxResults)
{
    int resultCount = 0;

    if (termCount <= 0 || termCount > MAX_WORDS || maxResults <= 0)
    {
        return 0;
    }

    for (int i = 0; i < termCount; i++)
    {
        int repeated = 0;

        for (int k = 0; k < i; k++)
        {
            if (strcmp(words[i], words[k]) == 0)
            {
                repeated = 1;
                break;
            }
        }

        if (repeated)
        {
            continue;
        }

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

            if (!found)
            {
                int frequencies[MAX_WORDS] = {0};

                for (int k = 0; k < termCount; k++)
                {
                    int duplicate = 0;

                    for (int p = 0; p < k; p++)
                    {
                        if (strcmp(words[k], words[p]) == 0)
                        {
                            duplicate = 1;
                            break;
                        }
                    }

                    if (duplicate)
                    {
                        continue;
                    }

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

                int score = calculateScore(frequencies, termCount);

                if (resultCount < maxResults)
                {
                    scores[resultCount] = score;
                    docIDs[resultCount] = docID;
                    resultCount++;
                }
                else
                {
                    int lowest = 0;

                    for (int j = 1; j < resultCount; j++)
                    {
                        if (scores[j] < scores[lowest] ||
                            (scores[j] == scores[lowest] &&
                             docIDs[j] > docIDs[lowest]))
                        {
                            lowest = j;
                        }
                    }

                    if (score > scores[lowest] ||
                        (score == scores[lowest] &&
                         docID < docIDs[lowest]))
                    {
                        scores[lowest] = score;
                        docIDs[lowest] = docID;
                    }
                }
            }

            current = current->next;
        }
    }

    return resultCount;
}
