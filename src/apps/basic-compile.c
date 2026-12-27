#include "basic-code.h"
#include <string.h>

#define MAX_LABELS BASIC_MAX_LABELS
#define MAX_BLOCKS BASIC_BLOCKS
#define MAX_NAME 31

typedef struct {
    unsigned int id, offset;
    unsigned char named;
} Target;
typedef struct {
    unsigned int line, offset;
} Location;
enum { IF_PENDING, IF_BODY, WHILE_BODY, DO_BODY, FOR_BODY };
typedef struct {
    unsigned char kind, counter, pretest;
    unsigned int start, exits;
    Location origin;
} Block;

static Target labels[MAX_LABELS], jumps[MAX_LABELS];
static Location origins[MAX_LABELS];
static Block blocks[MAX_BLOCKS];
static unsigned char nesting;
static unsigned int label_count, jump_count, cursor, source_size, used;
static unsigned int physical, previous_number;
static char names[4096], token[MAX_NAME + 1];
static unsigned int name_end;
static unsigned int (*source)(unsigned int);
static unsigned char* code;
static unsigned char failed, depth;
const char* basic_error;
unsigned int basic_error_line;
unsigned int basic_error_offset;

static unsigned char peek(void)
{
    unsigned int b;
    if (cursor >= source_size) return 13;
    b = source(cursor);
    if (b <= 255) return b;
    source_size = cursor;
    return 13;
}

static unsigned char upper(unsigned char c)
{
    if (c >= 0xc1 && c <= 0xda) return c - 0x80;
    if (c >= 0x61 && c <= 0x7a) return c - 0x20;
    return c;
}

static unsigned char letter(unsigned char c)
{
    c = upper(c);
    return c >= 0x41 && c <= 0x5a;
}

static void space(void)
{
    while (peek() == ' ' || peek() == 9) ++cursor;
}

static unsigned char take(unsigned char c)
{
    space();
    if (peek() != c) return 0;
    ++cursor;
    return 1;
}

static void require(unsigned char c)
{
    if (!take(c)) failed = 1;
}

static unsigned char ident_char(unsigned char c)
{
    return letter(c) || (c >= '0' && c <= '9') || c == 95;
}

static unsigned char identifier(void)
{
    unsigned char n = 0;
    space();
    if (!letter(peek())) return 0;
    do {
        if (n == MAX_NAME) {
            failed = 1;
            return 0;
        }
        token[n++] = upper(peek());
        ++cursor;
    } while (ident_char(peek()));
    token[n] = 0;
    return 1;
}

/* Intern complete PETSCII names. Never use a hash as a unique identity. */
static unsigned int intern(void)
{
    unsigned int pos = 0, len = strlen(token)+1;
    while (pos < name_end) {
        if (!strcmp(names+pos, token)) return pos;
        pos += strlen(names+pos)+1;
    }
    if (len > sizeof(names)-pos) {
        failed = 1;
        return 0;
    }
    strcpy(names+pos, token);
    name_end += len;
    return pos;
}

static unsigned char word(const char* text)
{
    unsigned int start;
    space();
    start = cursor;
    while (*text && upper(peek()) == upper(*text)) {
        ++cursor;
        ++text;
    }
    if (!*text && !ident_char(peek())) return 1;
    cursor = start;
    return 0;
}

static unsigned int number(unsigned int limit)
{
    unsigned int n = 0;
    unsigned char digit;
    space();
    if (peek() < '0' || peek() > '9') failed = 1;
    while (peek() >= '0' && peek() <= '9') {
        digit = peek() - '0';
        if (n > (limit - digit) / 10) failed = 1;
        else n = n * 10 + digit;
        ++cursor;
    }
    return n;
}

static void emit(unsigned char value)
{
    if (used == BASIC_CODE_LIMIT) { basic_error="Program too large"; failed=1; }
    else code[used++] = value;
}

static void emit_word(unsigned int value)
{
    emit((unsigned char)value);
    emit((unsigned char)(value >> 8));
}

static void expression(void);

static unsigned int symbols[BASIC_VARS];
static unsigned char types[BASIC_VARS], ranks[BASIC_VARS], symbol_count;
static unsigned char suffix(void)
{
    switch (peek()) {
        case '%': ++cursor; return BT_INTEGER;
        case '&': ++cursor; return BT_BYTE;
        case '$': ++cursor; return BT_STRING;
        case '!': ++cursor; break;
    }
    return BT_SINGLE;
}

/* Scalars and arrays have distinct entries. A and A! share a type. */
static unsigned char symbol(unsigned char declare)
{
    unsigned char i, type, array;
    unsigned int id;
    if (!identifier()) { failed = 1; return 0; }
    id = intern();
    type = suffix();
    space();
    array = peek() == '(';
    for (i=0; i<symbol_count; ++i)
        if (symbols[i] == id && types[i] == type && !!ranks[i] == array) return i;
    if (!declare || i == BASIC_VARS) {
        basic_error = declare ? "Too many variables" : "Undeclared variable";
        failed = 1;
        return 0;
    }
    symbols[i] = id;
    types[i] = type;
    ranks[i] = array;
    ++symbol_count;
    return i;
}

static unsigned char variable(void)
{
    unsigned char i = symbol(0);
    if (ranks[i] || types[i] == BT_STRING) failed = 1;
    return i;
}

static unsigned char indices(void)
{
    unsigned char n = 0;
    if (take('(')) {
        do {
            if (n == 255) { failed = 1; return 0; }
            expression();
            ++n;
        } while (!failed && take(','));
        require(')');
    }
    return n;
}

static void declare_vars(void)
{
    unsigned char i;
    do {
        i = symbol(1);
        if (failed) return;
        ranks[i] = indices();
        emit(BC_DIM);
        emit(i);
        emit(types[i]);
        emit(ranks[i]);
    } while (!failed && take(','));
}

static void clear_vars(void)
{
    unsigned char i;
    if (word("all")) { emit(BC_RESET); return; }
    do {
        i = symbol(0);
        if (ranks[i]) { require('('); require(')'); }
        emit(BC_ERASE);
        emit(i);
    } while (!failed && take(','));
}

static void literal(void)
{
    unsigned int offset;
    emit(BC_STRING);
    offset = used;
    emit_word(0);
    while (!failed && peek()!=13 && peek()!=10 && peek()!='"') {
        emit(peek());
        ++cursor;
    }
    require('"');
    if (!failed) {
        code[offset] = used-offset-2;
        code[offset+1] = (used-offset-2)>>8;
    }
}

static void atom(void)
{
    unsigned char v, indexed;
    unsigned int n;
    if (++depth > 12) {
        failed = 1;
    } else if (take('-')) {
        atom();
        emit(BC_NEG);
    } else if (take('(')) {
        expression();
        require(')');
    } else if (word("ubound")) {
        require('(');
        v=symbol(0);
        if (!ranks[v]) failed=1;
        if (take('(')) require(')');
        require(')');
        emit(BC_UBOUND);
        emit(v);
    } else if (word("key")) {
        require('(');
        require(')');
        emit(BC_KEY);
    } else if (word("rnd")) {
        require('(');
        expression();
        require(')');
        emit(BC_RND);
    } else if (take('"')) {
        literal();
    } else if (peek() >= '0' && peek() <= '9') {
        n = number(32768u);
        if (peek() == '.') {
            ++cursor;
            emit(BC_DECIMAL);
            emit_word(n);
            if (peek() < '0' || peek() > '9') failed = 1;
            while (!failed && peek()>='0' && peek()<='9') {
                emit(peek()-'0'+1);
                ++cursor;
            }
            emit(0);
        } else {
            emit(BC_PUSH);
            emit_word(n);
        }
    } else {
        v = symbol(0);
        indexed = indices();
        if (indexed != ranks[v]) failed = 1;
        emit(indexed ? BC_GET : BC_LOAD);
        emit(v);
        if (indexed) emit(indexed);
    }
    --depth;
}

static void product(void)
{
    unsigned char op;
    atom();
    while (!failed) {
        if (take('*')) op = BC_MUL;
        else if (take('/')) op = BC_DIV;
        else if (word("mod")) op = BC_MOD;
        else return;
        atom();
        emit(op);
    }
}

static void sum(void)
{
    unsigned char op;
    product();
    while (!failed) {
        if (take('+')) op = BC_ADD;
        else if (take('-')) op = BC_SUB;
        else return;
        product();
        emit(op);
    }
}

static void expression(void)
{
    unsigned char op;
    sum();
    if (failed) return;
    if (take('=')) op = BC_EQ;
    else if (take('<')) {
        if (take('=')) op = BC_LE;
        else if (take('>')) op = BC_NE;
        else op = BC_LT;
    } else if (take('>')) op = take('=') ? BC_GE : BC_GT;
    else return;
    sum();
    emit(op);
}

static unsigned char line_end(void)
{
    return cursor >= source_size || peek() == 13 || peek() == 10;
}

static unsigned char end_statement(void)
{
    space();
    return line_end() || peek() == 39 || peek() == ':';
}

static void patch(unsigned int at, unsigned int value)
{
    if (at+1 >= used) failed = 1;
    else {
        code[at] = value;
        code[at+1] = value >> 8;
    }
}

static void target(Target* item, unsigned char named, unsigned int id)
{
    item->named = named;
    item->id = id;
    item->offset = used;
}

static unsigned int find_target(unsigned char named, unsigned int id)
{
    unsigned int i;
    for (i=0; i<label_count; ++i)
        if (labels[i].named == named && labels[i].id == id) return labels[i].offset;
    return 0;
}

static void label(unsigned char named, unsigned int id)
{
    if (label_count == MAX_LABELS || find_target(named, id)) {
        basic_error = "Duplicate or excess label";
        failed = 1;
    }
    else target(&labels[label_count++], named, id);
}

static void location(Location* p)
{
    p->line = basic_error_line;
    p->offset = basic_error_offset;
}

static unsigned int report(Location* p)
{
    basic_error_line = p->line;
    basic_error_offset = p->offset;
    return 0;
}

static void jump(unsigned char op)
{
    unsigned char named;
    unsigned int id;
    if (jump_count == MAX_LABELS) {
        failed = 1;
        return;
    }
    named = identifier();
    id = named ? intern() : number(65535u);
    emit(op);
    location(&origins[jump_count]);
    target(&jumps[jump_count++], named, id);
    emit_word(0);
}

static Block* open_block(unsigned char kind)
{
    Block* b;
    if (nesting == MAX_BLOCKS) {
        failed = 1;
        return 0;
    }
    b = &blocks[nesting++];
    b->kind = kind;
    b->start = used;
    b->exits = b->pretest = 0;
    location(&b->origin);
    return b;
}

/* Pending forward branches form a linked list in the operand bytes. */
static void branch(Block* b, unsigned char op)
{
    unsigned int at;
    emit(op);
    at = used;
    emit_word(b->exits);
    b->exits = at;
}

static void resolve(Block* b)
{
    unsigned int at;
    while (!failed && b->exits) {
        at = b->exits;
        b->exits = code[at] | ((unsigned int)code[at+1] << 8);
        patch(at, used);
    }
}

static void exit_loop(void)
{
    unsigned char n = nesting;
    while (n && blocks[n-1].kind < WHILE_BODY) --n;
    if (!n) failed = 1;
    else branch(&blocks[n-1], BC_JUMP);
}

static void condition(void)
{
    Block* b;
    expression();
    if (!word("then")) { failed = 1; return; }
    if (word("exit")) {
        emit(BC_FALSE);
        emit_word(used+5);
        exit_loop();
    } else if (word("begin")) {
        b = open_block(IF_BODY);
        if (b) branch(b, BC_FALSE);
    } else if (end_statement()) {
        b = open_block(IF_PENDING);
        if (b) branch(b, BC_FALSE);
    } else jump(BC_IF);
}

static void begin_loop(unsigned char kind)
{
    Block* b = open_block(kind);
    if (!b) return;
    if (kind == WHILE_BODY || word("while")) b->pretest = BC_FALSE;
    else if (word("until")) b->pretest = BC_IF;
    if (b->pretest) {
        expression();
        branch(b, b->pretest);
    }
}

static void close_loop(unsigned char kind)
{
    Block* b;
    unsigned char op = BC_JUMP;
    if (!nesting || blocks[nesting-1].kind != kind) { failed = 1; return; }
    b = &blocks[--nesting];
    if (kind == DO_BODY && !b->pretest) {
        if (word("while")) op = BC_IF;
        else if (word("until")) op = BC_FALSE;
        if (op != BC_JUMP) expression();
    }
    emit(op);
    emit_word(b->start);
    resolve(b);
}

static void begin_for(void)
{
    Block* b = open_block(FOR_BODY);
    if (!b) return;
    b->counter = variable();
    require('=');
    expression();
    if (!word("to")) { failed = 1; return; }
    expression();
    if (word("step")) expression();
    else { emit(BC_PUSH); emit_word(1); }
    emit(BC_FOR);
    emit(b->counter);
    emit(nesting-1);
    b->exits = used;
    emit_word(0);
    b->start = used;
}

static void next_for(void)
{
    Block* b;
    if (!nesting || blocks[nesting-1].kind != FOR_BODY) { failed = 1; return; }
    b = &blocks[--nesting];
    if (!end_statement() && variable()!=b->counter) failed = 1;
    emit(BC_NEXT);
    emit(b->counter);
    emit(nesting);
    emit_word(b->start);
    resolve(b);
}

static void print_statement(void)
{
    space();
    if (end_statement()) {
        emit(BC_NEWLINE);
        return;
    }
    do {
        space();
        if (end_statement()) return;
        expression();
        emit(BC_PRINT);
    } while (!failed && take(';'));
    emit(BC_NEWLINE);
}

/* Keep the filename token intact for the shared CMD-OS path parser.
 * A drive colon belongs to the filename. A later colon starts a statement. */
static void run_file(unsigned char op)
{
    unsigned char n=0, quoted=0, c, end;
    char arg[80];
    space();
    while (!line_end()) {
        c = peek();
        if (!quoted && (c==39 || (c==':' && (n!=1 || !letter(arg[0]))))) break;
        if (n==79) { failed=1; return; }
        if (c=='"') quoted=!quoted;
        arg[n++]=c;
        ++cursor;
    }
    while (n && (arg[n-1]==' ' || arg[n-1]==9)) --n;
    if (quoted || !n) { failed=1; return; }
    if (op==BC_RUN) {
        end=n-(arg[n-1]=='"');
        if (end<5 || arg[end-4]!='.' || upper(arg[end-3])!=0x50 ||
            upper(arg[end-2])!=0x52 || upper(arg[end-1])!=0x47) { failed=1; return; }
    }
    emit(op);
    for (c=0; c<n; ++c) emit(arg[c]);
    emit(0);
}

static void window_statement(void)
{
    unsigned char n=0;
    if (!end_statement()) {
        do {
            if (++n>6) { failed=1; return; }
            expression();
        } while (!failed && take(','));
        if (n<4) failed=1;
    }
    emit(BC_WINDOW);
    emit(n);
}

static void attribute(unsigned char ch)
{
    if (word("off")) ch |= 128;
    else if (!word("on")) failed=1;
    emit(BC_ATTRIBUTE);
    emit(ch);
}

static void statement(void)
{
    unsigned char v, indexed;
    if (word("rem") || take('\'')) {
        while (!line_end()) ++cursor;
    } else if (word("print") || take('?')) print_statement();
    else if (word("directory")) {
        v=255;
        if (!end_statement()) {
            unsigned int mark;
            if (!identifier()) { failed=1; return; }
            mark=intern();
            if (suffix()!=BT_STRING) failed=1;
            if (take('(')) require(')');
            for (v=0; v<symbol_count; ++v)
                if (symbols[v]==mark && types[v]==BT_STRING && ranks[v]==1) break;
            if (v==symbol_count) failed=1;
        }
        emit(BC_DIRECTORY);
        emit(v);
    }
    else if (word("dim")) declare_vars();
    else if (word("clear")) clear_vars();
    else if (word("run")) run_file(BC_RUN);
    else if (word("run64")) run_file(BC_RUN64);
    else if (word("run128")) run_file(BC_RUN128);
    else if (word("goto")) jump(BC_JUMP);
    else if (word("gosub")) jump(BC_CALL);
    else if (word("return")) emit(BC_RETURN);
    else if (word("if")) condition();
    else if (word("bend")) {
        if (!nesting || blocks[nesting-1].kind != IF_BODY) failed = 1;
        else resolve(&blocks[--nesting]);
    } else if (word("while")) begin_loop(WHILE_BODY);
    else if (word("wend")) close_loop(WHILE_BODY);
    else if (word("do")) begin_loop(DO_BODY);
    else if (word("loop")) close_loop(DO_BODY);
    else if (word("for")) begin_for();
    else if (word("next")) next_for();
    else if (word("exit")) exit_loop();
    else if (word("window")) window_statement();
    else if (word("reverse")) attribute(18);
    else if (word("underline")) attribute(2);
    else if (word("blink")) attribute(15);
    else if (word("cls")) emit(BC_CLEAR);
    else if (word("end")) emit(BC_END);
    else if (word("locate")) {
        expression();
        require(',');
        expression();
        emit(BC_LOCATE);
    } else if (word("sleep")) { expression(); emit(BC_SLEEP); }
    else {
        word("let");
        v = symbol(0);
        indexed = indices();
        if (indexed != ranks[v]) failed = 1;
        require('=');
        expression();
        emit(indexed ? BC_PUT : BC_STORE);
        emit(v);
        if (indexed) emit(indexed);
    }
}

static void parse_line(void)
{
    unsigned int start;
    unsigned char numbered = 0;
    basic_error_offset = cursor;
    basic_error_line = ++physical;
    space();
    if (line_end()) return;
    if (peek()>='0' && peek()<='9') {
        numbered = 1;
        basic_error_line = number(65535u);
        if (!basic_error_line || basic_error_line <= previous_number) {
            failed = 1;
            return;
        }
        previous_number = basic_error_line;
        label(0, previous_number);
        space();
    }
    if (line_end() || failed) return;
    if (nesting && blocks[nesting-1].kind == IF_PENDING) {
        if (!word("begin")) { failed = 1; return; }
        blocks[nesting-1].kind = IF_BODY;
    } else {
        start = cursor;
        if (!numbered && identifier() && peek() == ':') {
            ++cursor;
            space();
            if (line_end()) { label(1,intern()); return; }
        }
        cursor = start;
        statement();
    }
    while (!failed) {
        space();
        if (line_end()) return;
        if (take(39)) {
            while (!line_end()) ++cursor;
            return;
        }
        if (!take(':') || end_statement()) { failed = 1; return; }
        statement();
    }
}

unsigned int basic_compile(unsigned int (*read_byte)(unsigned int),
                           unsigned char* output,
                           void (*progress)(void))
{
    unsigned int i, address;
    source = read_byte;
    source_size = 0xffff;
    code = output;
    memcpy(code, BASIC_HEADER, BASIC_HEADER_SIZE);
    used = BASIC_HEADER_SIZE;
    basic_error = "Syntax error";
    symbol_count = 0;
    physical = previous_number = name_end = nesting = 0;
    cursor = label_count = jump_count = basic_error_line = failed = depth = 0;
    basic_error_offset = 0;
    while (cursor < source_size && !failed) {
        parse_line();
        if (progress && !(physical & 15)) progress();
        if (cursor < source_size) ++cursor;
    }
    if (failed) return 0;
    if (nesting) { basic_error="Unclosed block"; return report(&blocks[nesting-1].origin); }
    emit(BC_END);
    if (failed) return 0;
    for (i=0; i<jump_count; ++i) {
        address = find_target(jumps[i].named, jumps[i].id);
        if (!address) { basic_error="Unknown jump target"; return report(&origins[i]); }
        patch(jumps[i].offset, address);
    }
    return failed ? 0 : used;
}
