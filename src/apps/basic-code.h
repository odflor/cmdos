#ifndef CMDOS_BASIC_CODE_H
#define CMDOS_BASIC_CODE_H

/* BASCOMP needs one contiguous output buffer. Runtimes use the rest
 * of their respective arenas for variables and directory snapshots. */
#define BASIC_CODE_LIMIT 19712u
#ifdef BASIC_NATIVE
#define BASIC_ARENA 22528u
#else
#define BASIC_ARENA 22016u
#endif
#define BASIC_HEADER "\x00\x10\x43\x42\x50\x02"
#define BASIC_HEADER_SIZE 6
#define BASIC_VARS 96
enum { BT_SINGLE, BT_INTEGER, BT_BYTE, BT_STRING };
#define BASIC_MAX_LABELS 256

#define BASIC_BLOCKS 32

enum {
    BC_END, BC_PUSH, BC_LOAD, BC_STORE, BC_GET, BC_PUT,
    BC_ADD, BC_SUB, BC_MUL, BC_DIV, BC_MOD, BC_NEG,
    BC_EQ, BC_NE, BC_LT, BC_LE, BC_GT, BC_GE,
    BC_JUMP, BC_IF, BC_CALL, BC_RETURN, BC_PRINT, BC_NEWLINE,
    BC_CLEAR, BC_LOCATE, BC_KEY, BC_RND,
    BC_FALSE, BC_FOR, BC_NEXT, BC_SLEEP, BC_DIM, BC_RESET, BC_ERASE, BC_DECIMAL, BC_STRING,
    /* Leave the former launcher slots unused in p-code v2. */
    BC_RUN, BC_DIRECTORY = BC_RUN + 3, BC_UBOUND, BC_WINDOW, BC_ATTRIBUTE,
    BC_U16, BC_PEEK, BC_POKE, BC_LEN, BC_ASC, BC_CHR,
    BC_LEFT, BC_RIGHT, BC_MID, BC_STR, BC_VAL
};

unsigned int basic_compile(unsigned int (*read_byte)(unsigned int),
                           unsigned char* output,
                           void (*progress)(void));
extern unsigned char basic_target;
extern const char* basic_error;
extern unsigned int basic_error_line;
extern unsigned int basic_error_offset;
extern char basic_run_arg[80];
extern unsigned char basic_run_op;
void basic_vm_run(unsigned char* program, unsigned int length);
void basic_vm_message(const char* text);
void basic_vm_wait(void);

#endif
