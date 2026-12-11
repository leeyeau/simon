
#ifndef APP_H
#define APP_H

#include "document.h"        
#include "index.h"           
#include "search.h"         

#define DEFAULT_FOLDER   "20_newsgroups"       
#define DEFAULT_LIST     "document_list.txt"
#define DEFAULT_TOP_N    10                    
#define MAX_QUERY_LEN    256
#define MAX_RESULTS      100

typedef struct {
    int docID;
    int score;
} SearchResult;

typedef struct {
    DocumentCollection documents;    //loaded documents     
    int documentsLoaded;                    
    int indexBuilt;                 
    SearchResult results[MAX_RESULTS];   
    int resultCount;
    char lastQuery[MAX_QUERY_LEN];
    int topN;                       
} AppState;

#endif
