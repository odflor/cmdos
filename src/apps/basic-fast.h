/* Decode straight-line FOR bodies once. Keep exact integral SINGLEs in
 * signed longs until exit. On loss of precision resume at the first
 * unexecuted assignment, with the preceding stores committed. */

long flimit, fstep;
unsigned char fn, fi, fc, fshort;
#define touched basic_scratch.fast.touched
#define fpos basic_scratch.fast.fpos
#define fa basic_scratch.fast.fa
#define fb basic_scratch.fast.fb
#define fd basic_scratch.fast.fd
#define fsub basic_scratch.fast.fsub
#define narrow basic_scratch.fast.narrow
unsigned char fast_batch(void);

static void set_fast(unsigned char v, long n)
{
    unsigned char j;
    for (j=0;j<4;++j) {
        basic_scratch.fast.lane[j][v]=(unsigned char)n;
        n>>=8;
    }
}

static unsigned char exact(Value x, long *out)
{
    unsigned char e;
    unsigned long m;
    if (SMALL(x)) { *out=(int)x; return 1; }
    if (x==SIGN) { *out=0; return 1; }
    e=(unsigned char)(x>>23);
    if (e<127 || e>150) return 0;
    m=(x & (UNIT-1)) | UNIT;
    while (e++<150) {
        if (m&1) return 0;
        m>>=1;
    }
    *out=(x&SIGN) ? -(long)m : (long)m;
    return 1;
}

static unsigned char scalar(unsigned char v)
{
    Value x=0;
    long n;
    if (v>=BASIC_VARS || ranks[v] || !bytes[v] || types[v]>BT_INTEGER) return 0;
    if (!touched[v]) {
        memcpy(&x,pool+offsets[v],widths[types[v]]);
        if (!exact(x,&n)) return 0;
        set_fast(v,n);
        touched[v]=1;
    }
    return 1;
}

static void commit_fast(void)
{
    unsigned char v, e;
    Value x;
    long n;
    for (v=0;v<BASIC_VARS;++v) if (touched[v]) {
        n=0;
        for (e=4;e;) n=((Value)n<<8)|basic_scratch.fast.lane[--e][v];
        if (types[v]==BT_INTEGER) x=INTVAL(n);
        else if (!n) x=SIGN;
        else {
            x=n<0 ? -n : n;
            e=150;
            while (x<UNIT) { x<<=1; --e; }
            x=pack(n<0,e,x);
        }
        memcpy(pool+offsets[v],&x,widths[types[v]]);
    }
}

static void fast_for(unsigned char v, unsigned char slot, unsigned end)
{
    unsigned p=pc;
    unsigned char a,b,d,op;
#ifdef BASIC_TEST
    if (reference_vm) return;
#endif
    if (sp || end<pc+5 || code[p]==BC_FOR ||
        !exact(limits[slot],&flimit) || !exact(steps[slot],&fstep)) return;
    memset(touched,0,sizeof(touched));
    if (!scalar(v)) return;
    fc=v; fshort=types[v]==BT_INTEGER;
    fn=0;
    while (p<end-5) {
        if (fn==FAST_COUNT || p+7>end-5 || code[p]!=BC_LOAD) return;
        fpos[fn]=p;
        a=code[p+1];
        if (!scalar(a)) return;
        if (code[p+2]==BC_PUSH) {
            if (p+8>end-5) return;
            b=BASIC_VARS+fn;
            set_fast(b,(int)(code[p+3]|((unsigned)code[p+4]<<8)));
            p+=5;
        } else if (code[p+2]==BC_LOAD) {
            b=code[p+3];
            if (!scalar(b)) return;
            p+=4;
        } else return;
        op=code[p++];
        if ((op!=BC_ADD && op!=BC_SUB) || code[p++]!=BC_STORE) return;
        d=code[p++];
        if (d==v || !scalar(d)) return;
        fa[fn]=a; fb[fn]=b; fd[fn]=d; fsub[fn]=op==BC_SUB;
        narrow[fn]=types[d]==BT_INTEGER ||
            (types[a]==BT_INTEGER && (b>=BASIC_VARS || types[b]==BT_INTEGER));
        ++fn;
    }
    if (p!=end-5 || code[p]!=BC_NEXT || code[p+1]!=v || code[p+2]!=slot ||
        (code[p+3]|((unsigned)code[p+4]<<8))!=pc) return;
    fpos[fn]=p;
    do {
        op=fast_batch();
        if (op==2) poll();
    } while (op==2 && !cancelled);
    pc=op ? end : fpos[fi];
    commit_fast();
}
