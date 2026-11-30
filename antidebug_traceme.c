/*
 * antidebug_traceme.c — PTRACE_TRACEME ile Klasik Debugger Tespiti
 * Yazar: expo
 *
 * Linux çekirdeğinde bir süreç (process) aynı anda yalnızca tek bir tracer
 * (izleyici/debugger) tarafından izlenebilir. Zararlı yazılımlar başlangıçta
 * ptrace(PTRACE_TRACEME, 0, 0, 0) çağrısı yaparak kendilerini izlemeye çalışır.
 * Eğer süreç zaten GDB veya strace altında çalışıyorsa bu çağrı -1 (EPERM) döner.
 *
 * Derleme:
 *   gcc -O0 -g -o antidebug_traceme antidebug_traceme.c
 */

#include <stdio.h>
#include <sys/ptrace.h>

int main(void) {
    if (ptrace(PTRACE_TRACEME, 0, 0, 0) < 0) {
        printf("[-] [Anti-Debug] Debugger tespit edildi (PTRACE_TRACEME basarisiz)! Cikiliyor...\n");
        return -1;
    }

    printf("[+] [Normal Akis] Debugger yok, program normal sekilde calisiyor.\n");
    return 0;
}
