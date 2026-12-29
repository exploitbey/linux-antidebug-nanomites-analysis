import pytest

import nanomite_cozucu


def write_header(path, rows):
    satirlar = ["struct nanomite_t nm_tablosu[] = {"]
    for rip_off, target1, target0, kosul_id, bayrak in rows:
        satirlar.append(
            '    {0x%x, 0x%x, 0x%x, %d, "%s"},' % (rip_off, target1, target0, kosul_id, bayrak)
        )
    satirlar.append("    {0, 0, 0, 0, NULL}")
    satirlar.append("};")
    path.write_text("\n".join(satirlar) + "\n", encoding="utf-8")


def make_protected_binary(path, traps, total_size=0x200):
    veri = bytearray([0x90] * total_size)
    for offset, kalan_bayt in traps:
        veri[offset] = 0xCC
        for i, b in enumerate(kalan_bayt, start=1):
            veri[offset + i] = b
    path.write_bytes(veri)
    return bytes(veri)


SHORT_CASES = [
    pytest.param("ne", 0x75, [0x0A], id="jne-rel8"),
    pytest.param("le", 0x7E, [0x38], id="jle-rel8"),
    pytest.param("g", 0x7F, [0x24], id="jg-rel8"),
    pytest.param("mp", 0xEB, [0x11], id="jmp-rel8"),
    pytest.param("e", 0x74, [0x05], id="je-rel8"),
]


@pytest.mark.parametrize("bayrak,opcode,kalan", SHORT_CASES)
def test_short_jump_opcode_is_restored(tmp_path, bayrak, opcode, kalan):
    offset = 0x100
    header = tmp_path / "tablo.h"
    write_header(header, [(offset + 1, 0x180, offset + 2, 0, bayrak)])
    girdi = tmp_path / "korumali.bin"
    orijinal = make_protected_binary(girdi, [(offset, kalan)])
    cikti = tmp_path / "temiz.bin"

    nanomite_cozucu.deobfuscate_binary(str(girdi), str(cikti), str(header))

    sonuc = cikti.read_bytes()
    assert sonuc[offset] == opcode
    assert sonuc[offset + 1:offset + 2] == bytes(kalan)


@pytest.mark.parametrize("bayrak,opcode,kalan", SHORT_CASES)
def test_input_binary_stays_untouched(tmp_path, bayrak, opcode, kalan):
    offset = 0x40
    header = tmp_path / "tablo.h"
    write_header(header, [(offset + 1, 0x90, offset + 2, 0, bayrak)])
    girdi = tmp_path / "korumali.bin"
    orijinal = make_protected_binary(girdi, [(offset, kalan)])
    cikti = tmp_path / "temiz.bin"

    nanomite_cozucu.deobfuscate_binary(str(girdi), str(cikti), str(header))

    assert girdi.read_bytes() == orijinal


def test_only_trap_first_byte_changes(tmp_path):
    traps = [(0x100, [0x0A]), (0x140, [0x50]), (0x1A0, [0x11])]
    header = tmp_path / "tablo.h"
    write_header(
        header,
        [
            (0x101, 0x180, 0x102, 0, "ne"),
            (0x141, 0x1C0, 0x142, 0, "mp"),
            (0x1A1, 0x1C0, 0x1A2, 0, "le"),
        ],
    )
    girdi = tmp_path / "korumali.bin"
    orijinal = make_protected_binary(girdi, traps)
    cikti = tmp_path / "temiz.bin"

    nanomite_cozucu.deobfuscate_binary(str(girdi), str(cikti), str(header))

    beklenen = bytearray(orijinal)
    beklenen[0x100] = 0x75
    beklenen[0x140] = 0xEB
    beklenen[0x1A0] = 0x7E
    assert cikti.read_bytes() == bytes(beklenen)


def test_summary_reports_restored_trap_count(tmp_path, capsys):
    header = tmp_path / "tablo.h"
    write_header(
        header,
        [
            (0x21, 0x60, 0x22, 0, "e"),
            (0x81, 0xA0, 0x82, 0, "g"),
        ],
    )
    girdi = tmp_path / "korumali.bin"
    make_protected_binary(girdi, [(0x20, [0x05]), (0x80, [0x24])])
    cikti = tmp_path / "temiz.bin"

    nanomite_cozucu.deobfuscate_binary(str(girdi), str(cikti), str(header))

    cikti_metni = capsys.readouterr().out
    assert "Toplam 2 adet" in cikti_metni
    assert "(2 kayit)" in cikti_metni
