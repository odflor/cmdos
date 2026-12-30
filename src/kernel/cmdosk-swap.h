#ifndef CMDOSK_SWAP_H
#define CMDOSK_SWAP_H

/* Call with the Bank 1 gate installed and with all file channels closed.
 * The caller owns the capture and restoration of the CPU context.
 * Returns zero on success. Save requires a new .swp name. */
unsigned char krnl_swap_save(const char* name, unsigned int ram_size);
unsigned char krnl_swap_restore(const char* name, unsigned int* ram_size);

unsigned char krnl_swap_available(unsigned char slot);
void krnl_show_transfer(const char* title, unsigned int size);
void __fastcall__ krnl_swap_progress(unsigned int remaining);

#endif
