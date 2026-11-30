#include "../locale/locale.h"
#include <conio.h>
#include <string.h>
#include "cmdosk-context.h"
#include "cmdosk-internal.h"
#include "cmdosk-swap.h"
#include "reu.h"

#define SHIFT_FLAGS (*(volatile unsigned char*)0xD3)
#define C128_ALT 0x08
#define C128_TAB 0x09
#define CTRL_Y 0x19
#define MENU_WIDTH 30
#define MENU_X ((KRNL_TUI_WIDTH - MENU_WIDTH) / 2)
#define SESSION_DISCARD 256
#define SESSION_CANCEL 257
#define SESSION_SHELL 258

static const char digits[] = "0123456789abcdef";
static unsigned int pending_target;
static unsigned int active_ram_size;

void krnl_session_set_ram_size(unsigned int size)
{
    active_ram_size = size;
}

unsigned char krnl_session_hotkey(unsigned char key)
{
    return key == CTRL_Y || (key == C128_TAB && (SHIFT_FLAGS & C128_ALT));
}

static void swap_message(const char* message)
{
    krnl_tui_box(MENU_X, 10, MENU_WIDTH, 3, KRNL_TUI_POPUP);
    krnl_tui_text_span(MENU_X + 1, 11, MENU_WIDTH - 2, KRNL_TUI_POPUP,
                  (const unsigned char*)message);
}

static void swap_error(const char* reason)
{
    const unsigned char x = 15, width = 50;

    krnl_tui_box(x, 9, width, 5, KRNL_TUI_POPUP);
    krnl_tui_text_span(x + 1, 10, width - 2, KRNL_TUI_POPUP | 0x80,
                  (const unsigned char*)TXT_SESSION_ERROR);
    krnl_tui_text_span(x + 1, 11, width - 2, KRNL_TUI_POPUP,
                  (const unsigned char*)reason);
    krnl_tui_text_span(x + 1, 12, width - 2, KRNL_TUI_POPUP,
                  (const unsigned char*)TXT_RETURN_KEY);
    cgetc();
}

static unsigned char session_disk_busy(void)
{
    if (!krnl_disk_busy()) return 0;
    swap_error(TXT_SESSION_CLOSE_FILES);
    return 1;
}

static unsigned char session_entry(unsigned char slot)
{
    krnl_reu_dir_read(slot);
    return *reu_dir_name && reu_dir_type == KRNL_SWAP_TYPE;
}

static void remove_session(unsigned char slot)
{
    krnl_reu_delete(slot + 1);
}

static unsigned int choose_session(unsigned char from_app, unsigned char discard)
{
    unsigned int targets[18];
    unsigned char slot, count = 0;
    char* label = (char*)KRNL_REQUEST.data + 3;

    if (from_app) {
        targets[count++] = SESSION_SHELL;
        memcpy(label, TXT_SESSION_SHELL, sizeof(TXT_SESSION_SHELL));
        label += sizeof(TXT_SESSION_SHELL);
    }
    for (slot = 0; slot < reu_slots; ++slot) {
        if (!session_entry(slot) ||
            (!discard && !krnl_swap_available(slot, KRNL_CONTEXT_SIZE))) continue;
        if (count == 17) break;
        targets[count++] = slot;
        memcpy(label, "EDIT0", 6);
        label[4] = reu_dir_name[6];
        label += 6;
    }
    if (!discard) {
        targets[count++] = SESSION_DISCARD;
        memcpy(label, TXT_SESSION_DISCARD, sizeof(TXT_SESSION_DISCARD));
        label += sizeof(TXT_SESSION_DISCARD);
    }
    if (!count) {
        cputs(TXT_SESSION_EMPTY);
        return SESSION_CANCEL;
    }

    KRNL_REQUEST.data[0] = 1;
    KRNL_REQUEST.data[1] = MENU_X;
    KRNL_REQUEST.data[2] = count;
    KRNL_REQUEST.count = (unsigned char)(label - (char*)KRNL_REQUEST.data);
    KRNL_REQUEST.y = (24 - count - 2) / 2;
    KRNL_REQUEST.style = MENU_WIDTH;
    KRNL_REQUEST.result = 0;
    krnl_tui_menu();
    if (!KRNL_REQUEST.result || KRNL_REQUEST.result > count) return SESSION_CANCEL;
    return targets[KRNL_REQUEST.result - 1];
}

static unsigned char confirm(void)
{
    unsigned char key;

    do {
        key = cgetc();
    } while (key != CMDOS_YES_LOWER && key != CMDOS_YES_UPPER && key != 'n' && key != 'N' && key != CH_ESC);
    return key == CMDOS_YES_LOWER || key == CMDOS_YES_UPPER;
}

static unsigned int select_session(unsigned char from_app)
{
    unsigned int slot = choose_session(from_app, 0);

    if (slot != SESSION_DISCARD) return slot;
    slot = choose_session(0, 1);
    if (slot < reu_slots && session_entry(slot)) {
        swap_message(TXT_SESSION_ASK_DISCARD);
        if (confirm()) remove_session(slot);
    }
    return SESSION_CANCEL;
}

void krnl_session_boot_notice(void)
{
    unsigned char slot;

    if (!mounted) return;
    for (slot = 0; slot < reu_slots; ++slot) {
        if (session_entry(slot) && krnl_swap_available(slot, KRNL_CONTEXT_SIZE)) {
            cputs(TXT_SESSION_RECOVERABLE);
            return;
        }
    }
}

unsigned char krnl_session_confirm_exit(void)
{
    unsigned char slot, found = 0;

    if (!mounted) return 1;
    for (slot = 0; slot < reu_slots; ++slot) {
        if (!session_entry(slot)) continue;
        if (!found) cputs(TXT_SESSION_SUSPENDED);
        found = 1;
        cputs(reu_dir_name);
        cputs("\r\n");
    }
    if (!found) return 1;
    cputs(TXT_SESSION_ASK_EXIT);
    found = confirm();
    cputs("\r\n");
    return found;
}

void krnl_session_suspend(void)
{
    char name[] = "sesion0.swp";
    unsigned char i;
    unsigned int target;

    if (!mounted) {
        swap_error(reu_slots ? TXT_SESSION_UNFORMATTED
                                     : TXT_SESSION_REU_REQUIRED);
        return;
    }
    if (session_disk_busy()) return;
    target = select_session(1);
    if (target == SESSION_CANCEL) return;
    for (i = 0; i < 16; ++i) {
        name[6] = digits[i];
        if (!krnl_reu_find(name)) {
            swap_message(TXT_SESSION_SAVING);
            krnl_bank1_capture_context();
            cmdosk_context[KRNL_CONTEXT_DEVICE] = KRNL_REQUEST.device;
            if (!krnl_swap_save(name, cmdosk_context, KRNL_CONTEXT_SIZE, active_ram_size)) {
                pending_target = target;
                bank1_suspend_pending = 1;
                return;
            }
            break;
        }
    }
    swap_error(TXT_SESSION_CHECK_SPACE);
}

static void resume_session(unsigned int slot)
{
    unsigned char device;
    char name[17];

    if (slot >= reu_slots || session_disk_busy()) return;
    krnl_reu_dir_read(slot);
    if (!*reu_dir_name || reu_dir_type != KRNL_SWAP_TYPE) return;
    strcpy(name, reu_dir_name);
    swap_message(TXT_SESSION_LOADING);

    krnl_bank1_prepare(8);
    if (krnl_swap_restore(name, cmdosk_context, KRNL_CONTEXT_SIZE, &active_ram_size) ||
        cmdosk_context[1] != 0x4e) {
        krnl_bank1_finish();
        krnl_tui_reset();
        cputs(TXT_SESSION_INVALID);
        return;
    }
    device = cmdosk_context[KRNL_CONTEXT_DEVICE];
    if (device && (device < 8 || device > 11)) {
        krnl_bank1_finish();
        krnl_tui_reset();
        cputs(TXT_SESSION_INVALID);
        return;
    }
    remove_session(slot);
    KRNL_REQUEST.device = device;
    KRNL_REQUEST.count = KRNL_SESSION_RESUMED;
    krnl_keyboard_editor_keys(1);
    krnl_bank1_resume();
    krnl_keyboard_editor_keys(0);
    krnl_bank1_finish();
    krnl_tui_reset();
}

void krnl_session_menu(void)
{
    if (session_disk_busy()) return;
    if (mounted) resume_session(select_session(0));
    else cputs(TXT_SESSION_NOT_MOUNTED);
}

void krnl_session_switch_pending(void)
{
    resume_session(pending_target);
}
