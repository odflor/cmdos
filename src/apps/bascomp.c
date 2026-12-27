#include "../lib/tui.h"
#include "../locale/locale.h"
#include "basic-code.h"
#include "basic-flow.h"
#include "file-progress.h"
#include <cbm.h>
#include <stdlib.h>

#define TEMP "cmdos-prg.tmp"
#define BACKUP "cmdos-prg.bak"
#define SOURCE_LIMIT 28160u
static BasicFlow flow;
static unsigned char device, handle, compiled[BASIC_CODE_LIMIT];
static char output[17], message[48];
static unsigned char source[256], last_cr, read_error;
static unsigned int loaded;

static unsigned char call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0e00)();
    return KRNL_REQUEST.result;
}

static unsigned char open_file(const char* name, unsigned char write, unsigned char type)
{
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = device;
    KRNL_REQUEST.style = type;
    call(write ? KRNL_DISK_WRITE_OPEN : KRNL_DISK_READ_OPEN);
    handle = KRNL_REQUEST.x;
    return handle;
}

static unsigned char close_file(unsigned char abort)
{
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = abort;
    return call(KRNL_DISK_CLOSE);
}

static unsigned char command(const char* prefix, const char* name)
{
    strcpy((char*)KRNL_REQUEST.data, prefix);
    strcat((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.device = device;
    return call(KRNL_DISK_COMMAND);
}

/* Keep two blocks so keyword lookahead can rewind across a read boundary.
 * Offset and line numbering use the same CR normalization as EDIT. */
static unsigned int read_byte(unsigned int pos)
{
    unsigned char n, i, b;
    if (loaded > pos && loaded - pos > sizeof(source)) goto failed;
    while (pos >= loaded) {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = KRNL_BUFFER_SIZE;
        n = call(KRNL_DISK_READ);
        if (n > KRNL_BUFFER_SIZE) goto failed;
        if (!n) return 256;
        for (i = 0; i < n; ++i) {
            b = KRNL_REQUEST.data[i];
            if (b != 10 || !last_cr) {
                if (loaded == SOURCE_LIMIT) goto failed;
                source[(unsigned char)loaded++] = b == 10 ? 13 : b;
            }
            last_cr = b == 13;
        }
        file_progress_tick();
    }
    return source[(unsigned char)pos];
failed:
    read_error = 1;
    return 256;
}

static unsigned int compile(void)
{
    unsigned int size;
    if (!open_file(flow.name, 0, CBM_T_SEQ)) return 0;
    file_progress_start(flow.name, 2);
    size = basic_compile(read_byte, compiled, file_progress_tick);
    if (close_file(0) || read_error) return 0;
    if (!size) {
        strcpy(message, basic_error);
        strcat(message, " at line ");
        utoa(basic_error_line, message + strlen(message), 10);
        FLOW_POSITION(&flow, basic_error_offset);
    }
    return size;
}

/* Publish only a fully written PRG. Keep the original until rename succeeds. */
static const char* publish(unsigned int size)
{
    unsigned int pos = 0;
    unsigned char n, replace, failed = 0;
    char rename[26];
    file_progress_start(output, 3);
    replace = open_file(output, 0, CBM_T_PRG);
    if (replace && close_file(0)) return "Cannot close existing PRG";
    if (!open_file(TEMP, 1, CBM_T_PRG)) return TXT_EDIT_TEMP_FAILED;
    while (pos < size) {
        n = size-pos > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : size-pos;
        memcpy(KRNL_REQUEST.data, compiled+pos, n);
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = n;
        if (call(KRNL_DISK_WRITE)) {
            failed = 1;
            break;
        }
        pos += n;
        file_progress_tick();
    }
    if (close_file(failed) || failed) {
        command("s0:", TEMP);
        return TXT_EDIT_WRITE_FAILED;
    }
    if (replace && command("r0:" BACKUP "=0:", output)) {
        command("s0:", TEMP);
        return TXT_EDIT_BACKUP_FAILED;
    }
    strcpy(rename, "r0:");
    strcat(rename, output);
    strcat(rename, "=0:");
    if (command(rename, TEMP)) {
        if (replace && command(rename, BACKUP)) return "Recover from " BACKUP;
        command("s0:", TEMP);
        return TXT_EDIT_SAVE_FAILED;
    }
    if (replace && command("s0:", BACKUP) > 1) return "Saved; " BACKUP " remains";
    return 0;
}

int main(void)
{
    unsigned int size;
    char* ext;
    const char* error = "Usage: BASCOMP [drive:]name[.bas]";
    krnl_tui_clear();
    call(KRNL_ARGS);
    if (FLOW_IN->tag == FLOW_TAG) {
        flow = *FLOW_IN;
        flow.name[16] = 0;
        device = flow.drive-1;
    } else {
        KRNL_REQUEST.style = 0;
        if (!call(KRNL_PATH)) goto notice;
        device = KRNL_REQUEST.y;
        strcpy(flow.name, (char*)KRNL_REQUEST.data);
        if (!strrchr(flow.name, '.') && strlen(flow.name)<=12) strcat(flow.name, ".bas");
    }
    strcpy(output, flow.name);
    ext = strrchr(output, '.');
    if (!ext || stricmp(ext, ".bas")) goto notice;
    strcpy(ext, ".prg");
    size = compile();
    if (!size) {
        error = *message ? message : "Cannot read source or source too large";
        goto notice;
    }
    error = publish(size);
    if (!error && flow.action == FLOW_RUN) {
        *FLOW_OUT = flow;
        basic_next("basrun.cmd");
        return 0;
    }
    if (!error) {
        strcpy(message, "Compiled: ");
        strcat(message, output);
    }
notice:
    krnl_tui_clear();
    tui_dialog(" BASCOMP", error ? error : message, TXT_RETURN_KEY, 0);
    tui_application_key();
    if (flow.tag) {
        *FLOW_OUT = flow;
        basic_next("edit.cmd");
    }
    return error != 0;
}
