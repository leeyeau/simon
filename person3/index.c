#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "index.h"
#include <stdio.h>

static struct Term terms[MAX_TERMS];
static int termCount = 0;

int addWord(char word[], int docID)
{
    int i;
    int position = -1;
    struct Posting *current;
    struct Posting *newPosting;
    
    // 不能接收过长，空单词。
    if (word == NULL)
    {
        return 0;
    }

    if (word[0] == '\0' || strlen(word) >= MAX_WORD_LENGTH || docID < 0)
    {
        return 0;
    }

    //找单词，-1 表示没找到。
    for (i = 0; i < termCount; i++)
    {
        if (strcmp(terms[i].word, word) == 0)
        {
        position = i;
        break;
        }
    }

    if (position != -1)
    {
        // 同一个单词在同一篇文档里再次出现，次数加 1。
        current = terms[position].head;
        while (current != NULL)
        {
            if (current->docID == docID)
            {
                // 次数不能超过 int 能保存的最大值。
                if (current->frequency == INT_MAX)
                {
                return 0;
                }
                current->frequency++;
                return 1;
            }
            current = current->next;
        }
    }
    else if (termCount == MAX_TERMS)
    {
        return 0;
    }
    
// 如果没有这篇文档的记录，就整一个新记录。
    newPosting = malloc(sizeof(struct Posting));
    if (newPosting == NULL)
    {
        return 0;
    }

    newPosting->docID = docID;
    newPosting->frequency = 1;
    
// 如果单词也是新的，先在单词库里加上这个单词。
    if (position == -1)
    {
        position = termCount;
        strcpy(terms[position].word, word);
        terms[position].head = NULL;
        termCount++;
    }

    // 把新记录接到链表开头。
    newPosting->next = terms[position].head;
    terms[position].head = newPosting;

    return 1;
}

// 找到单词就返回第一个记录的地址。
  // 没找到或输入为空则返回 NULL。这里不打印。
struct Posting *searchIndex(char word[])
{
    int i;

    if (word == NULL || word[0] == '\0')
    {
        return NULL;
    }

    for (i = 0; i < termCount; i++)
    {
    if (strcmp(terms[i].word, word) == 0)
    {
        return terms[i].head;
    }
    }
    return NULL;
}

// 从第一个记录开始，顺着 next 依次打印。
void displayPostings(struct Posting *head)
{
    struct Posting *current = head;

    if (head == NULL)
    {
        printf("No documents found.\n");
        return;
    }

    while (current != NULL)
    {
        printf("Doc %d: %d times\n", current->docID, current->frequency);
        current = current->next;
    }
}

// 把 malloc 申请的记录逐个free。
void freeIndex(void)
{
    int i;
    struct Posting *current;
    struct Posting *nextPosting;

    for (i = 0; i < termCount; i++)
    {
        current = terms[i].head;
        while (current != NULL)
        {
            nextPosting = current->next;
            free(current);
            current = nextPosting;
        }
        terms[i].head = NULL;
    }
    termCount = 0;
}

int indexTermCount(void)
{
    return termCount;
}

const struct Term *indexTermAt(int position)
{
    if (position < 0 || position >= termCount)
    {
        return NULL;
    }
    return &terms[position];
}
