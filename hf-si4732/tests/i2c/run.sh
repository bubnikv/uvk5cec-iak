#!/bin/bash
# driver/i2c.c: order of every register access and delay, old against new.
. "$(dirname "$0")/../lib.sh"
N=${N:-300000}; W=$WORK/i2c; fresh i2c || exit 1
build() { gcc -O1 -w -I"$TESTS/i2c/shim" -I"$WORK/$1" -o "$W/$3" "$TESTS/i2c/harness.c" "$2"; } # TREE I2C_C OUT
build old "$WORK/old/driver/i2c.c" old && build new "$WORK/new/driver/i2c.c" new || { echo "FAIL  i2c: build"; exit 1; }
one() { "$W/old" $1 $N > "$W/o$1" & "$W/new" $1 $N > "$W/n$1"; wait; same "i2c, seed $1" "$W/o$1" "$W/n$1"; }
bug() {
	plant "$WORK/new/driver/i2c.c" "$W/$1.c" "$2" && build new "$W/$1.c" $1 || { echo "FAIL  i2c $1: build"; return 1; }
	"$W/old" 1 20000 > "$W/$1.o"; "$W/$1" 1 20000 > "$W/$1.n"; caught "i2c, $1" "$W/$1.o" "$W/$1.n"
}
p=(); for s in 1 2 3; do one $s & p+=($!); done
bug swapped_writes 's/(\tPORTCON_PORTA_IE &= [^\n]*\n)(\tPORTCON_PORTA_OD \|= [^\n]*\n)/$2$1/' & p+=($!)
bug extra_delay 's/GPIO_SetBit\(&GPIOA->DATA, GPIOA_PIN_I2C_SDA\);/I2C_SetPin(GPIOA_PIN_I2C_SDA, true);/' & p+=($!)
rc=0; for i in ${p[@]}; do wait $i || rc=1; done; exit $rc
