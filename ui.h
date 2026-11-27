
#ifndef UI_H
#define UI_H

#include <stddef.h>


typedef enum {
    INPUT_OK,        
    INPUT_TOO_LONG,  
    INPUT_CLOSED     
} InputStatus;

InputStatus readLine(const char *prompt, char buf[], size_t size);

void trim(char s[]);

int parseInt(const char *s, int *out);

int readIntInRange(const char *prompt, int min, int max, int *out);

int readText(const char *prompt, char buf[], size_t size, const char *defaultText);

int isSafeFileName(const char *name);

int askYesNo(const char *prompt);

void pauseForEnter(void);

int inputClosed(void);

void printLine(void);

#endif
