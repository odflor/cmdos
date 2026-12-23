#ifndef CMDOS_FILENAME_H
#define CMDOS_FILENAME_H

#define KRNL_FILENAME_MAX 16

/* Printable PETSCII, excluding IEC DOS command delimiters. */
static unsigned char krnl_valid_filename(const char* name)
{
    unsigned char ch, length = 0;

    while ((ch = (unsigned char)*name++) != 0) {
        if (length == KRNL_FILENAME_MAX ||
            !((ch >= 32 && ch <= 127) || ch >= 160) ||
            ch == '"' || ch == ':' || ch == ',' || ch == '=' ||
            ch == '*' || ch == '?') return 0;
        ++length;
    }
    return length != 0;
}

#endif
