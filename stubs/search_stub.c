/*
 * stubs/search_stub.c - FAKE version of Person 4's search, FOR TESTING ONLY.
 *
 * It finds the first index word that appears in the query and returns that
 * word's documents as the results. Enough to test the results table,
 * "no match", View Document #rank and Save Report. Do not hand this in.
 */
#include <string.h>

#include "search.h"

int searchDocuments(Term *index, const char *query,
                    SearchResult results[], int maxResults)
{
    Term *t;
    Posting *p;
    SearchResult r;
    int count = 0;
    int i, j;

    if (index == NULL || query == NULL) {
        return -1;
    }
    for (t = index; t != NULL; t = t->next) {
        if (strstr(query, t->word) != NULL) {
            for (p = t->postings; p != NULL && count < maxResults; p = p->next) {
                results[count].docID = p->docID;
                results[count].score = p->frequency;
                count++;
            }
            break;
        }
    }

    /* Sort: highest score first, ties by lower docID (simple insertion). */
    for (i = 1; i < count; i++) {
        r = results[i];
        j = i;
        while (j > 0 && (results[j - 1].score < r.score ||
               (results[j - 1].score == r.score && results[j - 1].docID > r.docID))) {
            results[j] = results[j - 1];
            j--;
        }
        results[j] = r;
    }
    return count;                       /* 0 = no query word is in the index */
}
