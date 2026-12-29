from __future__ import annotations

from pathlib import Path

import pytest

from mr_brain.patterns import (
    PatternsError,
    PatternTable,
    load_patterns,
    patterns_path,
    save_patterns,
    valid_name,
)


def test_path_sits_next_to_the_project() -> None:
    assert patterns_path(Path("projects/solaris.yaml")) == Path("projects/solaris.patterns.yaml")


def test_missing_file_is_an_empty_table(tmp_path: Path) -> None:
    table = load_patterns(tmp_path / "solaris.patterns.yaml")
    assert table.patterns == {} and table.patches("A12") == {} and table.names() == []


def test_round_trip_is_sorted_and_replayable(tmp_path: Path) -> None:
    path = tmp_path / "solaris.patterns.yaml"
    table = PatternTable(
        patterns={"B03": {14: "lead/corne"}, "A12": {14: "lead/corne", 13: "pad/brume"}}
    )
    save_patterns(path, table)
    first = path.read_text(encoding="utf-8")
    assert first == "A12:\n  13: pad/brume\n  14: lead/corne\nB03:\n  14: lead/corne\n"
    read = load_patterns(path)
    assert read.patches("A12") == {13: "pad/brume", 14: "lead/corne"}
    assert read.patches("B03") == {14: "lead/corne"}  # entrée partielle
    assert read.names() == ["lead/corne", "pad/brume"]
    save_patterns(path, read)
    assert path.read_text(encoding="utf-8") == first
    assert not (tmp_path / "solaris.patterns.yaml.tmp").exists()


def test_names_stay_inside_patches() -> None:
    assert valid_name("pad/brume") and valid_name("acid/diode-saw")
    for bad in ("", "/etc/passwd", "../x", "pad//brume", "pad/", "pad/brume.json", "a" * 97):
        assert not valid_name(bad)


@pytest.mark.parametrize(
    "text",
    [
        "I01: {13: pad/brume}\n",  # banque hors de A à H
        "A17: {13: pad/brume}\n",  # pattern hors de 01 à 16
        "A12: {17: pad/brume}\n",  # track hors de 1 à 16
        "A12: {13: ../secret}\n",  # nom qui sort de patches/
        "A12: [pad/brume]\n",  # pas une table par track
    ],
)
def test_invalid_file_is_refused(tmp_path: Path, text: str) -> None:
    path = tmp_path / "solaris.patterns.yaml"
    path.write_text(text, encoding="utf-8")
    with pytest.raises(PatternsError):
        load_patterns(path)
