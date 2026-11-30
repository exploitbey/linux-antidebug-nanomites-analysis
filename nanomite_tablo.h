/*
 * nanomite_tablo.h — Otomatik Üretilen Nanomite Dallanma Tablosu
 * Yazar: expo
 *
 * Not: "make" komutu çalıştırıldığında nanomite_uretici aracı bu dosyayı
 * kendi derleyicinizin ürettiği güncel offsetlerle otomatik olarak yeniden oluşturur.
 */

#ifndef NANOMITE_TABLO_H
#define NANOMITE_TABLO_H

struct nanomite_t {
    uint64_t    offset;   /* INT3 sonrası RIP offseti (orijinal_offset + 1) */
    uint64_t    target1;  /* Koşul DOĞRU ise atlanacak hedef offset         */
    uint64_t    target0;  /* Koşul YANLIŞ ise devam edilecek sonraki offset */
    int         kosul_id; /* 0=jne, 1=jle, 2=jmp, 3=jg, 4=je                */
    const char *bayrak;   /* Görsel takip için koşul adı                    */
};

struct nanomite_t nm_tablosu[] = {
    {0x1268, 0x1512, 0x126d, 0, "ne"},
    {0x1275, 0x12c6, 0x1276, 2, "mp"},
    {0x1289, 0x12c2, 0x128a, 1, "le"},
    {0x129d, 0x12c2, 0x129e, 3, "g"},
    {0x12cb, 0x1276, 0x12cc, 1, "le"},
    {0x1304, 0x1512, 0x1309, 0, "ne"},
    {0x1326, 0x1512, 0x132b, 1, "le"},
    {0x1339, 0x1512, 0x133e, 3, "g"},
    {0x135b, 0x1512, 0x1360, 1, "le"},
    {0x136e, 0x1512, 0x1373, 3, "g"},
    {0x1390, 0x1512, 0x1395, 1, "le"},
    {0x13a3, 0x1512, 0x13a8, 3, "g"},
    {0x1468, 0x1512, 0x146d, 0, "ne"},
    {0x149c, 0x1512, 0x149d, 0, "ne"},
    {0x14ba, 0x1512, 0x14bb, 0, "ne"},
    {0x14c9, 0x1512, 0x14ca, 0, "ne"},
    {0x14fb, 0x1512, 0x14fc, 0, "ne"},
    {0x1511, 0x1517, 0x1512, 2, "mp"},
    {0, 0, 0, 0, NULL}
};

#endif /* NANOMITE_TABLO_H */
