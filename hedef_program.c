/*
 * hedef_program.c — Nanomites ile Korunacak Özel ELF Bölümlü (.nanomited) Uygulama
 * Yazar: expo
 *
 * Kritik doğrulama fonksiyonu (__attribute__((section(".nanomited")))) ile
 * ayrı bir ELF bölümüne yerleştirilir. Derleme sonrası nanomite_uretici aracı
 * bu bölümdeki koşullu/koşulsuz tüm dallanma (jmp, je, jne, jle, jg) komutlarının
 * ilk baytını 0xCC (INT3) ile değiştirerek statik disassembler'ları (Ghidra/IDA)
 * işlevsiz bırakır.
 *
 * Geçerli Örnek Anahtar (13 karakter): 423842-ACE-12
 *   - Uzunluk: 13
 *   - k[0]=4, k[2]=3, k[3]=8 -> 4 + 30 + 8 = 42 (0x2a) veya
 *   - 426242-ACE-10 -> 4 + 6*10 + 2 = 66 (0x42), k[4]=4 == k[5]+2 (2+2),
 *     k[6]='-', k[10]='-', k[7]='A', k[8]='C', k[9]='E', k[1]=2 ('A'+2='C' -> k[7]+k[1]==k[9]: 'A'+4='E' -> k[1]=4)
 *     Tam Geçerli Anahtar: 446242-ACE-31
 *
 * Derleme:
 *   gcc -O0 -g -pie -fPIE -o hedef_program hedef_program.c
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#define NANOMITED __attribute__((section(".nanomited")))

NANOMITED int anahtar_dogrula(char *girilen) {
    char *k = strdup(girilen);
    if (!k) return 0;

    /* 13 karakterlik ürün anahtarı kontrolü (Örn: 446242-ACE-31) */
    if (strlen(k) == 13) {
        for (int i = 0; i < 13; i++) {
            if (k[i] >= '0' && k[i] <= '9') {
                k[i] -= '0';
            }
        }

        if (k[0] + (k[2] * 10) + k[3] == 0x42) {
            if (k[7] >= 'A' && k[7] <= 'Z') {
                if (k[8] >= 'A' && k[8] <= 'Z') {
                    if (k[9] >= 'A' && k[9] <= 'Z') {
                        if (((k[8] + k[11]) == (k[9] + k[12])) && (k[7] + k[1] == k[9])) {
                            if (k[10] == '-' && k[6] == '-') {
                                if (k[4] == k[5] + 2) {
                                    free(k);
                                    return 1;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    free(k);
    return 0;
}

int main(void) {
    char girdi[1024];

    puts("=== Nanomites Korumali Uygulama ===");
    printf("Lisans Anahtarini Girin: ");
    fflush(stdout);

    if (!fgets(girdi, sizeof(girdi), stdin)) {
        return 1;
    }
    girdi[strcspn(girdi, "\r\n")] = 0;

    if (anahtar_dogrula(girdi)) {
        puts("[+] Anahtar Dogrulandi! Uygulama baslatiliyor...");
    } else {
        puts("[-] Gecersiz Anahtar! Erisim reddedildi.");
    }
    return 0;
}
