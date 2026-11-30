#include <string.h>
#include "cmdosk-internal.h"
#include "cmdosk-swap.h"
#include "cmdosk-memory.h"
#include "filename.h"
#include "reu.h"
#include "../locale/locale.h"

#define HEADER_SIZE 16
#define SWAP_LAYOUT (1 + CMDOS_LANGUAGE_ID)

/* KSWP identifies snapshots tied to the kernel ABI. */
static const unsigned char signature[] = {0x4B, 0x53, 0x57, 0x50, KRNL_ABI_VERSION};
static const unsigned long build_tag = CMDOS_BUILD_TAG;

void __fastcall__ krnl_bank1_fetch(unsigned int address);

static unsigned char swap_name(const char* name)
{
    const char* suffix = strchr(name, '.');
    return suffix && !strcmp(suffix, ".swp") && krnl_valid_filename(name);
}

static unsigned int checksum(unsigned int crc, const unsigned char* data,
                             unsigned int size)
{
    static const unsigned int nibble[16] = {
        0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50a5, 0x60c6, 0x70e7,
        0x8108, 0x9129, 0xa14a, 0xb16b, 0xc18c, 0xd1ad, 0xe1ce, 0xf1ef
    };

    while (size--) {
        crc ^= (unsigned int)*data++ << 8;
        crc = (crc << 4) ^ nibble[crc >> 12];
        crc = (crc << 4) ^ nibble[crc >> 12];
    }
    return crc;
}

static unsigned char swap_dma(unsigned char slot, unsigned int offset,
                              void* data, unsigned int size, unsigned char command)
{
    return krnl_reu_file_transfer(slot, offset, data, size, command);
}

static unsigned char write_verified(unsigned char slot, unsigned int offset,
                                    const void* data, unsigned int size)
{
    return swap_dma(slot, offset, (void*)data, size, 0x90) &&
           swap_dma(slot, offset, (void*)data, size, 0x93);
}

static unsigned char verify(unsigned char slot, unsigned int size,
                            const unsigned char* header)
{
    unsigned char readback[HEADER_SIZE];
    unsigned int crc = 0xffffu, offset = HEADER_SIZE, chunk;

    if (!swap_dma(slot, 0, readback, HEADER_SIZE, 0x91) ||
        memcmp(readback, header, HEADER_SIZE)) return 0;
    while (offset < size) {
        chunk = size - offset;
        if (chunk > KRNL_BUFFER_SIZE) chunk = KRNL_BUFFER_SIZE;
        if (!swap_dma(slot, offset, KRNL_REQUEST.data, chunk, 0x91)) return 0;
        crc = checksum(crc, KRNL_REQUEST.data, chunk);
        offset += chunk;
    }
    return (unsigned char)crc == header[7] && (unsigned char)(crc >> 8) == header[8];
}

unsigned char krnl_swap_save(const char* name, const void* context,
                             unsigned int context_size, unsigned int ram_size)
{
    unsigned char header[HEADER_SIZE], slot;
    unsigned int copied, chunk, offset, crc = 0xffffu;

    if (!mounted || !swap_name(name) || !ram_size || ram_size > CMDP_BANK1_SIZE ||
        context_size > 0xffffu - HEADER_SIZE - ram_size ||
        krnl_reu_find(name) || !(slot = krnl_reu_find(""))) return 1;
    memcpy(header, signature, sizeof(signature));
    header[5] = (unsigned char)context_size;
    header[6] = (unsigned char)(context_size >> 8);
    header[9] = (unsigned char)ram_size;
    header[10] = (unsigned char)(ram_size >> 8);
    header[11] = SWAP_LAYOUT;
    memcpy(header + 12, &build_tag, sizeof(build_tag));
    header[7] = header[8] = 0;
    if (!write_verified(slot, 0, header, HEADER_SIZE)) goto failed;
    crc = checksum(crc, context, context_size);
    if (!write_verified(slot, HEADER_SIZE, context, context_size)) goto failed;

    offset = HEADER_SIZE + context_size;
    for (copied = 0; copied < ram_size; copied += chunk) {
        chunk = ram_size - copied;
        if (chunk > KRNL_BUFFER_SIZE) chunk = KRNL_BUFFER_SIZE;
        KRNL_REQUEST.count = (unsigned char)chunk;
        krnl_bank1_fetch(CMDP_BANK1_START + copied);
        crc = checksum(crc, KRNL_REQUEST.data, chunk);
        if (!write_verified(slot, offset, KRNL_REQUEST.data, chunk)) goto failed;
        offset += chunk;
    }
    header[7] = (unsigned char)crc;
    header[8] = (unsigned char)(crc >> 8);
    if (!write_verified(slot, 0, header, HEADER_SIZE)) goto failed;

    if (krnl_reu_publish(slot, name, offset, KRNL_SWAP_TYPE)) return 0;
failed:
    krnl_reu_delete(slot);
    return 1;
}

static unsigned int read_swap_size(unsigned char slot, unsigned int context_size,
                                   unsigned char* header)
{
    unsigned int ram_size;
    if (reu_dir_size < HEADER_SIZE ||
        !swap_dma(slot, 0, header, HEADER_SIZE, 0x91) ||
        memcmp(header, signature, sizeof(signature)) || header[11] != SWAP_LAYOUT ||
        memcmp(header + 12, &build_tag, sizeof(build_tag)) ||
        header[5] != (unsigned char)context_size ||
        header[6] != (unsigned char)(context_size >> 8)) return 0;
    ram_size = header[9] | ((unsigned int)header[10] << 8);
    if (!ram_size || ram_size > CMDP_BANK1_SIZE ||
        context_size > 0xffffu - HEADER_SIZE - ram_size ||
        reu_dir_size != HEADER_SIZE + context_size + ram_size) return 0;
    return ram_size;
}

unsigned char krnl_swap_available(unsigned char slot, unsigned int context_size)
{
    unsigned char header[HEADER_SIZE];
    return read_swap_size(slot + 1, context_size, header) != 0;
}

unsigned char krnl_swap_restore(const char* name, void* context,
                                unsigned int context_size, unsigned int* ram_size)
{
    unsigned char header[HEADER_SIZE], slot;
    unsigned int size, copied, chunk, offset;

    if (!mounted || !swap_name(name) ||
        !(slot = krnl_reu_find(name)) || reu_dir_type != KRNL_SWAP_TYPE) return 1;
    size = read_swap_size(slot, context_size, header);
    if (!size || !verify(slot, reu_dir_size, header)) return 1;

    if (!swap_dma(slot, HEADER_SIZE, context, context_size, 0x91)) return 1;
    offset = HEADER_SIZE + context_size;
    for (copied = 0; copied < size; copied += chunk) {
        chunk = size - copied;
        if (chunk > KRNL_BUFFER_SIZE) chunk = KRNL_BUFFER_SIZE;
        if (!swap_dma(slot, offset, KRNL_REQUEST.data, chunk, 0x91)) return 1;
        KRNL_REQUEST.count = (unsigned char)chunk;
        krnl_bank1_store(CMDP_BANK1_START + copied);
        offset += chunk;
    }
    *ram_size = size;
    return 0;
}
