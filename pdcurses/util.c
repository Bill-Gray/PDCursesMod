/* PDCursesMod */

#include <curspriv.h>
#include <assert.h>

/*man-start**************************************************************

util
----

### Synopsis

    char *unctrl(chtype c);
    void filter(void);
    void use_env(bool x);
    int delay_output(int ms);

    int getcchar(const cchar_t *wcval, wchar_t *wch, attr_t *attrs,
                 short *color_pair, void *opts);
    int setcchar(cchar_t *wcval, const wchar_t *wch, const attr_t attrs,
                 short color_pair, const void *opts);
    wchar_t *wunctrl(cchar_t *wc);

    int PDC_mbtowc(wchar_t *pwc, const char *s, size_t n);
    size_t PDC_mbstowcs(wchar_t *dest, const char *src, size_t n);
    size_t PDC_wcstombs(char *dest, const wchar_t *src, size_t n);

### Description

   unctrl() expands the text portion of the chtype c into a printable
   string. Control characters are changed to the "^X" notation; others
   are passed through. wunctrl() is the wide-character version of the
   function.

   filter() and use_env() are no-ops in PDCurses.

   delay_output() inserts an ms millisecond pause in output.

   getcchar() works in two modes: When wch is not NULL, it reads the
   cchar_t pointed to by wcval and stores the attributes in attrs, the
   color pair in color_pair, and the text in the wide-character string
   wch.  If opts is non-NULL,  it is treated as a pointer to an integer
   and the color pair is stored in it (this is an ncurses extension).
   When wch is NULL, getcchar() merely returns the number of wide
   characters in wcval.

   setcchar constructs a cchar_t at wcval from the wide-character text
   at wch, the attributes in attr and the color pair in color_pair.  If
   the opts argument is non-NULL,  it is treated as a pointer to an
   integer containing the desired color pair and color_pair is ignored.

   PDC_mbtowc(),  PDC_mbstowcs(), and PDC_wcstombs() correspond to the
   POSIX and C99 standard functions mbtowc(),  mbstowcs(),  and
   wcstombs().  If the library is built for "forced" UTF8 encoding,
   the PDC_* functions do UTF8 encoding and decoding.  If it is built
   without forced encoding,  then the standard library functions are
   used instead.  Note that (unlike the standard library wcstombs()
   function) PDC_wcstombs() will null-terminate the destination string
   if it runs out of space or if src contains unencodable values.

### Return Value

   wunctrl() returns NULL on failure. delay_output() always returns OK.

   getcchar() returns the number of wide characters wcval points to when
   wch is NULL; when it's not, getcchar() returns OK or ERR.

   setcchar() returns OK or ERR.

### Portability
   Function              | X/Open | ncurses | NetBSD
   :---------------------|:------:|:-------:|:------:
   unctrl                |    Y   |    Y    |   Y
   filter                |    Y   |    Y    |   Y
   use_env               |    Y   |    Y    |   Y
   delay_output          |    Y   |    Y    |   Y
   getcchar              |    Y   |    Y    |   Y
   setcchar              |    Y   |    Y    |   Y
   wunctrl               |    Y   |    Y    |   Y
   PDC_mbtowc            |    -   |    -    |   -
   PDC_mbstowcs          |    -   |    -    |   -
   PDC_wcstombs          |    -   |    -    |   -

**man-end****************************************************************/

#ifdef PDC_WIDE
# ifdef PDC_FORCE_UTF8
#  include <string.h>
# else
#  include <stdlib.h>
# endif
#endif

char *unctrl(chtype c)
{
    static char strbuf[3] = {0, 0, 0};

    chtype ic;

    PDC_LOG(("unctrl() - called\n"));

    ic = c & A_CHARTEXT;

    if (ic >= 0x20 && ic != 0x7f)       /* normal characters */
    {
        strbuf[0] = (char)ic;
        strbuf[1] = '\0';
        return strbuf;
    }

    strbuf[0] = '^';            /* '^' prefix */

    if (ic == 0x7f)             /* 0x7f == DEL */
        strbuf[1] = '?';
    else                    /* other control */
        strbuf[1] = (char)(ic + '@');

    return strbuf;
}

void filter(void)
{
    PDC_LOG(("filter() - called\n"));
}

void use_env(bool x)
{
    INTENTIONALLY_UNUSED_PARAMETER( x);
    PDC_LOG(("use_env() - called: x %d\n", x));
}

int delay_output(int ms)
{
    PDC_LOG(("delay_output() - called: ms %d\n", ms));

    return napms(ms);
}

PDCEX int PDC_wc_to_utf8( char *dest, const int32_t code)
{
   int n_bytes_out;

   if( code < 0)
       n_bytes_out = 0;
   else if (code < 0x80)
   {
       if( dest)
           dest[0] = (char)code;
       n_bytes_out = 1;
   }
   else
       if (code < 0x800)
       {
           if( dest)
           {
               dest[0] = (char) (((code >> 6) & 0x1f) | 0xc0);
               dest[1] = (char) ((code & 0x3f) | 0x80);
           }
           n_bytes_out = 2;
       }
       else if( code < 0x10000)
       {
           if( dest)
           {
               dest[0] = (char) (((code >> 12) & 0x0f) | 0xe0);
               dest[1] = (char) (((code >> 6) & 0x3f) | 0x80);
               dest[2] = (char) ((code & 0x3f) | 0x80);
           }
           n_bytes_out = 3;
       }
       else if( code < 0x110000)      /* Unicode past 64K,  i.e.,  SMP */
       {
           if( dest)
           {
               dest[0] = (char) (((code >> 18) & 0x0f) | 0xf0);
               dest[1] = (char) (((code >> 12) & 0x3f) | 0x80);
               dest[2] = (char) (((code >> 6) & 0x3f) | 0x80);
               dest[3] = (char) ((code & 0x3f) | 0x80);
           }
           n_bytes_out = 4;
       }
       else                      /* not valid Unicode */
           n_bytes_out = 0;
   return( n_bytes_out);
}

#ifdef PDC_WIDE

         /* I think that only under Windows is wchar_t 16 bits. */
#ifdef _WIN32
   #define WCHAR_T_IS_16_BITS
#endif

   /* This expands a string of wchar_t values,  possibly including surrogate
   pairs,  into an array of int32_t Unicode points.  The output array will
   contain exactly as many values as the input array,  _unless_ the input
   has Unicode surrogate pairs in it.  In that case,  each input pair will
   result in only one output value. */

static int _wchar_to_int32_array( int32_t *obuff, const int obuffsize, const wchar_t *wch)
{
    int i;

    for( i = 0; i < obuffsize && *wch; i++)
    {
        if( PDC_IS_SURROGATE( wch[0]))
        {
            if( PDC_IS_LOW_SURROGATE( wch[1]) && PDC_IS_HIGH_SURROGATE( wch[0]))
                obuff[i] = (((int32_t)wch[0] - 0xd800) << 10) + 0x10000
                       + (int32_t)wch[1] - 0xdc00;
            else         /* malformed surrogate pair */
                return( -1);
            wch++;
            wch++;
        }
        else
            obuff[i] = *wch++;
    }
    if( i < obuffsize)
        obuff[i] = (int32_t)0;
    else             /* no room for null terminator */
        i = -1;
    return( i);
}

/* Encode one Unicode scalar into one or two wchar_t units.  Returns the
   number of units written, or -1 if there is not enough room. */

static int _codepoint_to_wchar( wchar_t *obuff, const int obuffsize, const int32_t code)
{
#ifdef WCHAR_T_IS_16_BITS
    if( code >= 0x10000)
    {
        const int32_t u = code - 0x10000;

        if( obuffsize < 2)
            return( -1);
        obuff[0] = (wchar_t)( 0xd800 + (u >> 10));
        obuff[1] = (wchar_t)( 0xdc00 + (u & 0x3ff));
        return( 2);
    }
#else
    INTENTIONALLY_UNUSED_PARAMETER( obuffsize);
#endif
    if( obuffsize < 1)
        return( -1);
    obuff[0] = (wchar_t)code;
    return( 1);
}

/* Inverse of the above function : given a null-terminated array of Unicode
points,  encode them as a null-terminated array of wchar_t values.  On
strange systems where wchar_t does not handle all of Unicode (is 16 bits),
such as Microsoft Windows,  input values in the SMP will be converted to
a surrogate pair of wchar_t values.  On more modern systems,  the output
will essentially equal the input.  */

static int _int32_to_wchar_array( wchar_t *obuff, const int obuffsize, const int32_t *wint)
{
    int i = 0;

    if( !obuff)         /* just getting the size of the output array */
    {
#ifdef WCHAR_T_IS_16_BITS
        while( *wint)
            i += 1 + (*wint++ >= 0x10000 ? 1 : 0);
#else
        while( *wint++)
            i++;
#endif
        return( i + 1);    /* include the '\0' terminator */
    }
    while( i < obuffsize && *wint)
    {
        const int n_units = _codepoint_to_wchar( obuff + i, obuffsize - i, *wint);

        if( n_units < 0)
            return( -1);
        i += n_units;
        wint++;
    }
    if( i < obuffsize)
        obuff[i++] = '\0';
    else       /* didn't fit in the buffer */
        i = -1;
    return( i);
}

#ifdef USING_COMBINING_CHARACTER_SCHEME
   int PDC_expand_combined_characters( const cchar_t c, cchar_t *added);
   int PDC_find_combined_char_idx( const cchar_t root, const cchar_t added);

   #define COMBINED_CHAR_START          (MAX_UNICODE + 1)
#endif

int getcchar(const cchar_t *wcval, wchar_t *wch, attr_t *attrs,
             short *color_pair, void *opts)
{
    int32_t c[CCHARW_MAX];
    int n = 0;

    assert( wcval);
    if (!wcval)
        return ERR;
    c[0] = (int32_t)( *wcval & A_CHARTEXT);
            /* TODO: if c[0] == 0x110000,  it's a placeholder with a
            fullwidth character to its left.  If c[0] > 0x110001,  it's
            a marker for a combining character string. */
#ifdef USING_COMBINING_CHARACTER_SCHEME
    while( n < CCHARW_MAX - 1 && c[n] >= COMBINED_CHAR_START)
    {
        cchar_t added;

        c[n + 1] = PDC_expand_combined_characters( c[n], &added);
        c[n] = (int32_t)added;
        n++;
    }
#endif
    c[++n] = 0;
    if( !wch)
        return( c[0] ? _int32_to_wchar_array( NULL, 0, c) : -1);
    else
    {
        int i, j;
        int32_t swap_val;

        for( i = 0, j = n - 1; i < j; i++, j--)
        {
            swap_val = c[i];
            c[i] = c[j];
            c[j] = swap_val;
        }
        _int32_to_wchar_array( wch, CCHARW_MAX, c);
        assert( attrs);
        assert( color_pair);
        if (!attrs || !color_pair)
            return ERR;

        *attrs = (*wcval & (A_ATTRIBUTES & ~A_COLOR));
        *color_pair = (short)( PAIR_NUMBER(*wcval & A_COLOR));
        if( opts)
            *(int *)opts = (int)( PAIR_NUMBER(*wcval & A_COLOR));
        return OK;
    }
}

int setcchar(cchar_t *wcval, const wchar_t *wch, const attr_t attrs,
             short color_pair, const void *opts)
{
    int32_t ochar[CCHARW_MAX], rval;
    const int integer_color_pair = (opts ? *(int *)opts : (int)color_pair);
    int n;
#ifdef USING_COMBINING_CHARACTER_SCHEME
    int i;
#endif

    assert( wcval);
    assert( wch);
    if (!wcval || !wch)
        return ERR;
    n = _wchar_to_int32_array( ochar, CCHARW_MAX, wch);
    if( n < 0)
        return ERR;
    rval = ochar[0];
         /* If n > 1,  we have combining characters.  See */
         /* 'addch.c' for a discussion of how we handle those.  */
#ifdef USING_COMBINING_CHARACTER_SCHEME
    for( i = 1; i < n; i++)
        rval = COMBINED_CHAR_START + PDC_find_combined_char_idx( rval, ochar[i]);
#endif
    *wcval = rval | attrs | COLOR_PAIR(integer_color_pair);
    return OK;
}

wchar_t *wunctrl(cchar_t *wc)
{
    static wchar_t strbuf[3] = {0, 0, 0};

    cchar_t ic;

    PDC_LOG(("wunctrl() - called\n"));

    assert( wc);
    if (!wc)
        return NULL;

    ic = *wc & A_CHARTEXT;

    if (ic >= 0x20 && ic != 0x7f)       /* normal characters */
    {
        strbuf[0] = (wchar_t)ic;
        strbuf[1] = L'\0';
        return strbuf;
    }

    strbuf[0] = '^';            /* '^' prefix */

    if (ic == 0x7f)             /* 0x7f == DEL */
        strbuf[1] = '?';
    else                    /* other control */
        strbuf[1] = (wchar_t)(ic + '@');

    return strbuf;
}

#define IS_CONTINUATION_BYTE( c) (((c) & 0xc0) == 0x80)

#ifdef PDC_FORCE_UTF8
/* Decode one well-formed UTF-8 sequence into a Unicode scalar value.  Unlike
   PDC_mbtowc(), this returns a full 21-bit code point;  on Windows, wchar_t is
   only 16 bits and cannot hold the SMP.  Returns bytes consumed (1-4), 0 at
   end of string, or -1 for malformed/overlong/surrogate/out-of-range/truncated
   input.  'n' bounds the bytes that may be read from 's'. */

int PDC_utf8_to_codepoint( int32_t *code, const char *s, size_t n)
{
    const unsigned char *p = (const unsigned char *)s;
    uint32_t key;
    int len;

    assert( code);
    assert( s);
    if( !code || !s || n < 1)
        return( -1);
    if( !*p)
        return( 0);

    key = p[0];
    if( key < 0x80)
        len = 1;
    else if( key >= 0xc2 && key <= 0xdf)
    {
        if( n < 2 || !IS_CONTINUATION_BYTE( p[1]))
            return( -1);
        key = ((key & 0x1f) << 6) | (p[1] & 0x3f);
        len = 2;
    }
    else if( key >= 0xe0 && key <= 0xef)
    {
        if( n < 3 || !IS_CONTINUATION_BYTE( p[1]) ||
            !IS_CONTINUATION_BYTE( p[2]))
            return( -1);
        if( (key == 0xe0 && p[1] < 0xa0) ||     /* overlong */
            (key == 0xed && p[1] >= 0xa0))      /* UTF-16 surrogate */
            return( -1);
        key = ((key & 0x0f) << 12) | ((p[1] & 0x3f) << 6) | (p[2] & 0x3f);
        len = 3;
    }
    else if( key >= 0xf0 && key <= 0xf4)
    {
        if( n < 4 || !IS_CONTINUATION_BYTE( p[1]) ||
            !IS_CONTINUATION_BYTE( p[2]) || !IS_CONTINUATION_BYTE( p[3]))
            return( -1);
        if( (key == 0xf0 && p[1] < 0x90) ||     /* overlong */
            (key == 0xf4 && p[1] > 0x8f))       /* beyond U+10FFFF */
            return( -1);
        key = ((key & 0x07) << 18) | ((p[1] & 0x3f) << 12) |
              ((p[2] & 0x3f) << 6) | (p[3] & 0x3f);
        len = 4;
    }
    else
        return( -1);

    *code = (int32_t)key;
    return( len);
}
#endif

int PDC_mbtowc(wchar_t *pwc, const char *s, size_t n)
{
# ifdef PDC_FORCE_UTF8
    uint32_t key;
    int i = -1;
    const unsigned char *string;

    assert( s);
    assert( pwc);
    if (!s || (n < 1))
        return -1;

    if (!*s)
        return 0;

    string = (const unsigned char *)s;

    key = string[0];

    /* Simplistic UTF-8 decoder -- a little validation */

    if( !(key & 0x80))      /* 'ordinary' 7-bit ASCII */
        i = 1;
    else if ((key & 0xc0) == 0xc0 && IS_CONTINUATION_BYTE( string[1]))
    {
        if ((key & 0xe0) == 0xc0 && 1 < n)
        {
            key = ((key & 0x1f) << 6) | (string[1] & 0x3f);
            i = 2;      /* two-byte sequence : U+0080 to U+07FF */
        }
        else if ((key & 0xf0) == 0xe0 && 2 < n
                  && IS_CONTINUATION_BYTE( string[2]))
        {
            key = ((key & 0x0f) << 12) | ((string[1] & 0x3f) << 6) |
                  (string[2] & 0x3f);
            i = 3;      /* three-byte sequence : U+0800 to U+FFFF */
        }
        else if ((key & 0xf8) == 0xf0 && 3 < n    /* SMP:  Unicode past 64K */
                  && IS_CONTINUATION_BYTE( string[2])
                  && IS_CONTINUATION_BYTE( string[3]))
        {
            key = ((key & 0x07) << 18) | ((string[1] & 0x3f) << 12) |
                  ((string[2] & 0x3f) << 6) | (string[3] & 0x3f);
            if( key < MAX_UNICODE)
                i = 4;     /* four-byte sequence : U+10000 to U+10FFFF */
        }
    }

    if( i > 0)
       *pwc = (wchar_t)key;

    return i;
# else
    assert( s);
    assert( pwc);
    return mbtowc(pwc, s, n);
# endif
}

size_t PDC_mbstowcs(wchar_t *dest, const char *src, size_t n)
{
# ifdef PDC_FORCE_UTF8
    size_t i = 0, len;

    assert( src);
    assert( dest);
    if (!src || !dest || n == 0)
        return 0;

    len = strlen(src);

    while( *src && i + 1 < n)      /* leave room for the terminator */
    {
        int32_t code;
        int retval = PDC_utf8_to_codepoint( &code, src, len);
        int n_units;

        if( retval < 1)
        {
            i = (size_t)-1;
            break;
        }
        n_units = _codepoint_to_wchar( dest + i, (int)(n - i - 1), code);
        if( n_units < 0)           /* no room for the whole scalar */
            break;
        src += retval;
        len -= retval;
        i += (size_t)n_units;
    }
    if( i < n)
        dest[i] = 0;
    return i;
# else
    size_t i = mbstowcs(dest, src, n);

    if( i < n)
        dest[i] = 0;
    return i;
# endif
}

size_t PDC_wcstombs(char *dest, const wchar_t *src, size_t n)
{
# ifdef PDC_FORCE_UTF8
    size_t i = 0;

    assert( src);
    assert( dest);
    if( !src || !dest || n == 0)
        return 0;

    while( *src && i + 1 < n)   /* leave room for the terminator */
    {
        int32_t code = (int32_t)*src++;
        int count;

#ifdef WCHAR_T_IS_16_BITS
        if( PDC_IS_HIGH_SURROGATE( code) && PDC_IS_LOW_SURROGATE( *src))
        {
            code = 0x10000 + ((code - 0xd800) << 10) + ((int32_t)*src - 0xdc00);
            src++;
        }
        if( PDC_IS_SURROGATE( code))
        {
            i = (size_t)-1;     /* unpaired surrogate */
            break;
        }
#endif
        count = PDC_wc_to_utf8( NULL, code);
        if( count < 1)
        {
            i = (size_t)-1;
            break;
        }
        if( i + (size_t)count + 1 > n)
            break;              /* no room for a whole sequence + terminator */
        PDC_wc_to_utf8( dest + i, code);
        i += (size_t)count;
    }
    if( i < n)
        dest[i] = '\0';
# else
    const size_t i = wcstombs(dest, src, n);

    if( i != (size_t)-1)
        dest[i] = '\0';
# endif
    assert( i != (size_t)-1);
    return i;
}
#endif
