#ifndef SEARCH_H
#define SEARCH_H

#include "document.h"
#include "index.h"
#include "tokenizer.h"

typedef struct Posting *(*LookupFunction)(char word[]);

typedef enum {
    RANK_FREQUENCY,
    RANK_TFIDF,
    RANK_BM25
} RankingMethod;

const char *rankingName(RankingMethod method);

int selectQueryWords(char words[][WORD_LEN], int count,
                     int ignoreStopwords, int selected[]);

double wordScore(RankingMethod method, int frequency, int documentFrequency,
                 const DocumentCollection *docs, int docID);

void addScore(double totals[], int docID, double score);

int pickTopResults(const double totals[], int maxDocID,
                   double scores[], int docIDs[], int maxResults);

void sortResults(double scores[], int docIDs[], int count);

int searchDocuments(const DocumentCollection *docs, RankingMethod method,
                    int ignoreStopwords, LookupFunction lookup,
                    char words[][WORD_LEN], int termCount,
                    double scores[], int docIDs[], int maxResults);

#endif // SEARCH_H
