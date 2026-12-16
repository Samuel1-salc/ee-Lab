#include "patch.h"

#define JSMN_STATIC
#include "jsmn.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int token_equals(const char *json, const jsmntok_t *t, const char *s) {
    size_t n = strlen(s);
    return t->type == JSMN_STRING && t->end - t->start == n &&
           memcmp(json + t->start, s, n) == 0;
}

static size_t skip_tree(const jsmntok_t *tokens, size_t count, size_t i) {
    size_t end = tokens[i].end;
    ++i;
    while (i < count && tokens[i].start < end) ++i;
    return i;
}

static int find_member(const char *json, const jsmntok_t *tokens, size_t count,
                       const char *name, size_t *value_index) {
    if (count == 0 || tokens[0].type != JSMN_OBJECT) return -1;
    for (size_t i = 1; i + 1 < count && tokens[i].start < tokens[0].end;) {
        size_t value = i + 1;
        if (token_equals(json, &tokens[i], name)) { *value_index = value; return 0; }
        i = skip_tree(tokens, count, value);
    }
    return -1;
}

static int token_size(const char *json, const jsmntok_t *t, size_t *value) {
    char *end = NULL;
    errno = 0;
    unsigned long long n = strtoull(json + t->start, &end, 10);
    if (errno || end != json + t->end || n == 0 || n > (size_t)-1) return -1;
    *value = (size_t)n;
    return 0;
}

int patch_load_json_pinned(const char *path, double **pixels,
                           size_t *width, size_t *height, size_t *channels) {
    FILE *file = NULL; char *json = NULL; jsmntok_t *tokens = NULL;
    size_t token_count, file_size, wi = 0, hi = 0, ci = 0, pi = 0, values;
    int result = -1;
    if (!path || !pixels || !width || !height || !channels) return -1;
    *pixels = NULL; *width = *height = *channels = 0;
    file = fopen(path, "rb");
    if (!file || fseek(file, 0, SEEK_END) != 0) goto done;
    long file_length = ftell(file);
    if (file_length < 0 || fseek(file, 0, SEEK_SET) != 0) goto done;
    file_size = (size_t)file_length;
    json = (char *)malloc(file_size + 1);
    if (!json || fread(json, 1, file_size, file) != file_size) goto done;
    json[file_size] = '\0';

    jsmn_parser parser; jsmn_init(&parser);
    int counted = jsmn_parse(&parser, json, file_size, NULL, 0);
    if (counted <= 0) goto done;
    token_count = (size_t)counted;
    tokens = (jsmntok_t *)malloc(token_count * sizeof(*tokens));
    if (!tokens) goto done;
    jsmn_init(&parser);
    if (jsmn_parse(&parser, json, file_size, tokens, token_count) != counted) goto done;

    if (find_member(json,tokens,token_count,"width",&wi) ||
        find_member(json,tokens,token_count,"height",&hi) ||
        find_member(json,tokens,token_count,"channels",&ci) ||
        find_member(json,tokens,token_count,"pixels",&pi) ||
        token_size(json,&tokens[wi],width) || token_size(json,&tokens[hi],height) ||
        tokens[ci].type != JSMN_ARRAY || tokens[pi].type != JSMN_ARRAY) goto done;

    *channels = tokens[ci].size;
    if (*channels == 0 || *width > (size_t)-1 / *height ||
        *width * *height > (size_t)-1 / *channels) goto done;
    values = *width * *height * *channels;
    if (values > (size_t)-1 / sizeof(double) ||
        patch_allocate_pinned((void **)pixels, values * sizeof(double)) != 0) goto done;

    size_t written = 0;
    for (size_t i = pi + 1; i < token_count && tokens[i].start < tokens[pi].end; ++i) {
        if (tokens[i].type != JSMN_PRIMITIVE) continue;
        char *end = NULL;
        double value = strtod(json + tokens[i].start, &end);
        if (end != json + tokens[i].end || written >= values) goto done;
        (*pixels)[written++] = value;
    }
    if (written != values) goto done;
    result = 0;
done:
    free(tokens); free(json); if (file) fclose(file);
    if (result != 0 && *pixels) { patch_free_pinned(*pixels); *pixels = NULL; }
    return result;
}
