#ifndef MATHLINK_KEYS_H
#define MATHLINK_KEYS_H
#include <gint/keycodes.h>
#include <stdbool.h>
#include <stddef.h>
static inline char alpha_character(int key)
{
    const int keys[]={KEY_XOT,KEY_LOG,KEY_LN,KEY_SIN,KEY_COS,KEY_TAN,KEY_FRAC,KEY_FD,KEY_LEFTP,KEY_RIGHTP,KEY_COMMA,KEY_ARROW,
        KEY_7,KEY_8,KEY_9,KEY_4,KEY_5,KEY_6,KEY_MUL,KEY_DIV,KEY_1,KEY_2,KEY_3,KEY_ADD,KEY_SUB,KEY_0};
    for(int i=0;i<26;i++)if(key==keys[i])return 'a'+i;
    return key==KEY_DOT?' ':0;
}
/* Linear text equivalents for the calculator's mathematical keys. */
static inline const char *yellow_math(int key)
{
    switch(key) {
    case KEY_SQUARE:return "sqrt(";
    case KEY_POWER:return "root(";
    case KEY_LOG:return "10^(";
    case KEY_LN:return "e^(";
    case KEY_SIN:return "asin(";
    case KEY_COS:return "acos(";
    case KEY_TAN:return "atan(";
    case KEY_RIGHTP:return "^(-1)";
    case KEY_NEG:return "Ans";
    default:return NULL;
    }
}
static inline const char *unlettered_math(int key)
{
    switch(key) {
    case KEY_SQUARE:return "^2";
    case KEY_POWER:return "^";
    case KEY_NEG:return "-";
    case KEY_EXP:return "*10^";
    default:return NULL;
    }
}
#endif
