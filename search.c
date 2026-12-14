#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "search.h"

#define BM25_K1 1.2
#define BM25_B 0.75

static const char *STOPWORDS[] = {
    "a", "about", "above", "after", "again", "all", "also", "am",
    "an", "and", "any", "are", "as", "at", "be", "because",
    "been", "before", "being", "below", "between", "both", "but", "by",
    "can", "could", "did", "do", "does", "doing", "down", "during",
    "each", "few", "for", "from", "further", "had", "has", "have",
    "having", "he", "her", "here", "hers", "him", "his", "how",
    "i", "if", "in", "into", "is", "it", "its", "itself",
    "just", "may", "me", "might", "more", "most", "must", "my",
    "no", "nor", "not", "now", "of", "off", "on", "once",
    "only", "or", "other", "our", "out", "over", "own", "same",
    "shall", "she", "should", "so", "some", "such", "than", "that",
    "the", "their", "them", "then", "there", "these", "they", "this",
    "those", "through", "to", "too", "under", "until", "up", "upon",
    "very", "was", "we", "were", "what", "when", "where", "which",
    "while", "who", "whom", "why", "will", "with", "would", "you",
    "your",
};

static int compareWords(const void *key, const void *entry)
{
    return strcmp(key, *(const char *const *)entry);
}

static int isStopword(const char *word)
{
    return bsearch(word, STOPWORDS, sizeof STOPWORDS / sizeof STOPWORDS[0],
                   sizeof STOPWORDS[0], compareWords) != NULL;
}

const char *rankingName(RankingMethod method)
{
    switch (method) {
    case RANK_FREQUENCY:
        return "Frequency";
    case RANK_TFIDF:
        return "TF-IDF";
    default:
        return "BM25";
    }
}

static int isRepeatedWord(char words[][WORD_LEN], int position)
{
    for (int i = 0; i < position; i++) {
        if (strcmp(words[i], words[position]) == 0) {
            return 1;
        }
    }
    return 0;
}

int selectQueryWords(char words[][WORD_LEN], int count,
                     int ignoreStopwords, int selected[])
{
    int total = 0;

    for (int i = 0; i < count; i++) {
        if (!isRepeatedWord(words, i)
            && !(ignoreStopwords && isStopword(words[i]))) {
            selected[total++] = i;
        }
    }
    if (total == 0 && ignoreStopwords) {
        return selectQueryWords(words, count, 0, selected);
    }
    return total;
}

double wordScore(RankingMethod method, int frequency, int documentFrequency,
                 const DocumentCollection *docs, int docID)
{
    double documents = (double)docs->count;

    if (method == RANK_FREQUENCY) {
        return frequency;
    }
    if (method == RANK_TFIDF) {
        return frequency * log(documents / documentFrequency);
    }

    double average = (double)docs->total_words / documents;
    double length = (double)docs->items[docID - 1].word_count;
    double rarity = log(1.0 + (documents - documentFrequency + 0.5)
                              / (documentFrequency + 0.5));

    return rarity * frequency * (BM25_K1 + 1.0)
         / (frequency + BM25_K1 * (1.0 - BM25_B + BM25_B * length / average));
}

void addScore(double totals[], int docID, double score)
{
    if (totals[docID] < 0) {
        totals[docID] = 0;
    }
    totals[docID] += score;
}

void sortResults(double scores[], int docIDs[], int count)
{
    for (int i = 0; i < count - 1; i++)
    {
        for (int j = 0; j < count - 1 - i; j++)
        {
            if (scores[j] < scores[j + 1] ||
                (scores[j] == scores[j + 1] &&
                 docIDs[j] > docIDs[j + 1]))
            {
                double swapScore = scores[j];
                scores[j] = scores[j + 1];
                scores[j + 1] = swapScore;

                int temp = docIDs[j];
                docIDs[j] = docIDs[j + 1];
                docIDs[j + 1] = temp;
            }
        }
    }
}

int pickTopResults(const double totals[], int maxDocID,
                   double scores[], int docIDs[], int maxResults)
{
    int count = 0;

    for (int docID = 1; docID <= maxDocID; docID++) {
        if (totals[docID] < 0) {
            continue;
        }
        if (count < maxResults) {
            scores[count] = totals[docID];
            docIDs[count] = docID;
            count++;
            continue;
        }

        int lowest = 0;
        for (int i = 1; i < count; i++) {
            if (scores[i] < scores[lowest] ||
                (scores[i] == scores[lowest] && docIDs[i] > docIDs[lowest])) {
                lowest = i;
            }
        }
        if (totals[docID] > scores[lowest]) {
            scores[lowest] = totals[docID];
            docIDs[lowest] = docID;
        }
    }
    return count;
}

int searchDocuments(const DocumentCollection *docs, RankingMethod method,
                    int ignoreStopwords, LookupFunction lookup,
                    char words[][WORD_LEN], int termCount,
                    double scores[], int docIDs[], int maxResults)
{
    if (termCount <= 0 || termCount > MAX_WORDS || maxResults <= 0) {
        return 0;
    }

    int maxDocID = (int)docs->count;
    double *totals = malloc(((size_t)maxDocID + 1) * sizeof *totals);
    if (totals == NULL) {
        return 0;
    }
    for (int i = 0; i <= maxDocID; i++) {
        totals[i] = -1.0;
    }

    int selected[MAX_WORDS];
    int selectedCount = selectQueryWords(words, termCount, ignoreStopwords, selected);

    for (int i = 0; i < selectedCount; i++) {
        struct Posting *head = lookup(words[selected[i]]);
        int documentFrequency = 0;

        for (struct Posting *p = head; p != NULL; p = p->next) {
            documentFrequency++;
        }
        for (struct Posting *p = head; p != NULL; p = p->next) {
            addScore(totals, p->docID,
                     wordScore(method, p->frequency, documentFrequency,
                               docs, p->docID));
        }
    }

    int count = pickTopResults(totals, maxDocID, scores, docIDs, maxResults);
    free(totals);
    return count;
}
