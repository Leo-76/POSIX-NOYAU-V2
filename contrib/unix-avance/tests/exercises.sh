# Sourced by run.sh: checks for the exercise programs and the spooler additions.
has ex2_2 'size_t +8 bytes' $B/ex2_2
has ex2_3 'open max = [0-9]+' $B/ex2_3
has ex3_2 'bad source: -1' $B/ex3_2
has ex3_6 '0123456789ab' $B/ex3_6
has ex4_1 'directory' $B/ex4_1 /tmp
truncate -s 1M $T/sparse; echo end >> $T/sparse; $B/ex4_6 $T/sparse $T/sparse2; same $T/sparse $T/sparse2 ex4_6
[ $(stat -c %b $T/sparse2) -lt 100 ] && ok || bad "ex4_6 holes"
has ex4_11 'directories' $B/ex4_11 lib
$B/ex4_13 -m $T/sparse2 && ok || bad ex4_13
has ex4_16 'pathname of [0-9]{4,}' $B/ex4_16
has ex5_1 'buffered through' $B/ex5_1
in_ ex5_2 'a long line indeed' 'a long line indeed\n' $B/ex5_2
has ex5_5 synced $B/ex5_5 $T/synced
has ex5_7 'read back: hello memory' $B/ex5_7
has ex6_2 'getspnam|hash of' $B/ex6_2
has ex6_3 'sysname: +Linux' $B/ex6_3
has ex6_4 '2038' $B/ex6_4
has ex6_5 '20[0-9][0-9]$' $B/ex6_5
has ex7_3 'arg 1: x' $B/ex7_3 x
has ex7_5 bye $B/ex7_5
has ex8_1 'printf returned -1' $B/ex8_1
has ex8_2 'experiment ended' $B/ex8_2
has ex8_3 'exit status = 7' $B/ex8_3
has ex8_4 '^output from child$' $B/ex8_4
has ex8_6 'Z' $B/ex8_6
has ex8_7 'opendir: close-on-exec set' $B/ex8_7
has ex9_2 'open /dev/tty: No such device' $B/ex9_2
has ex10_2 'RTMIN\+3' $B/ex10_2
has ex10_5 'timer 1 timer 2 timer 3' sh -c "$B/ex10_5 | tr '\n' ' '"
has ex10_6 'child: 10' $B/ex10_6
has ex10_9 'SIGINT SIGUSR1 SIGTERM' $B/ex10_9
has ex10_10 'tm_sec' $B/ex10_10 0 5 -a
has ex10_11 'write returned 24 of 100' sh -c "head -c 3000 /dev/zero | $B/ex10_11 > $T/xfsz"
has ex10_12 'fwrite wrote 64 of 64' $B/ex10_12 64
has ex11_1 'foo = 1 2 3 4' $B/ex11_1
has ex11_3 'total = 80200' $B/ex11_3
has ex11_5 '100 serial returns' $B/ex11_5
has ex12_2 'EX = two' $B/ex12_2
has ex12_6 'about 1 s' $B/ex12_6
$B/ex13_4 $T/login; sleep 0.5; grep -q getlogin $T/login && ok || bad ex13_4
has ex14_1 'new reader while a writer waits' $B/ex14_1
has ex14_3 'returned 1' $B/ex14_3
has ex14_5 'asked 1500' $B/ex14_5
has ex14_6 'child 4' $B/ex14_6
has ex14_7 'capacity [0-9]+' $B/ex14_7
$B/ex14_8 < $T/bin.dat > $T/a1; $B/ex14_8 < $T/a1 | cat > $T/a2; same $T/bin.dat $T/a2 ex14_8
has ex14_9 'writev' $B/ex14_9 100
has ex14_11 'copied after close' $B/ex14_11 $T/bin.dat $T/a3; same $T/bin.dat $T/a3 ex14_11copy
has ex15_3 'exit status = 127' $B/ex15_3
in_ ex15_5 '^9$' '4 5\n' $B/ex15_5
has ex15_7 'output, reader closed: select 1; poll.*POLLERR' $B/ex15_7
has ex15_10 'round trip: ping' $B/ex15_10
has ex15_12 'left behind' $B/ex15_12
for k in sysv lock posix; do has "ex15_15 $k" 'final value 1000' $B/ex15_15 $k; done
has ex16_2 'type socket' $B/ex16_2
has ex16_6 'enabled: yes, after disabling: 0' $B/ex16_6
$B/ex16_3 $((port+5)) $((port+6)) 2>/dev/null & pids="$pids $!"
$B/ex16_4 serve $((port+7)) & pids="$pids $!"
sleep 0.4
has ex16_3a 'load average' $B/ruptime 127.0.0.1 $((port+5))
has ex16_3b 'load average' $B/ruptime 127.0.0.1 $((port+6))
has ex16_4 'processes: [0-9]+' $B/ex16_4 ask 127.0.0.1 $((port+7))
has ex17_2 'parent sees offset 20' $B/ex17_2
has ex17_4 '500 arguments' $B/ex17_4
has ex17_7 'one array: received 2' $B/ex17_7
has ex18_1 'raw mode' $B/pty -i $B/ex18_1
has ex19_2 'window' $B/ex19_2
has ex19_4 'fd 0: read-only' $B/ex19_4
has ex19_9 'after closing the master: abnormal termination, signal number = 1' $B/ex19_9
grep -q 'Script started on' $T/ts && grep -q 'Script done on' $T/ts && ok || bad "script stamps"
# database
$B/t_dbdemo $T/db20 >/dev/null
has ex20_6 '3 records, 137 chains' $B/ex20_6 $T/db20
$B/ex20_10 $T/db20 $T/db21 7 && has ex20_10 '3 records, 7 chains' $B/ex20_6 $T/db21 || bad ex20_10
# spooler: queue management, with a printer that is not there
printf 'listen %s\nprinter a 127.0.0.1 1\nprinter b 127.0.0.1 1\nspool %s\nretry 60\n' $((port+8)) $T/spool2 > $T/p2.conf
$B/printd -d -c $T/p2.conf 2>$T/p2.log & pids="$pids $!"
sleep 0.6
has q_submit 'request accepted' $B/print -t2l -p $((port+8)) Makefile
has q_unknown 'no such printer' $B/print -P zz -p $((port+8)) Makefile
has q_status '^1 .* a [0-9]+ bytes .*Makefile' $B/printq -s $T/spool2/control status
sleep 0.3
has q_move '^ok' $B/printq -s $T/spool2/control move 1 b
has q_moved '^1 [^ ]+ b ' $B/printq -s $T/spool2/control status
sleep 1.5
has q_cancel '^ok' $B/printq -s $T/spool2/control cancel 1
has q_gone 'no such job' $B/printq -s $T/spool2/control cancel 1
