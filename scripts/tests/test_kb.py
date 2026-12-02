"""Tests de la base de connaissance Digitakt (scripts/kb.py) et de ses routes API.

Lancer (depuis scripts/) :
    python -m pytest tests/test_kb.py
    python -m pytest tests/test_kb.py::test_search_ignores_accents
"""
from __future__ import annotations

from pathlib import Path

import pytest
from fastapi.testclient import TestClient

import api
import kb

NOTE = """---
tags: [digitakt, kb]
page: 42
lot: 2
ordre: 7
theme: FILL et conditions
manuel: "§10.8.4, §12.6-12.9 (p49)"
statut: draft
---

# Trigs FILL

Chapeau de la note.

## Mode FILL

Maintenir [YES] + [PAGE] active le mode fill. Un trig conditionnel FILL ne
joue que pendant le fill.

## Conditions

```
## pas un titre dans un bloc de code
```
NOT FILL joue hors du fill. Voir aussi le pattern modèle (§17, §99.9).
"""

OUTLINE = {
    "10.8.4": kb.ManualRef(section="10.8.4", title="FILL MODE", page=49),
    "12.6": kb.ManualRef(section="12.6", title="COMPRESSOR", page=65),
    "12.9": kb.ManualRef(section="12.9", title="EXTERNAL", page=67),
    "17": kb.ManualRef(section="17", title="KEY COMBINATIONS", page=88),
}


@pytest.fixture
def vault(tmp_path: Path, monkeypatch: pytest.MonkeyPatch) -> Path:
    kb_dir = tmp_path / "digitakt" / "kb"
    kb_dir.mkdir(parents=True)
    (kb_dir / "fill.md").write_text(NOTE, encoding="utf-8")
    (tmp_path / "digitakt" / "doctrine.md").write_text(
        "# Doctrine\n\n## Mutes\n\nLe mute est le vrai sequenceur.\n", encoding="utf-8")
    # doctrine de live : groupe `doctrine` du sommaire, apres la doctrine generale
    (tmp_path / "digitakt" / "doctrine-dt2-solaris.md").write_text(
        "---\nstatus: en cours\n---\n\n# Live solaris\n\n## Structure du set\n\n"
        "Half-time puis DnB ; voir la doctrine §1 et le manuel §10.7.\n", encoding="utf-8")
    (tmp_path / "secret.md").write_text("# hors corpus\n", encoding="utf-8")
    monkeypatch.setattr(kb, "VAULT_ROOT", tmp_path)
    monkeypatch.setattr(kb, "KB_DIR", kb_dir)
    monkeypatch.setattr(kb, "DOCTRINE", tmp_path / "digitakt" / "doctrine.md")
    (kb_dir / "_index.md").write_text("# Hub\n\n## Lot 2 — Remplir les patterns\n", encoding="utf-8")
    monkeypatch.setattr(kb, "KB_INDEX", kb_dir / "_index.md")
    # sous-dossier theorie (7.M2) : son propre hub, ses propres lots (numeros en collision voulue)
    theorie = kb_dir / "theorie"
    theorie.mkdir()
    (theorie / "_index.md").write_text(
        "# KB théorie\n\n### Lot 2 — Socle rythmique\n\n### Lot 3 — Styles cœur\n", encoding="utf-8")
    (theorie / "kt-cellules.md").write_text(
        "---\nlot: 2\nordre: 1\ntheme: Cellules rythmiques\nstatut: à rédiger\n---\n\n"
        "# Cellules rythmiques\n\n## Tresillo\n\nLe tresillo `x..x..x.` ; voir [[../euclidien]].\n",
        encoding="utf-8")
    # guide mk-brain absent par defaut (fixture `guide` pour l'ecrire)
    monkeypatch.setattr(kb, "MK_BRAIN_GUIDE", tmp_path / "mk-brain" / "docs" / "GUIDE.md")
    monkeypatch.setattr(kb, "MANUAL_PDF", tmp_path / "refs" / "manuel.pdf")
    monkeypatch.setattr(kb, "manual_outline", lambda: OUTLINE)
    return tmp_path


def test_split_sections_by_headings():
    secs = kb.split_sections(NOTE, "digitakt/kb/fill.md")
    assert [s.heading for s in secs] == ["", "Mode FILL", "Conditions"]
    assert {s.title for s in secs} == {"Trigs FILL"}
    assert secs[1].anchor == "mode-fill"
    assert "pas un titre" in secs[2].body  # titre dans un bloc de code ignore
    assert "page: 42" not in secs[0].body


def test_search_requires_all_terms_and_ranks_heading(vault: Path):
    hits = kb.search("fill trig", kb.load_corpus())
    assert hits[0].heading == "Mode FILL"
    assert all(h.path == "digitakt/kb/fill.md" for h in hits)
    assert kb.search("fill sequenceur", kb.load_corpus()) == []


def test_search_ignores_accents(vault: Path):
    hits = kb.search("modele", kb.load_corpus())
    assert [h.heading for h in hits] == ["Conditions"]
    assert "modèle" in hits[0].snippet


def test_corpus_includes_doctrine(vault: Path):
    hits = kb.search("SÉQUENCEUR", kb.load_corpus())
    assert hits and hits[0].path == "digitakt/doctrine.md" and hits[0].anchor == "mutes"


def test_api_search_and_note(vault: Path):
    client = TestClient(api.create_app())
    res = client.get("/api/kb/search", params={"q": "fill"})
    assert res.status_code == 200 and res.json()[0]["path"] == "digitakt/kb/fill.md"
    note = client.get("/api/kb/note", params={"path": "digitakt/kb/fill.md"}).json()
    assert note["title"] == "Trigs FILL" and not note["markdown"].startswith("---")


def test_api_note_refuses_path_outside_corpus(vault: Path):
    client = TestClient(api.create_app())
    for path in ("secret.md", "../secret.md", "digitakt/kb/../../secret.md"):
        assert client.get("/api/kb/note", params={"path": path}).status_code == 404


def test_api_manual_outline(vault: Path):
    client = TestClient(api.create_app())
    res = client.get("/api/manual/outline")
    assert res.status_code == 200 and res.json()["12.6"] == {
        "section": "12.6", "title": "COMPRESSOR", "page": 65}


def test_parse_frontmatter():
    fm = kb.parse_frontmatter(NOTE)
    assert fm["manuel"] == "§10.8.4, §12.6-12.9 (p49)" and fm["lot"] == "2"
    assert kb.parse_frontmatter("# sans frontmatter\n") == {}


def test_manual_refs_resolves_ranges_and_skips_unknown():
    refs = kb.manual_refs("§10.8.4, §12.6-12.9 et §10.8.4 encore, §99.9", OUTLINE)
    assert [(r.section, r.page) for r in refs] == [("10.8.4", 49), ("12.6", 65), ("12.9", 67)]


def test_manual_refs_skips_doctrine_sections():
    text = "voir la doctrine §17 puis §10.8.4 ; cf. §17 et §10.8.4"
    assert [r.section for r in kb.manual_refs(text, OUTLINE)] == ["10.8.4", "17"]
    assert [r.section for r in kb.manual_refs("cf. §17 et §10.8.4", OUTLINE, in_doctrine=True)] == ["10.8.4"]


def test_read_note_includes_manual_refs(vault: Path):
    note = kb.read_note("digitakt/kb/fill.md")
    assert note is not None
    assert [r.section for r in note.manual] == ["10.8.4", "12.6", "12.9"]
    assert set(note.manual_index) == {"10.8.4", "12.6", "12.9", "17"}  # §17 cite dans le texte


def test_table_of_contents_groups_by_lot(vault: Path):
    toc = kb.table_of_contents()
    assert [(lot.group, lot.number, lot.name, lot.hub) for lot in toc] == [
        ("fiches", 2, "Remplir les patterns", "digitakt/kb/_index.md"),
        ("doctrine", 1, "Doctrine", ""),
        ("theorie", 2, "Socle rythmique", "digitakt/kb/theorie/_index.md"),
        ("theorie", 3, "Styles cœur", "digitakt/kb/theorie/_index.md")]
    assert toc[0].notes[0].model_dump() == {
        "path": "digitakt/kb/fill.md", "title": "FILL et conditions", "ordre": 7, "statut": "draft"}
    # doctrine generale d'abord, puis les doctrines de live, titre du `#` et `status`
    assert [(e.path, e.title, e.ordre, e.statut) for e in toc[1].notes] == [
        ("digitakt/doctrine.md", "Doctrine", 1, ""),
        ("digitakt/doctrine-dt2-solaris.md", "Live solaris", 2, "en cours")]
    assert toc[2].notes[0].path == "digitakt/kb/theorie/kt-cellules.md"
    assert toc[3].notes == []  # lot declare dans le hub, aucune note encore


def test_table_of_contents_keeps_lot_folders_in_their_group(vault: Path):
    """Une note rangee dans un dossier de lot (`tutos/4-sounddesign/`) reste
    dans le groupe `tutos`, avec le hub `tutos/_index.md`."""
    tutos = vault / "digitakt" / "kb" / "tutos"
    (tutos / "4-sounddesign").mkdir(parents=True)
    (tutos / "_index.md").write_text("# Tutos\n\n## Lot 4 — Sound design\n", encoding="utf-8")
    (tutos / "4-sounddesign" / "04-kick.md").write_text(
        "---\ntheme: Kick\nlot: 4\nordre: 3\nstatut: draft\n---\n# Kick\n", encoding="utf-8")
    lots = [lot for lot in kb.table_of_contents() if lot.group.startswith("tutos")]
    assert [(lot.group, lot.number, lot.name, lot.hub) for lot in lots] == [
        ("tutos", 4, "Sound design", "digitakt/kb/tutos/_index.md")]
    assert [e.path for e in lots[0].notes] == ["digitakt/kb/tutos/4-sounddesign/04-kick.md"]


def test_live_doctrine_in_corpus_and_doctrine_refs(vault: Path):
    hits = kb.search("half-time", kb.load_corpus())
    assert [h.path for h in hits] == ["digitakt/doctrine-dt2-solaris.md"]
    note = kb.read_note("digitakt/doctrine-dt2-solaris.md")
    assert note is not None and note.title == "Live solaris"
    # « doctrine §1 » vise la doctrine, « §10.7 » le manuel (meme regle que doctrine.md)
    assert list(note.manual_index) == []  # 10.7 absent de l'OUTLINE de test, 1 = doctrine


def test_theorie_notes_searchable_and_readable(vault: Path):
    hits = kb.search("tresillo", kb.load_corpus())
    assert [(h.path, h.heading) for h in hits] == [("digitakt/kb/theorie/kt-cellules.md", "Tresillo")]
    note = kb.read_note("digitakt/kb/theorie/kt-cellules.md")
    assert note is not None and note.title == "Cellules rythmiques"
    assert kb.read_note("digitakt/kb/theorie/_index.md") is not None  # hub lisible dans le front


def test_outline_from_pdf(tmp_path: Path):
    from pypdf import PdfWriter

    writer = PdfWriter()
    for _ in range(3):
        writer.add_blank_page(width=100, height=100)
    parent = writer.add_outline_item("10. THE SEQUENCER", 1)
    writer.add_outline_item("10.8.6 TEMPORARY SAVE", 2, parent=parent)
    writer.add_outline_item("Introduction", 0)
    pdf = tmp_path / "m.pdf"
    with pdf.open("wb") as fh:
        writer.write(fh)
    outline = kb.outline_from_pdf(pdf)
    assert {k: (r.title, r.page) for k, r in outline.items()} == {
        "10": ("THE SEQUENCER", 2), "10.8.6": ("TEMPORARY SAVE", 3)}


def test_api_toc_and_manual(vault: Path):
    client = TestClient(api.create_app())
    assert client.get("/api/kb/toc").json()[0]["notes"][0]["path"] == "digitakt/kb/fill.md"
    assert client.get("/api/manual").status_code == 404
    (vault / "refs").mkdir()
    (vault / "refs" / "manuel.pdf").write_bytes(b"%PDF-1.4 fake")
    res = client.get("/api/manual")
    assert res.status_code == 200 and res.headers["content-type"] == "application/pdf"


@pytest.fixture
def guide(vault: Path) -> Path:
    docs = vault / "mk-brain" / "docs"
    (docs / "img").mkdir(parents=True)
    (docs / "GUIDE.md").write_text(
        "---\nversion: 0.49.0\n---\n\n# Guide utilisateur — mk-brain\n\n"
        "## Pads MPC\n\nUn pad joue une track.\n\n![Jeu](img/04-mpc-jeu.png)\n",
        encoding="utf-8")
    (docs / "img" / "04-mpc-jeu.png").write_bytes(b"\x89PNG\r\n\x1a\n")
    (docs / "screens.py").write_text("print('code')\n", encoding="utf-8")
    return docs


def test_mk_brain_guide_in_toc_and_search(guide: Path):
    toc = kb.table_of_contents()
    assert (toc[-1].group, toc[-1].name, toc[-1].hub) == ("mk-brain", "Guide utilisateur", "")
    assert [(e.path, e.title, e.statut) for e in toc[-1].notes] == [
        ("mk-brain/docs/GUIDE.md", "Guide utilisateur — mk-brain", "v0.49.0")]
    hits = kb.search("pad track", kb.load_corpus())
    assert hits[0].path == "mk-brain/docs/GUIDE.md" and hits[0].anchor == "pads-mpc"
    assert kb.read_note("mk-brain/docs/GUIDE.md") is not None


def test_api_asset_serves_guide_images_only(guide: Path):
    client = TestClient(api.create_app())
    res = client.get("/api/kb/asset", params={"path": "mk-brain/docs/img/04-mpc-jeu.png"})
    assert res.status_code == 200 and res.headers["content-type"] == "image/png"
    for path in ("mk-brain/docs/screens.py", "mk-brain/docs/GUIDE.md", "secret.md",
                 "mk-brain/docs/img/../../../secret.md", "mk-brain/docs/img/absent.png"):
        assert client.get("/api/kb/asset", params={"path": path}).status_code == 404
