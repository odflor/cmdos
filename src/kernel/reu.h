#ifndef CMDOS_REU_H
#define CMDOS_REU_H

#define REU_BLOCK_SIZE 512

extern char reu_dir_name[17];
extern unsigned char reu_dir_type;
extern unsigned int reu_dir_size;
void __fastcall__ krnl_reu_dir_read(unsigned char slot);
unsigned char krnl_reu_find(const char* name);
unsigned char krnl_reu_file_transfer(unsigned char slot, unsigned int offset,
                                      void* buffer, unsigned int size, unsigned char command);
unsigned char krnl_reu_delete(unsigned char slot);
unsigned char krnl_reu_rename(unsigned char slot, const char* name);
unsigned int krnl_reu_used_blocks(void);
unsigned int krnl_reu_data_blocks(void);
unsigned char krnl_reu_publish(unsigned char slot, const char* name,
                               unsigned int size, unsigned char type);

#endif
