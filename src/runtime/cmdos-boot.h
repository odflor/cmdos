#ifndef CMDOS_BOOT_H
#define CMDOS_BOOT_H

#define CMDOS_KERNEL_ADDRESS 0x1300u
#define CMDOS_BOOT_LOAD_SHELL ((unsigned char (*)(void))0xB103)
#define CMDOS_BOOT_STATUS ((void (__fastcall__ *)(unsigned char))0xB106)

#endif
