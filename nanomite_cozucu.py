#!/usr/bin/env python3
"""
nanomite_cozucu.py — Blue Team / Zararlı Yazılım Analisti Nanomite Deobfuscator Aracı
Yazar: expo

Nanomites ile korunmuş bir ELF ikili dosyasında (binary) Ghidra, IDA Pro ve objdump
gibi araçlar 0xCC (INT3) baytlarından sonraki artık baytları yanlış talimatlar
(junk instructions) olarak çözer.

Bu araç, izleyiciden çıkarılan nanomite_tablo.h dosyasını (veya varsayılan tabloyu)
okuyarak:
  1. Her bir 0xCC tuzağının gerçek dallanma tipini (JE, JNE, JLE, JG, JMP),
  2. Talimat uzunluğunu (2-byte short jump veya 6-byte near jump),
  3. Orijinal x86_64 makine kodu (opcode) baytlarını yeniden hesaplar ve
     binary dosyasını orijinal temiz kontrol akışına (CFG) geri döndürür.

Kullanım:
    python3 nanomite_cozucu.py <korumali_binary> <temiz_cikti_binary> [nanomite_tablo.h]
"""

import os
import re
import sys
import shutil

# Varsayılan tablo (nanomite_tablo.h bulunamazsa kullanılır)
VARSAYILAN_TABLO = [
    (0x1268, 0x1512, 0x126d, 0, "ne"),
    (0x1275, 0x12c6, 0x1276, 2, "mp"),
    (0x1289, 0x12c2, 0x128a, 1, "le"),
    (0x129d, 0x12c2, 0x129e, 3, "g"),
    (0x12cb, 0x1276, 0x12cc, 1, "le"),
    (0x1304, 0x1512, 0x1309, 0, "ne"),
    (0x1326, 0x1512, 0x132b, 1, "le"),
    (0x1339, 0x1512, 0x133e, 3, "g"),
    (0x135b, 0x1512, 0x1360, 1, "le"),
    (0x136e, 0x1512, 0x1373, 3, "g"),
    (0x1390, 0x1512, 0x1395, 1, "le"),
    (0x13a3, 0x1512, 0x13a8, 3, "g"),
    (0x1468, 0x1512, 0x146d, 0, "ne"),
    (0x149c, 0x1512, 0x149d, 0, "ne"),
    (0x14ba, 0x1512, 0x14bb, 0, "ne"),
    (0x14c9, 0x1512, 0x14ca, 0, "ne"),
    (0x14fb, 0x1512, 0x14fc, 0, "ne"),
    (0x1511, 0x1517, 0x1512, 2, "mp"),
]

# 2-byte Short Jump (rel8) ilk byte opcode tablosu
SHORT_OPCODES = {
    "ne": 0x75,  # JNE rel8
    "le": 0x7E,  # JLE rel8
    "mp": 0xEB,  # JMP rel8
    "g":  0x7F,  # JG  rel8
    "e":  0x74,  # JE  rel8
}

# 6-byte Near Jump (0F 8x rel32) ilk byte her zaman 0x0F'dir
NEAR_PREFIX = 0x0F


def tabloyu_yukle(baslik_dosyasi: str):
    if not os.path.exists(baslik_dosyasi):
        return VARSAYILAN_TABLO

    tablo = []
    desen = re.compile(r"\{\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(0x[0-9a-fA-F]+)\s*,\s*(-?\d+)\s*,\s*\"([a-z]+)\"\s*\}")
    with open(baslik_dosyasi, "r", encoding="utf-8") as f:
        for satir in f:
            eslesme = desen.search(satir)
            if eslesme:
                rip_off = int(eslesme.group(1), 16)
                t1      = int(eslesme.group(2), 16)
                t0      = int(eslesme.group(3), 16)
                cid     = int(eslesme.group(4))
                bayrak  = eslesme.group(5)
                tablo.append((rip_off, t1, t0, cid, bayrak))
    return tablo if tablo else VARSAYILAN_TABLO


def deobfuscate_binary(girdi_yolu: str, cikti_yolu: str, tablo_yolu: str = "nanomite_tablo.h") -> None:
    tablo = tabloyu_yukle(tablo_yolu)
    shutil.copyfile(girdi_yolu, cikti_yolu)

    with open(cikti_yolu, "r+b") as f:
        veri = bytearray(f.read())

        print(f"[*] Blue Team Nanomite Cozucu Baslatildi")
        print(f"[*] Girdi Dosyasi : {girdi_yolu}")
        print(f"[*] Cikti Dosyasi : {cikti_yolu}")
        print(f"[*] Tablo Kaynagi : {tablo_yolu} ({len(tablo)} kayit)\n")
        print(f"{'Adr (Offset)':<14} | {'Boyut':<6} | {'Komut':<8} | {'Hedef':<10} | {'Onarilan Ilk Byte'}")
        print("-" * 70)

        onarilan = 0
        for rip_off, target1, target0, kosul_id, bayrak in tablo:
            gercek_offset = rip_off - 1
            boyut = target0 - gercek_offset
            komut_adi = "j" + bayrak

            if boyut <= 2:
                orijinal_ilk_byte = SHORT_OPCODES[bayrak]
            else:
                orijinal_ilk_byte = NEAR_PREFIX

            if gercek_offset < len(veri):
                eski_byte = veri[gercek_offset]
                veri[gercek_offset] = orijinal_ilk_byte
                onarilan += 1
                print(f"0x{gercek_offset:08x}     | {boyut:<6} | {komut_adi:<8} | 0x{target1:08x} | "
                      f"0x{eski_byte:02X} -> 0x{orijinal_ilk_byte:02X}")

        f.seek(0)
        f.write(veri)

    print(f"\n[+] Toplam {onarilan} adet Nanomite (0xCC) tuzagi orijinal dallanma komutuna geri cevrildi!")
    print(f"[+] Temizlenmis dosyayi Ghidra / IDA Pro veya 'objdump -d {cikti_yolu}' ile inceleyebilirsiniz.")


if __name__ == "__main__":
    if len(sys.argv) < 3:
        print(f"Kullanim: {sys.argv[0]} <korumali_binary> <temiz_cikti_binary> [nanomite_tablo.h]")
        sys.exit(1)

    tablo_arg = sys.argv[3] if len(sys.argv) >= 4 else "nanomite_tablo.h"
    deobfuscate_binary(sys.argv[1], sys.argv[2], tablo_arg)
