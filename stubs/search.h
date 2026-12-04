/*
 * stubs/search.h - FOR PERSON 5's TESTING ONLY.
 *
 * This is what Person 5's menu needs from Person 4's search. Send this
 * file to Person 4 so they can confirm the names, or tell you what theirs
 * are called. When Person 4's real search.h is in the main folder, it is
 * used instead of this one automatically.
 */

/* These lines stop this header being read twice in one .c file. */
#ifndef SEARCH_H
#define SEARCH_H

#include "index.h"

#define MAX_RESULTS 100      /* most results one search returns */

/* One ranked result (Lecture 8: an array of these holds a search). */
typedef struct {
    int docID;
    int score;               /* sum of the query words' frequencies */
} SearchResult;

/* Search the index for query (Person 2's tokenizer cleans it up).
 * Fills results[] sorted by score, highest first (ties: lower docID first).
 * Returns how many results were stored (0 = no match), or -1 on error. */
int searchDocuments(Term *index, const char *query,
                    SearchResult results[], int maxResults);

#endif
