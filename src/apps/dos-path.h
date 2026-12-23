#ifndef CMDOS_DOS_PATH_H
#define CMDOS_DOS_PATH_H

#include <string.h>
#include "../kernel/filename.h"

typedef struct {
    unsigned char device;
    char name[KRNL_FILENAME_MAX + 1];
} Path;

#ifdef DOS_FILE_PATTERNS
static unsigned char dos_pattern(const char* name)
{
    char literal[17];
    unsigned char i, length = strlen(name);

    if (!length || length > 16) return 0;
    for (i = 0; i < length; ++i) {
        literal[i] = name[i] == '*' || name[i] == '?' ? 'a' : name[i];
    }
    literal[i] = 0;
    return krnl_valid_filename(literal);
}

#endif

/* Preserve quotes until the filename parser validates the token. */
static const char* dos_word_end(const char* text)
{
    unsigned char quoted = 0;
    while (*text) {
        if (*text == '"') quoted = !quoted;
        if (!quoted && (*text == ' ' || *text == '\t')) break;
        ++text;
    }
    return text;
}

static char* dos_next_word(char** text)
{
    char* word;
    *text += strspn(*text, " \t");
    word = *text;
    *text = (char*)dos_word_end(word);
    if (**text) *(*text)++ = 0;
    return word;
}

static unsigned char dos_simple_name(const char* text)
{
    return !text[strspn(text,
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.*?")];
}

static unsigned char dos_path(const char* text, unsigned char device,
                              unsigned char empty, Path* path)
{
    unsigned char letter = *text;
    unsigned int length;
    if (letter && text[1] == ':') {
        if (letter >= 'a' && letter <= 'z') letter -= 'a' - 'A';
        if (letter == 'M') device = 0;
        else if (letter >= 'A' && letter <= 'D') device = 8 + letter - 'A';
        else if (letter != '.') return 0;
        text += 2;
    }
    path->device = device;
    if (text[0] == '.' && !text[1]) ++text;
    length = strlen(text);
    if (*text == '"') {
        if (length < 3 || text[length - 1] != '"') return 0;
        ++text;
        length -= 2;
    } else if (!dos_simple_name(text)) return 0;
    if (length > KRNL_FILENAME_MAX) return 0;
    memcpy(path->name, text, length);
    path->name[length] = 0;
#ifdef DOS_FILE_PATTERNS
    return length ? dos_pattern(path->name) : empty;
#else
    return length ? krnl_valid_filename(path->name) : empty;
#endif
}

#ifdef DOS_FILE_PATTERNS
static unsigned char dos_wild(const char* name)
{
    return strpbrk(name, "*?") != 0;
}

static unsigned char dos_match_part(const char* pattern, const char* pend,
                                    const char* name, const char* nend)
{
    const char* star = 0;
    const char* retry = 0;
    while (name != nend) {
        if (pattern != pend && (*pattern == '?' || *pattern == *name)) {
            ++name;
            ++pattern;
        } else if (pattern != pend && *pattern == '*') {
            star = ++pattern;
            retry = name;
        } else if (star) {
            pattern = star;
            name = ++retry;
        } else return 0;
    }
    while (pattern != pend && *pattern == '*') ++pattern;
    return pattern == pend;
}

static unsigned char dos_match(const char* pattern, const char* name)
{
    const char* pext;
    const char* next;
    const char* pend = pattern + strlen(pattern);
    const char* nend = name + strlen(name);

    if (!dos_wild(pattern)) return !strcmp(pattern, name);
    if (!strcmp(pattern, "*")) return 1;
    pext = strrchr(pattern, '.');
    next = strrchr(name, '.');
    if (!dos_match_part(pattern, pext ? pext : pend,
                        name, next ? next : nend)) return 0;
    if (!pext) return !next;
    return dos_match_part(pext + 1, pend, next ? next + 1 : nend, nend);
}

static char* dos_fill_part(const char* mask, const char* mend,
                           const char* name, const char* nend,
                           char* out, char* limit)
{
    while (mask != mend && out < limit) {
        if (*mask == '*') {
            while (name != nend && out < limit) *out++ = *name++;
        } else if (*mask == '?') {
            if (name != nend) *out++ = *name++;
        } else {
            *out++ = *mask;
            if (name != nend) ++name;
        }
        ++mask;
    }
    return out;
}

static unsigned char dos_destination(const char* mask, const char* name, char* dest)
{
    const char* pext;
    const char* next;
    char* end;

    if (!*mask || !strcmp(mask, "*") || !strcmp(mask, "*.*")) {
        strcpy(dest, name);
        return 1;
    }
    if (!dos_wild(mask)) {
        strcpy(dest, mask);
        return 1;
    }
    pext = strrchr(mask, '.');
    next = strrchr(name, '.');
    end = dos_fill_part(mask, pext ? pext : mask + strlen(mask),
                        name, next ? next : name + strlen(name), dest, dest + 17);
    if (pext && end < dest + 16) {
        char* dot = end++;
        *dot = '.';
        end = dos_fill_part(pext + 1, mask + strlen(mask),
                            next ? next + 1 : name + strlen(name),
                            name + strlen(name), end, dest + 17);
        if (end == dot + 1) end = dot;
    } else if (pext) {
        return 0;
    }
    if (end == dest + 17) return 0;
    *end = 0;
    return krnl_valid_filename(dest);
}

#endif

#endif
