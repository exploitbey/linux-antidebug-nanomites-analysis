import subprocess
import sys
from pathlib import Path

import nanomite_cozucu

REPO_KOKU = Path(__file__).resolve().parent.parent
SCRIPT = str(REPO_KOKU / "nanomite_cozucu.py")


def run_cli(args, cwd):
    return subprocess.run(
        [sys.executable, SCRIPT, *args],
        cwd=str(cwd),
        capture_output=True,
        text=True,
    )


def write_table(path, rows):
    satirlar = ["struct nanomite_t nm_tablosu[] = {"]
    for rip_off, target1, target0, kosul_id, bayrak in rows:
        satirlar.append(
            '    {0x%x, 0x%x, 0x%x, %d, "%s"},' % (rip_off, target1, target0, kosul_id, bayrak)
        )
    satirlar.append("    {0, 0, 0, 0, NULL}")
    satirlar.append("};")
    path.write_text("\n".join(satirlar) + "\n", encoding="utf-8")


def test_cli_without_arguments_shows_usage(tmp_path):
    sonuc = run_cli([], tmp_path)
    assert sonuc.returncode == 1
    assert "Kullanim:" in sonuc.stdout


def test_cli_falls_back_to_builtin_table_when_header_missing(tmp_path):
    girdi = tmp_path / "korumali.bin"
    orijinal = bytearray([0xCC] * 0x2000)
    girdi.write_bytes(orijinal)
    cikti = tmp_path / "temiz.bin"

    sonuc = run_cli([str(girdi), str(cikti)], tmp_path)

    assert sonuc.returncode == 0
    assert "(18 kayit)" in sonuc.stdout
    assert "Toplam 18 adet" in sonuc.stdout
    veri = cikti.read_bytes()
    assert len(veri) == len(orijinal)
    beklenen = bytearray(orijinal)
    for rip_off, target1, target0, kosul_id, bayrak in nanomite_cozucu.VARSAYILAN_TABLO:
        offset = rip_off - 1
        if target0 - offset <= 2:
            beklenen[offset] = nanomite_cozucu.SHORT_OPCODES[bayrak]
        else:
            beklenen[offset] = 0x0F
        beklenen[offset + 1] = 0xCC
    assert veri == bytes(beklenen)
    assert girdi.read_bytes() == bytes(orijinal)


def test_cli_uses_explicit_table_path(tmp_path):
    header = tmp_path / "ozel_tablo.h"
    write_table(
        header,
        [
            (0x51, 0x90, 0x52, 0, "e"),
            (0x91, 0xB0, 0x92, 2, "mp"),
            (0xB1, 0xC0, 0xB2, 1, "le"),
        ],
    )
    girdi = tmp_path / "korumali.bin"
    orijinal = bytearray([0x90] * 0x100)
    for offset, kalan in [(0x50, [0x05]), (0x90, [0x11, 0x22]), (0xB0, [0x38])]:
        orijinal[offset] = 0xCC
        orijinal[offset + 1:offset + 1 + len(kalan)] = bytes(kalan)
    girdi.write_bytes(orijinal)
    cikti = tmp_path / "temiz.bin"

    sonuc = run_cli([str(girdi), str(cikti), str(header)], tmp_path)

    assert sonuc.returncode == 0
    assert f"{header} (3 kayit)" in sonuc.stdout
    assert "Toplam 3 adet" in sonuc.stdout
    veri = cikti.read_bytes()
    beklenen = bytearray(orijinal)
    beklenen[0x50] = 0x74
    beklenen[0x90] = 0xEB
    beklenen[0xB0] = 0x7E
    assert veri == bytes(beklenen)


def test_cli_skips_entries_past_end_of_file(tmp_path):
    header = tmp_path / "kisa_tablo.h"
    write_table(
        header,
        [
            (0x21, 0x60, 0x22, 0, "ne"),
            (0x501, 0x600, 0x502, 0, "ne"),
            (0x801, 0x900, 0x802, 3, "g"),
        ],
    )
    girdi = tmp_path / "kucuk.bin"
    orijinal = bytearray([0xCC] * 0x100)
    girdi.write_bytes(orijinal)
    cikti = tmp_path / "temiz.bin"

    sonuc = run_cli([str(girdi), str(cikti), str(header)], tmp_path)

    assert sonuc.returncode == 0
    assert "Toplam 1 adet" in sonuc.stdout
    veri = cikti.read_bytes()
    assert len(veri) == 0x100
    assert veri[0x20] == 0x75
    assert veri[0x21:] == bytes(orijinal[0x21:])


def test_cli_missing_input_file_fails_without_creating_output(tmp_path):
    header = tmp_path / "tablo.h"
    write_table(header, [(0x21, 0x60, 0x22, 0, "ne")])
    cikti = tmp_path / "temiz.bin"

    sonuc = run_cli([str(tmp_path / "yok.bin"), str(cikti), str(header)], tmp_path)

    assert sonuc.returncode == 1
    assert "FileNotFoundError" in sonuc.stderr
    assert not cikti.exists()
