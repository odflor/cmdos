#include "../lib/tui.h"
#include "../locale/locale.h"
#include <cbm.h>
#include <conio.h>
#include <stdlib.h>
#include <string.h>
#include "../kernel/cmdosk-abi.h"
#include "file-progress.h"
#include "basic-flow.h"

#define CAPACITY (28160u)
#define SOURCE_EXT ".txt"
#define SAVE_TEMP "cmdos-edit.tmp"
#define SAVE_BACKUP "cmdos-edit.bak"
#define EDIT_BAR TXT_EDIT_BAR
#define NO_SELECTION 0xffffu
#define COLUMNS KRNL_TUI_WIDTH
/* Cache row lengths and repaint only from the changed column on local edits. */
#define CACHE_VALID 0
static unsigned char changed_column;
#define DOCUMENT_TOP 1
#define ROWS 21
#define FILENAME_MAX 16
#define ESCAPE 27
#define MENU_EXIT TUI_KEY_EXIT
#define MENU_NEW 241
#define MENU_SAVE_AS 242
#define MENU_HELP 243
#define MENU_ABOUT 244
#define HELP_KEY 0x84
#define KEY_COPY 3
#define KEY_CUT 24
#define KEY_PASTE 22
#define KEY_PAGE_UP 21
#define KEY_PAGE_DOWN 4
#define REVERSE 0x80

/* The cursor is the gap. Text after it starts at tail. */
unsigned int head, tail = CAPACITY;
const unsigned int edit_capacity = CAPACITY;
static unsigned int top;
static unsigned char dirty, basic;


static unsigned char active_device, document_device, file_device;
static unsigned char fast_edit, edit_y;
static unsigned int edit_row, edit_end;
#define STATUS_ROW 22
#define SIZE_ROW 23
#define CURSOR_ONLY 2
static char screen[ROWS + 1][CACHE_VALID + 1];
static unsigned char marked_to[24];
static char filename[FILENAME_MAX + 1];
unsigned char document[CAPACITY];
static unsigned int selection = NO_SELECTION;
static const char* status = TXT_EDIT_NEW;

static void invalidate_screen(void)
{
    memset(screen, 0, sizeof(screen));
}

static void set_name(const char* name)
{
    const char* ext = strrchr(name, '.');
    basic = ext && !stricmp(ext, ".bas");
    strcpy(filename, name);
    screen[0][CACHE_VALID] = 0;
}

static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0E00)();
}

static unsigned char key(void)
{
    call(KRNL_KEY_READ);
    return KRNL_REQUEST.result;
}

#define draw(x,y,w,style,text) krnl_tui_text_span(x,y,w,style,(const unsigned char*)(text))

static void draw_row(unsigned char x, unsigned char y, unsigned char width,
                     unsigned char style, const char* text)
{
    unsigned char* old = (unsigned char*)screen[y==SIZE_ROW ? 0 : y];
    unsigned char n = strlen(text);
    if (*old) {
        width = *old - 1;
        if (n > width) width = n;
        if (fast_edit && y != SIZE_ROW) x = changed_column;
    }
    if (width > x) draw(x,y,width-x,style,text+x);
    *old = n+1;
}

/* edit-row.s scans each span directly without copying the row. */
unsigned int length(void);
unsigned char byte_at(unsigned int offset);
unsigned int row_end(unsigned int start);

static unsigned char printable(unsigned char value)
{
    return (value >= 32 && value <= 126) || value >= 160;
}

void move_to(unsigned int position);

static unsigned char next_row(unsigned int* start)
{
    unsigned int end = row_end(*start);

    if (end >= length()) {
        return 0;
    }
    *start = end + (byte_at(end) == CH_ENTER);
    return 1;
}

/* All bytes before the cursor are contiguous. A soft wrap always spans
   COLUMNS bytes. At a hard break only the preceding logical line matters. */
static unsigned int previous_row(unsigned int row)
{
    unsigned int start;
    if (!row) return 0;
    if (document[row-1] != CH_ENTER) return row-COLUMNS;
    start = --row;
    while (start && document[start-1] != CH_ENTER) --start;
    if (start == row) return start;
    return row - 1 - (row - start - 1) % COLUMNS;
}

static void vertical(unsigned char down, unsigned char count)
{
    unsigned int row = edit_row, end;
    unsigned char column = head - edit_row;
    unsigned char page = count != 1;
    unsigned char y = edit_y;

    do {
        if (down) {
            if (!next_row(&row)) break;
        } else row = previous_row(row);
    } while (--count && row);
    if (row == edit_row) return;
    end = row_end(row);
    if (page || (down ? y == ROWS : y == DOCUMENT_TOP)) {
        /* Scroll in blocks so held arrows do not repaint on every key. */
        if (!page) y = down ? ROWS-6 : DOCUMENT_TOP+6;
        page = y; /* Desired cursor row after repositioning the viewport. */
    } else if (selection == NO_SELECTION && screen[y][CACHE_VALID]) {
        edit_y += down ? 1 : -1;
        fast_edit = CURSOR_ONLY;
    }
    edit_row = row;
    edit_end = end;
    if (end-row > column) end = row+column;
    else if (end < length() && byte_at(end) != CH_ENTER) --end;
    move_to(end);
    if (page) {
        top = row;
        while (--page && top) top = previous_row(top);
    }
}

#define KEY_FIND 6
#define KEY_REPLACE 18
#define KEY_CONTINUE 7
#define KEY_UNDO 26

static char pattern[41], substitute[41];
static unsigned char replacing, was_dirty;
static unsigned int undo_at = NO_SELECTION, removed, inserted;
/* Longer cuts live in the reversible gap (edit-row.s). */
static unsigned char original[40];

static void reset_history(void)
{
    undo_at = NO_SELECTION;
    pattern[0] = 0;
}

/* Record a single splice at the gap, before advancing either edge. */
static void remember(unsigned int old_size, unsigned int new_size)
{
    changed_column = head - edit_row;
    undo_at = head;
    was_dirty = dirty;
    removed = old_size;
    inserted = new_size;
    if (old_size && old_size <= sizeof(original)) memcpy(original, document + tail, old_size);
}

static void undo(void)
{
    if (undo_at == NO_SELECTION) {
        status = "No undo";
        return;
    }
    move_to(undo_at);
    tail += inserted;
    tail -= removed;
    if (removed <= sizeof(original)) memcpy(document + tail, original, removed);
    undo_at = selection = NO_SELECTION;
    dirty = was_dirty;
    status = "Undone";
}

static void clipboard_call(unsigned char op, unsigned int offset, unsigned char count)
{
    KRNL_REQUEST.x = offset;
    KRNL_REQUEST.y = offset >> 8;
    KRNL_REQUEST.count = count;
    call(op);
}

static void copy_selection(unsigned char cut)
{
    unsigned int start, count, offset = 0;
    unsigned char i, chunk;
    if (selection == NO_SELECTION || selection == head) {
        status = TXT_EDIT_MARK;
        return;
    }
    start = selection < head ? selection : head;
    count = selection < head ? head - selection : selection - head;
    if (count > KRNL_CLIP_CAPACITY) {
        status = TXT_EDIT_TOO_LONG;
        return;
    }
    while (offset < count) {
        chunk = count - offset > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : count - offset;
        for (i = 0; i < chunk; ++i) KRNL_REQUEST.data[i] = byte_at(start + offset + i);
        clipboard_call(KRNL_CLIP_WRITE, offset, chunk);
        if (!KRNL_REQUEST.result) return;
        offset += chunk;
    }
    selection = NO_SELECTION;
    if (cut) {
        move_to(start);
        remember(count, 0);
        tail += count;
        dirty = 1;
    }
    status = cut ? TXT_EDIT_CUT : TXT_EDIT_COPIED;
}

static void paste(void)
{
    unsigned int clipboard_size, offset = 0;
    unsigned char chunk;

    clipboard_call(KRNL_CLIP_READ, 0, 0);
    clipboard_size = KRNL_REQUEST.x | ((unsigned int)KRNL_REQUEST.y << 8);
    if (!clipboard_size) {
        status = TXT_EDIT_CLIP_EMPTY;
    } else if (clipboard_size > tail - head) {
        status = TXT_EDIT_PASTE_FULL;
    } else {
        while (offset < clipboard_size) {
            clipboard_call(KRNL_CLIP_READ, offset, KRNL_BUFFER_SIZE);
            chunk = KRNL_REQUEST.count;
            if (!KRNL_REQUEST.result || !chunk) {
                if (offset) undo_at = NO_SELECTION;
                return;
            }
            memcpy(document + head + offset, KRNL_REQUEST.data, chunk);
            offset += chunk;
        }
        remember(0, clipboard_size);
        head += clipboard_size;
        dirty = 1;
        selection = NO_SELECTION;
        status = TXT_EDIT_PASTED;
    }
}

static void render_line(unsigned int row, unsigned int end, unsigned char y)
{
    char line[COLUMNS + 1];
    static unsigned int first, last;
    static unsigned char left, right, i, value;
    char* cached = screen[y];
    left = right = i = 0;

    if (selection != NO_SELECTION) {
        first = selection < head ? selection : head;
        last = selection < head ? head : selection;
        if (first < last && first < end && last > row) {
            left = first > row ? first - row : 0;
            right = (last < end ? last : end) - row;
        }
    }
    /* Walk the two spans without indexing through byte_at for every byte. */
    {
        register const unsigned char* p = document + row;
        if (row > head && row < end) p += tail - head;
        while (row < end) {
            if (row++ == head) p = document + tail;
            value = *p++;
            line[i++] = printable(value) ? value : '.';
        }
    }
    line[i] = 0;
    if (!right && !marked_to[y]) {
        draw_row(0, y, COLUMNS, KRNL_TUI_TEXT, line);
    } else {
        if (left) draw(0, y, left, KRNL_TUI_TEXT, line);
        if (right) draw(left, y, right - left, KRNL_TUI_TEXT | REVERSE, line + left);
        if (right < COLUMNS)
            draw(right, y, COLUMNS - right, KRNL_TUI_TEXT, line + right);
        cached[CACHE_VALID] = 0;
        marked_to[y] = right;
    }
}

static void render_document(void)
{
    static unsigned int row, end;
    unsigned int size = length();
    static unsigned char y;

    /* Find the cursor's visual row from the local line, even after a jump. */
    row = head;
    while (row && document[row-1] != CH_ENTER) --row;
    if (head != row) {
        unsigned int span = head-row;
        if (head == size || document[tail] == CH_ENTER) --span;
        row += span / COLUMNS * COLUMNS;
    }
    edit_row = row;
    if (row < top) top = row;
    for (y=1; y<ROWS && row>top; ++y) row=previous_row(row);
    if (row>top) top=row;
    row = top;
    for (y=DOCUMENT_TOP; y<=ROWS; ++y) {
        end = row_end(row);
        render_line(row,end,y);
        if (row==edit_row) {
            edit_end=end;
            edit_y=y;
        }
        row = end<size ? end+(byte_at(end)==CH_ENTER) : size+1;
    }
}

static void render(void)
{
    char line[79];
    unsigned int column;
    unsigned int size = length();
    unsigned char marked = selection != NO_SELECTION;

    if (fast_edit == 1) {
        render_line(edit_row, edit_end, edit_y);
    } else if (!fast_edit) {
        if (!screen[0][CACHE_VALID]) {
            draw(0, 0, COLUMNS, KRNL_TUI_ACCENT | REVERSE, EDIT_BAR);
            if (basic) draw(31,0,sizeof(TXT_BASIC_BAR_PATCH)-1,KRNL_TUI_ACCENT | REVERSE,TXT_BASIC_BAR_PATCH);
        }
        render_document();
    }
    if (!fast_edit) {
        strcpy(line, TXT_EDIT_FILENAME);
        strcat(line, filename[0] ? filename : TXT_EDIT_UNNAMED);
        strcat(line, "  |  ");
        strcat(line, status);
        draw(0, STATUS_ROW, 79, KRNL_TUI_ACCENT | REVERSE, line);
    }
    if (fast_edit != CURSOR_ONLY) {
        strcpy(line, dirty ? TXT_EDIT_DIRTY : "  ");
        utoa(size, line + strlen(line), 10);
        strcat(line, " / 28160");
        strcat(line, marked ? TXT_EDIT_SELECTED : " bytes");
        draw_row(0, SIZE_ROW, 79, KRNL_TUI_TEXT, line);
    }
    column = head - edit_row;
    gotoxy(column < COLUMNS ? (unsigned char)column : COLUMNS - 1, edit_y);
}

static void move_cursor(unsigned int position)
{
    if (selection == NO_SELECTION && screen[edit_y][CACHE_VALID] &&
        position >= edit_row && position <= edit_end &&
        (position != edit_end || edit_end == length() || byte_at(edit_end) == CH_ENTER)) {
        fast_edit = CURSOR_ONLY;
    }
    move_to(position);
}


static void popup(const char* title, const char* message, const char* keys, unsigned char input)
{
    unsigned char row;

    for (row = 8; row <= (input ? 15 : 13); ++row) {
        screen[row][CACHE_VALID] = 0;
    }
    tui_dialog(title, message, keys, input);
}

static unsigned char prompt_text(const char* label, char* text)
{
    popup(" Search", label, " Enter OK  Esc Cancel", 1);
    *text = 0;
    return file_name_input(text, 0) == 1;
}

static void search(unsigned char action)
{
    char term[41], replacement[41];
    static unsigned char n, m;
    register unsigned char* match;
    if (action != KEY_CONTINUE) {
        if (!prompt_text(" Find text", term) || !*term) return;
        if (action == KEY_REPLACE) {
            if (!prompt_text(" Replace (blank deletes)", replacement)) return;
            strcpy(substitute, replacement);
        }
        replacing = action == KEY_REPLACE;
        strcpy(pattern, term);
    }
    if (!*pattern) {
        status = "Find first";
        return;
    }
    /* The suffix after the gap is contiguous, even across soft wraps. */
    n = strlen(pattern);
    match = document + tail;
    for (;;) {
        if (match > document + CAPACITY - n ||
            !(match = memchr(match, *pattern, document + CAPACITY - n - match + 1))) {
            status = "No more matches";
            return;
        }
        if (!memcmp(match, pattern, n)) break;
        ++match;
    }
    m = strlen(substitute);
    if (replacing && m > tail - head + n) {
        status = TXT_EDIT_FULL;
        return;
    }
    move_to(head + (match - (document + tail)));
    if (!replacing) {
        selection = head;
        move_to(head + n);
        status = "Found";
        return;
    }
    remember(n, m);
    tail += n;
    memcpy(document + head, substitute, m);
    head += m;
    selection = NO_SELECTION;
    dirty = 1;
    status = "Replaced";
}

/* The gap is the cursor. Pass the word, never a pointer into Bank 1. */
static unsigned char word_letter(unsigned int offset)
{
    unsigned char c=byte_at(offset)&127;
    return c>=65 && c<=90;
}

static void show_help(unsigned char about)
{
    if (about) {
        popup(" EDIT - Command-OS", TXT_ABOUT_CREDIT, TXT_RETURN_KEY, 0);
        key();
    } else {
        unsigned int start=head, end=length();
        unsigned char i=0;
        if (basic) {
            while (start && head-start<16 && word_letter(start-1)) --start;
            while (start<end && i<16 && word_letter(start))
                KRNL_REQUEST.data[i++]=byte_at(start++);
            KRNL_REQUEST.data[i]=0;
            KRNL_REQUEST.style=4;
        } else {
            strcpy((char*)KRNL_REQUEST.data,"edit.hlp");
            KRNL_REQUEST.style=2;
        }
        call(KRNL_VIEW);
        invalidate_screen();
    }
}

static unsigned char discard(void)
{
    unsigned char answer;

    if (!dirty) {
        return 1;
    }
    popup(TXT_EDIT_UNSAVED, TXT_EDIT_DISCARD, TXT_YES_NO_KEYS, 0);
    answer = key();
    return answer == CMDOS_YES_LOWER || answer == CMDOS_YES_UPPER;
}

static unsigned char complete_name(char* name);

static unsigned char browse_name(char* name)
{
    unsigned char result;
    KRNL_REQUEST.style = CBM_T_SEQ;
    result = krnl_tui_pick_file(&file_device);
    invalidate_screen();
    if (result != 2) return result;
    KRNL_REQUEST.y = file_device;
    KRNL_REQUEST.style = KRNL_PATH_DIALOG | KRNL_PATH_LEAF_ONLY;
    call(KRNL_PATH);
    if (!KRNL_REQUEST.result) {
        status = TXT_EDIT_BAD_NAME;
        return 0;
    }
    strcpy(name, (char*)KRNL_REQUEST.data);
    render();
    return 2;
}

static unsigned char complete_name(char* name)
{
    if (!strrchr(name, '.')) {
        if (strlen(name) + sizeof(SOURCE_EXT) - 1 > FILENAME_MAX) return 0;
        strcat(name, SOURCE_EXT);
    }
    return 1;
}

static unsigned char ask_name(const char* title, char* name, const char* suggestion)
{
    unsigned char result;

    strcpy(name, suggestion);
    file_device = *name ? document_device : active_device;
    popup(title, TXT_EDIT_PICK_TIP, TXT_NAME_KEYS, 1);
    while ((result = file_name_input(name, &file_device)) != 0) {
        if (result == 2 || !*name) {
            result = browse_name(name);
            if (result != 1) return result;
            render();
            popup(title, TXT_EDIT_PICK_TIP, TXT_NAME_KEYS, 1);
            continue;
        }
        if (!strcmp(name, suggestion) || complete_name(name)) return 1;
        popup(title, TXT_EDIT_NAME_TIP, TXT_NAME_KEYS, 1);
    }
    return 0;
}

static unsigned char open_file(const char* name, unsigned char write)
{
    strcpy((char*)KRNL_REQUEST.data, name);
    KRNL_REQUEST.y = file_device;
    KRNL_REQUEST.style = CBM_T_SEQ;
    call(write ? KRNL_DISK_WRITE_OPEN : KRNL_DISK_READ_OPEN);
    return KRNL_REQUEST.x;
}


static void start_progress(const char* name, unsigned char saving)
{
    invalidate_screen();
    file_progress_start(name, saving);
}

static void load_document(const char* name, unsigned char allow_new)
{
    unsigned char count, i, value, last_cr = 0, failed = 0;
    unsigned char handle;

    start_progress(name, 0);
    handle = open_file(name, 0);

    if (!handle) {
        if (allow_new && KRNL_REQUEST.result == KRNL_DISK_NOT_FOUND) {
            set_name(name);
            document_device = file_device;
            status = TXT_EDIT_NEW;
        } else {
            status = TXT_EDIT_OPEN_FAILED;
        }
        return;
    }
    reset_history();
    head = top = 0;
    tail = CAPACITY;
    do {
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = KRNL_BUFFER_SIZE;
        call(KRNL_DISK_READ);
        count = KRNL_REQUEST.result;
        if (count == KRNL_DISK_ERROR) {
            failed = 1;
            break;
        }
        for (i = 0; i < count; ++i) {
            value = KRNL_REQUEST.data[i];
            if (!(last_cr && value == 10)) {
                if (head == CAPACITY) {
                    failed = 1;
                    break;
                }
                document[head++] = value == 10 ? CH_ENTER : value;
            }
            last_cr = value == CH_ENTER;
        }
        if (count && !failed) file_progress_tick();
    } while (count && !failed);
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = 0;
    call(KRNL_DISK_CLOSE);
    move_to(0);
    failed |= KRNL_REQUEST.result != 0;
    dirty = failed;
    if (failed) {
        set_name("");
        status = TXT_EDIT_PARTIAL_READ;
    } else {
        set_name(name);
        document_device = file_device;
        status = TXT_EDIT_OPENED;
    }
}

static void read_document(void)
{
    char name[FILENAME_MAX + 1];

    if (discard() && ask_name(TXT_EDIT_OPEN, name, "")) {
        load_document(name, 0);
    }
}

static unsigned char disk_command(const char* command, const char* name,
                                  const char* old_name)
{
    char* request = (char*)KRNL_REQUEST.data;

    strcpy(request, command);
    strcat(request, name);
    if (old_name) {
        strcat(request, "=0:");
        strcat(request, old_name);
    }
    KRNL_REQUEST.device = file_device;
    call(KRNL_DISK_COMMAND);
    return KRNL_REQUEST.result;
}

static unsigned char confirm_replace(void)
{
    unsigned char answer;
    popup(TXT_EDIT_REPLACE, TXT_EDIT_REPLACE_ASK, TXT_YES_NO_KEYS, 0);
    answer = key();
    return answer == CMDOS_YES_LOWER || answer == CMDOS_YES_UPPER;
}

static void save_document(unsigned char save_as)
{
    char name[FILENAME_MAX + 1];
    unsigned char handle, count, failed = 0, backed_up = 0, result, replace;
    unsigned int offset = 0;

    if (save_as == 2) {
        strcpy(name, filename);
        file_device = document_device;
        result = 1;
    } else result = ask_name(save_as ? TXT_EDIT_SAVE_AS : TXT_EDIT_SAVE, name, filename);
    if (!result) return;
    replace = file_device == document_device && strcmp(name, filename) == 0;
    if (result == 2 && !replace) {
        if (!confirm_replace()) return;
        replace = 1;
    }
#define temporary SAVE_TEMP
#define backup SAVE_BACKUP
    start_progress(name, 1);
#define SAVE_FAILURE return
    if (strcmp(name, temporary) == 0 || strcmp(name, backup) == 0 ||
        !(handle = open_file(temporary, 1))) {
        status = TXT_EDIT_TEMP_FAILED;
        SAVE_FAILURE;
    }
    while (offset < length()) {
        count = 0;
        while (count < KRNL_BUFFER_SIZE && offset < length()) {
            KRNL_REQUEST.data[count++] = byte_at(offset++);
        }
        KRNL_REQUEST.x = handle;
        KRNL_REQUEST.count = count;
        call(KRNL_DISK_WRITE);
        if (KRNL_REQUEST.result) {
            failed = 1;
            break;
        }
        file_progress_tick();
    }
    KRNL_REQUEST.x = handle;
    KRNL_REQUEST.count = failed;
    call(KRNL_DISK_CLOSE);
    if (failed || KRNL_REQUEST.result) {
        disk_command("s0:", temporary, 0);
        status = TXT_EDIT_WRITE_FAILED;
        SAVE_FAILURE;
    }
    if (replace) {
        result = disk_command("r0:", backup, name);
        backed_up = result == 0;
        if (!backed_up && result != 62) {
            disk_command("s0:", temporary, 0);
            status = TXT_EDIT_BACKUP_FAILED;
            SAVE_FAILURE;
        }
    }
    if (disk_command("r0:", name, temporary)) {
        if (backed_up && disk_command("r0:", name, backup)) {
            status = TXT_EDIT_RECOVER;
            SAVE_FAILURE;
        }
        disk_command("s0:", temporary, 0);
        status = TXT_EDIT_SAVE_FAILED;
        SAVE_FAILURE;
    }
    set_name(name);
    document_device = file_device;
    dirty = 0;
    was_dirty = 1;
    result = backed_up ? disk_command("s0:", backup, 0) : 0;
    status = result > 1 ? TXT_EDIT_BACKUP_REMAINS : TXT_EDIT_SAVED;
#undef temporary
#undef backup
#undef SAVE_FAILURE
}


static unsigned char menu(void)
{
#define HELP_GROUP "\x28\x02" TXT_EDIT_MENU_HELP
#define BASIC_GROUP "\x1e\x04" "Import BASIC...\0\0Compile Ctrl+B\0Run Ctrl+E\0"
    static unsigned char definition[] =
        "\x04"
        "\x00\x06" TXT_EDIT_MENU_FILE
        "\x0a\x0e" "Line start F6\0Line end F8\0Document start F2\0Document end F4\0"
        "\0" TXT_EDIT_MENU_PAGES TXT_EDIT_MENU_EDIT
        "\x14\x04" "Find Ctrl+F\0Replace Ctrl+R\0Continue Ctrl+G\0Undo Ctrl+Z\0"
        BASIC_GROUP HELP_GROUP;
    static const unsigned char actions[] = {
        0,
        MENU_NEW, CH_F1, CH_F3, MENU_SAVE_AS, 0, MENU_EXIT,
        CH_F6, CH_F8, CH_F2, CH_F4, 0,
        KEY_PAGE_UP, KEY_PAGE_DOWN,
        0, CH_F5, KEY_COPY, KEY_CUT, KEY_PASTE, 0, CH_DEL,
        KEY_FIND, KEY_REPLACE, KEY_CONTINUE, KEY_UNDO,
        FLOW_IMPORT, 0, FLOW_COMPILE, FLOW_RUN, MENU_HELP, MENU_ABOUT
    };
    /* Hide Basic in text mode while retaining stable action numbers. */
    definition[0] = basic ? 5 : 4;
    definition[sizeof(definition) - sizeof(BASIC_GROUP HELP_GROUP)] = basic ? 30 : 255;
    definition[sizeof(definition) - sizeof(HELP_GROUP)] = basic ? 40 : 30;
    KRNL_REQUEST.y = 1;
    KRNL_REQUEST.style = 22;
    tui_menu(definition, sizeof(definition), 0);
    invalidate_screen();
    return KRNL_REQUEST.result < sizeof(actions) ? actions[KRNL_REQUEST.result] : 0;
}

int main(void)
{
    unsigned char value;
    char name[FILENAME_MAX + 1];

    krnl_tui_clear();
    call(KRNL_ARGS);
    active_device = document_device = file_device = KRNL_REQUEST.y;
    if (FLOW_IN->tag == FLOW_TAG) {
        unsigned int pos = FLOW_OFFSET(FLOW_IN);
        file_device = FLOW_IN->drive - 1;
        memcpy(name, FLOW_IN->name, sizeof(name));
        name[FILENAME_MAX] = 0;
        load_document(name, 0);
        if (pos <= length()) move_to(pos);
    } else if (KRNL_REQUEST.data[0]) {
        status = TXT_EDIT_BAD_NAME;
        /* EDIT takes one path. KRNL_ARGS already supplied the drive and text. */
        KRNL_REQUEST.style = 0;
        call(KRNL_PATH);
        if (KRNL_REQUEST.result) {
            file_device = KRNL_REQUEST.y;
            strcpy(name, (char*)KRNL_REQUEST.data);
            if (KRNL_REQUEST.x || complete_name(name)) load_document(name, 1);
        }
    }
    for (;;) {
        render();
        call(KRNL_KEY_CURSOR);
        value = KRNL_REQUEST.result;
        fast_edit = 0;
        if (KRNL_REQUEST.count == KRNL_SESSION_RESUMED) {
            invalidate_screen();
            krnl_tui_clear();
            continue;
        }
        if (value == CH_F7) {
            value = menu();
            if (value == MENU_HELP || value == MENU_ABOUT) {
                show_help(value == MENU_ABOUT);
                continue;
            }
            if (value == MENU_SAVE_AS) {
                save_document(1);
                continue;
            }
            if (value == MENU_NEW) {
                if (discard()) {
                    reset_history();
                    head = top = 0;
                    tail = CAPACITY;
                    selection = NO_SELECTION;
                    set_name("");
                    dirty = 0;
                    status = TXT_EDIT_NEW;
                }
                continue;
            }
        }
        if (value == MENU_EXIT) {
            if (discard()) return 0;
            continue;
        }
        switch (value) {
            case FLOW_IMPORT: case FLOW_COMPILE: case FLOW_RUN:
                if (!basic) break;
                if (dirty) save_document(2);
                if (dirty) break;
                FLOW_OUT->tag = FLOW_TAG;
                FLOW_OUT->action = value;
                FLOW_OUT->drive = document_device + 1;
                FLOW_POSITION(FLOW_OUT,head);
                strcpy(FLOW_OUT->name, filename);
                basic_next(value==FLOW_IMPORT ? "basimp.cmd" : "bascomp.cmd");
                return 0;
            case KEY_FIND: case KEY_REPLACE: case KEY_CONTINUE: search(value); break;
            case KEY_UNDO: undo(); break;
            case CH_F1: case 15: selection = NO_SELECTION; read_document(); break;
            case CH_HOME: case CH_F2: move_to(0); break;
            case CH_F3: save_document(0); break;
            case CH_F4: move_to(length()); break;
            case CH_F5:
                selection = selection == NO_SELECTION ? head : NO_SELECTION;
                break;
            case CH_F6: move_cursor(edit_row); break;
            case CH_F8:
                move_cursor(edit_end - (edit_end < length() && byte_at(edit_end) != CH_ENTER));
                break;
            case KEY_PAGE_UP: vertical(0, ROWS); break;
            case KEY_PAGE_DOWN: vertical(1, ROWS); break;
            case HELP_KEY: show_help(0); break;
            case KEY_COPY: copy_selection(0); break;
            case KEY_CUT: copy_selection(1); break;
            case KEY_PASTE: paste(); break;
            case CH_ESC: selection = NO_SELECTION; break;
            case 9:
                if (tail - head >= 4) {
                    fast_edit = selection == NO_SELECTION && screen[edit_y][CACHE_VALID] &&
                                edit_end - edit_row < COLUMNS - 4;
                    if (fast_edit) edit_end += 4;
                    remember(0, 4);
                    memset(document + head, ' ', 4);
                    head += 4;
                    selection = NO_SELECTION;
                    dirty = 1;
                } else {
                    status = TXT_EDIT_TAB_FULL;
                }
                break;
            case CH_CURS_LEFT: if (head) move_cursor(head - 1); break;
            case CH_CURS_RIGHT: if (tail < CAPACITY) move_cursor(head + 1); break;
            case CH_CURS_UP: vertical(0, 1); break;
            case CH_CURS_DOWN: vertical(1, 1); break;
            case CH_DEL:
                if (head) {
                    fast_edit = selection == NO_SELECTION &&
                                    screen[DOCUMENT_TOP][CACHE_VALID] &&
                                head > edit_row && edit_end - edit_row < COLUMNS;
                    if (fast_edit) --edit_end;
                    --head;
                    remember(0, 0);
                    original[0] = document[head];
                    removed = 1;
                    selection = NO_SELECTION;
                    dirty = 1;
                }
                break;
            default:
                if (value == CH_ENTER || value == 10 || printable(value)) {
                    if (head < tail) {
                        fast_edit = selection == NO_SELECTION &&
                                    screen[DOCUMENT_TOP][CACHE_VALID] &&
                                    value != CH_ENTER && value != 10 &&
                                    edit_end - edit_row < COLUMNS - 1;
                        if (fast_edit) ++edit_end;
                        remember(0, 1);
                        document[head++] = value == 10 ? CH_ENTER : value;
                        selection = NO_SELECTION;
                        dirty = 1;
                    } else {
                        status = TXT_EDIT_FULL;
                    }
                }
                break;
        }
    }
}
