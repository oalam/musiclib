"""Table des réglages de miss-tables, telle que `miss-tables-render --params` l'écrit.

Le moteur reste la seule source : noms, plages, défauts et choix viennent de sa
table (ARBITRAGES.md, slice 15.A). Rien n'est recopié ici.
"""

from __future__ import annotations

from pydantic import BaseModel, ConfigDict, Field


class UnknownParamError(Exception):
    """Réglage ou modèle de source absent de la table du moteur."""


class _Frozen(BaseModel):
    model_config = ConfigDict(frozen=True, populate_by_name=True)


class ParamInfo(_Frozen):
    """Un réglage : `values` nomme les valeurs 0, 1, 2... d'un réglage à choix."""

    name: str
    min: float
    max: float
    default: float = Field(alias="def")
    continuous: bool
    octaves: bool = False  # valeur en Hz, modulée en octaves
    values: list[str] = []

    @property
    def choices(self) -> int:
        """Nombre de valeurs d'un réglage à choix."""
        return len(self.values) if self.values else int(self.max - self.min) + 1


class CaseInfo(_Frozen):
    """Une case (0 à 1) dont un modèle de source se sert, sous son nom de patch."""

    index: int
    name: str
    default: float = Field(alias="def")
    steps: int = 0  # 0 : continue ; sinon nombre de crans
    shown_min: float = Field(default=0.0, alias="shownMin")
    shown_max: float = Field(default=1.0, alias="shownMax")


class SourceInfo(_Frozen):
    name: str
    machine: bool
    cases: list[CaseInfo]


class ParamTable(_Frozen):
    sample_rate: int = Field(alias="sampleRate")
    params: list[ParamInfo]
    sources: list[SourceInfo]
    cell_types: list[str] = Field(alias="cellTypes")
    operators: int

    def param(self, name: str) -> ParamInfo:
        for info in self.params:
            if info.name == name:
                return info
        raise UnknownParamError(f"réglage inconnu du moteur : {name}")

    def source(self, name: str) -> SourceInfo:
        for info in self.sources:
            if info.name == name:
                return info
        raise UnknownParamError(f"modèle de source inconnu du moteur : {name}")
