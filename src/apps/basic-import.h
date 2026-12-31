#define IMPORT_LIMIT 28160u
extern unsigned import_size;
extern unsigned char import_tail;
const char* basic_import(unsigned (*read_next)(void),char* buffer,unsigned char dialect);
