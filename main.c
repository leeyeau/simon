#include <stdio.h>
#include "document.h"

int main(void)
{
    DocumentCollection documents;

    printf("Welcome to Simon!\n");
    printf("Loading documents...\n\n");
    
    if (!loadDocuments("20_newsgroups",
                   "document_list.txt",
                   &documents)) {
        printf("Document loading failed.\n");
        return 1;
    }

    printf("Total documents loaded: %zu\n",
           documents.count);

    printf("Total words: %zu\n\n",
           documents.total_words);

    printf("First five documents:\n\n");

    displayDocumentList(&documents);

    freeDocuments(&documents);

    printf("Memory released successfully.\n");

    return 0;
}
