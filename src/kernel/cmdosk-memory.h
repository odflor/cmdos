#ifndef CMDOSK_MEMORY_H
#define CMDOSK_MEMORY_H

#define CMDP_BANK0_START 0x7400u
#define CMDP_BANK0_END   0xB800u
/* Fixed resident buffers grow up from the Bank 0 application limit.
 * The resident software stack grows down from $C000 above these buffers. */
#define CMDOS_SHELL_HISTORY_START CMDP_BANK0_END
#define CMDOS_SHELL_HISTORY_SIZE 80
#define CMDOS_SHELL_HISTORY ((char*)CMDOS_SHELL_HISTORY_START)
#define CMDOS_MENU_START (CMDOS_SHELL_HISTORY_START + CMDOS_SHELL_HISTORY_SIZE)
#define CMDP_BANK1_START 0x1000u
#define CMDP_BANK1_END   0xC000u
#define CMDP_BANK1_SIZE  (CMDP_BANK1_END - CMDP_BANK1_START)

#endif
