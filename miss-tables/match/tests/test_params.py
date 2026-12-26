from __future__ import annotations

import pytest

from miss_match.params import ParamTable, UnknownParamError


def test_lecture_de_la_table(table: ParamTable) -> None:
    ratio = table.param("op1.ratio")
    assert (ratio.min, ratio.max, ratio.default, ratio.continuous) == (0.25, 32.0, 1.0, True)
    assert table.param("filter1.cutoff").octaves
    assert table.sample_rate == 48000 and table.operators == 4


def test_nombre_de_choix(table: ParamTable) -> None:
    assert table.param("op1.table").choices == 3  # les noms comptent, pas la plage de la banque
    assert table.param("filter.routing").choices == 2


def test_cases_d_une_source(table: ParamTable) -> None:
    drum = table.source("FM DRUM")
    assert drum.machine and drum.cases[0].steps == 7
    assert drum.cases[1].shown_max == 127


def test_nom_inconnu(table: ParamTable) -> None:
    with pytest.raises(UnknownParamError):
        table.param("op9.ratio")
    with pytest.raises(UnknownParamError):
        table.source("ABSENT")
