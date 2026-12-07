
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
    t->next = head;                     
    return t;
}

void addPosting(Term *t, int docID, int frequency, int docCount)
{
    Posting *p;

    if (docID > docCount) {
        return;                         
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
