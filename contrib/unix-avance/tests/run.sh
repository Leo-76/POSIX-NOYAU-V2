#!/bin/sh
# Non-interactive checks. Terminal programs are driven through bin/pty.
cd "$(dirname "$0")/.." || exit 1
B=$PWD/bin
T=$(mktemp -d /tmp/apue-test.XXXXXX) || exit 1
pids=
trap 'for p in $pids; do kill $p 2>/dev/null; done; rm -rf "$T"' EXIT
pass=0 fail=0
ok()  { pass=$((pass+1)); }
bad() { fail=$((fail+1)); echo "FAIL: $1"; }
# has NAME PATTERN COMMAND...
has() { n=$1 re=$2; shift 2; out=$(timeout 30 "$@" 2>&1 </dev/null); echo "$out" | grep -qE -- "$re" && ok || bad "$n: $out"; }
# in_ NAME PATTERN INPUT COMMAND...
in_() { n=$1 re=$2 i=$3; shift 3; out=$(printf '%b' "$i" | timeout 30 "$@" 2>&1); echo "$out" | grep -qE -- "$re" && ok || bad "$n: $out"; }
same(){ cmp -s "$1" "$2" && ok || bad "$3"; }

head -c 300000 /dev/urandom > $T/bin.dat
for c in mycat1 getputc; do
  timeout 30 $B/$c < $T/bin.dat > $T/out; same $T/bin.dat $T/out $c
done
timeout 30 $B/fgetsputs < Makefile > $T/out; same Makefile $T/out fgetsputs
has ls1 '^Makefile$' $B/ls1 .
has hello 'process ID [0-9]+' $B/hello
in_ shell1 "$PWD" "pwd\\n" $B/shell1
in_ shell1b "couldn.t execute" "no-such-cmd\\n" $B/shell1
has testerror 'Permission denied' $B/testerror
has uidgid "uid = $(id -u)" $B/uidgid
has seek 'seek OK' sh -c "$B/seek < $T/bin.dat"
in_ seekpipe 'cannot seek' 'x' $B/seek
(cd $T && $B/hole) && [ $(stat -c %s $T/file.hole) = 16394 ] && ok || bad hole
has fileflags 'write only, append' sh -c "$B/fileflags 1 >>$T/ff; cat $T/ff"
has filetype 'directory' $B/filetype /tmp
has access 'read access OK' $B/access Makefile
(cd $T && umask 022 && $B/umask) && [ $(stat -c %a $T/foo) = 666 ] && [ $(stat -c %a $T/bar) = 600 ] && ok || bad umask
(cd $T && $B/changemod) && [ $(stat -c %a $T/bar) = 644 ] && ok || bad changemod
echo x > $T/tempfile; (cd $T && timeout 10 $B/unlink tempfile 0 >/dev/null) && [ ! -e $T/tempfile ] && ok || bad unlink
echo data > $T/z; touch -d '2001-02-03 04:05:06' $T/z; $B/zap $T/z
[ $(stat -c %s $T/z) = 0 ] && [ "$(date -r $T/z +%Y%m%d)" = 20010203 ] && ok || bad zap
has ftw 'directories += +[1-9]' $B/ftw lib
has mycd 'cwd = /' $B/mycd /
has devrdev 'character. rdev = 1/3' $B/devrdev /dev/null
has buf 'stream = stderr, unbuffered' sh -c "echo a | $B/buf"
has tempfiles 'one line of output' $B/tempfiles
has mkstemp 'mode 600' $B/mkstemp
has memstr 'after flush: len 12 "hello, world"' $B/memstr
has getpwnam 'root uid=0' $B/getpwnam root
has strftime 'time and date' $B/strftime
has echoarg 'argv\[2\]: b' $B/echoarg a b
has doatexit 'main is done' $B/doatexit
in_ cmd '^6$' 'add 1 2 3\n' $B/cmd
in_ cmderr 'error' 'bogus\nadd 1\n' $B/cmd
has jmpvars 'after longjmp: globval = 95.*regival = .*volaval = 97, statval = 99' $B/jmpvars
has openbuf . $B/openbuf /etc/passwd
has getrlimit 'RLIMIT_NOFILE' $B/getrlimit
has fork1 'glob = 7, var = 89' $B/fork1
has vfork1 'glob = 7' $B/vfork1
has wait1 'exit status = 7' $B/wait1
has wait1sig 'signal number = 6' $B/wait1
has fork2 'second child' sh -c "$B/fork2; sleep 2"
has tellwait1 'output from' $B/tellwait1
has tellwait2 '^output from child$' $B/tellwait2
has exec1 'argv\[1\]: only 1 arg' $B/exec1
has system1 'exit status = 44' $B/system1
has printuids 'real uid' $B/printuids
has acctgen . sh -c "$B/acctgen; echo \$?"
has nice 'child  count' $B/nice 5 1
has times1 'child user' $B/times1 'sleep 0.2'
has sigset 'SIGINT 0, SIGTERM 1, bad -1' $B/sigset
has sleep2 'sleep2 returned: 0' $B/sleep2
in_ read1 'hi' 'hi\n' $B/read1
in_ read2 'hi' 'hi\n' $B/read2
has abort1 'handler' sh -c "$B/abort1; echo \$?"
has abort1st '^134$' sh -c "$B/abort1 >/dev/null 2>&1; echo \$?"
has systest 'caught SIGCHLD|^$' $B/systest true
has sleeptest 'slept 1 s, 0 left' $B/sleeptest
in_ sigtstp 'line' 'line\n' $B/sigtstp
# signals delivered from outside
$B/sigusr > $T/usr & p=$!; sleep 0.3; kill -USR1 $p; sleep 0.2; kill -USR2 $p; sleep 0.2; kill $p; wait $p 2>/dev/null
grep -q SIGUSR1 $T/usr && grep -q SIGUSR2 $T/usr && ok || bad sigusr
$B/critical > $T/c & p=$!; sleep 1; kill -QUIT $p; wait $p; grep -q 'SIGQUIT unblocked' $T/c && grep -q pending $T/c && ok || bad critical
$B/mask > $T/m & p=$!; sleep 0.5; kill -USR1 $p; wait $p; grep -q 'ending main' $T/m && grep -q 'in sig_alrm: SIGUSR1 SIGALRM' $T/m && ok || bad "mask: $(cat $T/m)"
$B/suspend1 > $T/s & p=$!; sleep 0.5; kill -INT $p; wait $p; grep -q 'program exit' $T/s && ok || bad suspend1
$B/suspend2 & p=$!; sleep 0.3; kill -QUIT $p; wait $p && ok || bad suspend2
$B/sigwait > $T/w & p=$!; sleep 0.3; kill -INT $p; sleep 0.2; kill -QUIT $p; wait $p && grep -q interrupt $T/w && ok || bad sigwait

has queue 'first = 3, last = 2, found = 3' $B/queue
has threadid 'new thread' $B/threadid
has exitstatus 'thread 2 exit code 2' $B/exitstatus
has badexit 'foo = 1 2 3 4' $B/badexit
has cleanup 'cleanup: first handler' $B/cleanup
has hashref 'count = 1' $B/hashref
has timedlock 'timed out' $B/timedlock
has condvar 'total = 500500' $B/condvar
has barrier 'sorted 800000' $B/barrier
has detach 'detached thread ran' $B/detach
has recursive 'retry.1.' $B/recursive
has getenv '^ok$' $B/getenv
has atfork 'child unlocking' $B/atfork
has single 'running as' $B/single $T/pid 0
$B/single $T/pid 2 >/dev/null & p=$!; sleep 0.3; has single2 'already running' $B/single $T/pid 0; wait $p
$B/reread -d 2> $T/rr & p=$!; sleep 0.3; kill -HUP $p; sleep 0.2; kill $p; wait $p && grep -q rereading $T/rr && ok || bad reread

in_ nonblockw '^abc$' 'abc\n' $B/nonblockw
has deadlock 'Resource deadlock avoided' $B/deadlock
has mandatory 'advisory locking only' $B/mandatory $T/mand
in_ rot13 'uryyb' 'hello\n' $B/rot13
timeout 30 $B/rot13aio $T/bin.dat $T/r1 && $B/rot13 < $T/r1 > $T/r2; same $T/bin.dat $T/r2 rot13aio
has writev 'writev' $B/writev 1000
$B/mcopy $T/bin.dat $T/mc; same $T/bin.dat $T/mc mcopy
has pipe1 'hello world' $B/pipe1
has pager1 'CFLAGS' env PAGER=cat $B/pager1 Makefile
has pager2 'CFLAGS' env PAGER=cat $B/pager2 Makefile
in_ popen1 'mixed case' 'MiXeD Case\n' $B/popen1
in_ coprocess '^7$' '3 4\n' $B/coprocess
in_ coprocess2 '^30$' '10 20\n' $B/coprocess add2stdio
$B/fifoserver serve $T/fifo 2 & p=$!; sleep 0.3
has fifo1 'server got: one' $B/fifoserver ask $T/fifo one
has fifo2 'server got: two' $B/fifoserver ask $T/fifo two
wait $p
has msgqueue '1: message of type 1' $B/msgqueue
has semlock 'counter = 40000' $B/semlock
has tshm 'shared memory attached' $B/tshm
has devzero 'final value 1000' $B/devzero
has slocktest 'counter = 80000' $B/slocktest
has byteorder '0x0' $B/byteorder
has addrinfo 'address 127.0.0.1 port 80' $B/addrinfo 127.0.0.1 80

# network servers on loopback
port=$((20000 + $$ % 20000))
$B/ruptimed -d $port 2>/dev/null & pids="$pids $!"
$B/ruptimed -d -x $((port+1)) 2>/dev/null & pids="$pids $!"
$B/ruptimed -d -u $((port+2)) 2>/dev/null & pids="$pids $!"
sleep 0.5
has ruptime 'load average' $B/ruptime 127.0.0.1 $port
has ruptime_x 'load average' $B/ruptime 127.0.0.1 $((port+1))
has ruptime_u 'load average' $B/ruptime -u 127.0.0.1 $((port+2))

# open servers
in_ open1 'CFLAGS' 'Makefile\n' $B/open1
in_ open1err "can't open /no/such" '/no/such\n' $B/open1
for mode in "" -p; do
  $B/opend2 -d $mode -s $T/opend.sock 2>/dev/null & p=$!; pids="$pids $p"; sleep 0.3
  in_ "open2$mode" 'CFLAGS' "$PWD/Makefile\n" $B/open2 $T/opend.sock
  in_ "open2err$mode" "can't open" '/no/such\n' $B/open2 $T/opend.sock
  kill $p; wait $p 2>/dev/null
done

# database
has dbdemo 'gamma=record3' $B/t_dbdemo $T/db4
DBSTRESS_ALONE=1 has db1 '^ok$' $B/t_dbstress $T/dbs 1 400
has db6 '^ok$' $B/t_dbstress $T/dbm 6 250

# pseudo terminals
has pty 'fd 0: /dev/pts' $B/pty -i $B/ttyname
in_ ptycat 'through the pty' 'through the pty\n' $B/pty -i sh -c 'read x; echo "$x"'
has ptyname 'fd 1: /dev/pts/[0-9]+' $B/pty -i $B/ttyname
has csize '8 bits/byte' $B/pty -i $B/csize
has settty 'intr = <undef>; quit.*eof = \^B' $B/pty -i sh -c "$B/settty && stty -a | tr '\n' ' '"
has winsize 'rows, [0-9]+ columns' $B/pty -i timeout 1 $B/winch
has orphan 'SIGHUP received|parent: pid' $B/pty -i $B/orphan
(sleep 0.5; printf 'secret\n') | timeout 10 $B/pty -i $B/getpass > $T/gp 2>&1
grep -q 'read 6 characters' $T/gp && ! grep -q secret $T/gp && ok || bad "getpass: $(cat $T/gp)"
(sleep 0.5; printf 'ab\177'; sleep 0.3; printf 'c\n'; sleep 0.3; printf '\003') | timeout 10 $B/pty -i $B/raw > $T/raw 2>&1
grep -q '^141' $T/raw && grep -q 'signal caught' $T/raw && ok || bad "raw: $(cat $T/raw)"
(sleep 0.5; printf 'echo scr$((6*7))\nexit\n') | SHELL=/bin/sh timeout 10 $B/script $T/ts >/dev/null 2>&1
grep -q scr42 $T/ts && ok || bad script

# print spooler against a fake IPP printer
python3 -I tests/fakeipp.py $((port+4)) $T/printed & pids="$pids $!"
printf 'listen %s\nprinter main 127.0.0.1 %s\nspool %s\nretry 1\n' $((port+3)) $((port+4)) $T/spool > $T/printer.conf
$B/printd -d -c $T/printer.conf 2>$T/printd.log & pids="$pids $!"
sleep 0.7
has print 'request accepted' $B/print -t -p $((port+3)) Makefile
sleep 1.5
same Makefile $T/printed "printed document differs: $(cat $T/printd.log)"
[ -z "$(ls $T/spool/reqs $T/spool/data 2>/dev/null | grep -v : )" ] && ok || bad "spool not emptied"

. tests/exercises.sh
echo "programs: $pass ok, $fail failed"
[ $fail = 0 ]
