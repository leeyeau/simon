#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#include "ui.h"

#define MAX_INPUT_NUMBER 1000000

int inputHasEnded = 0;

int inputClosed(void)
{
    return inputHasEnded;
}

InputStatus readLine(const char *prompt, char buf[], size_t size)
{
    size_t len;
    int ch;
    int extra = 0;

    if (prompt != NULL) {
        printf("%s", prompt);
    }

    if (fgets(buf, (int)size, stdin) == NULL) {
        buf[0] = '\0';
        inputHasEnded = 1;
        return INPUT_CLOSED;
    }

    len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';                 
        len--;
    } else {

        while ((ch = getchar()) != '\n' && ch != EOF) {
            extra = 1;
        }
        if (extra) {
            buf[0] = '\0';
            return INPUT_TOO_LONG;
        }
    }

    if (len > 0 && buf[len - 1] == '\r') {
        buf[len - 1] = '\0';
    }
    return INPUT_OK;
}

void trim(char s[])
{
    char *start = s;
    size_t len;

    while (*start != '\0' && isspace((unsigned char)*start)) {
        start++;
    }
    if (start != s) {
        memmove(s, start, strlen(start) + 1);   
    }

    len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) {
        s[len - 1] = '\0';
        len--;
    }
}

int parseInt(const char *s, int *out)
{
    char *end;
    long value;

    if (s == NULL || *s == '\0') {
        return 0;                        
    }
    value = strtol(s, &end, 10);
    if (end == s || *end != '\0') {
        return 0;                         /* e.g. "abc" or "12abc" */
    }
    if (value < -MAX_INPUT_NUMBER || value > MAX_INPUT_NUMBER) {
        return 0;                         /* number too big */
    }
    *out = (int)value;
    return 1;
}

int readIntInRange(const char *prompt, int min, int max, int *out)
{
    char buf[64];
    int value;
    InputStatus status;

    for (;;) {
        status = readLine(prompt, buf, sizeof buf);
        if (status == INPUT_CLOSED) {
            return 0;
        }
        if (status == INPUT_TOO_LONG) {
            printf("  Too long. Please enter a number from %d to %d.\n", min, max);
            continue;
        }
        trim(buf);
        if (buf[0] == '\0') {
            printf("  Nothing entered. Please enter a number from %d to %d.\n", min, max);
            continue;
        }
        if (!parseInt(buf, &value)) {
            printf("  '%s' is not a valid whole number. Please try again.\n", buf);
            continue;
        }
        if (value < min || value > max) {
            printf("  %d is out of range. Please enter %d to %d.\n", value, min, max);
            continue;
        }
        *out = value;
        return 1;
    }
}

int readText(const char *prompt, char buf[], size_t size, const char *defaultText)
{
    InputStatus status = readLine(prompt, buf, size);

    if (status == INPUT_CLOSED) {
        return 0;
    }
    if (status == INPUT_TOO_LONG) {
        printf("  Too long (max %d characters).\n", (int)(size - 1));
        return 0;
    }
    trim(buf);
    if (buf[0] == '\0') {
        strncpy(buf, defaultText, size - 1);
        buf[size - 1] = '\0';
    }
    return 1;
}

int isSafeFileName(const char *name)
{
    if (name[0] == '\0') {
        return 0;
    }
    return strpbrk(name, "*?\"<>|") == NULL;
}

int askYesNo(const char *prompt)
{
    char buf[16];

    if (readLine(prompt, buf, sizeof     buf) != INPUT_OK) {
        return 0;
    }
    trim(buf);
    return buf[0] == 'y' || buf[0] == 'Y';
}

void pauseForEnter(void)
{
    char buf[8];

    if (!inputHasEnded) {
        readLine("\nPress Enter to continue...", buf, sizeof buf);
    }
}

void printLine(void)
{
    printf("----------------------------------------------------------\n");
}
