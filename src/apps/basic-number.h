/* BASIC numeric values. Integers use the low 16 bits. Normalized SINGLEs
 * use a sign bit, an 8-bit biased exponent and 23 fraction bits. Zero in
 * a SINGLE slot uses the negative-zero bit pattern to retain its type.
 * No infinities, NaNs or subnormals. Strings refer to immutable p-code. */
typedef unsigned long Value;
#define SIGN 0x80000000UL
#define UNIT 0x800000UL
#define STRING_REF 0x7f800000UL
#define IS_STRING(x) (((x) & STRING_REF) == STRING_REF)
#define SMALL(x) ((x) <= 65535UL)
#define INTVAL(x) ((Value)(unsigned int)(x))

static Value pack(unsigned char sign, int e, Value m)
{
    if (!m || e < 1) return SIGN;
    if (e >= 255) { fault = 1; return 0; }
    return (sign ? SIGN : 0) | ((Value)e << 23) | (m & (UNIT-1));
}

static Value real(Value a)
{
    int e = 150;
    unsigned char neg;
    if (IS_STRING(a)) { fault = 1; return 0; }
    if (!SMALL(a)) return a;
    if (!a) return SIGN;
    neg = (int)a < 0;
    if (neg) a = 65536UL-a;
    while (a < UNIT) { a <<= 1; --e; }
    return pack(neg,e,a);
}

static int integer(Value a)
{
    int e;
    Value m;
    if (SMALL(a)) return (int)a;
    e = (int)((a >> 23) & 255);
    if (e < 127) return 0;
    if (e > 142) { fault = 1; return 0; }
    m = ((a & (UNIT-1)) | UNIT) >> (150-e);
    if (m > ((a & SIGN) ? 32768UL : 32767UL)) { fault = 1; return 0; }
    return (a & SIGN) ? (int)(0u-(unsigned int)m) : (int)m;
}

static unsigned char truth(Value a)
{
    if (IS_STRING(a)) fault = 1;
    return a && a != SIGN;
}

static Value negate(Value a)
{
    if (IS_STRING(a)) fault = 1;
    if (SMALL(a)) return INTVAL(0u-(unsigned int)a);
    return a == SIGN ? a : a ^ SIGN;
}

static int compare(Value a, Value b)
{
    if (SMALL(a) && SMALL(b))
        return (int)a == (int)b ? 0 : (int)a < (int)b ? -1 : 1;
    a = real(a);
    b = real(b);
    if (a == b) return 0;
    if ((a ^ b) & SIGN) return a & SIGN ? -1 : 1;
    if (a & SIGN) return a > b ? -1 : 1;
    return a < b ? -1 : 1;
}

/* Align with guard bits for addition. Products and quotients use a
 * shift-and-add or shift-and-subtract loop to avoid a 64-bit dependency. */
static Value calc(unsigned char op, Value a, Value b)
{
    int e, f;
    unsigned char sign, i;
    Value x, y, t, z = 0;
    if (op == BC_MOD || (SMALL(a) && SMALL(b))) {
        int l = integer(a), r = integer(b);
        switch (op) {
            case BC_ADD: return INTVAL((unsigned int)l+r);
            case BC_SUB: return INTVAL((unsigned int)l-r);
            case BC_MUL: return INTVAL((unsigned int)l*r);
            default:
                if (!r) { fault = 1; return 0; }
                if (l == (-32767-1) && r == -1) return op==BC_DIV ? INTVAL(l) : 0;
                return INTVAL(op==BC_DIV ? l/r : l%r);
        }
    }
    a = real(a);
    b = real(b);
    if (fault) return 0;
    if (op == BC_SUB) b = negate(b);
    if (op == BC_ADD || op == BC_SUB) {
        if (a == SIGN) return b;
        if (b == SIGN) return a;
        if ((a & ~SIGN) < (b & ~SIGN)) { t = a; a = b; b = t; }
    } else {
        if (op == BC_DIV && b == SIGN) { fault = 1; return 0; }
        if (a == SIGN || b == SIGN) return SIGN;
    }
    e = (a >> 23) & 255;
    f = (b >> 23) & 255;
    x = UNIT | (a & (UNIT-1));
    y = UNIT | (b & (UNIT-1));
    sign = ((a ^ b) & SIGN) != 0;
    if (op == BC_ADD || op == BC_SUB) {
        if (e-f > 25) return a;
        x <<= 4;
        y = (y << 4) >> (e-f);
        z = sign ? x-y : x+y;
        if (!z) return SIGN;
        while (z < (UNIT<<4)) { z <<= 1; --e; }
        z = (z+8) >> 4;
        sign = (a & SIGN) != 0;
    } else if (op == BC_MUL) {
        e += f-127;
        x <<= 5;
        for (i=0; i<24; ++i) {
            if (y & 1) z += x;
            y >>= 1;
            z >>= 1;
        }
        z = (z+8) >> 4;
    } else {
        e += 127-f;
        if (x < y) { x <<= 1; --e; }
        for (i=0; i<25; ++i) {
            z <<= 1;
            if (x >= y) { x -= y; ++z; }
            x <<= 1;
        }
        z = (z+1) >> 1;
    }
    if (z >= (UNIT<<1)) { z >>= 1; ++e; }
    return pack(sign,e,z);
}
