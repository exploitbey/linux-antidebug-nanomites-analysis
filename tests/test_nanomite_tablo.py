from pathlib import Path

import pytest

import nanomite_cozucu

REPO_KOKU = Path(__file__).resolve().parent.parent


def test_missing_header_falls_back_to_builtin_table(tmp_path):
    tablo = nanomite_cozucu.tabloyu_yukle(str(tmp_path / "olmayan_tablo.h"))
    assert tablo == nanomite_cozucu.VARSAYILAN_TABLO


def test_empty_header_falls_back_to_builtin_table(tmp_path):
    bos = tmp_path / "bos.h"
    bos.write_text("", encoding="utf-8")
    assert nanomite_cozucu.tabloyu_yukle(str(bos)) == nanomite_cozucu.VARSAYILAN_TABLO


def test_header_without_matching_rows_falls_back_to_builtin_table(tmp_path):
    baslik = tmp_path / "yapisal.h"
    baslik.write_text(
        "struct nanomite_t {\n"
        "    uint64_t offset;\n"
        "    uint64_t target1;\n"
        "};\n"
        "struct nanomite_t nm_tablosu[] = {\n"
        "    {0, 0, 0, 0, NULL}\n"
        "};\n",
        encoding="utf-8",
    )
    assert nanomite_cozucu.tabloyu_yukle(str(baslik)) == nanomite_cozucu.VARSAYILAN_TABLO


def test_rows_are_parsed_in_file_order(tmp_path):
    baslik = tmp_path / "tablo.h"
    baslik.write_text(
        "#ifndef NANOMITE_TABLO_H\n"
        "#define NANOMITE_TABLO_H\n"
        "struct nanomite_t nm_tablosu[] = {\n"
        "    {0x101, 0x200, 0x102, 0, \"ne\"},\n"
        "    {0x145, 0x300, 0x14a, 1, \"le\"},\n"
        "    {0x189, 0x400, 0x18b, 2, \"mp\"},\n"
        "    {0x1C0, 0x500, 0x1C1, 3, \"g\"},\n"
        "    {0x1F4, 0x600, 0x1F5, 4, \"e\"},\n"
        "    {0, 0, 0, 0, NULL}\n"
        "};\n",
        encoding="utf-8",
    )

    tablo = nanomite_cozucu.tabloyu_yukle(str(baslik))

    assert tablo == [
        (0x101, 0x200, 0x102, 0, "ne"),
        (0x145, 0x300, 0x14A, 1, "le"),
        (0x189, 0x400, 0x18B, 2, "mp"),
        (0x1C0, 0x500, 0x1C1, 3, "g"),
        (0x1F4, 0x600, 0x1F5, 4, "e"),
    ]


def test_terminator_and_malformed_lines_are_ignored(tmp_path):
    baslik = tmp_path / "karisik.h"
    baslik.write_text(
        "struct nanomite_t nm_tablosu[] = {\n"
        "    {0x101, 0x200, 0x102, 0, \"ne\"},\n"
        "    {0x110, 0x200},\n"
        "    {0x120, 0x300, 0x121, 1, le},\n"
        "    bozuk satir\n"
        "    {0x140, 0x400, 0x141, 4, \"e\"},\n"
        "    {0, 0, 0, 0, NULL}\n"
        "};\n",
        encoding="utf-8",
    )

    tablo = nanomite_cozucu.tabloyu_yukle(str(baslik))

    assert tablo == [
        (0x101, 0x200, 0x102, 0, "ne"),
        (0x140, 0x400, 0x141, 4, "e"),
    ]


@pytest.mark.parametrize("kosul_id", [-1, 0, 4, 9])
def test_negative_and_large_condition_ids_survive(tmp_path, kosul_id):
    baslik = tmp_path / "kosul.h"
    baslik.write_text(
        "struct nanomite_t nm_tablosu[] = {\n"
        '    {0x2A04, 0x2B00, 0x2A0A, %d, "ne"},\n'
        "    {0, 0, 0, 0, NULL}\n"
        "};\n" % kosul_id,
        encoding="utf-8",
    )

    tablo = nanomite_cozucu.tabloyu_yukle(str(baslik))

    assert tablo == [(0x2A04, 0x2B00, 0x2A0A, kosul_id, "ne")]


def test_whitespace_and_uppercase_hex_variants_are_accepted(tmp_path):
    baslik = tmp_path / "bosluk.h"
    baslik.write_text(
        "struct nanomite_t nm_tablosu[] = {\n"
        "  {  0x12AB ,  0x2CDE ,  0x12B0 ,   -1 ,  \"mp\"  },\n"
        "  {0x1f00,0x2000,0x1f02,3,\"g\"},\n"
        "    {0, 0, 0, 0, NULL}\n"
        "};\n",
        encoding="utf-8",
    )

    tablo = nanomite_cozucu.tabloyu_yukle(str(baslik))

    assert tablo == [
        (0x12AB, 0x2CDE, 0x12B0, -1, "mp"),
        (0x1F00, 0x2000, 0x1F02, 3, "g"),
    ]


def test_checked_in_header_is_parseable():
    baslik = REPO_KOKU / "nanomite_tablo.h"
    assert baslik.exists()

    tablo = nanomite_cozucu.tabloyu_yukle(str(baslik))

    assert len(tablo) >= 10
    for rip_off, target1, target0, kosul_id, bayrak in tablo:
        assert rip_off > 0
        assert target0 >= rip_off
        assert kosul_id in (0, 1, 2, 3, 4)
        assert bayrak in nanomite_cozucu.SHORT_OPCODES
