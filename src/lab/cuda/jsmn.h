#ifndef JSMN_H
#define JSMN_H

#include <stddef.h>

/* Small, header-only JSMN-compatible tokenizer with a NULL-token count pass. */
#ifdef JSMN_STATIC
#define JSMN_API static
#else
#define JSMN_API
#endif

typedef enum { JSMN_UNDEFINED = 0, JSMN_OBJECT = 1, JSMN_ARRAY = 2,
               JSMN_STRING = 3, JSMN_PRIMITIVE = 4 } jsmntype_t;
typedef struct { jsmntype_t type; size_t start, end, size; } jsmntok_t;
typedef struct { size_t pos, toknext; } jsmn_parser;

JSMN_API void jsmn_init(jsmn_parser *p) { p->pos = 0; p->toknext = 0; }

JSMN_API int jsmn_parse(jsmn_parser *p, const char *s, size_t len,
                        jsmntok_t *tokens, size_t capacity) {
    size_t stack[64], depth = 0, i = p->pos;
    while (i < len) {
        unsigned char c = (unsigned char)s[i];
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == ',' || c == ':') { ++i; continue; }
        if (c == '}' || c == ']') {
            if (depth == 0) return -1;
            size_t t = stack[--depth];
            if (tokens) tokens[t].end = i + 1;
            ++i; continue;
        }
        jsmntype_t type; size_t start = i, end;
        if (c == '{' || c == '[') {
            type = c == '{' ? JSMN_OBJECT : JSMN_ARRAY;
            if (tokens) {
                if (p->toknext >= capacity) return -2;
                tokens[p->toknext] = (jsmntok_t){type, i, 0, 0};
                if (depth) ++tokens[stack[depth - 1]].size;
            }
            size_t idx = p->toknext++;
            if (depth >= sizeof(stack) / sizeof(stack[0])) return -1;
            stack[depth++] = idx; ++i; continue;
        } else if (c == '"') {
            type = JSMN_STRING; start = ++i;
            while (i < len && s[i] != '"') {
                if (s[i] == '\\') { if (++i >= len) return -1; }
                ++i;
            }
            if (i >= len) return -1;
            end = i++;
        } else {
            type = JSMN_PRIMITIVE;
            while (i < len && s[i] != ',' && s[i] != ']' && s[i] != '}' &&
                   s[i] != ' ' && s[i] != '\n' && s[i] != '\r' && s[i] != '\t') ++i;
            end = i;
            if (end == start) return -1;
        }
        if (tokens) {
            if (p->toknext >= capacity) return -2;
            tokens[p->toknext] = (jsmntok_t){type, start, end, 0};
        }
        ++p->toknext;
        if (depth && tokens) ++tokens[stack[depth - 1]].size;
    }
    if (depth) return -1;
    p->pos = i;
    return (int)p->toknext;
}
#endif
