# Makefile — Zararlı Yazılım Analizi: Anti-Debugging, LD_PRELOAD, Direct Syscall & Nanomites Labı
# Yazar: expo

CC = gcc

all: antidebug_traceme libbypass_ptrace.so antidebug_direct_syscall hedef_program nanomite_uretici nanomite_calistirici

antidebug_traceme: antidebug_traceme.c
	$(CC) -O0 -g -o antidebug_traceme antidebug_traceme.c

libbypass_ptrace.so: libbypass_ptrace.c
	$(CC) -shared -fPIC -o libbypass_ptrace.so libbypass_ptrace.c -ldl

antidebug_direct_syscall: antidebug_direct_syscall.c
	$(CC) -O0 -g -o antidebug_direct_syscall antidebug_direct_syscall.c

hedef_program: hedef_program.c
	$(CC) -O0 -g -pie -fPIE -o hedef_program hedef_program.c

nanomite_uretici: nanomite_uretici.c
	$(CC) -O2 -g -o nanomite_uretici nanomite_uretici.c

nanomite_calistirici: nanomite_calistirici.c
	$(CC) -O2 -g -o nanomite_calistirici nanomite_calistirici.c

clean:
	rm -f antidebug_traceme libbypass_ptrace.so antidebug_direct_syscall hedef_program hedef_program_korumali hedef_program_temiz nanomite_uretici nanomite_calistirici nanomites.lst
