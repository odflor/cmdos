#ifndef CMDOS_BOOT_H
#define CMDOS_BOOT_H

#define CMDOS_KERNEL_ADDRESS 0x1400u
extern const unsigned long build_tag;
#define CMDOS_BOOT_LOAD_SHELL ((unsigned char (*)(const unsigned long*))0xB383)
#define CMDOS_BOOT_STATUS ((unsigned int (*)(void))0xB386)

#endif
