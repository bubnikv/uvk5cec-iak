# link_with_stubs DIR "OLD_OBJECTS" "NEW_OBJECTS": generate one set of stubs for everything either
# side leaves undefined, then link DIR/run_old and DIR/run_new. DIR/*.i are the preprocessed sources.
link_with_stubs() {
	local d=$1 undef def syms
	undef=$(nm -u $2 $3 | awk 'NF==2 && $1=="U" {print $2}' | sort -u)
	def=$(nm --defined-only $2 $3 | awk 'NF==3 {print $3}' | sort -u)
	syms=$(comm -23 <(echo "$undef") <(echo "$def") | grep -v '^_\|^mem\|^str\|^printf$\|^puts$\|^putchar$\|^abs$\|^vsnprintf$\|^stub_\|^g_stub')
	cat "$d"/*.i > "$d/all.txt"
	python3 "$TESTS/gen_stubs.py" "$d/all.txt" "$d/stubs.c" "$WORK/sizes.txt" $syms &&
	gcc -c -O2 -w -o "$d/stubs.o" "$d/stubs.c" &&
	gcc -o "$d/run_old" $2 "$d/stubs.o" && gcc -o "$d/run_new" $3 "$d/stubs.o"
}
