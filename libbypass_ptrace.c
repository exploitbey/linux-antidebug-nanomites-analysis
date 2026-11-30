/*
 * libbypass_ptrace.c — Blue Team / Analist LD_PRELOAD ptrace Kancalama Kütüphanesi
 * Yazar: expo
 *
 * Dinamik bağlayıcıya (ld-linux-x86-64.so.2) LD_PRELOAD üzerinden enjekte edilen
 * bu paylaşımlı kütüphane (shared object), hedef ikili dosyanın libc üzerinden
 * yaptığı ptrace() çağrılarını yakalar. Eğer istek PTRACE_TRACEME ise çekirdeğe
 * gitmeden doğrudan 0 (başarılı) döndürerek anti-debug kontrolünü etkisizleştirir.
 *
 * Derleme:
 *   gcc -shared -fPIC -o libbypass_ptrace.so libbypass_ptrace.c -ldl
 *
 * Kullanım (GDB veya strace ile):
 *   strace -E LD_PRELOAD=./libbypass_ptrace.so ./antidebug_traceme
 *   gdb -ex "set environment LD_PRELOAD=./libbypass_ptrace.so" ./antidebug_traceme
 */

#define _GNU_SOURCE
#include <stdio.h>
#include <stdarg.h>
#include <sys/ptrace.h>
#include <dlfcn.h>
#include <sys/types.h>

static long (*orijinal_ptrace)(enum __ptrace_request, pid_t, void *, void *) = NULL;

/* glibc'nin variadic ptrace(enum __ptrace_request request, ...) imzasıyla birebir uyumlu */
long ptrace(enum __ptrace_request request, ...) {
    va_list ap;
    va_start(ap, request);

    pid_t pid  = va_arg(ap, pid_t);
    void *addr = va_arg(ap, void *);
    void *data = va_arg(ap, void *);

    va_end(ap);

    if (request == PTRACE_TRACEME) {
        fprintf(stderr, "[+] [LD_PRELOAD Analist Hook] ptrace(PTRACE_TRACEME) yakalandi -> Sahte 0 donduruluyor.\n");
        return 0;
    }

    if (!orijinal_ptrace) {
        orijinal_ptrace = dlsym(RTLD_NEXT, "ptrace");
    }

    return orijinal_ptrace(request, pid, addr, data);
}
