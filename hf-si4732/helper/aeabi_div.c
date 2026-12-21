/* Compact replacements for the libgcc integer division helpers.
 *
 * The Cortex-M0 has no divide instruction, so every '/' and '%' on 32-bit
 * integers calls one of these. libgcc's versions are fully unrolled for speed
 * and take ~730 bytes of flash; this shift-and-subtract version is a fraction
 * of that. It is slower per call (up to 32 iterations), which does not matter
 * for the UI / settings arithmetic this firmware does.
 *
 * Divide by zero matches libgcc's __aeabi_uidivmod: quotient 0, remainder = dividend.
 *
 * The ARM EABI returns {quotient, remainder} in r0:r1, which is how a 64-bit
 * value is returned, hence the uint64_t return types.
 *
 * 'used' keeps the symbols through LTO: calls to them are only created during
 * code generation, after LTO has decided what is referenced.
 */

#include <stdint.h>

#define DIV_API __attribute__((used, noinline))

static inline __attribute__((always_inline)) uint64_t udivmod32(uint32_t n, uint32_t d)
{
	uint32_t q = 0;

	if (d != 0 && n >= d) {
		uint32_t bit = 1;

		// Shift the divisor up until it is just above half of n (or its top bit is set).
		while (!(d & 0x80000000u) && (d << 1) <= n) {
			d   <<= 1;
			bit <<= 1;
		}
		// Long division, one quotient bit per step.
		do {
			if (n >= d) {
				n -= d;
				q |= bit;
			}
			d   >>= 1;
			bit >>= 1;
		} while (bit);
	}

	return ((uint64_t)n << 32) | q;
}

DIV_API uint64_t __aeabi_uidivmod(uint32_t n, uint32_t d)
{
	return udivmod32(n, d);
}

DIV_API uint32_t __aeabi_uidiv(uint32_t n, uint32_t d)
{
	return (uint32_t)__aeabi_uidivmod(n, d);
}

DIV_API uint64_t __aeabi_idivmod(int32_t n, int32_t d)
{
	const uint32_t un = n < 0 ? 0u - (uint32_t)n : (uint32_t)n;
	const uint32_t ud = d < 0 ? 0u - (uint32_t)d : (uint32_t)d;
	const uint64_t qr = __aeabi_uidivmod(un, ud);
	uint32_t       q  = (uint32_t)qr;
	uint32_t       r  = (uint32_t)(qr >> 32);

	if ((n < 0) != (d < 0))
		q = 0u - q;   // quotient is negative when the signs differ
	if (n < 0)
		r = 0u - r;   // remainder takes the sign of the dividend

	return ((uint64_t)r << 32) | q;
}

DIV_API int32_t __aeabi_idiv(int32_t n, int32_t d)
{
	return (int32_t)(uint32_t)__aeabi_idivmod(n, d);
}

// GCC also emits calls to the traditional libgcc names.
uint32_t __udivsi3(uint32_t n, uint32_t d) __attribute__((used, alias("__aeabi_uidiv")));
int32_t  __divsi3(int32_t n, int32_t d)    __attribute__((used, alias("__aeabi_idiv")));
