#include <string.h>
#include <conio.h>
#include "cmdosk-internal.h"
#include "cmdosk-swap.h"
#include "cmdosk-context.h"
#include "cmdosk-memory.h"
#include "reu.h"
#include "../locale/locale.h"
#include "../runtime/cmdos-progress.h"

#define HEADER_SIZE 16
#define SWAP_LAYOUT (3 + CMDOS_LANGUAGE_ID)
#define PROGRESS_X 16
#define PROGRESS_WIDTH CMDOS_PROGRESS_WIDTH

static unsigned char progress_pages, progress_width;
static unsigned char header[HEADER_SIZE];

/* KSWP identifies snapshots tied to the kernel ABI. */
static const unsigned char signature[] = {0x4B, 0x53, 0x57, 0x50, KRNL_ABI_VERSION,
    (unsigned char)KRNL_CONTEXT_SIZE, KRNL_CONTEXT_SIZE >> 8};
const unsigned long build_tag = CMDOS_BUILD_TAG;

void krnl_show_transfer(const char* title, unsigned int size)
{
    /* Callers validate a nonzero payload of at most 176 pages. */
    progress_pages = (size + 255) >> 8;
    progress_width = 0;
    krnl_tui_box(PROGRESS_X, 10, PROGRESS_WIDTH + 2, 6, title, "");
    textcolor(COLOR_GRAY2);
    chlinexy(PROGRESS_X + 1, 13, PROGRESS_WIDTH);
    krnl_swap_progress(size);
}

void __fastcall__ krnl_swap_progress(unsigned int remaining)
{
    static unsigned char done, width, percent;
    done = progress_pages - ((remaining + 255) >> 8);
    width = done * PROGRESS_WIDTH / progress_pages;
    percent = done * 100 / progress_pages;

    gotoxy(PROGRESS_X + 1 + progress_width, 13);
    revers(1);
    while (progress_width < width) {
        textcolor(cmdos_colors[(progress_width / CMDOS_PROGRESS_STRIPE) & 7]);
        cputc(' ');
        ++progress_width;
    }
    revers(0);
    textcolor(KRNL_TUI_POPUP);
    gotoxy(38,14);
    if (percent == 100) cputs("100");
    else {
        cputc(' ');
        cputc(percent < 10 ? ' ' : '0' + percent / 10);
        cputc('0' + percent % 10);
    }
    cputc('%');
}

unsigned char krnl_swap_save(const char* name, unsigned int ram_size)
{
    unsigned char slot;
    unsigned char padding[REU_BLOCK_SIZE - HEADER_SIZE - KRNL_CONTEXT_SIZE];

    if (!mounted || !ram_size || ram_size > CMDP_BANK1_SIZE ||
        krnl_reu_find(name) || !(slot = krnl_reu_find(""))) return 1;
    krnl_show_transfer(TXT_SESSION_SAVING, ram_size);
    memcpy(header, signature, sizeof(signature));
    header[7] = header[8] = 0;
    header[9] = ram_size;
    header[10] = ram_size >> 8;
    header[11] = SWAP_LAYOUT;
    memcpy(header + 12, &build_tag, sizeof(build_tag));

    if (!krnl_reu_file_transfer(slot, 0, header, HEADER_SIZE, 0x90) ||
        !krnl_reu_file_transfer(slot, HEADER_SIZE, cmdosk_context, KRNL_CONTEXT_SIZE, 0x90))
        goto failed;

    /* The first block holds only metadata. Pad it so either device can
     * transfer the payload directly from the following block. */
    memset(padding, 0, sizeof(padding));
    if (!krnl_reu_file_transfer(slot, HEADER_SIZE + KRNL_CONTEXT_SIZE, padding,
                                sizeof(padding), 0x90)) goto failed;
    if (krnl_reu_swap_payload(slot, ram_size, 0x90) &&
        krnl_reu_publish(slot, name, REU_BLOCK_SIZE + ram_size, KRNL_SWAP_TYPE)) return 0;
failed:
    krnl_reu_delete(slot);
    return 1;
}

static unsigned int read_swap_size(unsigned char slot)
{
    unsigned int ram_size;

    if (reu_dir_size <= REU_BLOCK_SIZE ||
        !krnl_reu_file_transfer(slot, 0, header, HEADER_SIZE, 0x91) ||
        memcmp(header, signature, sizeof(signature)) || header[11] != SWAP_LAYOUT ||
        memcmp(header + 12, &build_tag, sizeof(build_tag))) return 0;
    ram_size = header[9] | ((unsigned int)header[10] << 8);
    if (!ram_size || ram_size > CMDP_BANK1_SIZE ||
        reu_dir_size != REU_BLOCK_SIZE + ram_size) return 0;
    return ram_size;
}

unsigned char krnl_swap_available(unsigned char slot)
{
    return read_swap_size(slot + 1) != 0;
}

unsigned char krnl_swap_restore(const char* name, unsigned int* ram_size)
{
    unsigned int size;
    unsigned char slot;

    if (!mounted ||
        !(slot = krnl_reu_find(name)) || reu_dir_type != KRNL_SWAP_TYPE) return 1;
    size = read_swap_size(slot);
    if (!size ||
        !krnl_reu_file_transfer(slot, HEADER_SIZE, cmdosk_context, KRNL_CONTEXT_SIZE, 0x91)) return 1;
    krnl_show_transfer(TXT_SESSION_LOADING, size);
    if (!krnl_reu_swap_payload(slot, size, 0x91)) return 1;
    *ram_size = size;
    return 0;
}
