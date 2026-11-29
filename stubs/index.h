/*
 * stubs/index.h - FOR PERSON 5's TESTING ONLY.
 *
 * The Posting and Term structures are exactly the ones on the task sheet
 * for Person 3. The two functions are what Person 5's menu calls.
 * Send this file to Person 3 so they can confirm the names, or tell you
 * what theirs are called.
 *
 * When Person 3's real index.h is in the main folder, it is used
 * instead of this one automatically.
 */

/* These lines stop this header being read twice in one .c file. */
#ifndef INDEX_H
#define INDEX_H

#include "document.h"

typedef struct Posting {
    int docID;
    int frequency;
    struct Posting *next;
} Posting;

typedef struct Term {
    char word[100];
    Posting *postings;
    struct Term *next;
} Term;

/* Build the inverted index from every document.
 * Returns the first Term of the list, or NULL if it failed. */
Term *buildIndex(const DocumentCollection *documents);

/* Free every Term and Posting. */
void freeIndex(Term *head);

#endif
