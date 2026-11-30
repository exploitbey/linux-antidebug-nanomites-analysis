/*
 * antidebug_direct_syscall.c — Direct Syscall (Inline ASM) ile LD_PRELOAD Atlatma
 * Yazar: expo
 *
 * Analistin LD_PRELOAD ile libc içindeki ptrace() sarmalayıcısını (wrapper)
 * kancalamasını engellemek için libc'yi tamamen devre dışı bırakır.
 * x86_64 Linux ABI'sinde 101 numaralı sistem çağrısı (sys_ptrace) doğrudan
 * inline assembly "syscall" talimatıyla Ring 0 çekirdeğine iletilir.
 *
 * Derleme:
 *   gcc -O0 -g -o antidebug_direct_syscall antidebug_direct_syscall.c
 */

#include <stdio.h>

int main(void) {
    long sonuc = 0;

    /*
     * x86_64 Linux Syscall ABI:
     *   RAX = 101 (sys_ptrace)
     *   RDI = 0   (PTRACE_TRACEME)
     *   RSI = 0   (pid)
     *   RDX = 0   (addr)
     *   R10 = 0   (data — syscall ABI'de 4. argüman RCX yerine R10'dur)
     *   syscall komutu RCX ve R11 yazmaçlarını ezer (clobber listesine eklenmelidir).
     */
    __asm__ volatile (
        "movq $101, %%rax;"
        "movq $0,   %%rdi;"
        "movq $0,   %%rsi;"
        "movq $0,   %%rdx;"
        "movq $0,   %%r10;"
        "syscall;"
        : "=a" (sonuc)
        :
        : "rcx", "r11", "rdi", "rsi", "rdx", "r10", "memory"
    );

    if (sonuc < 0) {
        printf("[-] [Direct Syscall Anti-Debug] Debugger tespit edildi (RAX=%ld)! LD_PRELOAD ise yaramadi.\n", sonuc);
        return -1;
    }

    printf("[+] [Normal Akis] Debugger yok, program calisiyor.\n");
    return 0;
}
