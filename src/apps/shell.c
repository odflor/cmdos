#include "../locale/locale.h"
#include <cbm.h>
#include <conio.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include "../kernel/cmdosk-abi.h"
#include "../kernel/cmdosk-memory.h"
#define DOS_SHELL_MATCH_SCRATCH
#define DOS_FILE_PATTERNS
#include "dos-path.h"


#define CMDLINE_SIZE CMDOS_SHELL_HISTORY_SIZE
#define REU_DRIVE 0

static unsigned char current_drive, volume_slots, volume_mounted;
static char command_line[CMDLINE_SIZE];
static int last_exit_code;
static void (*const service)(void) = (void (*)(void))0x0E00;

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    service();
}

#include "dos-directory.h"

static void write_text(const char* text, unsigned char raw)
{
    KRNL_REQUEST.count = strlen(text);
    memcpy(KRNL_REQUEST.data, text, KRNL_REQUEST.count);
    KRNL_REQUEST.style = raw;
    call(KRNL_CONSOLE_WRITE);
}

static void put_char(char character)
{
    KRNL_REQUEST.count = 1;
    KRNL_REQUEST.data[0] = character;
    KRNL_REQUEST.style = 0;
    call(KRNL_CONSOLE_WRITE);
}

static unsigned char read_key(void)
{
    call(KRNL_KEY_READ);
    return KRNL_REQUEST.result;
}

#define cputs(text) write_text(text, 0)
#define cputc put_char
#define cgetc read_key

static void cursor_state(unsigned char enabled)
{
    KRNL_REQUEST.style = 2;
    KRNL_REQUEST.x = enabled;
    call(KRNL_CONSOLE_POSITION);
}

static void position(unsigned char x, unsigned char y)
{
    KRNL_REQUEST.x = x;
    KRNL_REQUEST.y = y;
    KRNL_REQUEST.style = 1;
    call(KRNL_CONSOLE_POSITION);
}

static char letter_for(unsigned char device)
{
    return device ? (char)('A' + (device - 8)) : 'M';
}

static void print_unsigned(unsigned long value, unsigned char width, char pad)
{
    char digits[11];
    unsigned char length;

    ultoa(value, digits, 10);
    length = strlen(digits);
    while (length < width) {
        cputc(pad);
        ++length;
    }
    cputs(digits);
}

static void print_drive(void)
{
    cputc(letter_for(current_drive));
    cputc(':');
}

static void uppercase(char* text)
{
    while (*text) {
        if (*text >= 'a' && *text <= 'z') {
            *text = (char)(*text - ('a' - 'A'));
        }
        ++text;
    }
}

static void trim_left(char** text)
{
    while (**text == ' ' || **text == '\t') {
        ++(*text);
    }
}

static void trim_right(char* text)
{
    unsigned int length = (unsigned int)strlen(text);

    while (length > 0 &&
           (text[length - 1] == ' ' || text[length - 1] == '\t')) {
        text[--length] = '\0';
    }
}

static const char* file_type(unsigned char type)
{
    switch (type) {
        case KRNL_CACHE_TYPE: return "CCH";
        case KRNL_SWAP_TYPE: return "SWP";
        case CBM_T_PRG: return "PRG";
        case CBM_T_SEQ: return "SEQ";
        case CBM_T_USR: return "USR";
        case CBM_T_REL: return "REL";
        case CBM_T_DIR: return "DIR";
        case CBM_T_HEADER: return "HDR";
        default: return "???";
    }
}

static void directory_error(unsigned char error, const char* action)
{
    cputs(TXT_ERROR_PREFIX);
    print_unsigned(error, 0, ' ');
    cputs(TXT_ERROR_ACTION);
    cputs(action);
    cputs(TXT_ERROR_DRIVE);
    print_drive();
    cputs(".\r\n");
}

static void print_kib(unsigned long whole, unsigned int fraction,
                      unsigned char width, unsigned char parentheses)
{
    char digits[11];
    unsigned char length;

    if (fraction == 100) {
        ++whole;
        fraction = 0;
    }
    ultoa(whole, digits, 10);
    length = strlen(digits) + 3 + (parentheses ? 2 : 0);
    while (length++ < width) cputc(' ');
    if (parentheses) cputc('(');
    cputs(digits);
    cputc('.');
    print_unsigned(fraction, 2, '0');
    if (parentheses) cputc(')');
}

static void print_block_size(unsigned long blocks, unsigned char width)
{
    /* 254 bytes of file data per block. Split blocks * 127 / 512
       so the intermediate products fit in a 16-bit unsigned int. */
    unsigned int remainder = ((unsigned int)blocks & 511) * 127;
    unsigned long whole = (blocks >> 9) * 127 + (remainder >> 9);
    unsigned int fraction = ((remainder & 511) * 100 + 256) >> 9;

    if (width) {
        print_kib(whole, fraction, width, 1);
    } else {
        cputs(" (");
        print_kib(whole, fraction, 0, 0);
        cputs(" KiB)");
    }
}


static void show_directory(const Path* path, unsigned char bare,
                           unsigned char paged, unsigned char wide)
{
    unsigned char result, type, used = 0, rows = 0, column = 0, padding;
    unsigned char device = path->device;
    unsigned int size, free_blocks;
    unsigned long used_blocks = 0;
    char name[17];

    if (!bare && device) {
        cputs(TXT_DIR_IEC);
        cputc(letter_for(device));
        cputs(":\r\n");
    } else if (!bare) {
        cputs(TXT_DIR_M);
    }
    KRNL_REQUEST.y = device;
    call(KRNL_DIR_OPEN);
    result = KRNL_REQUEST.result;
    if (result) {
        directory_error(result, "DIR");
        return;
    }

    if (!bare && device) {
        /* The header is already in the mailbox, including PETSCII controls. */
        KRNL_REQUEST.style = 1;
        call(KRNL_CONSOLE_WRITE);
        cputs("\r\n\r\n");
    }
    if (!bare && !wide) cputs(TXT_DIR_HEADINGS);
    for (;;) {
        call(KRNL_DIR_NEXT);
        result = KRNL_REQUEST.result;
        type = KRNL_REQUEST.style;
        size = KRNL_REQUEST.data[17] | ((unsigned int)KRNL_REQUEST.data[18] << 8);
        if (result) break;
        memcpy(name, KRNL_REQUEST.data, sizeof(name));
        if (*path->name && !dos_match(path->name, name)) continue;
        if (paged && rows == 17 && !column) {
            cputs(TXT_DIR_NEXT_PAGE);
            if (cgetc() == CH_ESC) {
                cputs("\r\n");
                call(KRNL_DIR_CLOSE);
                return;
            }
            cputs("\r\n");
            rows = 0;
        }
        if (!wide || !column) ++rows;
        ++used;
        if (bare) {
            write_text(name, 1);
            cputs("\r\n");
            continue;
        }
        if (wide) {
            if (device) used_blocks += size;
            write_text(name, 1);
            if (++column == 4) {
                cputs("\r\n");
                column = 0;
            } else {
                for (padding = strlen(name); padding < 19; ++padding) cputc(' ');
            }
            continue;
        }
        if (device) {
            used_blocks += size;
            print_unsigned(size, 6, ' ');
            cputc(' ');
            print_block_size(size, 10);
        } else {
            print_unsigned((size >> 9) + ((size & 511) != 0), 6, ' ');
            cputc(' ');
            print_kib(size >> 10, ((size & 1023) * 25 + 128) >> 8, 10, 1);
        }
        cputs("  ");
        cputs(file_type(type));
        cputs("   \"");
        write_text(name, device != 0);
        cputs("\"\r\n");
    }
    free_blocks = KRNL_REQUEST.data[19] | ((unsigned int)KRNL_REQUEST.data[20] << 8);
    call(KRNL_DIR_CLOSE);
    if (column) cputs("\r\n");
    if (result != KRNL_DIR_END) {
        cputs(TXT_DIR_INCOMPLETE);
    } else if (!used && *path->name) {
        cputs(TXT_FILE_NOT_FOUND);
    } else if (bare) {
        return;
    } else if (device) {
        cputs("\r\n");
        print_unsigned(used_blocks, 0, ' ');
        cputs(TXT_BLOCKS_USED);
        print_block_size(used_blocks, 0);
        cputs("\r\n");
        print_unsigned(size, 0, ' ');
        cputs(TXT_BLOCKS_FREE);
        print_block_size(size, 0);
        cputs("\r\n");
    } else {
        if (used) cputs("\r\n");
        print_unsigned(size >> 1, 0, ' ');
        if (size & 1) cputs(".5");
        cputs(TXT_KIB_USED);
        free_blocks -= size;
        print_unsigned(free_blocks >> 1, 0, ' ');
        if (free_blocks & 1) cputs(".5");
        cputs(TXT_KIB_FREE);
    }
}

static void request_run(unsigned char device, const char* name,
                        const char* arguments, unsigned char flags)
{
    strcpy((char*)KRNL_REQUEST.data, name);
    strcpy((char*)KRNL_REQUEST.data + KRNL_SHELL_ARGUMENT_OFFSET, arguments);
    KRNL_REQUEST.x = KRNL_SHELL_RUN;
    KRNL_REQUEST.y = device;
    KRNL_REQUEST.style = flags;
    call(KRNL_SHELL_ACTION);
}

static void select_drive(unsigned char drive)
{
    KRNL_REQUEST.y = drive;
    call(KRNL_SHELL_DRIVE);
    current_drive = drive;
    cputs(TXT_ACTIVE_DRIVE);
    print_drive();
    cputs(TXT_DRIVE_DEVICE);
    print_unsigned(current_drive, 0, ' ');
    cputs(")\r\n");
}

static void prompt(void)
{
    cputs("CMD-OS ");
    print_drive();
    cputs("> ");
}

static unsigned char read_command(void)
{
    unsigned char length = 0, recalled, key, x, y, saved_x, saved_y;

    cursor_state(1);
    for (;;) {
        KRNL_REQUEST.style = 0;
        call(KRNL_CONSOLE_POSITION);
        saved_x = KRNL_REQUEST.x;
        saved_y = KRNL_REQUEST.y;
        call(KRNL_SHELL_KEY);
        key = KRNL_REQUEST.result;
        if (KRNL_REQUEST.count) {
            if (KRNL_REQUEST.count == 1) {
                if (length) {
                    position(saved_x >= length ? saved_x - length
                                               : KRNL_TUI_WIDTH + saved_x - length,
                             saved_y - (saved_x < length));
                    command_line[length] = 0;
                    cputs(command_line);
                }
                position(saved_x, saved_y);
                cursor_state(1);
                continue;
            }
            if (KRNL_REQUEST.count == 3) return 0;
            position(saved_x, saved_y);
            cputs("\r\n");
            cursor_state(0);
            KRNL_REQUEST.x = KRNL_SHELL_SESSIONS;
            call(KRNL_SHELL_ACTION);
            return 0;
        }
        if (key == CH_CURS_LEFT && !length && current_drive) {
            strcpy(command_line, "cd ..");
            length = 5;
            cputs(command_line);
            break;
        }
        if (key == 0x84) {
            strcpy(command_line, "HELP");
            length = 4;
            break;
        }
        if (key == CH_F3) {
            if (!cmdos_shell_history[0]) continue;
            strcpy(command_line, cmdos_shell_history);
            recalled = strlen(command_line);
            x = saved_x >= length ? saved_x - length : KRNL_TUI_WIDTH + saved_x - length;
            y = saved_y - (saved_x < length);
            if (recalled < length) {
                position(x, y);
                while (length--) cputc(' ');
            }
            position(x, y);
            cputs(command_line);
            length = recalled;
            continue;
        }
        if (key == CH_ENTER || key == 10) break;
        if (key == CH_DEL || key == '\b') {
            if (!length) continue;
            --length;
            KRNL_REQUEST.style = 0;
            call(KRNL_CONSOLE_POSITION);
            x = KRNL_REQUEST.x;
            y = KRNL_REQUEST.y;
            if (x) --x;
            else {
                x = KRNL_TUI_WIDTH - 1;
                --y;
            }
            position(x, y);
            cputc(' ');
            position(x, y);
        } else if (length < CMDLINE_SIZE - 1 && ((key >= 32 && key <= 127) || key >= 160)) {
            command_line[length++] = key;
            cputc(key);
        }
    }
    command_line[length] = 0;
    cputs("\r\n");
    cursor_state(0);
    return 1;
}

static void format_reu_volume(unsigned char force)
{
    unsigned char key;

    if (!volume_slots) {
        cputs(TXT_REU_REQUIRED);
        return;
    }
    if (volume_mounted && !force) {
        cputs(TXT_ALREADY_MOUNTED);
        return;
    }

    cputs(TXT_FORMAT_ASK);
    do {
        key = cgetc();
    } while (key != CMDOS_YES_LOWER && key != CMDOS_YES_UPPER && key != 'n' && key != 'N' && key != CH_ESC);
    cputs("\r\n");
    if (key != CMDOS_YES_LOWER && key != CMDOS_YES_UPPER) {
        cputs(TXT_FORMAT_CANCEL);
        return;
    }
    KRNL_REQUEST.style = force;
    call(KRNL_SHELL_FORMAT);
    volume_mounted = KRNL_REQUEST.result;
    cputs(volume_mounted ? TXT_FORMAT_DONE : TXT_FORMAT_FAILED);
}

#define next_word dos_next_word

static void directory_command(char* args)
{
    Path path;
    const char* pattern = "";
    char* word;
    unsigned char bare = 0, paged = 0, wide = 0;

    while (*(word = next_word(&args))) {
        if (!strcmp(word, "/b") || !strcmp(word, "/B")) bare = 1;
        else if (!strcmp(word, "/p") || !strcmp(word, "/P")) paged = 1;
        else if (!strcmp(word, "/w") || !strcmp(word, "/W")) wide = 1;
        else if (!*pattern) pattern = word;
        else goto usage;
    }
    if (dos_path(pattern, current_drive, 1, &path)) {
        show_directory(&path, bare, paged, wide && !bare);
        return;
    }
usage:
    cputs(TXT_DIR_USAGE);
}

#include "dos-files.h"
#include "dos-batch.h"

static void request_command(char* command, unsigned char flags, unsigned char nested)
{
    char* name = next_word(&command);
    Path path;

    trim_left(&command);
    if (!*name) {
        cputs(nested ? TXT_BATCH_CALL : TXT_RUN_USAGE);
    } else if (!dos_path(name, current_drive, 0, &path) || dos_wild(path.name)) {
        cputs(TXT_BAD_NAME);
    } else if (!batch_start(&path, command, nested)) {
        if (nested) cputs(TXT_BATCH_CALL);
        else
            request_run(path.device, path.name, command, strpbrk(name, ":/") ? flags | KRNL_RUN_EXPLICIT : flags);
    }
}

static void device_command(char* args, unsigned char cd)
{
    Path path;
    char* text = (char*)KRNL_REQUEST.data;
    char prefix[3] = "";
    unsigned char change = 0;
    unsigned char length;

    trim_left(&args);
    if (cd && !strncasecmp(args, "/d ", 3)) {
        change = 1;
        args += 3;
        trim_left(&args);
    }
    if (*args && args[1] == ':' && strchr("abcdABCDmM.", *args)) {
        memcpy(prefix, args, 2);
        args += 2;
        trim_left(&args);
    }
    if (!dos_path(prefix, current_drive, 1, &path) || (!cd && !path.device)) {
        cputs(cd ? "CD [drive:][path]\r\n" : "DOS [drive:] [DOS command]\r\n");
        return;
    }
    length = strlen(args);
    if (*args == '"') {
        if (length < 2 || args[length - 1] != '"') {
            cputs(TXT_BAD_NAME);
            return;
        }
        args[length - 1] = 0;
        ++args;
    } else if (cd && args[strspn(args,
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-./\x5c")]) {
        cputs(TXT_BAD_NAME);
        return;
    }
    if (cd) {
        char* p;
        for (p=args; *p; ++p) if (*p == 0x5c) *p='/';
        if (!path.device) {
            if (!volume_mounted) cputs(TXT_M_UNFORMATTED);
            else if (*args && strcmp(args,".") && strcmp(args,"/"))
                cputs("M: has no folders.\r\n");
            else {
                if (change) {
                    KRNL_REQUEST.y = 0;
                    call(KRNL_SHELL_DRIVE);
                }
                cputs("M:/\r\n");
            }
            return;
        }
        if (!*args || !strcmp(args,".")) {
            KRNL_REQUEST.y = path.device;
            call(KRNL_CWD);
            strcpy(command_line,text);
            if (change) select_drive(path.device);
            cputc(letter_for(path.device));
            cputs(":/");
            cputs(command_line);
            cputs("\r\n");
            return;
        }
        if (strpbrk(args,"*?:,=\"")) {
            cputs(TXT_BAD_NAME);
            return;
        }
        KRNL_REQUEST.device = path.device;
        if (*args == '/') {
            strcpy(text,"cd//");
            call(KRNL_IEC_COMMAND);
            if (KRNL_REQUEST.result == 30) {
                /* VICE filesystem and similar devices only accept CD:leaf. */
                for (;;) {
                    KRNL_REQUEST.y = path.device;
                    call(KRNL_CWD);
                    if (!*text) break;
                    strcpy(text,"cd:\x5f");
                    call(KRNL_IEC_COMMAND);
                    if (KRNL_REQUEST.result) goto reply;
                }
            } else if (KRNL_REQUEST.result) goto reply;
        }
        while (*args) {
            while (*args == '/') ++args;
            if (!*args) break;
            p = strchr(args,'/');
            if (p) *p = 0;
            if (strcmp(args,".")) {
                strcpy(text,"cd:");
                strcat(text,!strcmp(args,"..") ? "\x5f" : args);
                call(KRNL_IEC_COMMAND);
                if (KRNL_REQUEST.result) goto reply;
            }
            if (!p) break;
            args = p+1;
        }
        if (change) select_drive(path.device);
        return;
    }
    strcpy(text,args);
    KRNL_REQUEST.device = path.device;
    call(KRNL_IEC_COMMAND);
reply:
    cputs(*text ? text : "Device not ready");
    cputs("\r\n");
}

static unsigned char keyword(const char* line, const char* verb)
{
    unsigned char n = strlen(verb);
    return !strncmp(line,verb,n) && (!line[n] || line[n]==' ');
}

static void execute_command(char* command)
{
    char command_upper[CMDLINE_SIZE];
    char* args;
    unsigned char key;

    trim_left(&command);
    trim_right(command);
    strcpy(command_upper, command);
    uppercase(command_upper);

    if (!*command || (batch_active && *command == ':') ||
        keyword(command_upper,"REM")) return;
    if (keyword(command_upper,"DOS")) {
        device_command(command + 3,0);
    } else if (!strncmp(command_upper,"CD",2) &&
               (!command[2] || strchr(" /\x5c",command[2]) || !strcmp(command+2,"..") || !strcmp(command+2,"."))) {
        device_command(command + 2,1);
    } else if (!strcmp(command_upper, "ECHO ON") || !strcmp(command_upper, "ECHO OFF")) {
        if (batch_active) {
            batch.echo = command_upper[6] == 'N';
            batch_state(KRNL_BATCH_PUT);
        }
    } else if (!strcmp(command_upper, "ECHO")) {
        cputs(!batch_active || batch.echo ? TXT_BATCH_ECHO_ON : TXT_BATCH_ECHO_OFF);
    } else if (!strncmp(command_upper, "ECHO ", 5) || !strcmp(command_upper, "ECHO.")) {
        if (command[4] == ' ') cputs(command + 5);
        cputs("\r\n");
    } else if (keyword(command_upper,"CALL")) {
        request_command(command + 4, 0, 1);
    } else if (!strcmp(command_upper, "PAUSE")) {
        cputs(TXT_BATCH_PAUSE);
        key = cgetc();
        cputs("\r\n");
        if (batch_active && (key == CH_STOP || key == CH_ESC))
            batch_state(KRNL_BATCH_CLEAR);
    } else if (!strncmp(command_upper, "IF ", 3)) {
        batch_if(command + 3);
    } else if (batch_active && keyword(command_upper,"GOTO")) {
        args = command + 4;
        trim_left(&args);
        batch_goto(args);
    } else if (batch_active && !strcmp(command_upper, "SHIFT")) {
        if (batch.shift < sizeof(batch.arguments)) ++batch.shift;
        batch_state(KRNL_BATCH_PUT);
    } else if (keyword(command_upper,"DIR")) directory_command(command + 3);
    else if (keyword(command_upper,"RUN")) {
        request_command(command + 3, 0, 0);
    } else if (keyword(command_upper,"RUN128") ||
               keyword(command_upper,"RUN64")) {
        args = command + (command_upper[3] == '6' ? 5 : 6);
        trim_left(&args);
        request_run(SYSTEM_DEVICE, command_upper[3] == '6' ? "run64.cmd" : "run128.cmd", args, KRNL_RUN_SYSTEM);
    } else if (keyword(command_upper, "HELP")) {
        request_run(SYSTEM_DEVICE, "help.cmd", command+4, KRNL_RUN_QUIET_STATUS | KRNL_RUN_SYSTEM);
    } else if (!strcmp(command_upper, "STATUS")) {
        if (last_exit_code < 0) cputc('-');
        print_unsigned(last_exit_code < 0 ? -(long)last_exit_code : last_exit_code, 0, ' ');
        cputs("\r\n");
    } else if (!strcmp(command_upper, "CLS")) {
        call(KRNL_CONSOLE_CLEAR);
    } else if (!strcmp(command_upper, "VER")) {
        request_run(SYSTEM_DEVICE,"ver.cmd","",KRNL_RUN_SYSTEM | KRNL_RUN_QUIET_STATUS);
    } else if (!strcmp(command_upper, "EXIT")) {
        KRNL_REQUEST.x = KRNL_SHELL_EXIT;
        call(KRNL_SHELL_ACTION);
    } else if (command_upper[0] >= 'A' && command_upper[0] <= 'D' &&
               command_upper[1] == ':' && !command_upper[2]) {
        select_drive(command_upper[0] - 'A' + 8);
    } else if (keyword(command_upper,"COPY")) {
        file_command(command + 4, FILE_COPY);
    } else if (keyword(command_upper,"DEL") ||
               keyword(command_upper,"ERASE") ||
               keyword(command_upper,"REN") ||
               keyword(command_upper,"RENAME")) {
        args = strchr(command,' ');
        file_command(args ? args : command+strlen(command), command_upper[0] == 'R' ? FILE_RENAME : FILE_DELETE);
    } else if (!strcmp(command_upper, "M:")) {
        if (volume_mounted) {
            KRNL_REQUEST.y = REU_DRIVE;
            call(KRNL_SHELL_DRIVE);
            cputs(TXT_ACTIVE_DRIVE_M);
        } else if (volume_slots) {
            cputs(TXT_M_UNFORMATTED);
        } else {
            call(KRNL_REU_STATUS);
            cputs(KRNL_REQUEST.result ? TXT_REU_TOO_SMALL
                                     : TXT_REU_ABSENT);
        }
    } else if (!strcmp(command_upper, "FORMAT M:")) format_reu_volume(0);
    else if (!strcmp(command_upper, "FORMAT M: /F")) format_reu_volume(1);
    else request_command(command, KRNL_RUN_IMPLICIT, 0);
}

void main(void)
{
    char expanded[CMDLINE_SIZE];
    char* command;
    unsigned char echo;

    call(KRNL_SHELL_STATE);
    current_drive = KRNL_REQUEST.y;
    volume_mounted = KRNL_REQUEST.result;
    volume_slots = KRNL_REQUEST.count;
    last_exit_code = (int)(KRNL_REQUEST.data[0] | ((unsigned int)KRNL_REQUEST.data[1] << 8));

    batch_active = batch_next();
    if (!batch_active) {
        if (NAVI_BATCH_RETURN) {
            cputs(TXT_BATCH_PAUSE);
            cgetc();
            request_run(SYSTEM_DEVICE, "navi", "", KRNL_RUN_SYSTEM);
            return;
        }
        prompt();
        if (read_command() && command_line[strspn(command_line, " \t")]) {
            strcpy(cmdos_shell_history, command_line);
            execute_command(command_line);
        }
        return;
    }
    command = command_line;
    trim_left(&command);
    if (!*command || *command == ':') return;
    echo = batch.echo && *command != '@';
    if (*command == '@') ++command;
    if (!batch_expand(expanded, command)) {
        cputs(TXT_BATCH_READ);
        batch_state(KRNL_BATCH_POP);
        return;
    }
    if (echo) {
        prompt();
        cputs(expanded);
        cputs("\r\n");
    }
    execute_command(expanded);
}

