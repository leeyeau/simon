#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "document.h"

/* Count the words in a document */
static size_t countWords(const char *text)
{
    size_t count = 0;
    int inWord = 0;

    while (*text != '\0') {
        if (isspace((unsigned char)*text)) {
            inWord = 0;
        } else if (!inWord) {
            count++;
            inWord = 1;
        }

        text++;
    }

    return count;
}

/* Load documents from the document list */
int loadDocuments(const char *folder_path,
                  const char *manifest_path,
                  DocumentCollection *collection)
{
    FILE *list;
    FILE *file;
    char filename[1024];
    char fullPath[1536];
    char *content;
    long fileSize;
    size_t bytesRead;
    Document *newItems;

    collection->items = NULL;
    collection->count = 0;
    collection->total_words = 0;

    list = fopen(manifest_path, "r");

    if (list == NULL) {
        printf("Cannot open document list.\n");
        return 0;
    }

    while (fgets(filename, sizeof(filename), list) != NULL) {

        filename[strcspn(filename, "\r\n")] = '\0';

        if (filename[0] == '\0') {
            continue;
        }
        if (strlen(filename) >= DOCUMENT_FILENAME_MAX) {
        continue;
        }

        if (snprintf(fullPath, sizeof(fullPath), "%s/%s",
             folder_path, filename) >= (int)sizeof(fullPath)) {
            continue;
        }

        file = fopen(fullPath, "rb");

        if (file == NULL) {
            continue;
        }

        fseek(file, 0, SEEK_END);
        fileSize = ftell(file);
        rewind(file);

        if (fileSize <= 0) {
            fclose(file);
            continue;
        }

        content = malloc((size_t)fileSize + 1);

        if (content == NULL) {
            fclose(file);
            fclose(list);
            freeDocuments(collection);
            return 0;
        }

        bytesRead = fread(content, 1, (size_t)fileSize, file);
        fclose(file);

        if (bytesRead == 0) {
            free(content);
            continue;
        }

        content[bytesRead] = '\0';

        newItems = realloc(collection->items,
                           (collection->count + 1) * sizeof(Document));

        if (newItems == NULL) {
            free(content);
            fclose(list);
            freeDocuments(collection);
            return 0;
        }

        collection->items = newItems;

        Document *doc = &collection->items[collection->count];

        doc->id = (int)collection->count + 1;
        strcpy(doc->filename, filename);
        doc->content = content;
        doc->content_length = bytesRead;
        doc->word_count = countWords(content);

        collection->total_words += doc->word_count;
        collection->count++;
    }

    fclose(list);
    return 1;
}

/* Display the first five documents */
void displayDocumentList(const DocumentCollection *collection)
{
    size_t i;
    size_t limit = collection->count;

    if (limit > 5) {
        limit = 5;
    }

    for (i = 0; i < limit; i++) {
        printf("ID: %d\n", collection->items[i].id);
        printf("Filename: %s\n", collection->items[i].filename);
        printf("Words: %zu\n\n", collection->items[i].word_count);
    }
}

/* Free the allocated memory */
void freeDocuments(DocumentCollection *collection)
{
    size_t i;

    for (i = 0; i < collection->count; i++) {
        free(collection->items[i].content);
    }

    free(collection->items);

    collection->items = NULL;
    collection->count = 0;
    collection->total_words = 0;
}
