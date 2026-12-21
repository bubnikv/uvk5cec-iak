/* Small sprintf_() replacement for external/printf (selected by ENABLE_TINY_PRINTF).
 *
 * The firmware only formats integers, characters and strings into RAM buffers,
 * so the full library (~1.6 KB of flash) is more than it needs. This version
 * produces the same output as external/printf for everything it supports:
 *
 *   flags      - 0 + space
 *   width      digits or *
 *   precision  .digits or .*   (strings: max length; integers: min digits)
 *   length     h hh (cast to short / char, as external/printf does);
 *              l z j t (accepted; int and long are both 32-bit here)
 *   specifiers d i u o x X c s %
 *
 * Not supported: floats, long long (ll), %p, %b and the '#' prefix ('#' is
 * accepted and ignored). An unknown specifier is copied to the output as is,
 * like external/printf does.
 *
 * Every conversion builds its text in buf[] (or points at the string), then
 * one shared tail does the space padding and copying.
 */

#include <stdarg.h>
#include <stdint.h>

#include "external/printf/printf.h"

enum {
	F_LEFT  = 1u << 0,
	F_ZERO  = 1u << 1,
	F_PLUS  = 1u << 2,
	F_SPACE = 1u << 3,
	F_PREC  = 1u << 4,
};

#define NTOA_BUFFER_SIZE 32u   // same cap on zero padding as external/printf

// Width or precision: decimal digits, or '*' to take an int argument.
static int read_number(const char **pf, va_list *va)
{
	const char *f = *pf;
	int         n = 0;

	if (*f == '*') {
		*pf = f + 1;
		return va_arg(*va, int);
	}
	while (*f >= '0' && *f <= '9')
		n = n * 10 + (*f++ - '0');
	*pf = f;
	return n;
}

static int tiny_vsprintf(char *out, const char *f, va_list *va)
{
	char *const start = out;
	char        c;

	while ((c = *f++) != 0) {
		if (c != '%') {
			*out++ = c;
			continue;
		}

		unsigned flags = 0;
		for (;; f++) {
			c = *f;
			if      (c == '-') flags |= F_LEFT;
			else if (c == '0') flags |= F_ZERO;
			else if (c == '+') flags |= F_PLUS;
			else if (c == ' ') flags |= F_SPACE;
			else if (c != '#') break;
		}

		int      n     = read_number(&f, va);
		unsigned width = (unsigned)n;
		if (n < 0) {           // negative '*' width means left-justify
			flags |= F_LEFT;
			width  = 0u - width;
		}

		unsigned prec = 0;
		if (*f == '.') {
			f++;
			flags |= F_PREC;
			n = read_number(&f, va);
			if (n > 0)
				prec = (unsigned)n;
		}

		unsigned h = 0;        // number of 'h' length modifiers
		for (;; f++) {
			c = *f;
			if (c == 'h')
				h++;
			else if (c != 'l' && c != 'z' && c != 'j' && c != 't')
				break;
		}
		if (c == 0)
			break;             // '%' at the very end of the format
		f++;

		char        buf[NTOA_BUFFER_SIZE];
		const char *p = buf;
		unsigned    len;

		if (c == 's') {
			p = va_arg(*va, const char *);
			for (len = 0; p[len] && (!(flags & F_PREC) || len < prec); len++)
				;
			flags &= ~F_ZERO;  // strings are always padded with spaces
		}
		else if (c == 'c') {
			buf[0] = (char)va_arg(*va, int);
			len    = 1;
			flags &= ~F_ZERO;
		}
		else if (c == 'd' || c == 'i' || c == 'u' || c == 'o' || c == 'x' || c == 'X') {
			unsigned v    = va_arg(*va, unsigned);
			unsigned base = 10;
			char     sign = 0;

			if (c == 'd' || c == 'i') {
				if (h)
					v = (unsigned)(h > 1 ? (int)(signed char)v : (int)(short)v);
				if ((int)v < 0) {
					sign = '-';
					v    = 0u - v;
				}
				else if (flags & F_PLUS)
					sign = '+';
				else if (flags & F_SPACE)
					sign = ' ';
			} else {
				if (h)
					v = h > 1 ? (unsigned char)v : (unsigned short)v;
				if (c == 'o')
					base = 8;
				else if (c != 'u')
					base = 16;
			}
			if (flags & F_PREC)
				flags &= ~F_ZERO;

			// Digits are written from the end of buf[] backwards.
			unsigned i = NTOA_BUFFER_SIZE;
			if (!(flags & F_PREC) || v) {
				do {
					const unsigned d = v % base;
					buf[--i] = (char)(d < 10u ? '0' + d : (c == 'X' ? 'A' - 10 : 'a' - 10) + d);
					v /= base;
				} while (v);
			}
			if (!(flags & F_LEFT)) {
				if (width && (flags & F_ZERO) && sign)
					width--;   // the sign takes one of the zero-padded places
				while (NTOA_BUFFER_SIZE - i < prec && i)
					buf[--i] = '0';
				if (flags & F_ZERO)
					while (NTOA_BUFFER_SIZE - i < width && i)
						buf[--i] = '0';
			}
			if (sign && i)
				buf[--i] = sign;

			p   = buf + i;
			len = NTOA_BUFFER_SIZE - i;
		}
		else {
			*out++ = c;        // "%%" and unknown specifiers
			continue;
		}

		unsigned pad = width > len ? width - len : 0;
		if (!(flags & (F_LEFT | F_ZERO)))
			for (; pad; pad--)
				*out++ = ' ';
		while (len--)
			*out++ = *p++;
		if (flags & F_LEFT)
			for (; pad; pad--)
				*out++ = ' ';
	}

	*out = 0;
	return (int)(out - start);
}

int sprintf_(char *buffer, const char *format, ...)
{
	va_list va;
	va_start(va, format);
	const int ret = tiny_vsprintf(buffer, format, &va);
	va_end(va);
	return ret;
}
