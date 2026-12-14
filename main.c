#include <stdio.h>
#include <string.h>
#include <time.h>

#include "app.h"
#include "benchmark.h"
#include "persist.h"
#include "report.h"
#include "stats.h"
#include "tokenizer.h"
#include "ui.h"

#define PATH_LENGTH 512
#define LINES_PER_PAGE 20

static double secondsSince(clock_t start)
{
    return (double)(clock() - start) / CLOCKS_PER_SEC;
}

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

    clock_t start = clock();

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
    app->folder = folder;
    app->loadSeconds = secondsSince(start);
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
    clock_t start = clock();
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
    app->buildSeconds = secondsSince(start);
    printf("Index built with %d unique terms in %.3f seconds.\n",
           indexTermCount(), app->buildSeconds);
}

static void searchCollection(AppState *app)
{
    char query[MAX_QUERY_LEN];
    char words[MAX_WORDS][WORD_LEN];
    double scores[MAX_RESULTS];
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

    int count = searchDocuments(&app->documents, app->ranking, 1, searchIndex,
                                words, wordCount, scores, docIDs, MAX_RESULTS);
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

static void viewDocument(const AppState *app)
{
    char buf[8];
    int id;
    int lines = 0;

    if (!app->documentsLoaded) {
        puts("Load the documents first (option 1).");
        return;
    }
    if (!readIntInRange("Document ID: ", 1, (int)app->documents.count, &id)) {
        return;
    }

    const Document *doc = &app->documents.items[id - 1];
    printf("\n=== %s (ID %d, %lu words) ===\n", doc->filename, doc->id,
           (unsigned long)doc->word_count);

    for (const char *c = doc->content; *c != '\0'; c++) {
        putchar(*c);
        if (*c == '\n' && ++lines % LINES_PER_PAGE == 0) {
            if (readLine("-- Enter for more, q to stop -- ", buf, sizeof buf) != INPUT_OK
                || buf[0] == 'q' || buf[0] == 'Q') {
                break;
            }
        }
    }
    putchar('\n');
}

static void saveIndexToFile(const AppState *app)
{
    char path[PATH_LENGTH];

    if (!app->indexBuilt) {
        puts("Build the index first (option 2).");
        return;
    }
    if (!readText("Save index as [index.dat]: ", path, sizeof path, "index.dat")) {
        return;
    }
    if (saveIndex(app, path)) {
        printf("Index saved to %s.\n", path);
    } else {
        printf("Could not write %s.\n", path);
    }
}

static void loadIndexFromFile(AppState *app)
{
    char path[PATH_LENGTH];

    if (!app->documentsLoaded) {
        puts("Load the documents first (option 1).");
        return;
    }
    if (!readText("Index file [index.dat]: ", path, sizeof path, "index.dat")) {
        return;
    }

    clock_t start = clock();
    if (loadIndex(app, path)) {
        app->indexBuilt = 1;
        app->buildSeconds = -1;
        app->resultCount = 0;
        app->lastQuery[0] = '\0';
        printf("Loaded %d terms from %s in %.3f seconds.\n",
               indexTermCount(), path, secondsSince(start));
    } else if (indexTermCount() == 0) {
        app->indexBuilt = 0;
    }
}

static void benchmarkCollection(const AppState *app)
{
    char queries[PATH_LENGTH];
    char answers[PATH_LENGTH];

    if (!app->indexBuilt) {
        puts("Build the index first (option 2).");
        return;
    }
    int bbc = strcmp(app->folder, DEFAULT_FOLDER) == 0;
    const char *defaultQueries = bbc ? "archive/BBC_TEST/query.txt" : "archive/TEST/query.txt";
    const char *defaultAnswers = bbc ? "archive/BBC_TEST/RES" : "archive/TEST/RES";
    char prompt[PATH_LENGTH];

    snprintf(prompt, sizeof prompt, "Query file [%s]: ", defaultQueries);
    if (!readText(prompt, queries, sizeof queries, defaultQueries)) {
        return;
    }
    snprintf(prompt, sizeof prompt, "Answer folder [%s]: ", defaultAnswers);
    if (!readText(prompt, answers, sizeof answers, defaultAnswers)) {
        return;
    }
    runBenchmark(app, queries, answers);
}

static void chooseRanking(AppState *app)
{
    int choice;

    printf("1. %s\n2. %s\n3. %s\n", rankingName(RANK_FREQUENCY),
           rankingName(RANK_TFIDF), rankingName(RANK_BM25));
    if (readIntInRange("Ranking method: ", 1, 3, &choice)) {
        app->ranking = (RankingMethod)(choice - 1);
        app->resultCount = 0;
        app->lastQuery[0] = '\0';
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
    app.ranking = RANK_BM25;
    while (!inputClosed()) {
        printf("\n--- SIMON DOCUMENT SEARCH ---\n"
               "1. Load documents\n"
               "2. Build index\n"
               "3. Search\n"
               "4. Show statistics\n"
               "5. Save report.txt and report.csv\n"
               "6. Set number of results (current: %d)\n"
               "7. View a document\n"
               "8. Save index to file\n"
               "9. Load index from file\n"
               "10. Run benchmark\n"
               "11. Set ranking method (current: %s)\n"
               "0. Exit\n", app.topN, rankingName(app.ranking));

        if (!readIntInRange("Choice: ", 0, 11, &choice) || choice == 0) {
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
        case 7:
            viewDocument(&app);
            break;
        case 8:
            saveIndexToFile(&app);
            break;
        case 9:
            loadIndexFromFile(&app);
            break;
        case 10:
            benchmarkCollection(&app);
            break;
        case 11:
            chooseRanking(&app);
            break;
        }
    }

    freeIndex();
    freeDocuments(&app.documents);
    return 0;
}
