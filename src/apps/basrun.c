#include "../locale/locale.h"
#include "../kernel/cmdosk-abi.h"
#include "dos-path.h"
#include "../kernel/filename.h"
#include "basic-code.h"
#include "basic-flow.h"
#include <cbm.h>
#include <stdlib.h>
#include <string.h>

#define USAGE "Usage: BASRUN [drive:]name[.prg]"
#define FILE_ERROR "Could not read the PRG file."

static unsigned char code[BASIC_CODE_LIMIT];
static unsigned int size;

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0e00)();
}

static unsigned char load(unsigned char device, const char* name)
{
    unsigned char handle, count, valid = 1;
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = device;
    KRNL_REQUEST.style = CBM_T_PRG;
    call(KRNL_DISK_READ_OPEN);
    handle = KRNL_REQUEST.x;
    if (!handle) return 0;
    for (;;) {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = KRNL_BUFFER_SIZE;
        call(KRNL_DISK_READ);
        count = KRNL_REQUEST.result;
        if (count > KRNL_BUFFER_SIZE || count > sizeof(code) - size) {
            valid = 0;
            break;
        }
        if (!count) break;
        memcpy(code + size, KRNL_REQUEST.data, count);
        size += count;
    }
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = 0;
    call(KRNL_DISK_CLOSE);
    return valid && !KRNL_REQUEST.result;
}

int main(void)
{
    char name[KRNL_FILENAME_MAX + 1];
    char* argument;
    Path path;
    BasicFlow flow;
    unsigned char device, exact;
    call(KRNL_ARGS);
    device = KRNL_REQUEST.y;
    argument = (char*)KRNL_REQUEST.data;
    flow.tag = 0;
    if (FLOW_IN->tag == FLOW_TAG) {
        flow = *FLOW_IN;
        flow.name[KRNL_FILENAME_MAX] = 0;
        strcpy(name, flow.name);
        argument = strrchr(name, '.');
        if (!argument || stricmp(argument, ".bas")) return 1;
        strcpy(argument, ".prg");
        device = flow.drive - 1;
        goto execute_file;
    }
    if (KRNL_REQUEST.x != KRNL_ARGS_DEFAULT) {
        device = KRNL_REQUEST.x;
        strcpy(name, argument);
        goto execute_file;
    }
    exact = !strncmp(argument, "/exact ", 7);
    if (exact) argument += 7;
    if (!dos_path(dos_next_word(&argument), device, 0, &path) ||
        *dos_next_word(&argument) || !krnl_valid_filename(path.name)) {
        basic_vm_message(USAGE);
        basic_vm_wait();
        return 0;
    }
    device = path.device;
    strcpy(name, path.name);
    if (exact) goto execute_file;
    if (!strrchr(name, '.') && strlen(name) <= KRNL_FILENAME_MAX - 4) strcat(name, ".prg");
    if (!strrchr(name, '.') || strcasecmp(strrchr(name, '.'), ".prg")) {
        basic_vm_message(USAGE);
        basic_vm_wait();
        return 0;
    }
execute_file:
    size = 0;
    if (!load(device, name)) {
        basic_vm_message(FILE_ERROR);
        basic_vm_wait();
    } else {
        basic_vm_run(code, size);
        if (basic_run_op == BC_RUN) {
            if (dos_path(basic_run_arg,device,0,&path) && strrchr(path.name,'.') &&
                !stricmp(strrchr(path.name,'.'),".prg")) {
                device=path.device;
                strcpy(name,path.name);
                goto execute_file;
            }
            basic_vm_message(FILE_ERROR);
            basic_vm_wait();
        } else if (basic_run_op) {
            strcpy((char*)KRNL_REQUEST.data + KRNL_SHELL_ARGUMENT_OFFSET,basic_run_arg);
            basic_next(basic_run_op == BC_RUN64 ? "run64.cmd" : "run128.cmd");
            return 0;
        }
    }
    if (flow.tag) {
        *FLOW_OUT = flow;
        basic_next("edit.cmd");
    }
    return 0;
}
