#ifndef CMDOSK_MEMORY_H
#define CMDOSK_MEMORY_H

#define CMDP_BANK0_START 0x7400u
#define CMDP_BANK0_END   0xB800u
/* The bottom of the resident stack reservation holds the shell recall line. */
#define CMDOS_SHELL_HISTORY_START CMDP_BANK0_END
#define CMDOS_SHELL_HISTORY_SIZE 80
#define CMDOS_SHELL_HISTORY ((char*)CMDOS_SHELL_HISTORY_START)
#define CMDP_BANK1_START 0x1000u
#define CMDP_BANK1_END   0xC000u
#define CMDP_BANK1_SIZE  (CMDP_BANK1_END - CMDP_BANK1_START)

#endif
