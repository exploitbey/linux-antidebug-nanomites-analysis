/*
 * nanomite_calistirici.c — Çift Süreçli (Parent/Child) Nanomites Çalışma Zamanı Motoru
 * Yazar: expo
 *
 * 1. Çocuk süreci (child) fork() ile oluşturur ve PTRACE_TRACEME ile izlemeye alır.
 * 2. Çocuk süreç kendi içindeki 0xCC (INT3) tuzaklarına çarptıkça SIGTRAP üretir ve durur.
 * 3. Ana süreç (parent) PTRACE_GETREGS ile çocuğun RIP ve EFLAGS (RFLAGS) yazmaçlarını okur.
 * 4. RIP adresi nanomite_tablo.h içindeki bir girişle eşleşirse; ZF, SF ve OF bayraklarını
 *    kontrol ederek dallanmanın gerçekleşip gerçekleşmeyeceğine karar verir ve
 *    PTRACE_SETREGS ile çocuğun RIP yazmacını doğrudan yeni hedefe yönlendirir.
 *
 * Derleme:
 *   gcc -O2 -g -o nanomite_calistirici nanomite_calistirici.c
 */

#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/ptrace.h>
#include <sys/wait.h>
#include <sys/user.h>

#include "nanomite_tablo.h"

#define HATA_CIKIS(s) do { perror(s); exit(1); } while (0)

static int nanomite_bul(uint64_t rip_offset) {
    for (int i = 0; nm_tablosu[i].offset != 0; i++) {
        if (rip_offset == nm_tablosu[i].offset) {
            return i;
        }
    }
    return -1;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        fprintf(stderr, "Kullanim: %s <korumali_binary_yolu>\n", argv[0]);
        return 1;
    }

    struct user_regs_struct regs;
    pid_t                   pid;
    int                     status;
    char                    maps_yolu[256];

    if ((pid = fork()) < 0) {
        HATA_CIKIS("fork");
    }

    if (pid == 0) {
        /* Çocuk süreç: kendisini ana sürece izlettirir ve hedef binary'yi çalıştırır */
        if (ptrace(PTRACE_TRACEME, 0, 0, 0) < 0) {
            HATA_CIKIS("PTRACE_TRACEME");
        }
        execl(argv[1], argv[1], NULL);
        HATA_CIKIS("execl");
    }

    /* Ana süreç: çocuğun exec() sonrası ilk SIGTRAP'ta durmasını bekler */
    waitpid(pid, &status, 0);
    if (WIFEXITED(status)) return 0;

    printf("[*] Nanomite Izleyici Aktif — Hedef: %s (PID: %d)\n", argv[1], pid);

    /* PIE taban adresini /proc/<pid>/maps üzerinden (dosya offseti 00000000 olan ilk eşleme) tespit et */
    snprintf(maps_yolu, sizeof(maps_yolu), "/proc/%d/maps", pid);
    FILE *f = fopen(maps_yolu, "rt");
    if (!f) HATA_CIKIS("fopen /proc/pid/maps");

    uint64_t taban_adres = 0;
    char satir[1024];
    const char *dosya_adi = strrchr(argv[1], '/');
    dosya_adi = dosya_adi ? dosya_adi + 1 : argv[1];

    while (fgets(satir, sizeof(satir), f)) {
        if (strstr(satir, dosya_adi) && strstr(satir, " 00000000 ")) {
            uint64_t baslangic = 0, bitis = 0;
            if (sscanf(satir, "%lx-%lx", &baslangic, &bitis) == 2) {
                taban_adres = baslangic;
                break;
            }
        }
    }
    fclose(f);

    printf("[*] Tespit edilen PIE taban adresi : 0x%lx\n", (unsigned long)taban_adres);

    if (ptrace(PTRACE_CONT, pid, 0, 0) < 0) {
        HATA_CIKIS("PTRACE_CONT");
    }

    while (1) {
        waitpid(pid, &status, 0);
        if (WIFEXITED(status) || WIFSIGNALED(status)) {
            break;
        }

        if (WIFSTOPPED(status) && WSTOPSIG(status) == SIGTRAP) {
            if (ptrace(PTRACE_GETREGS, pid, 0, &regs) < 0) {
                HATA_CIKIS("PTRACE_GETREGS");
            }

            int idx = nanomite_bul(regs.rip - taban_adres);
            if (idx >= 0) {
                /* x86_64 EFLAGS bitlerini ayıkla */
                int zf = (regs.eflags >> 6)  & 0x01; /* Bit 6  : Zero Flag     */
                int sf = (regs.eflags >> 7)  & 0x01; /* Bit 7  : Sign Flag     */
                int of = (regs.eflags >> 11) & 0x01; /* Bit 11 : Overflow Flag */

                uint64_t t0 = nm_tablosu[idx].target0;
                uint64_t t1 = nm_tablosu[idx].target1;
                int      c  = nm_tablosu[idx].kosul_id;

                /* Intel x86_64 dallanma koşullarını (Jcc) emüle et */
                if (c == 0)      regs.rip = taban_adres + (zf == 0               ? t1 : t0); /* JNE */
                else if (c == 1) regs.rip = taban_adres + ((zf != 0 || sf != of) ? t1 : t0); /* JLE */
                else if (c == 2) regs.rip = taban_adres + t1;                                /* JMP */
                else if (c == 3) regs.rip = taban_adres + ((zf == 0 && sf == of) ? t1 : t0); /* JG  */
                else if (c == 4) regs.rip = taban_adres + (zf != 0               ? t1 : t0); /* JE  */

                if (ptrace(PTRACE_SETREGS, pid, 0, &regs) < 0) {
                    HATA_CIKIS("PTRACE_SETREGS");
                }
            }
            if (ptrace(PTRACE_CONT, pid, 0, 0) < 0) {
                HATA_CIKIS("PTRACE_CONT");
            }
        } else if (WIFSTOPPED(status)) {
            /* SIGTRAP dışındaki sinyalleri çocuk sürece olduğu gibi ilet */
            int sig = WSTOPSIG(status);
            if (ptrace(PTRACE_CONT, pid, 0, (void *)(uintptr_t)sig) < 0) {
                HATA_CIKIS("PTRACE_CONT");
            }
        }
    }

    printf("[*] Izlenen cocuk surec sonlandi.\n");
    return 0;
}
