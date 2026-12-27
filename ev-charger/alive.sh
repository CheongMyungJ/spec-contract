# alive ARM: is the run's own process there? (a process number can be given to another program after a run ends)
alive() { p=$(cat $1.pid 2>/dev/null) && tr '\0' ' ' < /proc/$p/cmdline 2>/dev/null | grep -q "run.py"; }
