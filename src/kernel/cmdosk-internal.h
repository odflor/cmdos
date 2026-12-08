#ifndef CMDOSK_INTERNAL_H
#define CMDOSK_INTERNAL_H

#include "cmdosk-abi.h"
#include "cmdosk-memory.h"
#include "disk-api.h"

extern unsigned char reu_detected, reu_slots, mounted;
extern unsigned char expanded_hardware;
extern const char* cmdp_arguments;
extern unsigned char cmdp_basic_drive;
extern unsigned char current_drive;

#define KRNL_BANK1_COMMON_SAVE_SIZE 0x1F7
void krnl_bank1_prepare(unsigned char device);
void krnl_bank1_finish(void);
void krnl_bank1_store(unsigned int address);
void __fastcall__ krnl_bank1_fetch(unsigned int address);
int krnl_bank1_run(unsigned int address);
void krnl_keyboard_editor_keys(unsigned char enable);

void krnl_tui_reset(void);
void krnl_service_dispatch(void);
unsigned char krnl_disk_send_command(unsigned char device, const char* command);
void krnl_tui_text_span(unsigned char x, unsigned char y, unsigned char width,
                   unsigned char style, const unsigned char* text);
/* A null title draws a plain frame for a menu. */
void krnl_tui_box(unsigned char x, unsigned char y, unsigned char width,
             unsigned char height, const char* title, const char* keys);
void krnl_tui_pick_file(void);
void krnl_tui_menu(const char* title);
#define krnl_menu_payload ((unsigned char*)CMDOS_MENU_START)
extern unsigned int krnl_menu_size;
void krnl_tui_menu_chunk(void);
void krnl_disk_dispatch(void);
void krnl_directory_dispatch(void);
void krnl_directory_close(void);
unsigned char krnl_shell_dispatch(void);
void krnl_disk_finish(void);
unsigned char krnl_disk_busy(void);
void krnl_disk_copy(void);

#endif
