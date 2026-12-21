#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <limits.h>
#include "helper/aeabi_div.c"

static uint64_t s = 88172645463325252ull;
static uint32_t rnd(void) { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return (uint32_t)s; }

static long fails = 0, tests = 0;
static void tu(uint32_t n, uint32_t d) {
	tests++;
	uint64_t r = __aeabi_uidivmod(n, d);
	uint32_t q = (uint32_t)r, m = (uint32_t)(r >> 32);
	uint32_t eq = d ? n / d : 0, em = d ? n % d : n;
	if (q != eq || m != em || __aeabi_uidiv(n, d) != eq || __udivsi3(n, d) != eq) {
		if (fails++ < 10) printf("U FAIL %u/%u got %u r%u want %u r%u\n", n, d, q, m, eq, em);
	}
}
static void ts(int32_t n, int32_t d) {
	if (d == 0) return;
	if (n == INT_MIN && d == -1) return; // UB in C; skip
	tests++;
	uint64_t r = __aeabi_idivmod(n, d);
	int32_t q = (int32_t)(uint32_t)r, m = (int32_t)(uint32_t)(r >> 32);
	if (q != n / d || m != n % d || __aeabi_idiv(n, d) != n / d || __divsi3(n, d) != n / d) {
		if (fails++ < 10) printf("S FAIL %d/%d got %d r%d want %d r%d\n", n, d, q, m, n / d, n % d);
	}
}

int main(void) {
	const uint32_t edge[] = {0,1,2,3,7,9,10,16,100,255,256,1000,32767,32768,65535,65536,
		0x7FFFFFFFu,0x80000000u,0x80000001u,0xFFFFFFFEu,0xFFFFFFFFu,1000000u,30000000u,1300000000u};
	const int ne = sizeof edge / sizeof edge[0];
	for (int i = 0; i < ne; i++) for (int j = 0; j < ne; j++) {
		tu(edge[i], edge[j]);
		ts((int32_t)edge[i], (int32_t)edge[j]);
		ts((int32_t)-edge[i], (int32_t)edge[j]);
		ts((int32_t)edge[i], (int32_t)-edge[j]);
		ts((int32_t)-edge[i], (int32_t)-edge[j]);	// negated as unsigned: -INT_MIN is undefined
	}
	for (long i = 0; i < 20000000; i++) {
		uint32_t n = rnd(), d = rnd() >> (rnd() % 32);
		tu(n, d); tu(n >> (rnd() % 32), d);
		ts((int32_t)n, (int32_t)d); ts((int32_t)n, (int32_t)-d);
	}
	printf("%ld tests, %ld failures\n", tests, fails);
	return fails != 0;
}
