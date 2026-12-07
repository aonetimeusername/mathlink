#ifndef MATHLINK_TASKS_H
#define MATHLINK_TASKS_H
#include <stdbool.h>
#include <stddef.h>
#define TASK_FIELDS 6
#define TASK_VALUE 240
typedef enum {
    T_POINTS, T_ENDPOINT, T_SLOPE, T_GENERAL, T_PARALLEL, T_PERP, T_INTERSECT,
    T_EVAL, T_OUTPUT, T_FG, T_GF, T_FF, T_GG, T_INVERSE, T_DOMAIN,
    T_RELATION, T_GRAPH_DOMAIN, T_QUADRATIC, T_GDC_FEATURES, T_GDC_INTERSECT,
    T_GDC_SOLVE, T_COUNT
} task_id;
typedef struct {
    const char *title;
    int count;
    const char *fields[TASK_FIELDS];
    const char *hints[TASK_FIELDS];
    unsigned optional;
    bool numeric;
} task_info;
extern const task_info tasks[T_COUNT];
bool task_number_valid(const char *value);
bool task_prompt(task_id id, const char values[][TASK_VALUE], char *out, size_t size);
/* 1: exact offline result, 0: model task, -1: unsupported numeric size/data. */
int task_calculate(task_id id, const char values[][TASK_VALUE], char *out, size_t size);
#endif
