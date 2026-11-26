#ifndef DOCUMENT_H
#define DOCUMENT_H

#include <stddef.h>

#define DOCUMENT_FILENAME_MAX 512

typedef struct {
    int id;
    char filename[DOCUMENT_FILENAME_MAX];
    char *content;
    size_t content_length;
    size_t word_count;
} Document;

typedef struct {
    Document *items;
    size_t count;
    size_t total_words;
} DocumentCollection;

int loadDocuments(const char *folder_path,
                  const char *manifest_path,
                  DocumentCollection *collection);

void displayDocumentList(const DocumentCollection *collection);

void freeDocuments(DocumentCollection *collection);

#endif