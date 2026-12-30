#ifndef CMDOSK_INTERNAL_H
#define CMDOSK_INTERNAL_H

#include "cmdosk-abi.h"
#include "cmdosk-memory.h"
#include "disk-api.h"

extern unsigned char reu_detected, reu_slots, mounted;
extern unsigned char expanded_hardware;
extern const char* cmdp_arguments;
extern unsigned char cmdp_basic_drive;
extern unsigned char current_drive, vdc_vram_kib;
void __fastcall__ krnl_aux_fetch(unsigned int address);
void __fastcall__ krnl_aux_store(unsigned int address);
extern unsigned char shell_active, navi_active;

#define KRNL_BANK1_COMMON_SAVE_SIZE 0x1F7
void krnl_bank1_prepare(unsigned char device);
void krnl_bank1_finish(void);
void krnl_bank1_store(unsigned int address);
void __fastcall__ krnl_bank1_fetch(unsigned int address);
int krnl_bank1_run(unsigned int address);
void krnl_keyboard_editor_keys(unsigned char enable);

#include "../lib/tui.h"
void krnl_service_dispatch(void);
unsigned char krnl_disk_send_command(unsigned char device, const char* command);
void krnl_disk_dispatch(void);
unsigned char __fastcall__ krnl_image_name(const char* name);
unsigned char krnl_in_image(unsigned char device);
void krnl_directory_dispatch(void);
void krnl_directory_close(void);
unsigned char krnl_shell_dispatch(void);
void krnl_disk_finish(void);
unsigned char krnl_disk_busy(void);
void krnl_disk_copy(void);

#endif
