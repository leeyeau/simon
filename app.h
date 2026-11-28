/*
 * app.h - Everything the program knows, kept in ONE structure.
 * Person 5 (User Interface, Statistics & Integration)
 *
 * Instead of many global variables, main() owns one AppState and passes
 * a pointer to it to the menu, statistics and report functions
 * (Lecture 8: structures and pointers to structures).
 */

/* These lines stop this header being read twice in one .c file. */
#ifndef APP_H
#define APP_H

#include "document.h"        /* Person 1: Document, DocumentCollection */

#define DEFAULT_FOLDER   "20_newsgroups"       /* same as Person 1 uses */
#define DEFAULT_LIST     "document_list.txt"
#define DEFAULT_TOP_N    10                    /* results shown per search */

typedef struct {
    DocumentCollection documents;    /* Person 1's loaded documents        */
    int documentsLoaded;             /* 1 after a successful load          */
    int topN;                        /* how many results to show           */
} AppState;

#endif
