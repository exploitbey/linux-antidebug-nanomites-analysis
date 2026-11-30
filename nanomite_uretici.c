/*
 * nanomite_uretici.c — ELF .nanomited Bölümü INT3 Yamalayıcı ve Tablo Üretici
 * Yazar: expo
 *
 * objdump -j .nanomited -d <hedef> çıktısındaki dallanma satırlarını okuyarak:
 *   1. Her dallanma talimatının (je, jne, jle, jg, jmp) adresini, boyutunu,
 *      koşul sağlandığında gidilecek hedef adresini (target1) ve koşul
 *      sağlanmadığında düşülecek bir sonraki talimat adresini (target0) hesaplar.
 *   2. İkili dosyadaki (binary) dallanma talimatının ilk baytını 0xCC (INT3)
 *      ile ezer (geri kalan baytlar disassembler'ları yanıltan junk code olur).
 *   3. Çalışma zamanı izleyicisinin (nanomite_calistirici) doğrudan #include
 *      edebileceği C başlık yapısı (struct nanomite_t nm_tablosu[]) üretir.
 *
 * Kullanım:
 *   cp hedef_program hedef_program_korumali
 *   objdump -j .nanomited -d hedef_program_korumali | grep -E "\sj(mp|e|ne|le|g)\s" > nanomites.lst
 *   ./nanomite_uretici nanomites.lst hedef_program_korumali > nanomite_tablo.h
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>

#define HATA_CIKIS(s) do { perror(s); exit(1); } while (0)

static const char *kosullar[] = {"ne", "le", "mp", "g", "e", NULL};

int main(int argc, char *argv[]) {
    if (argc < 3) {
        fprintf(stderr, "Kullanim: %s <nanomites.lst> <hedef_binary>\n", argv[0]);
        return 1;
    }

    FILE *fi = fopen(argv[1], "rt");
    int   f  = open(argv[2], O_WRONLY);

    if (fi == NULL || f < 0) {
        HATA_CIKIS("[-] Dosyalar acilamadi");
    }

    printf("#ifndef NANOMITE_TABLO_H\n");
    printf("#define NANOMITE_TABLO_H\n\n");
    printf("struct nanomite_t {\n");
    printf("    uint64_t    offset;\n");
    printf("    uint64_t    target1;\n");
    printf("    uint64_t    target0;\n");
    printf("    int         kosul_id;\n");
    printf("    const char *bayrak;\n");
    printf("};\n\n");
    printf("struct nanomite_t nm_tablosu[] = {\n");

    char satir[1024], fazlalik[1024], bayrak[16];
    while (fgets(satir, sizeof(satir), fi)) {
        unsigned long offset = 0, hedef = 0;

        char *iki_nokta = strchr(satir, ':');
        if (!iki_nokta) continue;
        *iki_nokta = 0;
        iki_nokta++;
        sscanf(satir, "%lx", &offset);

        char *j_konum = strchr(iki_nokta, 'j');
        if (!j_konum) continue;
        *j_konum = 0;

        while (*iki_nokta == ' ' || *iki_nokta == '\t') {
            iki_nokta++;
        }

        /* Talimatın kaç byte uzunluğunda olduğunu opcode sayısından hesapla */
        int boyut = 0;
        size_t len = strlen(iki_nokta);
        for (size_t i = 0; i < len; i++) {
            if (iki_nokta[i] != ' ' && iki_nokta[i] != '\t' &&
                (iki_nokta[i + 1] == ' ' || iki_nokta[i + 1] == '\t' || iki_nokta[i + 1] == '\0')) {
                boyut++;
            }
        }

        j_konum++;
        if (sscanf(j_konum, "%15s %lx %1023s", bayrak, &hedef, fazlalik) < 2) {
            continue;
        }

        int k_idx;
        for (k_idx = 0; kosullar[k_idx] != NULL; k_idx++) {
            if (!strcmp(kosullar[k_idx], bayrak)) break;
        }

        /*
         * x86_64 mimarisinde 1-byte'lık 0xCC (INT3) çalıştığında işlemci RIP
         * yazmacını 1 artırıp SIGTRAP üretir. Bu nedenle çalışma zamanında
         * yakalanacak RIP adresi (offset + 1) olacaktır.
         */
        printf("    {0x%lx, 0x%lx, 0x%lx, %d, \"%s\"},\n",
               offset + 1, hedef, offset + boyut,
               kosullar[k_idx] == NULL ? -1 : k_idx, bayrak);

        uint8_t int3_opcode = 0xCC;
        if (lseek(f, (off_t)offset, SEEK_SET) < 0) HATA_CIKIS("lseek");
        if (write(f, &int3_opcode, 1) != 1)        HATA_CIKIS("write");
    }

    printf("    {0, 0, 0, 0, NULL}\n};\n\n");
    printf("#endif /* NANOMITE_TABLO_H */\n");

    fclose(fi);
    close(f);
    return 0;
}
