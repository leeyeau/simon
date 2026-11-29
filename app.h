
#ifndef APP_H
#define APP_H

#include "document.h"        
#include "index.h"           

#define DEFAULT_FOLDER   "20_newsgroups"       
#define DEFAULT_LIST     "document_list.txt"
#define DEFAULT_TOP_N    10                    

typedef struct {
    DocumentCollection documents;    /* Person 1's loaded documents        */
    int documentsLoaded;             /* 1 after a successful load          */
    Term *index;                     /* Person 3's index: first Term       */
    int indexBuilt;                  /* 1 after a successful build         */
    int topN;                        /* how many results to show           */
} AppState;

#endif
