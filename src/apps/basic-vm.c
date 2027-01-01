#ifdef BASIC_NATIVE
#include <conio.h>
#else
#include "../lib/tui.h"
#include "../locale/locale.h"
#include "../kernel/cmdosk-abi.h"
#endif
#include "basic-code.h"
#include <cbm.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>

#define CODE_ERROR "Invalid BASIC p-code or runtime error."
#define RETURN_TIP "Press Enter or Esc to return."



char basic_run_arg[80];
unsigned char basic_run_op;
static const unsigned char* code;

static unsigned int returns[32], size, pc, random_state;
static unsigned char rp, pending_key, cancelled, fault;
#include "basic-number.h"
/* Fast FOR only runs with an empty expression stack. */
#define FAST_COUNT 16
union {
    Value values[320];
    struct {
        unsigned char lane[4][128];
        /* Keep the first five arrays after lane in sync with basic-fast.s. */
        unsigned char fa[FAST_COUNT], fb[FAST_COUNT], fd[FAST_COUNT];
        unsigned char fsub[FAST_COUNT], narrow[FAST_COUNT];
        unsigned char touched[BASIC_VARS];
        unsigned fpos[FAST_COUNT+1];
    } fast;
} basic_scratch;
#define stack basic_scratch.values
static unsigned int sp, available;
static unsigned char *pool;
static unsigned pool_limit;
static unsigned char types[BASIC_VARS], ranks[BASIC_VARS];
static unsigned int offsets[BASIC_VARS], bytes[BASIC_VARS];

#ifndef BASIC_NATIVE
static void call(unsigned char operation)
{
    KRNL_REQUEST.operation = operation;
    ((void (*)(void))0x0e00)();
}

static void console(const unsigned char* data, unsigned int count)
{
    unsigned char chunk;
    while (count) {
        chunk = count > KRNL_BUFFER_SIZE ? KRNL_BUFFER_SIZE : count;
        memcpy(KRNL_REQUEST.data, data, chunk);
        KRNL_REQUEST.style = 1;
        KRNL_REQUEST.count = chunk;
        call(KRNL_CONSOLE_WRITE);
        data += chunk;
        count -= chunk;
    }
}

#else
static void console(const unsigned char* data, unsigned int count)
{
    while (count--) cbm_k_bsout(*data++);
}
#endif

static void newline(void)
{
    /* KERNAL CR advances once at the active left margin. */
    cbm_k_bsout(13);
}

void basic_vm_message(const char* text)
{
    console((const unsigned char*)text, strlen(text));
    newline();
}

void basic_vm_wait(void)
{
#ifdef BASIC_NATIVE
    basic_vm_message("Press Return to finish.");
    while (cbm_k_getin()!=13) {}
#else
    KRNL_REQUEST.style = 0;
    call(KRNL_CONSOLE_POSITION);
    KRNL_REQUEST.x = 0;
    KRNL_REQUEST.style = KRNL_TUI_TEXT;
    KRNL_REQUEST.count = sizeof(RETURN_TIP) - 1;
    memcpy(KRNL_REQUEST.data, RETURN_TIP, sizeof(RETURN_TIP));
    krnl_tui_text_span(KRNL_REQUEST.x, KRNL_REQUEST.y, KRNL_REQUEST.count,
                       KRNL_REQUEST.style, KRNL_REQUEST.data);
    do {
        call(KRNL_KEY_READ);
    } while (KRNL_REQUEST.result != 13 && KRNL_REQUEST.result != 27);
#endif
}

static void poll(void)
{
    unsigned char key;
#ifdef BASIC_NATIVE
    key=cbm_k_getin();
#else
    call(KRNL_KEY_POLL);
    key = KRNL_REQUEST.result;
#endif
    if (key == 27) cancelled = 1;
    else if (key) pending_key = key;
}

static unsigned char fetch(void)
{
    if (pc >= size) {
        fault = 1;
        return 0;
    }
    return code[pc++];
}

static unsigned int word(void)
{
    unsigned int low = fetch();
    return low | ((unsigned int)fetch() << 8);
}

static Value pop(void)
{
    if (sp) return stack[--sp];
    fault = 1;
    return 0;
}

static void push(Value value)
{
    if (sp < sizeof(stack) / sizeof(stack[0])) stack[sp++] = value;
    else fault = 1;
}

#ifndef BASIC_NATIVE
/* Directory strings are immutable snapshots. Retain entries copied to
 * another variable when refreshing the destination array. */
typedef struct {
    char name[17];
    unsigned int size;
    unsigned char type, device, live;
} DirString;
/* Directory snapshots grow downward from the end of the arena. */
static DirString *dir_end;
static unsigned char slots;
#define ENTRY(i) (dir_end[-1-(int)(i)])
static char row_text[2][46];

static const char* kind(unsigned char type)
{
    switch (type) {
        case KRNL_SWAP_TYPE: return "SWP";
        case CBM_T_PRG: return "PRG";
        case CBM_T_SEQ: return "SEQ";
        case CBM_T_USR: return "USR";
        case CBM_T_REL: return "REL";
        case CBM_T_DIR: return "DIR";
        default: return "???";
    }
}

static void right_number(char* end, unsigned int n)
{
    do {
        *--end = '0'+n%10;
        n /= 10;
    } while (n);
}

/* Match the file rows of SHELL DIR (blocks, KiB, type, quoted name). */
static void format_entry(char* s, DirString* entry)
{
    unsigned int size = entry->size;
    unsigned int whole, fraction;
    unsigned long kb100;
    if (entry->device) kb100 = ((unsigned long)size*25400UL+512)/1024;
    else kb100 = ((unsigned long)size*100+512)/1024;
    whole = kb100/100;
    fraction = kb100%100;
    memset(s,' ',26);
    right_number(s+6,entry->device ? size : (size>>9)+((size&511)!=0));
    right_number(s+13,whole);
    s[whole>=10000 ? 7 : whole>=1000 ? 8 : whole>=100 ? 9 : whole>=10 ? 10 : 11]='(';
    /* One parenthesis immediately before the first digit. */
    s[13]='.';
    s[14]='0'+fraction/10;
    s[15]='0'+fraction%10;
    s[16]=')';
    memcpy(s+19,kind(entry->type),3);
    s[25]='"';
    strcpy(s+26,entry->name);
    strcat(s,"\"");
}

#endif
/* Inline one PETSCII byte above code offsets and below directory references. */
#define CHAR_REF 0x5000u
#if BASIC_CODE_LIMIT > CHAR_REF
#error BASIC code offsets overlap character references
#endif
static const unsigned char* string_data(unsigned int ref, unsigned char slot, unsigned int* len);
/* Computed strings live before the variable pool. Each block stores
 * capacity, length and bytes. References survive DIM and pool movement. */
#define TEXT_REF 0x9000u
static unsigned char* heap;

static unsigned char referenced(unsigned ref)
{
    unsigned i, p, other;
    for (i=0;i<sp;++i)
        if (stack[i]==(STRING_REF|ref)) return 1;
    for (i=0;i<BASIC_VARS;++i) {
        if (!bytes[i] || types[i]!=BT_STRING) continue;
        for (p=offsets[i]+2*ranks[i];p<offsets[i]+bytes[i];p+=2) {
            memcpy(&other,pool+p,2);
            if (ref==other) return 1;
        }
    }
    return 0;
}

static void make_text(const unsigned char* data, unsigned n)
{
    unsigned char *p=heap;
    unsigned ref=TEXT_REF, capacity=3;
    if (!n) { push(STRING_REF); return; }
    if (n==1) { push(STRING_REF|CHAR_REF|*data); return; }
    while (p<pool) {
        if (*p>=n && !referenced(ref)) break;
        ref+=*p+2;
        p+=*p+2;
    }
    if (p==pool) {
        /* Geometric growth bounds waste in LEFT$(s$,i) loops. */
        while (capacity<n) capacity=capacity*2+1;
        if (capacity+2>pool_limit-available) capacity=n;
        if (capacity+2>pool_limit-available) { fault=3; return; }
        memmove(pool+capacity+2,pool,available);
        pool+=capacity+2;
        pool_limit-=capacity+2;
        *p=capacity;
    }
    memmove(p+2,data,n);
    p[1]=n;
    push(STRING_REF|ref);
}

static void parse_number(const unsigned char* p, unsigned n)
{
    const unsigned char* end=p+n;
    unsigned char c,negative=0,dot=0,minus=0,significant=0;
    int scale=0,exponent=0;
    Value v=SIGN;
    while (p<end && *p==' ') ++p;
    if (p<end && (*p=='-' || *p=='+')) negative=*p++=='-';
    while (p<end && !fault) {
        c=*p++;
        if (c=='.' && !dot) { dot=1; continue; }
        if (c==' ') continue;
        if (c<'0' || c>'9') {
            if (c==69 || c==101 || c==197) {
                if (p<end && (*p=='-' || *p=='+')) minus=*p++=='-';
                while (p<end && *p>='0' && *p<='9' && exponent<1000)
                    exponent=exponent*10+*p++-'0';
            }
            break;
        }
        if (dot) --scale;
        if (significant<8) {
            if (significant || c!='0') ++significant;
            v=calc(BC_ADD,calc(BC_MUL,v,10),c-'0');
        } else ++scale;
    }
    scale+=minus ? -exponent : exponent;
    while (scale && !fault && v!=SIGN) {
        v=calc(scale<0 ? BC_DIV : BC_MUL,v,10);
        scale+=scale<0 ? 1 : -1;
    }
    push(negative ? negate(v) : v);
}

static void text_op(unsigned char op)
{
    int start=1, count=255;
    unsigned n;
    Value v;
    const unsigned char* data;
    if (op!=BC_VAL) {
        count=integer(pop());
        if (op==BC_MID) start=integer(pop());
    }
    v=pop();
    if (fault || !IS_STRING(v) || count<0 || count>255 || start<1 || start>255) {
        fault=1;
        return;
    }
    data=string_data((unsigned)v,0,&n);
    if (op==BC_VAL) { parse_number(data,n); return; }
    if (op==BC_RIGHT && n>count) data+=n-count;
    if (start>n) n=0;
    else { --start; data+=start; n-=start; }
    make_text(data,n<count ? n : count);
}

static const unsigned char* string_data(unsigned int ref, unsigned char slot, unsigned int* len)
{
    static unsigned char chars[2];
    if (ref>=TEXT_REF) {
        ref-=TEXT_REF;
        *len=heap[ref+1];
        return heap+ref+2;
    }
    if ((ref & 0xff00u)==CHAR_REF) {
        chars[slot]=(unsigned char)ref;
        *len=1;
        return chars+slot;
    }
#ifndef BASIC_NATIVE
    if (ref & 0x8000) {
        format_entry(row_text[slot], &ENTRY(ref&255));
        *len = strlen(row_text[slot]);
        return (const unsigned char*)row_text[slot];
    }
#endif
    *len = ref ? code[ref] | ((unsigned int)code[ref+1]<<8) : 0;
    return code+ref+2;
}

static void arithmetic(unsigned char op)
{
    Value b = pop();
    Value a = pop();
    int cmp;
    if (op < BC_EQ) { push(calc(op,a,b)); return; }
    if (IS_STRING(a) && IS_STRING(b)) {
        unsigned int m,n;
        const unsigned char* x = string_data((unsigned int)a,0,&m);
        const unsigned char* y = string_data((unsigned int)b,1,&n);
        cmp = memcmp(x,y,m<n?m:n);
        if (!cmp) cmp = (int)m-(int)n;
    } else cmp = compare(a,b);
    switch (op) {
        case BC_EQ: push(cmp == 0); break;
        case BC_NE: push(cmp != 0); break;
        case BC_LT: push(cmp < 0); break;
        case BC_LE: push(cmp <= 0); break;
        case BC_GT: push(cmp > 0); break;
        case BC_GE: push(cmp >= 0); break;
    }
}

static void erase(unsigned char v)
{
    unsigned char i;
    unsigned int start = offsets[v], n = bytes[v];
    if (!n) return;
    available -= n;
    memmove(pool+start,pool+start+n,available-start);
    for (i=0; i<BASIC_VARS; ++i)
        if (offsets[i] > start) offsets[i] -= n;
    bytes[v] = 0;
}

#ifndef BASIC_NATIVE
static void directory(unsigned char v)
{
    unsigned int i, p, ref, count=0, slot=0;
    unsigned char result, drive;
    DirString temp;
    DirString* e;
    if (v!=255) {
        if (v>=BASIC_VARS || !bytes[v] || types[v]!=BT_STRING || ranks[v]!=1) {
            fault=1;
            return;
        }
        erase(v);
        for (i=0; i<slots; ++i) ENTRY(i).live=0;
        for (i=0; i<BASIC_VARS; ++i) {
            if (!bytes[i] || types[i]!=BT_STRING) continue;
            for (p=offsets[i]+2*ranks[i]; p<offsets[i]+bytes[i]; p+=2) {
                memcpy(&ref,pool+p,2);
                if ((ref&0xff00)==0x8000) ENTRY(ref&255).live=1;
            }
        }
        if (available+2>pool_limit) { fault=3; return; }
        offsets[v]=available;
        available+=2;
    }
    call(KRNL_ARGS);
    drive=KRNL_REQUEST.y;
    call(KRNL_DIR_OPEN);
    if (KRNL_REQUEST.result) { fault=1; return; }
    for (;;) {
        call(KRNL_DIR_NEXT);
        result=KRNL_REQUEST.result;
        if (result) break;
        while (v!=255 && slot<slots && ENTRY(slot).live) ++slot;
        if (v!=255) {
            if (slot==255 || available+2u+(slot==slots ? sizeof(DirString) : 0)>pool_limit) {
                fault=3; break;
            }
            if (slot==slots) { ++slots; pool_limit-=sizeof(DirString); }
        }
        e=v==255 ? &temp : &ENTRY(slot);
        memcpy(e->name,KRNL_REQUEST.data,17);
        e->name[16]=0;
        e->size=KRNL_REQUEST.data[17] | ((unsigned int)KRNL_REQUEST.data[18]<<8);
        e->type=KRNL_REQUEST.style;
        e->device=drive;
        if (v==255) {
            format_entry(row_text[0],e);
            basic_vm_message(row_text[0]);
        } else {
            e->live=1;
            ref=0x8000 | slot++;
            memcpy(pool+available,&ref,2);
            available+=2;
            ++count;
        }
    }
    call(KRNL_DIR_CLOSE);
    if (!fault && result!=KRNL_DIR_END) fault=1;
    if (v!=255) {
        memcpy(pool+offsets[v],&count,2);
        bytes[v]=available-offsets[v];
    }
}

#endif
static void reset_vars(void)
{
    available = 0;
    heap=pool=(unsigned char*)code+size;
    pool_limit=BASIC_ARENA-size;
#ifndef BASIC_NATIVE
    slots=0;
    dir_end=(DirString*)(pool+pool_limit);
#endif
    memset(bytes,0,sizeof(bytes));
}

static const unsigned char widths[] = {4,2,1,2};
static void dimension(unsigned char v)
{
    unsigned char type = fetch(), rank = fetch();
    unsigned int i, elements = 1, room, n;
    int bound;
    if (type>BT_STRING || rank>sp || fault) { fault = 1; return; }
    erase(v);
    offsets[v] = available;
    ranks[v] = rank;
    types[v] = type;
    room = pool_limit-available;
    if (room < rank*2u) { fault = 3; return; }
    room = (room-rank*2u)/widths[type];
    sp -= rank;
    for (i=0; i<rank; ++i) {
        bound = integer(stack[sp+i]);
        n = (unsigned int)bound+1;
        if (fault || bound<0) { fault=1; return; }
        if (elements > room/n) { fault=3; return; }
        memcpy(pool+available,&n,2);
        available += 2;
        elements *= n;
    }
    if (elements>room) { fault = 3; return; }
    n = elements*widths[type];
    memset(pool+available,0,n);
    available += n;
    bytes[v] = available-offsets[v];
}

static Value convert(unsigned char type, Value value)
{
    int n;
    if (type == BT_STRING) {
        if (!IS_STRING(value)) fault = 1;
        return value;
    }
    if (type == BT_SINGLE) return real(value);
    n = integer(value);
    if (type == BT_BYTE && (n<0 || n>255)) fault = 1;
    return INTVAL(n);
}

static void variable(unsigned char op)
{
    unsigned char v = fetch(), rank, type;
    unsigned int i, n, index=0;
    Value value = 0;
    unsigned char* p;
    int sub;
    if (v >= BASIC_VARS || fault) { fault = 1; return; }
    if (op == BC_DIM) { dimension(v); return; }
    if (!bytes[v]) { fault = 2; return; }
    if (op == BC_ERASE) { erase(v); return; }
    rank = (op == BC_GET || op == BC_PUT) ? fetch() : 0;
    type = types[v];
    p = pool+offsets[v];
    if (op == BC_STORE || op == BC_PUT) value = convert(type,pop());
    if (fault || rank != ranks[v] || rank>sp) { fault = 1; return; }
    sp -= rank;
    for (i=0; i<rank; ++i) {
        sub = integer(stack[sp+i]);
        memcpy(&n,p,2);
        p+=2;
        if (sub<0 || sub>=n || fault) { fault=1; return; }
        index = index*n+sub;
    }
    p += index*widths[type];
    if (op == BC_STORE || op == BC_PUT) memcpy(p,&value,widths[type]);
    else {
        memcpy(&value,p,widths[type]);
        if (type == BT_STRING) value |= STRING_REF;
        else if (type == BT_SINGLE && !value) value=SIGN;
        push(value);
    }
}

static void decimal(void)
{
    Value a = real(word()), scale = real(1);
    unsigned char digit;
    while (!fault && (digit=fetch()) != 0) {
        if (digit>10) { fault=1; return; }
        scale = calc(BC_DIV,scale,10);
        a = calc(BC_ADD,a,calc(BC_MUL,scale,digit-1));
    }
    push(a);
}

static unsigned char exact(Value x, long *out);

static void print_value(Value v, unsigned char as_string)
{
    char buffer[25];
    char* digits=buffer+1;
    long whole;
    unsigned int pos, n;
    int exponent = 0, i, d;
    if (IS_STRING(v)) {
        const unsigned char* text = string_data((unsigned int)v,0,&n);
        if (as_string) fault=1;
        else console(text,n);
        return;
    }
    if (SMALL(v) || v == SIGN) itoa((int)v,digits,10);
    else if (exact(v,&whole) && whole>=-9999999L && whole<=9999999L)
        ltoa(whole,digits,10);
    else {
        pos = 0;
        if (v & SIGN) { digits[pos++]='-'; v ^= SIGN; }
        while (compare(v,10)>=0 && !fault) { v=calc(BC_DIV,v,10); ++exponent; }
        while (compare(v,1)<0 && !fault) { v=calc(BC_MUL,v,10); --exponent; }
        if (fault) return;
        /* Seven significant digits, rounded before decimal placement. */
        v=calc(BC_ADD,v,0x350637bdUL);
        if (compare(v,10)>=0) { v=real(1); ++exponent; }
        i = exponent < -4 || exponent > 6 ? 0 : exponent;
        if (i<0) {
            digits[pos++]='0'; digits[pos++]='.';
            while (++i<0) digits[pos++]='0';
            i=-1;
        }
        for (n=0; n<7; ++n) {
            d=integer(v);
            digits[pos++]='0'+d;
            if (i==(int)n) digits[pos++]='.';
            v=calc(BC_MUL,calc(BC_SUB,v,INTVAL(d)),10);
        }
        while (digits[pos-1]=='0') --pos;
        if (digits[pos-1]=='.') --pos;
        if (exponent < -4 || exponent > 6) {
            digits[pos++]='E';
            itoa(exponent,digits+pos,10);
        } else digits[pos]=0;
    }
    if (as_string) {
        if (*digits!='-') *--digits=' ';
        make_text((const unsigned char*)digits,strlen(digits));
    } else console((const unsigned char*)digits,strlen(digits));
}

/* The C128 KERNAL clock advances at 60 jiffies per second. */
static void sleep_ticks(unsigned char ticks)
{
    unsigned char start = (unsigned char)clock();
    while (!cancelled && (unsigned char)((unsigned char)clock()-start) < ticks)
        poll();
}

static Value limits[BASIC_BLOCKS], steps[BASIC_BLOCKS];

#include "basic-fast.h"

static void for_loop(unsigned char op)
{
    unsigned char v = fetch(), slot = fetch(), active;
    unsigned int target = word();
    Value value = 0;
    unsigned char* p;
    if (fault || v >= BASIC_VARS || slot >= BASIC_BLOCKS ||
        target < BASIC_HEADER_SIZE || target >= size || ranks[v] || types[v]==BT_STRING) {
        fault = 1;
        return;
    }
    if (!bytes[v]) { fault = 2; return; }
    p = pool+offsets[v];
    if (op == BC_FOR) {
        steps[slot] = pop();
        if (types[v]!=BT_SINGLE) steps[slot]=INTVAL(integer(steps[slot]));
        limits[slot] = pop();
        value = convert(types[v],pop());
    } else {
        memcpy(&value,p,widths[types[v]]);
        if (types[v]==BT_SINGLE && !value) value=SIGN;
        value = calc(BC_ADD,value,steps[slot]);
    }
    if (fault || !truth(steps[slot])) { fault=1; return; }
    if (types[v]==BT_BYTE && (unsigned int)value>255) {
        if (op==BC_FOR) fault=1;
        return;
    }
    if (types[v]==BT_INTEGER && op==BC_NEXT) {
        int prev;
        memcpy(&prev,p,2);
        if (((int)steps[slot]>0) != ((int)value>prev)) return;
    }
    memcpy(p,&value,widths[types[v]]);
    active = compare(steps[slot],0)>0 ? compare(value,limits[slot])<=0 : compare(value,limits[slot])>=0;
    if (active == (op==BC_NEXT)) pc=target;
    else if (op==BC_FOR && !fault) fast_for(v,slot,target);
}

#ifndef BASIC_NATIVE
/* KERNAL screen editor margins in common RAM. WINDOW uses absolute
 * zero-based columns and rows. LOCATE remains one-based within them. */
#define BOTTOM (*(volatile unsigned char*)0xe4)
#define TOP    (*(volatile unsigned char*)0xe5)
#define LEFT   (*(volatile unsigned char*)0xe6)
#define RIGHT  (*(volatile unsigned char*)0xe7)

static void full_screen(void)
{
    TOP=LEFT=0;
    RIGHT=79;
    BOTTOM=24;
}

static void set_window(void)
{
    unsigned char n=fetch(), row;
    int l,t,r,b,border=0,clear=0;
    if (!n) { full_screen(); gotoxy(0,0); return; }
    if (n<4 || n>6) { fault=1; return; }
    if (n==6) border=truth(pop());
    if (n>=5) clear=truth(pop());
    b=integer(pop());
    r=integer(pop());
    t=integer(pop());
    l=integer(pop());
    if (fault || t<0 || l<0 || b>24 || r>79 || b-t<2*border || r-l<2*border) {
        fault=1;
        return;
    }
    full_screen();
    if (border) {
        gotoxy(l,t);
        cputc(CH_ULCORNER); chline(r-l-1); cputc(CH_URCORNER);
        for (row=t+1; row<b; ++row) {
            cputcxy(l,row,CH_VLINE);
            cputcxy(r,row,CH_VLINE);
        }
        gotoxy(l,b);
        cputc(CH_LLCORNER); chline(r-l-1); cputc(CH_LRCORNER);
    }
    LEFT=l+border;
    RIGHT=r-border;
    TOP=t+border;
    BOTTOM=b-border;
    gotoxy(0,0);
    if (clear) cbm_k_bsout(147);
}

#endif
#ifdef BASIC_NATIVE
static unsigned int address(Value v)
{
    unsigned char exponent;
    if (SMALL(v)) {
        if ((int)v<0) fault=1;
        return (unsigned int)v;
    }
    if (v==SIGN) return 0;
    exponent=(v>>23)&255;
    if ((v&SIGN) || exponent>142) { fault=1; return 0; }
    if (exponent<127) return 0;
    return (unsigned int)(((v&(UNIT-1))|UNIT)>>(150-exponent));
}
#endif

static unsigned char execute(void)
{
    unsigned char op, instructions = 0;
    unsigned int operand;
    int x, y;
    Value value;

    pc = BASIC_HEADER_SIZE;
    while (!fault && !cancelled) {
        if (!(instructions++ & 15)) poll();
        if (cancelled) break;
        op = fetch();
        if (fault) break;
        if (op >= BC_ADD && op <= BC_GE && op != BC_NEG) {
            arithmetic(op);
            continue;
        }
        switch (op) {
            case BC_END: return !sp && !fault;
            case BC_PUSH: push(word()); break;
#ifdef BASIC_NATIVE
            case BC_U16: push(pack(0,142,(Value)word()<<8)); break;
            case BC_PEEK:
                operand=address(pop());
                if (!fault) push(*(volatile unsigned char*)operand);
                break;
            case BC_POKE:
                x=integer(pop());
                operand=address(pop());
                if (x<0 || x>255) fault=1;
                if (!fault) *(volatile unsigned char*)operand=(unsigned char)x;
                break;
#endif
            case BC_STR: print_value(pop(),1); break;
            case BC_LEFT: case BC_RIGHT: case BC_MID: case BC_VAL: text_op(op); break;
            case BC_CHR:
                x=integer(pop());
                if (x<0 || x>255) fault=1;
                if (!fault) push(STRING_REF | CHAR_REF | (unsigned char)x);
                break;
            case BC_LEN: case BC_ASC: {
                const unsigned char* data;
                value=pop();
                if (!IS_STRING(value)) { fault=1; break; }
                data=string_data((unsigned int)value,0,&operand);
                if (op==BC_LEN) push(operand);
                else if (operand) push(*data);
                else fault=1;
                break;
            }
            case BC_DECIMAL: decimal(); break;
            case BC_STRING:
                operand = word();
                if (operand > size-pc) fault=1;
                else { push(STRING_REF | (pc-2)); pc+=operand; }
                break;
#ifndef BASIC_NATIVE
            case BC_DIRECTORY: directory(fetch()); break;
#endif
            case BC_UBOUND:
                x=fetch();
                if (x>=BASIC_VARS || !bytes[x] || !ranks[x]) fault=1;
                else {
                    memcpy(&operand,pool+offsets[x],2);
                    push(INTVAL(operand-1));
                }
                break;
            case BC_RESET: reset_vars(); break;
            case BC_DIM: case BC_ERASE:
            case BC_LOAD: case BC_STORE: case BC_GET: case BC_PUT: variable(op); break;
            case BC_NEG: push(negate(pop())); break;
            case BC_JUMP: case BC_IF: case BC_FALSE: case BC_CALL:
                operand = word();
                if (operand < BASIC_HEADER_SIZE || operand >= size) {
                    fault = 1;
                    break;
                }
                if (op == BC_CALL) {
                    if (rp >= sizeof(returns) / sizeof(returns[0])) {
                        fault = 1;
                        break;
                    }
                    returns[rp++] = pc;
                }
                if (op == BC_IF || op == BC_FALSE) {
                    if (truth(pop()) == (op==BC_IF)) pc = operand;
                } else pc = operand;
                break;
            case BC_RETURN:
                if (rp) pc = returns[--rp];
                else fault = 1;
                break;
            case BC_PRINT: print_value(pop(),0); break;
            case BC_RUN:
                for (x=0; x<sizeof(basic_run_arg); ++x) {
                    basic_run_arg[x] = fetch();
                    if (fault) return 0;
                    if (!basic_run_arg[x]) {
                        if (!x) return 0;
                        basic_run_op = op;
                        return 1;
                    }
                }
                return 0;
            case BC_NEWLINE: newline(); break;
            case BC_ATTRIBUTE:
                op=fetch();
                if ((op&127)==18 || (op&127)==2 || (op&127)==15) cbm_k_bsout(op);
                else fault=1;
                break;
#ifndef BASIC_NATIVE
            case BC_WINDOW: set_window(); break;
#endif
            case BC_CLEAR: cbm_k_bsout(147); break;
            case BC_LOCATE:
                x = integer(pop());
                y = integer(pop());
#ifdef BASIC_NATIVE
                if (x<1 || x>40 || y<1 || y>25) fault=1;
                else gotoxy(x-1,y-1);
#else
                if (x < 1 || x > RIGHT-LEFT+1 || y < 1 || y > BOTTOM-TOP+1) fault = 1;
                else {
                    KRNL_REQUEST.x = x-1;
                    KRNL_REQUEST.y = y-1;
                    KRNL_REQUEST.style = 1;
                    call(KRNL_CONSOLE_POSITION);
                }
#endif
                break;
            case BC_KEY:
                poll();
                push(pending_key);
                pending_key = 0;
                break;
            case BC_RND:
                x = integer(pop());
                if (x <= 0) fault = 1;
                else {
                    random_state = random_state * 25173u + 13849u;
                    push((random_state >> 1) % x);
                }
                break;
            case BC_FOR: case BC_NEXT: for_loop(op); break;
            case BC_SLEEP:
                value = pop();
                x = integer(value);
                if (compare(value,0)<0 || fault) { fault=1; break; }
                while (x > 0 && !cancelled) { sleep_ticks(60); --x; }
                if (!SMALL(value)) {
                    value = calc(BC_SUB,value,INTVAL(integer(value)));
                    sleep_ticks(integer(calc(BC_ADD,calc(BC_MUL,value,60),0x3f000000UL)));
                }
                break;
            default: fault = 1; break;
        }
    }
    return !fault;
}

void basic_vm_run(unsigned char* program, unsigned int length)
{
    basic_run_op = 0;
    code = program;
    /* reset_vars establishes the heap and variable pool. */
    size = length;
    sp = rp = pending_key = cancelled = fault = 0;
    random_state = 0x9127;
    memset(steps, 0, sizeof(steps));
    reset_vars();
#ifndef BASIC_NATIVE
    full_screen();
#endif
    if (size <= BASIC_HEADER_SIZE || memcmp(code, BASIC_HEADER, BASIC_HEADER_SIZE) || !execute())
        fault = fault ? fault : 1;
    cbm_k_bsout(146);
#ifndef BASIC_NATIVE
    cbm_k_bsout(130); cbm_k_bsout(143);
    if (TOP || LEFT || RIGHT!=79 || BOTTOM!=24) {
        /* Reserve a line below the frame for BASRUN's final prompt. */
        full_screen();
        gotoxy(0,23);
    }
#endif
    if (basic_run_op && !fault) return;
    newline();
    if (fault) basic_vm_message(fault==3 ? "Out of BASIC memory." : fault==2 ? "Variable not active. Use DIM." : CODE_ERROR);
    if (!cancelled) basic_vm_wait();
}
