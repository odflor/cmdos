#ifndef CMDOS_BOOT_H
#define CMDOS_BOOT_H

#define CMDOS_KERNEL_ADDRESS 0x1C01u
#define CMDOS_BOOT_LOAD_SHELL ((unsigned char (*)(void))0xA803)
#define CMDOS_BOOT_STATUS ((void (__fastcall__ *)(unsigned char))0xA806)

#endif
