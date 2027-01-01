#ifndef CMDOS_BOOT_H
#define CMDOS_BOOT_H

#define CMDOS_KERNEL_ADDRESS 0x1400u
extern const unsigned long build_tag;
typedef unsigned char (*BootLoader)(const unsigned long*);
typedef unsigned int (*BootStatus)(void);
#define CMDOS_BOOT_LOAD_SHELL (*(BootLoader*)0xB383)
#define CMDOS_BOOT_STATUS (*(BootStatus*)0xB385)

#endif
