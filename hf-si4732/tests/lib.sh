# Shared by the test scripts; source it. Needs Linux or WSL with gcc, make, python3 and git,
# and arm-none-eabi-gcc on PATH (or its bin folder in ARM_BIN).
set -o pipefail
TESTS=$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)
HF=$(dirname "$TESTS")
REPO=$(dirname "$HF")
WORK=${HOME:?}/hf-si4732-tests	# everything is built here, nothing in the repository
[ -n "$ARM_BIN" ] && PATH=$ARM_BIN:$PATH
# git refuses a Windows checkout seen from WSL (other owner) unless told it is safe
git_repo() { git -c safe.directory="$REPO" -C "$REPO" "$@"; }

# fresh NAME: an empty folder NAME in the work folder. The only place that deletes anything.
fresh() { rm -rf "${WORK:?}/${1:?}" && mkdir -p "${WORK:?}/${1:?}"; }

# The sources use "driver\x.h" include paths and CRLF; fix both in a build copy.
fix_tree() (
	cd "${1:?}" || exit 1
	sed -i 's/\r$//' Makefile firmware.ld
	grep -rlE '#include\s*"[^"]*\\' --include='*.c' --include='*.h' --exclude-dir=external . |
		xargs -r sed -i -E '/#include/ s#\\#/#g'
	sed -i 's/LENGTH = 60K/LENGTH = 128K/' firmware.ld	# over-limit builds still link and can be measured
)
# copy_tree NAME: the working tree as it is now, without objects
copy_tree() {
	fresh "$1" || return 1
	tar -C "$HF" --exclude=./external --exclude=./tests --exclude='*.o' --exclude='*.d' -cf - . | tar -C "$WORK/$1" -xf - &&
	tar -C "$REPO" --exclude='*.o' --exclude='*.d' -cf - external | tar -C "$WORK/$1" -xf - && fix_tree "$WORK/$1"
}
# base_tree NAME REVISION: hf-si4732 as of a git revision
base_tree() {
	fresh "$1" || return 1
	git_repo archive "$2:hf-si4732" | tar -C "$WORK/$1" -xf - &&
	git_repo archive "$2" external | tar -C "$WORK/$1" -xf - && fix_tree "$WORK/$1"
}
# config_vars NAME: make variables of a named build configuration
PLAIN="ENABLE_CEC_CWTX=0 ENABLE_SCAN_RANGES=0 ENABLE_AUDIO_BAR=0 ENABLE_F_CAL_MENU=0"
config_vars() {
	case $1 in
		default) ;;
		plain) echo "$PLAIN" ;;
		sstv) echo "$PLAIN ENABLE_CEC_SSTV=1" ;;
		cwnoext) echo "ENABLE_CEC_CW_EXTKEY=0" ;;
		cwnokp) echo "ENABLE_CEC_CW_KEYPAD=0" ;;
		vox) echo "$PLAIN ENABLE_VOX=1" ;;
		noaa) echo "$PLAIN ENABLE_NOAA=1" ;;
		dtmf) echo "$PLAIN ENABLE_DTMF_CALLING=1" ;;
		all) echo "ENABLE_VOX=1 ENABLE_NOAA=1 ENABLE_DTMF_CALLING=1 ENABLE_ALARM=1" ;;
		*) echo "unknown configuration $1" >&2; return 1 ;;
	esac
}
# host_flags NAME: the -D flags the firmware is built with in that configuration.
# Both sides of a comparison get the flags of the working tree's Makefile. The AES lock is on,
# because older revisions always have it.
host_flags() {
	make -s -C "$WORK/new" -n -B app/menu.o $(config_vars $1) ENABLE_UART_AES_LOCK=1 2>/dev/null |
		grep -oE '(-D[A-Za-z_0-9]+(=[^ ]+)?|-fshort-enums|-std=[a-z0-9]+)' |
		grep -v 'AUTHOR_STRING\|VERSION_STRING' | sort -u | tr '\n' ' '
}
# Every other menu item that a switch can add, for the "all" configuration of the menu tests
ALL_MENU="-DENABLE_CEC_SSTV -DENABLE_LOCK_MENU -DENABLE_LIVE_SEEKMODE_MENU -DENABLE_10TIME_TRY_UNALL_LOCK -DENABLE_DTMF_RECEIVE -DENABLE_SCRAMBLER -DENABLE_BCL -DENABLE_VOICE -DENABLE_UINFO_MENU"
extra_flags() { [ "$1" = all ] && echo "$ALL_MENU"; true; }

# plant IN OUT PERL_EXPRESSION: write a copy with a bug; fail if the expression no longer matches
plant() {
	perl -0pe "$3" "$1" > "$2" || return 1
	if cmp -s "$1" "$2"; then echo "FAIL  planted bug does not apply to $1: $3"; return 1; fi
}
# same NAME FILE_OLD FILE_NEW / caught NAME FILE_OLD FILE_NEW: print the result
same() {
	local n; n=$(wc -l < "$2")
	if [ "$n" -gt 0 ] && cmp -s "$2" "$3"; then echo "ok    $1: $n lines identical"
	else echo "FAIL  $1: $(diff "$2" "$3" | grep -c '^<') of $n lines differ"; return 1; fi
}
caught() {
	if [ ! -s "$2" ] || cmp -s "$2" "$3"; then echo "FAIL  $1: planted bug not noticed"; return 1; fi
	echo "ok    $1: planted bug noticed"
}
