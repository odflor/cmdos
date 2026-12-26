#include "../locale/locale.h"
#include <conio.h>
#include <cbm.h>
#define DOS_FILE_PATTERNS
#include "dos-path.h"
#define next_word dos_next_word

static unsigned char current_drive;
static char args_buffer[KRNL_SHELL_ARGUMENT_SIZE];

static void call(unsigned char op)
{
    KRNL_REQUEST.operation = op;
    ((void (*)(void))0x0E00)();
}

#include "dos-directory.h"

static void print_name(const char* name)
{
    strcpy((char*)KRNL_REQUEST.data,name);
    KRNL_REQUEST.count = strlen(name);
    KRNL_REQUEST.style = 1;
    call(KRNL_CONSOLE_WRITE);
}

static unsigned char confirm_delete(void)
{
    unsigned char key;
    cputs(TXT_CONFIRM_PROMPT);
    call(KRNL_KEY_READ);
    key = KRNL_REQUEST.result;
    cputs("\r\n");
    return key == CMDOS_YES_LOWER || key == CMDOS_YES_UPPER;
}

static void file_command(char* args, unsigned char rename)
{
    Path src, dst;
    char name[17], matched[17];
    char* source = 0;
    char* target = 0;
    char* word;
    unsigned char i, result, ask = 0;
    char* request = (char*)KRNL_REQUEST.data;

    while (*(word = next_word(&args))) {
        if (!rename && (!strcmp(word, "/p") || !strcmp(word, "/P"))) ask = 1;
        else if (!source) source = word;
        else if (rename && !target) target = word;
        else goto usage;
    }
    if (!source || !dos_path(source, current_drive, 0, &src) ||
        (rename && (!target || !dos_path(target, *target == '.' ? current_drive : src.device, KRNL_PATH_LEAF_ONLY, &dst) ||
                    src.device != dst.device))) goto usage;
    if (!collect_matches(&src) || !match_count) {
        cputs(TXT_FILE_NOT_FOUND);
        return;
    }
    if (rename && match_count > 1 && !dos_wild(dst.name)) {
        cputs(TXT_RENAME_PATTERN);
        return;
    }
    if (!rename && !ask && (!strcmp(src.name, "*") || !strcmp(src.name, "*.*"))) {
        cputs(TXT_DELETE_ALL);
        if (!confirm_delete()) return;
    }
    for (i = 0; i < match_count; ++i) {
        strcpy(matched, matches[i]);
        if (!krnl_valid_filename(matched)) {
            cputs(TXT_BAD_FILENAME);
            continue;
        }
        if (rename) {
            if (!dos_destination(dst.name, matched, name)) {
                cputs(TXT_BAD_FILENAME);
                continue;
            }
            strcpy(request, "r0:");
            strcat(request, name);
            strcat(request, src.device ? "=" : "=0:");
        } else {
            if (ask) {
                cputs(TXT_DELETE_FILE);
                print_name(matched);
                cputs("?");
                if (!confirm_delete()) continue;
            }
            strcpy(request, "s0:");
        }
        strcat(request, matched);
        KRNL_REQUEST.device = src.device;
        call(KRNL_DISK_COMMAND);
        result = KRNL_REQUEST.result;
        if (!rename) {
            print_name(matched);
            cputs(": ");
        }
        cputs(result == (rename ? 0 : 1) ? (rename ? TXT_RENAMED : TXT_DELETED)
                                         : TXT_DISK_ERROR);
    }
    return;

usage:
    cputs(rename ? TXT_RENAME_USAGE : TXT_DELETE_USAGE);
}

int main(void)
{
    char* args = args_buffer;
    char* verb;
    call(KRNL_ARGS);
    current_drive = KRNL_REQUEST.y;
    strcpy(args, (char*)KRNL_REQUEST.data);
    verb = next_word(&args);
    if (!stricmp(verb,"ren") || !stricmp(verb,"rename")) file_command(args,1);
    else if (!stricmp(verb,"del") || !stricmp(verb,"erase")) file_command(args,0);
    else return 1;
    return 0;
}
