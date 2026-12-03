#include <unistd.h>
#include <stdint.h>
#include <float.h>
#include <limits.h>

typedef enum { T_INT, T_UINT,
                T_ILL, T_ULL,
                T_D, T_STR, 
                    T_PTR } Tag;
typedef struct { Tag tag;
                union { long long ill;
                        unsigned long long ull;
                        double d;
                        const char* str;
                        const void* ptr; } val; } Box;
static Box
Box_int(
    int x
){ return (Box){ .tag = T_INT,
                    .val.ill = x }; }
static Box
Box_ill(
    long long x
){ return (Box){ .tag = T_ILL,
                    .val.ill = x }; }
static Box
Box_uint(
    unsigned x
){ return (Box){ .tag = T_UINT,
                    .val.ull = x }; }
static Box
Box_ull(
    unsigned long long x
){ return (Box){ .tag = T_ULL,
                    .val.ull = x }; }
static Box
Box_d(
    double x
){ return (Box){ .tag = T_D,
                    .val.d = x }; }
static Box
Box_str(
    const char* x
){ return (Box){ .tag = T_STR,
                    .val.str = x }; }
static Box
Box_ptr(
    const void* x
){ return (Box){ .tag = T_PTR,
                    .val.ptr = x }; }
#define BOX(x) _Generic((x),        \
    char                : Box_int,  \
    short               : Box_int,  \
    int                 : Box_int,  \
    long                : Box_ill,  \
    long long           : Box_ill,  \
    unsigned char       : Box_uint, \
    unsigned short      : Box_uint, \
    unsigned            : Box_uint, \
    unsigned long       : Box_ull,  \
    unsigned long long  : Box_ull,  \
    float               : Box_d,    \
    double              : Box_d,    \
    char*               : Box_str,  \
    const char*         : Box_str,  \
    default             : Box_ptr   \
)(x)
#define GET(_1,_2,_3,_4,_5,_6,_7,_8,NAME,...) NAME
#define MAP1(f,_1) f(_1)
#define MAP2(f,_1,_2) f(_1),\
                    f(_2)
#define MAP3(f,_1,_2,_3) f(_1),\
                            f(_2),\
                            f(_3)
#define MAP4(f,_1,_2,_3,_4) f(_1),\
                            f(_2),\
                            f(_3),\
                            f(_4)
#define MAP5(f,_1,_2,_3,_4,_5) f(_1),\
                                f(_2),\
                                f(_3),\
                                f(_4),\
                                f(_5)
#define MAP6(f,_1,_2,_3,_4,_5,_6) f(_1),\
                                    f(_2),\
                                    f(_3),\
                                    f(_4),\
                                    f(_5),\
                                    f(_6)
#define MAP7(f,_1,_2,_3,_4,_5,_6,_7) f(_1),\
                                        f(_2),\
                                        f(_3),\
                                        f(_4),\
                                        f(_5),\
                                        f(_6),\
                                        f(_6)
#define MAP8(f,_1,_2,_3,_4,_5,_6,_7,_8) f(_1),\
                                        f(_2),\
                                        f(_3),\
                                        f(_4),\
                                        f(_5),\
                                        f(_6),\
                                        f(_6),\
                                        f(_8)
#define MAP(f,...) GET(__VA_ARGS__, \
                            MAP8,   \
                            MAP7,   \
                            MAP6,   \
                            MAP5,   \
                            MAP4,   \
                            MAP3,   \
                            MAP2,   \
                            MAP1)(f, __VA_ARGS__)
#define countof(arr)\
    sizeof arr / sizeof arr[0]

constexpr unsigned short
    bufsize = 1024;
typedef struct { char buf[bufsize];
                unsigned cursor,
                        total_printed;
                int fd; } Buffer;
static void
Buffer_flush(
    Buffer* pbuf
){
    if(pbuf->cursor > 0){
        write( pbuf->fd,
            pbuf->buf,
            pbuf->cursor);
        pbuf->total_printed += pbuf->cursor;
        pbuf->cursor = 0;
    }
}

static inline void
Buffer_emitChar(
    Buffer* pbuf,
    char c
){
    pbuf->buf[pbuf->cursor++] = c;
    if(pbuf->cursor >= bufsize ||
            c == '\n')
        Buffer_flush(pbuf);
}

static void
Buffer_emitStr(
    Buffer* pbuf,
    const char* str
){
    if(!str)
        str = "((null))";
    while(*str)
        Buffer_emitChar(pbuf,
                        *str++);
}

static void
Buffer_emitUnsigned(
    Buffer* pbuf,
    unsigned long long v,
    unsigned int base,
    int upper
){
    const char*
        digits = upper
                    ? "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ"
                    : "0123456789abcdefghijklmnopqrstuvwxyz";

    if(base < 2 ||
        base > 36)
    {
        Buffer_emitStr(pbuf,
                "((bad base))");
        return;
    }

    constexpr unsigned char
        tmpsize = sizeof v * CHAR_BIT + 1;
    char tmp[tmpsize] = {0};
    char* p = tmp + sizeof tmp;
    *p = '\0';

    do{
        *--p = digits[v % base];
        v /= base;
    }while(v);
    Buffer_emitStr(pbuf, p);
}

static void
Buffer_emitSigned(
    Buffer* pbuf,
    long long n,
    int base,
    int upper
){
    unsigned long long u = 0;
    if(n < 0 && base == 10){
        Buffer_emitChar(pbuf, '-');
        u = -(unsigned long long)n;
    }else
        u = (unsigned long long)n;
    Buffer_emitUnsigned(pbuf,
                    u,
                (unsigned) base,
                    upper);
}

static void
Buffer_emitFloat(
    Buffer* pbuf,
    double f,
    int afterpoint
){
    if(afterpoint < 0)
        afterpoint = 6;
    if(afterpoint > 17)
        afterpoint = 17;

    if(f != f){
        Buffer_emitStr(pbuf,
                        "NaN");
        return;
    }

    if(f > DBL_MAX){
        Buffer_emitStr(pbuf,
                        "inf");
        return;
    }

    if(f < -DBL_MAX){
        Buffer_emitStr(pbuf,
                        "-inf");
        return;
    }

    if(f < 0.0 || 
        (f == 0.0 && 
            1.0 / f < 0.0))
    {
        Buffer_emitChar(pbuf, '-');
        f = -f;
    }

    double half = 0.5;
    for(int i = 0; i < afterpoint; i++)
        half /= 10.0;
    f += half;

    if(f >= 1.8446744073709552e19){
        Buffer_emitUnsigned(pbuf,
                        ULLONG_MAX,
                        10, 0);
        return;
    }

    unsigned long long ipart =
        (unsigned long long)f;
    Buffer_emitUnsigned(pbuf,
                    ipart,
                        10, 0);
    f -= (double)ipart;

    if(afterpoint == 0)
        return;

    Buffer_emitChar(pbuf, '.');
    for(int i = 0; i < afterpoint; i++){
        f *= 10.0;
        int digit = (int) f;
        if(digit > 9)
            digit = 9;
        if(digit < 0)
            digit = 0;
        Buffer_emitChar(pbuf,
                (char)('0' + digit));
        f -= (double)digit;
    }
}

static void
Buffer_emitBox(
    Buffer* pbuf,
    const Box* box,
    int base,
    int upper,
    int afterpoint,
    const char* prefix
){
    switch(box->tag){
        case T_INT: case T_ILL:
            if(prefix)
                Buffer_emitStr(pbuf,
                                prefix);
            Buffer_emitSigned(pbuf,
                                box->val
                                  .ill,
                            base,
                            upper);
            break;
        case T_UINT: case T_ULL:
            if(prefix)
                Buffer_emitStr(pbuf,
                                prefix);
            Buffer_emitUnsigned(pbuf,
                                box->val
                                  .ull,
                            (unsigned)base,
                                upper);
            break;
        case T_D: Buffer_emitFloat(pbuf,
                                    box->val
                                      .d,
                                    afterpoint);
            break;
        case T_STR:
            if(prefix || base != 10){
                Buffer_emitStr(pbuf,
                                "((bad type))");
                break;
            }

            Buffer_emitStr(pbuf,
                            box->val
                                .str);
            break;
        case T_PTR:
            if(box->val.ptr == NULL ||
                    box->val.ptr == nullptr){
                Buffer_emitStr(pbuf,
                                "((null))");
                break;
            }

            if(prefix)
                Buffer_emitStr(pbuf,
                                prefix);
            Buffer_emitUnsigned(pbuf,
                                (uintptr_t)box->val
                                                .ull,
                                16, 0);
            break;
    }
}

static int
Error(
    const char *msg
){
    size_t n = 0;
    while(msg[n++]);
    write(2, msg, n);
    return 1;
}

typedef struct { int base,
                    upper,
                    afterpoint;
                struct { unsigned num;
                            enum { Left,
                                    Right,
                                    CenterAlign } direction;
                        char c; } pad;
                char* prefix; } Spec;
static int
parseSpec(
    const char* fmt,
    size_t* cursor,
    Spec* s
){
    size_t i = *cursor;

    s->base = 10;
    s->afterpoint = -1;
    s->prefix = nullptr;
    s->upper = 0;

    s->pad.num = 0;
    s->pad.direction = Left;
    s->pad.c = 0;

    if(fmt[i] == '}'){
        *cursor = i + 1;
        return 0;
    }

    if(fmt[i] != ':')
        goto bad;
    i += 1;

    {
        uint8_t seen_hash = 0,
            seen_prec = 0,
            seen_pad = 0;
        char fmt_char = 0;
        while(fmt[i] &&
                fmt[i] != '}')
        {
            char c = fmt[i];

            if(c == '#' &&
                !seen_hash &&
                !fmt_char)
            {
                seen_hash = 1;
                i += 1;
                continue;
            }

            if(c == '.' &&
                !seen_prec &&
                !fmt_char)
            {
                seen_prec = 1;
                i += 1;
                if(fmt[i] < '0' ||
                        fmt[i] > '9')
                    goto bad;

                int prec = 0;
                while(fmt[i] >= '0' &&
                        fmt[i] <= '9')
                {
                    prec = prec * 10 + (fmt[i] - '0');
                    if(prec > 17)
                        prec = 17;
                    i += 1;
                }
                s->afterpoint = prec;
                continue;
            }

            /** TODO: FINISH the padding formatting*/
            if((fmt[i + 1] == '^' ||
                fmt[i + 1] == '>' ||
                fmt[i + 1] == '<') &&
                    !seen_prec)
            {
                seen_pad = 1;
                switch(c){
                    case '^':
                        s->pad
                          .direction = CenterAlign;
                        break;
                    case '<':
                        s->pad
                          .direction = Left;
                        break;
                    case '>':
                        s->pad
                          .direction = Right;
                        break;
                }
                i += 2;
                if(fmt[i] != ':')
                    s->pad.c = fmt[i];

                if(fmt[i] < '0' ||
                        fmt[i] > '9')
                    goto bad;
                int pad = 0;
                while(fmt[i] >= '0' &&
                        fmt[i] <= '9')
                {
                    pad = pad * 10 + (fmt[i] - '0');
                    i += 1;
                }
                s->pad
                  .num = pad;
                continue;
            }

            if(fmt_char)
                goto bad;

            switch(c){
                case 'b':
                    s->base = 2; fmt_char = c;
                    i += 1; break;
                case 'o':
                    s->base = 8; fmt_char = c;
                    i += 1; break;
                case 'x':
                    s->base = 16; fmt_char = c;
                    i += 1; break;
                case 'X':
                    s->base = 16; s->upper = 1;
                        fmt_char = c;
                    i += 1; break;
                case 'p':
                    s->base = 16; fmt_char = c;
                    i += 1; break;
                default:
                    goto bad;
            }
        }

        if(!seen_hash &&
                !seen_pad &&
                !seen_prec &&
                !fmt_char)
            goto bad;
        if(fmt[i] != '}')
            goto bad;

        if(fmt_char == 'p'){
            s->prefix = "0x";
        }else if(seen_hash){
            switch(fmt_char){
                case 'x': s->prefix = "0x";
                            break;
                case 'X': s->prefix = "0X";
                            break;
                case 'o': s->prefix = "0o";
                            break;
                case 'b': s->prefix = "0b";
                            break;
                default:
                    break;
            }
        }

        *cursor = i + 1;
        return 0;
    }

    bad:
        i = *cursor;
        while(fmt[i] &&
                fmt[i] != '}')
            i += 1;
        if(fmt[i] == '}')
            i += 1;
        *cursor = i;
        return -1;
}

static int
vprint_f_impl(
    const int fd,
    const int with_new_line,
    const char* fmt,
    size_t argc,
    Box* argv
){
    if(!fmt)
        return -1;

    Buffer buf;
        buf.cursor = 0;
        buf.total_printed = 0;
        buf.fd = fd;

    size_t cursor = 0,
            next = 0,
            placeholders = 0;
    int errs = 0;

    while(fmt[cursor]){
        if(fmt[cursor] == '{' &&
            fmt[cursor + 1] != '{')
        {
            cursor += 1;

            Spec spec = {0};
            int ok =
                (parseSpec(fmt,
                            &cursor,
                            &spec) == 0);
            if(!ok){
                Buffer_emitStr(&buf,
                    "((bad spec))");
                errs += 1;
                if(next < argc)
                    next += 1;
                continue;
            }
            placeholders += 1;

            /**  TODO: padding format specifiers */
            if(next < argc){
                Buffer_emitBox(&buf,
                            &argv[next++],
                            spec.base,
                            spec.upper,
                        spec.afterpoint,
                            spec.prefix);
            }else{
                Buffer_emitStr(&buf,
                            "((missing))");
                errs += 1;
            }
        }else if(fmt[cursor] == '{' &&
                    fmt[cursor + 1] == '{')
        {
            Buffer_emitChar(&buf,
                            '{');
            cursor += 2;
        }else if(fmt[cursor] == '}' &&
                fmt[cursor + 1] == '}')
        {
            Buffer_emitChar(&buf,
                            '}');
            cursor += 2;
        }else
            Buffer_emitChar(&buf,
                        fmt[cursor++]);
    }

    if(next < argc){
        Buffer_emitChar(&buf,
                        '\n');
        errs += Error("extra argument(s) ignored\n");
        return -1;
    }

    if(with_new_line)
        Buffer_emitChar(&buf,
                        '\n');
    Buffer_flush(&buf);
    return errs
            ? -1
            : (int)buf.total_printed;
}

enum { wo_newline,
        w_newline };
#define print(str) \
    vprint_f_impl(STDOUT_FILENO,\
                    wo_newline, \
                    (str),      \
                    0,          \
                    nullptr);
#define println(str)            \
    vprint_f_impl(STDOUT_FILENO,\
                    w_newline,  \
                    (str),      \
                    0,          \
                    nullptr);
#define print_f(fmt, ...)                                       \
    vprint_f_impl(STDOUT_FILENO,                                \
                    wo_newline,                                 \
                    (fmt),                                      \
                countof((Box[]){ __VA_OPT__(MAP(BOX,            \
                                            __VA_ARGS__)) }),   \
                (Box[]){ __VA_OPT__(MAP(BOX,                    \
                                    __VA_ARGS__)) });
#define println_f(fmt, ...)                                     \
    vprint_f_impl(STDOUT_FILENO,                                \
                    w_newline,                                  \
                    (fmt),                                      \
                countof((Box[]){ __VA_OPT__(MAP(BOX,            \
                                            __VA_ARGS__)) }),   \
                (Box[]){ __VA_OPT__(MAP(BOX,                    \
                                    __VA_ARGS__)) });
#define eprint_f(fmt, ...)                                      \
    vprint_f_impl(STDERR_FILENO,                                \
                    wo_newline,                                 \
                    (fmt),                                      \
                countof((Box[]){ __VA_OPT__(MAP(BOX,            \
                                             __VA_ARGS__)) }),  \
                (Box[]){ __VA_OPT__(MAP(BOX,                    \
                                    __VA_ARGS__)) });
#define eprintln_f(fmt, ...)                                    \
    vprint_f_impl(STDERR_FILENO,                                \
                    w_newline,                                  \
                    (fmt),                                      \
                countof((Box[]){ __VA_OPT__(MAP(BOX,            \
                                            __VA_ARGS__)) }),   \
                (Box[]){ __VA_OPT__(MAP(BOX,                    \
                                    __VA_ARGS__)) });

typedef struct { unsigned id,
                        age;
                struct { float amount;
                    const char* currency; } salary;
                const char* name; } Employee;
int
main(
    void
){
    Employee john_doe = { .id = 1,
                        .age = 31,
                        .salary = { .amount = 1000.0,
                                    .currency = "usd" },
                        .name = "John Doe" };

    println_f("Employee:\n"
                "\tid: {}\n" 
                "\tname: {}\n"
                "\tage: {}\n"
                "\tsalary: {:.2} {}", 
                john_doe.id,
                john_doe.name,
                john_doe.age,
                john_doe.salary
                            .amount,
                john_doe.salary
                            .currency);
    eprintln_f("Err: {}", "only time i feel alive when i taste dick");
    eprint_f("Err: {}\n", "song by future");
    return 0;
}
