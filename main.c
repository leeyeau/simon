#include <stdio.h>
#include <string.h>

#include "app.h"
#include "report.h"
#include "stats.h"
#include "tokenizer.h"
#include "ui.h"

static void resetIndex(AppState *app)
{
    freeIndex();
    app->indexBuilt = 0;
    app->resultCount = 0;
    app->lastQuery[0] = '\0';
}

static void loadCollection(AppState *app, const char *folder, const char *list)
{
    DocumentCollection docs = {0};

    if (!loadDocuments(folder, list, &docs)) {
        return;
    }
    if (docs.count == 0) {
        printf("No documents found. Check %s and %s.\n", folder, list);
        freeDocuments(&docs);
        return;
    }

    resetIndex(app);
    freeDocuments(&app->documents);
    app->documents = docs;
    app->documentsLoaded = 1;
    printf("Loaded %zu documents.\n", docs.count);
}

static void buildIndex(AppState *app)
{
    char word[WORD_LEN];

    if (!app->documentsLoaded) {
        puts("Load the documents first (option 1).");
        return;
    }

    resetIndex(app);
    for (size_t i = 0; i < app->documents.count; i++) {
        const Document *doc = &app->documents.items[i];
        const char *text = doc->content;

        // Read each word in the document and add it to the index.
        while (nextTextWord(&text, word)) {
            if (addWord(word, doc->id) == 0) {
                printf("Could not finish indexing %s.\n", doc->filename);
                freeIndex();
                return;
            }
        }
    }

    app->indexBuilt = 1;
    printf("Index built with %d unique terms.\n", indexTermCount());
}

static void searchCollection(AppState *app)
{
    char query[MAX_QUERY_LEN];
    char words[MAX_WORDS][WORD_LEN];
    int scores[MAX_RESULTS];
    int docIDs[MAX_RESULTS];

    if (!app->indexBuilt) {
        puts("Build the index first (option 2).");
        return;
    }
    if (!readText("Search query: ", query, sizeof(query), "")) {
        return;
    }

    int wordCount = tokenizeText(query, words);
    if (wordCount == 0) {
        puts("Enter at least one search word.");
        return;
    }

    int count = searchDocuments(words, wordCount, scores, docIDs, MAX_RESULTS);
    sortResults(scores, docIDs, count);

    // Save the latest search so it can be exported later.
    strcpy(app->lastQuery, query);
    app->resultCount = count;
    for (int i = 0; i < count; i++) {
        app->results[i].docID = docIDs[i];
        app->results[i].score = scores[i];
    }

    if (count > 0) {
        writeResultsTable(stdout, app, app->topN);
    } else {
        puts("No matching documents found.");
    }
}

int main(int argc, char *argv[])
{
    AppState app = {0};
    const char *folder = DEFAULT_FOLDER;
    const char *list = DEFAULT_LIST;
    int choice;

    if (argc == 3) {
        folder = argv[1];
        list = argv[2];
    } else if (argc != 1) {
        printf("Usage: %s [document-folder document-list]\n", argv[0]);
        return 1;
    }

    app.topN = DEFAULT_TOP_N;
    while (!inputClosed()) {
        printf("\n--- SIMON DOCUMENT SEARCH ---\n"
               "1. Load documents\n"
               "2. Build index\n"
               "3. Search\n"
               "4. Show statistics\n"
               "5. Save report.txt and report.csv\n"
               "6. Set number of results (current: %d)\n"
               "0. Exit\n", app.topN);

        if (!readIntInRange("Choice: ", 0, 6, &choice) || choice == 0) {
            break;
        }

        switch (choice) {
        case 1:
            loadCollection(&app, folder, list);
            break;
        case 2:
            buildIndex(&app);
            break;
        case 3:
            searchCollection(&app);
            break;
        case 4:
            showStatistics(&app);
            break;
        case 5:
            if (saveReport(&app, "report.txt", "report.csv") == 0) {
                puts("Saved report.txt and report.csv.");
            }
            break;
        case 6:
            readIntInRange("Number of results: ", 1, MAX_RESULTS, &app.topN);
            break;
        }
    }

    freeIndex();
    freeDocuments(&app.documents);
    return 0;
}
