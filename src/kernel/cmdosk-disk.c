#include <cbm.h>
#include <conio.h>
#include <string.h>
#include "cmdosk-internal.h"
#include "reu.h"
#include "filename.h"

unsigned char system_cd;
/* Four 64-byte slots above the batch frames, released by BOOT. */
#define CWD(dev) ((char*)0xBB32 + ((dev) & 3) * 64u)
extern unsigned char basic_root;

static void track_cd(unsigned char device, const char* command)
{
    char* path;
    char* slash;
    if (device < 8 || device > 11 || strncasecmp(command, "cd", 2)) return;
    path = CWD(device);
    command += 2;
    if (*command == '/' && command[1] == '/') {
        *path = 0;
        command += 2;
    } else if (*command == ':' || *command == '/') ++command;
    if (*command == 0x5f && !command[1]) {
        slash = strrchr(path, '/');
        if (slash) *slash = 0;
        else *path = 0;
    } else if (*command) {
        if (strlen(path) + strlen(command) >= 63) {
            strcpy(path,"?");
            slash = strrchr(command,'/');
            if (slash) command = slash+1;
        }
        if (strlen(command) < 62) {
            if (*path) strcat(path,"/");
            strcat(path,command);
        }
    }
    if (device == SYSTEM_DEVICE) system_cd = *path != 0;
}
#define STATUS_LFN 15
#define KERNAL_IO_STATUS (*(volatile unsigned char*)0x90)
#define KERNAL_OPEN_FILES (*(volatile unsigned char*)0x98)
#define KERNAL_FILE_DEVICES ((volatile const unsigned char*)0x036C)

#define FIRST_LFN 4
#define CHANNELS 2
typedef struct {
    unsigned char mode, device, slot, type, failed;
    unsigned int position, size;
    char name[17];
} Channel;

static Channel channels[CHANNELS];

static unsigned char reu_disk_command(char* command)
{
    char* name = command + 3;
    char* equals;
    unsigned char slot;

    if (command[1] != '0' || command[2] != ':') return 255;
    if (*command == 's') {
        if (!*name || !(slot = krnl_reu_find(name))) return 62;
        return krnl_reu_delete(slot) ? 1 : KRNL_DISK_ERROR;
    }
    if (*command != 'r' || !(equals = strchr(name, '=')) ||
        equals[1] != '0' || equals[2] != ':' || !equals[3]) return 255;
    *equals = 0;
    if (!*name || strlen(name) > 16 || krnl_reu_find(name)) return 63;
    slot = krnl_reu_find(equals + 3);
    if (!slot) return 62;
    return krnl_reu_rename(slot, name) ? 0 : KRNL_DISK_ERROR;
}

static unsigned char krnl_disk_status(unsigned char lfn)
{
    unsigned char first, second, status = 255;

    if (cbm_k_chkin(lfn) == 0) {
        first = cbm_k_basin() - '0';
        second = cbm_k_basin() - '0';
        if (first <= 9 && second <= 9) {
            status = first * 10 + second;
        }
        while (!cbm_k_readst() && cbm_k_basin() != CH_ENTER) {
        }
    }
    cbm_k_clrch();
    return status;
}

unsigned char krnl_disk_send_command(unsigned char device, const char* command)
{
    unsigned char result = 255;

    if (device && cbm_open(STATUS_LFN, device, 15, command) == 0) {
        result = krnl_disk_status(STATUS_LFN);
        if (!result) track_cd(device, command);
        cbm_k_close(STATUS_LFN);
    }
    return result;
}

static unsigned char krnl_iec_in_use(unsigned char device)
{
    unsigned char i;
    for (i = 0; i < CHANNELS; ++i) {
        if (channels[i].mode && channels[i].device == device) return 1;
    }
    return 0;
}

unsigned char krnl_file_open(unsigned char device, const char* name,
                             unsigned char type, unsigned char write,
                             unsigned char* result)
{
    unsigned char i, slot, handle;
    Channel* ch;
    char request[26], suffix[] = ",p,r";
    unsigned char root = basic_root;
    if (shell_active && device == 255 && !write && type == CBM_T_SEQ) {
        device = SYSTEM_DEVICE;
        root = system_cd;
    }

    *result = KRNL_DISK_ERROR;
    if (!krnl_valid_filename(name) || (device && (device < 8 || device > 11))) return 0;
    for (handle = 0; handle < CHANNELS && channels[handle].mode; ++handle) {}
    if (handle == CHANNELS) return 0;
    ch = &channels[handle];
    if (type == CBM_T_SEQ) suffix[1] = 's';
    else if (type == CBM_T_USR) suffix[1] = 'u';
    else if (type != CBM_T_PRG) return 0;
    if (device) {
        unsigned char status_lfn = STATUS_LFN + device - 8;
        unsigned char first = !krnl_iec_in_use(device);

        if (write) suffix[3] = 'w';
        strcpy(request, root && !write && device == SYSTEM_DEVICE ? "0//:" : "0:");
        strcat(request, name);
        strcat(request, suffix);
        if (first && cbm_open(status_lfn, device, 15, "") != 0) return 0;
        i = cbm_open(FIRST_LFN + handle, device, FIRST_LFN + handle, request);
        *result = krnl_disk_status(status_lfn);
        if (i || *result) {
            cbm_close(FIRST_LFN + handle);
            if (first) cbm_close(status_lfn);
            if (!*result) *result = KRNL_DISK_ERROR;
            return 0;
        }
    } else {
        if (!mounted) return 0;
        slot = krnl_reu_find(name);
        if (write) {
            if (slot) return 0;
            for (i = 0; i < CHANNELS; ++i) {
                if (channels[i].mode == 2 && !channels[i].device &&
                    !strcmp(name, channels[i].name)) return 0;
            }
            for (slot = 1; slot && slot <= reu_slots; ++slot) {
                krnl_reu_dir_read(slot - 1);
                if (*reu_dir_name) continue;
                for (i = 0; i < CHANNELS; ++i) {
                    if (channels[i].mode && !channels[i].device && channels[i].slot == slot) break;
                }
                if (i == CHANNELS) break;
            }
            if (!slot || slot > reu_slots) return 0;
            strcpy(ch->name, name);
        } else {
            if (!slot) {
                *result = KRNL_DISK_NOT_FOUND;
                return 0;
            }
            if (reu_dir_type != type) return 0;
            ch->size = reu_dir_size;
        }
        ch->slot = slot;
    }
    ch->device = device;
    ch->type = type;
    if (device) ch->size = 0;
    ch->position = 0;
    ch->failed = 0;
    ch->mode = write ? 2 : 1;
    *result = 0;
    return handle + 1;
}

int krnl_file_transfer(unsigned char handle, void* data, unsigned char count,
                       unsigned char write)
{
    Channel* ch;
    int transferred;

    if (!handle || handle > CHANNELS || count > KRNL_BUFFER_SIZE) return -1;
    ch = &channels[handle - 1];
    if (ch->mode != (write ? 2 : 1) || ch->failed) return -1;
    if (!count) return 0;
    if (ch->device) {
        if (!write && ch->size) return 0;
        handle += FIRST_LFN - 1;
        /* READST is shared by all logical files, including the DOS status channel. */
        KERNAL_IO_STATUS = 0;
        transferred = write ? cbm_write(handle, data, count) : cbm_read(handle, data, count);
        if (cbm_k_readst() & (write ? 0xff : 0xbf)) return -1;
        ch->size = cbm_k_readst() & 0x40;
        return transferred;
    }
    if (write) {
        if (count > 0xffffu - ch->position) {
            ch->failed = 1;
            return -1;
        }
    } else if (count > ch->size - ch->position) {
        count = ch->size - ch->position;
    }
    if (!count) return 0;
    if (!krnl_reu_file_transfer(ch->slot, ch->position, data, count, write ? 0x90 : 0x91)) {
        ch->failed = write;
        return -1;
    }
    ch->position += count;
    return count;
}

unsigned char krnl_file_close(unsigned char handle, unsigned char abort)
{
    Channel* ch;
    unsigned char status = 0;

    if (!handle || handle > CHANNELS) return KRNL_DISK_ERROR;
    ch = &channels[handle - 1];
    if (!ch->mode) return KRNL_DISK_ERROR;
    if (ch->device) {
        unsigned char status_lfn = STATUS_LFN + ch->device - 8;
        cbm_close(FIRST_LFN + handle - 1);
        if (ch->mode == 2 && !abort) status = krnl_disk_status(status_lfn);
        ch->mode = 0;
        /* CLOSE on secondary 15 also closes the other files on this drive. */
        if (!krnl_iec_in_use(ch->device)) cbm_close(status_lfn);
    } else {
        if (ch->mode == 2) {
            if (!abort && !ch->failed &&
                krnl_reu_publish(ch->slot, ch->name, ch->position, ch->type)) {
                ch->mode = 0;
                return 0;
            }
            krnl_reu_delete(ch->slot);
            if (!abort) status = KRNL_DISK_ERROR;
        }
        ch->mode = 0;
    }
    return status;
}

void krnl_disk_finish(void)
{
    unsigned char i;
    for (i = 1; i <= CHANNELS; ++i) krnl_file_close(i, 1);
}

unsigned char krnl_disk_busy(void)
{
    unsigned char i;

    for (i = 0; i < CHANNELS; ++i) if (channels[i].mode) return 1;
    for (i = 0; i < KERNAL_OPEN_FILES && i < 10; ++i) {
        if (KERNAL_FILE_DEVICES[i] >= 8) return 1;
    }
    return 0;
}

/* DOS uses a separate operation so existing command callers keep their data. */
static void iec_command(void)
{
    char* text = (char*)KRNL_REQUEST.data;
    unsigned char n = 0, ch, device = KRNL_REQUEST.device;
    char original[KRNL_BUFFER_SIZE];

    KRNL_REQUEST.result = KRNL_DISK_ERROR;
    text[KRNL_BUFFER_SIZE - 1] = 0;
    if (device >= 8 && device <= 11 && !krnl_disk_busy() &&
        !cbm_open(STATUS_LFN, device, 15, text)) {
        strcpy(original, text);
        if (!cbm_k_chkin(STATUS_LFN)) {
            do {
                ch = cbm_k_basin();
                if (ch == CH_ENTER || !ch) break;
                text[n++] = ch;
            } while (!cbm_k_readst() && n < KRNL_BUFFER_SIZE - 1);
        }
        cbm_k_clrch();
        cbm_k_close(STATUS_LFN);
    }
    text[n] = 0;
    if (n >= 2 && (unsigned char)(text[0] - '0') < 10 &&
                  (unsigned char)(text[1] - '0') < 10)
        KRNL_REQUEST.result = (text[0] - '0') * 10 + text[1] - '0';
    if (!KRNL_REQUEST.result) track_cd(device, original);
}

/* Resolve a token in place. Leave subsequent application arguments intact.
 * A successful CD selects the directory on this device until the next CD. */
static void resolve_path(void)
{
    char* text = (char*)KRNL_REQUEST.data;
    char* leaf;
    char* slash;
    char cd[KRNL_BUFFER_SIZE + 3];
    unsigned char drive = KRNL_REQUEST.y, flags = KRNL_REQUEST.style;
    unsigned char length, letter, i;

    text[KRNL_BUFFER_SIZE - 1] = 0;
    if (*text && text[1] == ':') {
        letter = *text;
        if (letter >= 'a' && letter <= 'z') letter -= 'a' - 'A';
        if (letter == 'M') drive = 0;
        else if (letter >= 'A' && letter <= 'D') drive = 8 + letter - 'A';
        else if (letter != '.') return;
        text += 2;
    }
    /* The dot belongs to the selected device. Never issue CD for it. */
    if (text[0] == '.' && !text[1]) ++text;
    KRNL_REQUEST.x = *text == '"';
    length = strlen(text);
    if (*text == '"') {
        if (length < 3 || text[length - 1] != '"') return;
        text[length - 1] = 0;
        ++text;
    } else if (!(flags & KRNL_PATH_DIALOG) && text[strspn(text,
        "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.*?/")]) return;
    if (*text == '0' && text[1] == '/') ++text;
    slash = strrchr(text, '/');
    leaf = slash ? slash + 1 : text;
    length = strlen(leaf);
    if (length > KRNL_FILENAME_MAX || (!length && !(flags & KRNL_PATH_EMPTY))) return;
    if (length) {
        strcpy(cd, leaf);
        if (flags & KRNL_PATH_PATTERN) {
            for (i = 0; i < length; ++i)
                if (cd[i] == '*' || cd[i] == '?') cd[i] = 'a';
        }
        if (!krnl_valid_filename(cd)) return;
    }
    if (slash) {
        if (!drive || (flags & KRNL_PATH_LEAF_ONLY) || krnl_disk_busy()) return;
        *slash = 0;
        if (strpbrk(text, "\"*?:,=")) return;
        strcpy(cd, "cd");
        /* A single leading slash is absolute in CMD-OS. IEC CD uses two. */
        if (*text == '/') {
            if (text[1] != '/') strcat(cd, "/");
        } else strcat(cd, strchr(text, '/') ? "/" : ":");
        strcat(cd, text);
        if (slash == text || (slash == text + 1 && *text == '/')) strcpy(cd, "cd//");
        if (krnl_disk_send_command(drive, cd)) return;
    }
    memmove(KRNL_REQUEST.data, leaf, length + 1);
    KRNL_REQUEST.y = drive;
    KRNL_REQUEST.result = 1;
}

unsigned char krnl_in_image(unsigned char device)
{
    return device && krnl_image_name(CWD(device));
}

void krnl_disk_dispatch(void)
{
    int count;

    switch (KRNL_REQUEST.operation) {
        case KRNL_MKDIR:
            KRNL_REQUEST.result = KRNL_DISK_ERROR;
            if (krnl_in_image(KRNL_REQUEST.device) ||
                !krnl_valid_filename((char*)KRNL_REQUEST.data+3) ||
                strchr((char*)KRNL_REQUEST.data+3,'/')) break;
            goto send;
        case KRNL_CD_SUFFIX:
            count = strlen(CWD(KRNL_REQUEST.y));
            strcpy((char*)KRNL_REQUEST.data, count >= 4 ? CWD(KRNL_REQUEST.y)+count-4 : "");
            KRNL_REQUEST.x = krnl_in_image(KRNL_REQUEST.y);
            break;
        case KRNL_CWD:
            strcpy((char*)KRNL_REQUEST.data, CWD(KRNL_REQUEST.y));
            break;
        case KRNL_IEC_COMMAND:
            iec_command();
            break;
        case KRNL_PATH:
            resolve_path();
            break;
        case KRNL_COPY:
            KRNL_REQUEST.count = 0;
            if (krnl_disk_busy()) KRNL_REQUEST.result = KRNL_COPY_IO;
            else krnl_disk_copy();
            break;
        case KRNL_REU_STATUS:
            KRNL_REQUEST.result = reu_detected;
            KRNL_REQUEST.x = mounted;
            KRNL_REQUEST.count = reu_slots;
            KRNL_REQUEST.style = expanded_hardware;
            break;
        case KRNL_EXPANDED_RAW:
            if (mounted && KRNL_REQUEST.count <= KRNL_BUFFER_SIZE &&
                (KRNL_REQUEST.style == 0x90 || KRNL_REQUEST.style == 0x91))
                KRNL_REQUEST.result = krnl_expanded_transfer(
                    KRNL_REQUEST.x | ((unsigned int)KRNL_REQUEST.y << 8),
                    KRNL_REQUEST.device, KRNL_REQUEST.data, KRNL_REQUEST.count,
                    KRNL_REQUEST.style);
            break;
        case KRNL_REU_RESCAN:
            krnl_reu_invalidate_cache();
            break;
        case KRNL_DISK_COMMAND:
send:
            if (krnl_disk_busy()) {
                KRNL_REQUEST.result = KRNL_DISK_ERROR;
                break;
            }
            KRNL_REQUEST.result = KRNL_REQUEST.device
                ? krnl_disk_send_command(KRNL_REQUEST.device, (char*)KRNL_REQUEST.data)
                : reu_disk_command((char*)KRNL_REQUEST.data);
            break;
        case KRNL_DISK_READ_OPEN:
        case KRNL_DISK_WRITE_OPEN:
            KRNL_REQUEST.data[16] = 0;
            KRNL_REQUEST.x = krnl_file_open(KRNL_REQUEST.y,
                (const char*)KRNL_REQUEST.data, KRNL_REQUEST.style,
                KRNL_REQUEST.operation == KRNL_DISK_WRITE_OPEN, &KRNL_REQUEST.result);
            break;
        case KRNL_DISK_READ:
        case KRNL_DISK_WRITE:
            count = krnl_file_transfer(KRNL_REQUEST.x, KRNL_REQUEST.data, KRNL_REQUEST.count,
                                      KRNL_REQUEST.operation == KRNL_DISK_WRITE);
            if (KRNL_REQUEST.operation == KRNL_DISK_WRITE)
                KRNL_REQUEST.result = count == KRNL_REQUEST.count ? 0 : KRNL_DISK_ERROR;
            else
                KRNL_REQUEST.result = count < 0 ? KRNL_DISK_ERROR : (unsigned char)count;
            break;
        case KRNL_DISK_CLOSE:
            KRNL_REQUEST.result = krnl_file_close(KRNL_REQUEST.x, KRNL_REQUEST.count);
            break;
    }
}
