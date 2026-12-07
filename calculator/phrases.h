#ifndef MATHLINK_PHRASES_H
#define MATHLINK_PHRASES_H
#include <stdbool.h>
#define PHRASE_LIMIT 400
typedef struct {
    const char *label;
    const char *text;
    const char *keywords;
    int cursor_back;
} phrase_t;
extern const phrase_t phrases[];
extern const int phrase_count;
int phrase_search(const char *query,int *matches,int capacity);
#endif
