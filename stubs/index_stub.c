/*
 * stubs/index_stub.c - FAKE version of Person 3's index, FOR TESTING ONLY.
 *
 * It does not read the documents. It builds a small hard-coded index for
 * the three test documents, so Person 5 can test the menu and statistics
 * before Person 3's real index.c is ready. Do not hand this in as real work.
 */
#include <stdlib.h>
#include <string.h>

#include "index.h"

Term *addTerm(Term *head, const char *word)
{
    Term *t = malloc(sizeof(Term));

    if (t == NULL) {
        return NULL;
    }
    strncpy(t->word, word, sizeof(t->word) - 1);
    t->word[sizeof(t->word) - 1] = '\0';
    t->postings = NULL;
    t->next = head;                     /* insert at the front */
    return t;
}

void addPosting(Term *t, int docID, int frequency, int docCount)
{
    Posting *p;

    if (docID > docCount) {
        return;                         /* that document was not loaded */
    }
    p = malloc(sizeof(Posting));
    if (p == NULL) {
        return;
    }
    p->docID = docID;
    p->frequency = frequency;
    p->next = t->postings;
    t->postings = p;
}

Term *buildIndex(const DocumentCollection *documents)
{
    Term *head = NULL;
    Term *t;
    int n = (int)documents->count;

    t = addTerm(head, "transport"); if (t == NULL) return head; head = t;
    addPosting(t, 3, 1, n);
    t = addTerm(head, "reduce");    if (t == NULL) return head; head = t;
    addPosting(t, 3, 1, n); addPosting(t, 1, 1, n);
    t = addTerm(head, "wind");      if (t == NULL) return head; head = t;
    addPosting(t, 2, 1, n);
    t = addTerm(head, "solar");     if (t == NULL) return head; head = t;
    addPosting(t, 2, 1, n); addPosting(t, 1, 1, n);
    t = addTerm(head, "energy");    if (t == NULL) return head; head = t;
    addPosting(t, 2, 3, n); addPosting(t, 1, 1, n);
    t = addTerm(head, "renewable"); if (t == NULL) return head; head = t;
    addPosting(t, 2, 1, n); addPosting(t, 1, 1, n);
    return head;
}

void freeIndex(Term *head)
{
    while (head != NULL) {
        Term *nextTerm = head->next;
        Posting *p = head->postings;

        while (p != NULL) {
            Posting *nextPosting = p->next;
            free(p);
            p = nextPosting;
        }
        free(head);
        head = nextTerm;
    }
}
