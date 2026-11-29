/*
 * main.c - The menu program the user runs.
 * Person 5 (User Interface, Statistics & Integration)
 *
 * main() owns one AppState and loops: show the menu, read a choice,
 * call one function for that choice. Each option first checks the
 * earlier steps were done (you cannot search before building the index)
 * and prints a clear message instead of crashing.
 *
 * Who provides what:
 *   loadDocuments, freeDocuments ......... Person 1 (document.c)
 *   cleaning up words (inside index/search)  Person 2
 *   buildIndex, freeIndex ................. Person 3 (index.c)
 *   searchDocuments ....................... Person 4 (search.c)
 *   main.c, ui.c, stats.c, report.c ....... Person 5
 */
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "app.h"
#include "ui.h"

#define MIN_DOCS_REQUIRED   50        /* coursework brief, section 4.1 */
#define MIN_WORDS_REQUIRED  100000

void initApp(AppState *app)
{
    app->documents.items = NULL;
    app->documents.count = 0;
    app->documents.total_words = 0;
    app->documentsLoaded = 0;
    app->index = NULL;
    app->indexBuilt = 0;
    app->topN = DEFAULT_TOP_N;
}

/* Free the index. The last search goes too, because it came from it. */
void clearIndex(AppState *app)
{
    if (app->indexBuilt) {
        freeIndex(app->index);
    }
    app->index = NULL;
    app->indexBuilt = 0;
}

/* Free everything before the program ends or a new collection is loaded. */
void cleanupApp(AppState *app)
{
    clearIndex(app);
    freeDocuments(&app->documents);
    app->documentsLoaded = 0;
}

void displayMenu(const AppState *app)
{
    printf("\n===== DOCUMENT SEARCH SYSTEM =====\n");
    if (app->documentsLoaded) {
        printf("Documents : %zu loaded\n", app->documents.count);
    } else {
        printf("Documents : not loaded\n");
    }
    if (app->indexBuilt) {
        printf("Index     : ready\n");
    } else {
        printf("Index     : not built\n");
    }
    printLine();
    printf("1. Load Document Collection\n");
    printf("2. Build Inverted Index\n");
    printf("3. Show Statistics\n");
    printf("4. Search Documents\n");
    printf("5. View Document\n");
    printf("6. Save Report\n");
    printf("7. Exit\n");
    printLine();
}

/* For menu options that are not written yet. */
void notReadyYet(void)
{
    printf("This option is not ready yet.\n");
}

/* 1. Load Document Collection (calls Person 1's loadDocuments) */
void loadCollection(AppState *app)
{
    char folder[DOCUMENT_FILENAME_MAX];
    char listFile[DOCUMENT_FILENAME_MAX];
    char prompt[128];

    sprintf(prompt, "Folder of .txt files [Enter = %s]: ", DEFAULT_FOLDER);
    if (!readText(prompt, folder, sizeof folder, DEFAULT_FOLDER)) {
        return;
    }
    sprintf(prompt, "File that lists the documents [Enter = %s]: ", DEFAULT_LIST);
    if (!readText(prompt, listFile, sizeof listFile, DEFAULT_LIST)) {
        return;
    }

    if (app->documentsLoaded &&
        !askYesNo("Documents are already loaded. Replace them? (y/n): ")) {
        printf("Kept the current documents.\n");
        return;
    }

    cleanupApp(app);            /* the old index belongs to the old documents */

    printf("Loading documents from '%s' ...\n", folder);
    if (!loadDocuments(folder, listFile, &app->documents)) {
        printf("Error: could not load the documents. Check the folder and list file names.\n");
        return;
    }
    if (app->documents.count == 0) {
        printf("No readable documents were found. Check the folder name.\n");
        freeDocuments(&app->documents);
        return;
    }

    app->documentsLoaded = 1;
    printf("Loaded %zu documents, %zu words in total.\n",
           app->documents.count, app->documents.total_words);
    if (app->documents.count < (size_t)MIN_DOCS_REQUIRED ||
        app->documents.total_words < (size_t)MIN_WORDS_REQUIRED) {
        printf("Note: the brief needs at least %d documents and %d words.\n",
               MIN_DOCS_REQUIRED, MIN_WORDS_REQUIRED);
    }
    printf("Next step: option 2 (Build Inverted Index).\n");
}

/* 2. Build Inverted Index (calls Person 3's buildIndex) */
void buildIndexOption(AppState *app)
{
    if (!app->documentsLoaded) {
        printf("Please load the documents first (option 1).\n");
        return;
    }
    if (app->indexBuilt &&
        !askYesNo("The index is already built. Rebuild it? (y/n): ")) {
        return;
    }

    clearIndex(app);
    printf("Building the inverted index for %zu documents ...\n", app->documents.count);
    app->index = buildIndex(&app->documents);
    if (app->index == NULL) {
        printf("Error: the index could not be built.\n");
        return;
    }
    app->indexBuilt = 1;
    printf("Index built.\n");
    printf("You can now search (option 4).\n");
}

int main(void)
{
    AppState app;
    int choice;
    int running = 1;

    initApp(&app);
    printf("Welcome to the Document Search System (COMP1028).\n");
    printf("Start with option 1 to load documents, then option 2 to build the index.\n");

    while (running) {
        displayMenu(&app);
        if (!readIntInRange("Enter choice: ", 1, 7, &choice)) {
            break;                              /* input has ended */
        }
        printf("\n");

        switch (choice) {
        case 1:
            loadCollection(&app);
            break;
        case 2:
            buildIndexOption(&app);
            break;
        case 3:
            notReadyYet();
            break;
        case 4:
            notReadyYet();
            break;
        case 5:
            notReadyYet();
            break;
        case 6:
            notReadyYet();
            break;
        case 7:
            running = 0;
            break;
        default:
            break;                              /* cannot happen: range checked */
        }

        if (inputClosed()) {
            break;
        }
        /* Options 3 and 4 have their own loops, so no pause after them. */
        if (running && choice != 3 && choice != 4) {
            pauseForEnter();
        }
    }

    cleanupApp(&app);
    printf("\nGoodbye.\n");
    return 0;
}
