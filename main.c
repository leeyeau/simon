
#include <stdio.h>
#include <string.h>
#include <ctype.h>

#include "app.h"
#include "ui.h"
#include "stats.h"
#include "report.h"

#define MIN_DOCS_REQUIRED   50        
#define MIN_WORDS_REQUIRED  100000
#define LINES_PER_PAGE      20

void initApp(AppState *app)
{
    app->documents.items = NULL;
    app->documents.count = 0;
    app->documents.total_words = 0;
    app->documentsLoaded = 0;
    app->index = NULL;
    app->indexBuilt = 0;
    app->resultCount = 0;
    app->lastQuery[0] = '\0';
    app->topN = DEFAULT_TOP_N;
}

// Free the index. The last search goes too, because it came from it. 
void clearIndex(AppState *app)
{
    if (app->indexBuilt) {
        freeIndex(app->index);
    }
    app->index = NULL;
    app->indexBuilt = 0;
    app->resultCount = 0;
    app->lastQuery[0] = '\0';
}

// Free everything before the program ends or a new collection is loaded. 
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

// For menu options that are not written yet. 
void notReadyYet(void)
{
    printf("This option is not ready yet.\n");
}

// 1. Load Document Collection (calls Person 1's loadDocuments) 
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

    cleanupApp(app);            // the old index belongs to the old documents 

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

// 2. Build Inverted Index (calls Person 3's buildIndex) 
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
    printf("Index built: %d unique terms.\n", countTerms(app->index));
    printf("You can now search (option 4).\n");
}

void searchOption(AppState *app)
{
    char query[MAX_QUERY_LEN];
    InputStatus status;
    int count;

    if (!app->indexBuilt) {
        printf("Please build the index first (option 2).\n");
        return;
    }

    for (;;) {
        status = readLine("\nSearch query (blank line = back to menu): ", query, sizeof query);
        if (status == INPUT_CLOSED) {
            return;
        }
        if (status == INPUT_TOO_LONG) {
            printf("Query too long (max %d characters).\n", MAX_QUERY_LEN - 1);
            continue;
        }
        trim(query);
        if (query[0] == '\0') {
            return;
        }

        count = searchDocuments(app->index, query, app->results, MAX_RESULTS);
        if (count < 0) {
            printf("Error: the search failed.\n");
            app->resultCount = 0;
            continue;
        }

        app->resultCount = count;
        strcpy(app->lastQuery, query);

        if (count == 0) {
            printf("No documents matched \"%s\".\n", query);
            continue;
        }
        printf("Found %d matching documents. Top %d:\n\n",
               count, count < app->topN ? count : app->topN);
        writeResultsTable(stdout, app, app->topN);
        printf("\nTip: option 5, then #1, opens the top result.\n");
    }
}

int equalsIgnoreCase(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) {
            return 0;
        }
        a++;
        b++;
    }
    return *a == *b;
}

// Print a document's text, 20 lines at a time. 
void printDocumentPaged(const Document *d)
{
    const char *p = d->content;
    int lines = 0;
    char buf[8];

    printLine();
    while (*p != '\0') {
        putchar(*p);
        if (*p == '\n') {
            lines++;
            if (lines == LINES_PER_PAGE && p[1] != '\0') {
                lines = 0;
                if (readLine("-- Enter for more, q to stop -- ", buf, sizeof buf) != INPUT_OK
                    || buf[0] == 'q' || buf[0] == 'Q') {
                    printf("\n");
                    break;
                }
            }
        }
        p++;
    }
    printf("\n");
    printLine();
}

//view doc
void viewDocument(const AppState *app)
{
    char input[DOCUMENT_FILENAME_MAX];
    const Document *d = NULL;
    int number;
    size_t i;

    if (!app->documentsLoaded) {
        printf("Please load the documents first (option 1).\n");
        return;
    }

    printf("Document IDs run from 1 to %zu.\n", app->documents.count);
    if (readLine("Enter a document ID, a file name, or #rank from the last search: ",
                 input, sizeof input) != INPUT_OK) {
        printf("Invalid input.\n");
        return;
    }
    trim(input);
    if (input[0] == '\0') {
        return;
    }

    if (input[0] == '#') {                                   
        if (app->resultCount == 0) {
            printf("There are no search results yet. Run a search first.\n");
            return;
        }
        if (!parseInt(input + 1, &number) || number < 1 || number > app->resultCount) {
            printf("Rank must be from 1 to %d.\n", app->resultCount);
            return;
        }
        d = findDocumentById(&app->documents, app->results[number - 1].docID);
    } else if (parseInt(input, &number)) {                 
        d = findDocumentById(&app->documents, number);
        if (d == NULL) {
            printf("No document has ID %d (valid IDs: 1 to %zu).\n",
                   number, app->documents.count);
            return;
        }
    } else {                                                
        for (i = 0; i < app->documents.count; i++) {
            if (equalsIgnoreCase(app->documents.items[i].filename, input)) {
                d = &app->documents.items[i];
                break;
            }
        }
        if (d == NULL) {
            printf("No document is named '%s'.\n", input);
            return;
        }
    }

    if (d == NULL) {
        printf("Document not found.\n");
        return;
    }

    printf("\nDocument ID : %d\n", d->id);
    printf("File name   : %s\n", d->filename);
    printf("Size        : %zu bytes\n", d->content_length);
    printf("Words       : %zu\n", d->word_count);
    if (askYesNo("Show the document text? (y/n): ")) {
        printDocumentPaged(d);
    }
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
            showStatistics(&app);
            break;
        case 4:
            searchOption(&app);
            break;
        case 5:
            viewDocument(&app);
            break;
        case 6:
            notReadyYet();
            break;
        case 7:
            running = 0;
            break;
        default:
            break;                             
        }

        if (inputClosed()) {
            break;
        }
        // Options 3 and 4 have their own loops, so no pause after them. 
        if (running && choice != 3 && choice != 4) {
            pauseForEnter();
        }
    }

    cleanupApp(&app);
    printf("\nGoodbye.\n");
    return 0;
}
