#ifndef CMDOSK_MEMORY_H
#define CMDOSK_MEMORY_H

extern unsigned char cmdos_shell_start[];
#define CMDOS_SHELL_HISTORY_SIZE 80
extern char cmdos_shell_history[CMDOS_SHELL_HISTORY_SIZE];
/* Last byte of the 128-byte NAVI position area, outside both overlays. */
#define NAVI_BATCH_RETURN (*(unsigned char*)0x0793)
#define CMDP_BANK1_START 0x1000u
#define CMDP_BANK1_END   0xC000u
#define CMDP_BANK1_SIZE  (CMDP_BANK1_END - CMDP_BANK1_START)

#endif
