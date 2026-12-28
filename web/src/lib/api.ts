// Types miroir des modeles Pydantic de scripts/api.py et analyzer/types.py.

export interface TrackSummary {
  slug: string
  artist: string
  title: string
  bpm: string
  key: string
  duration: string
  genre: string
  energy: string
  mood: string
  quality_score: string
  groove_cluster: string
  /** Date d'ajout ISO (AAAA-MM-JJ). */
  added: string
  /** Tags manuels de library.md, separes par des virgules. */
  tags: string
  /** Morceau de reference (bookmark, colonne `ref` de library.md). */
  ref: boolean
  has_audio: boolean
  has_stems: boolean
  has_bank: boolean
}

export interface Segment {
  start_s: number
  end_s: number
  duration_s: number
  rms_dbfs: number
  label: string
}

export interface CuePoint {
  time_s: number
  type: string
  confidence: number
  label: string | null
}

/** Gamme candidate (7.H), `scale` = nom KB SCALE de la DT2. */
export interface ScaleMatch {
  root: number
  root_name: string
  scale: string
  label: string
  notes: string[]
  score: number
}

export interface ScaleResult extends ScaleMatch {
  margin: number
  uncertain: boolean
  candidates: ScaleMatch[]
}

/** Accord d'une mesure ; `label` = « N » sans contenu tonal. */
export interface BarChord {
  bar: number
  start_s: number
  end_s: number
  label: string
  root: number | null
  quality: string | null
  confidence: number
}

export interface SectionProgression { label: string; start_s: number; end_s: number; chords: string[] }

export interface Harmony {
  analyzed_at: string
  source: string
  scale: ScaleResult
  chords: BarChord[]
  progression: SectionProgression[]
}

export interface TrackDetail extends TrackSummary {
  tempo_bpm: number | null
  time_signature: string | null
  bar_times: number[]
  segments: Segment[]
  cues: CuePoint[]
  fields: Record<string, string>
  /** Absent tant que harmony.py n'a pas tourne sur le morceau. */
  harmony: Harmony | null
  /** Reglage DT2 de la gamme, ex. « KB SCALE = DORIAN, ROOT NOTE = F » (§8.5.2). */
  keyboard_setup: string | null
}

export interface Trig { step: number; velocity: number; note: number | null }

export interface BankTrack {
  index: number
  role: string
  source: string
  active: boolean
  level: number
  trigs: Trig[]
}

export interface Pattern {
  slot: number
  label: string
  start_s: number
  end_s: number
  bars: number
  steps: number
  repeats: number
  tracks: BankTrack[]
}

/** Section deduite des tracks (7.B2), jouee par un slot ; plusieurs sections peuvent partager un slot. */
export interface Section {
  index: number
  label: string
  bar: number
  bars: number
  start_s: number
  end_s: number
  pattern_slot: number
  active: number[]
}

export interface Phrase { start_s: number; bar: number; pattern_slot: number; active: number[] }

export interface Bank {
  slug: string
  artist: string
  title: string
  bpm: number
  time_signature: string
  steps_per_bar: number
  from_stems: boolean
  phrase_bars: number
  bar_times_s: number[]
  patterns: Pattern[]
  /** Absent des banks generees avant 7.B2. */
  sections?: Section[]
  /** Ordre de jeu des slots, ex. [1, 2, 1, 3]. */
  chain?: number[]
  mutes: Phrase[]
  generated_at: string
}

/** Section de la base de connaissance qui contient tous les termes (Phase 7.D). */
export interface KbHit {
  path: string
  title: string
  heading: string
  anchor: string
  snippet: string
  score: number
}

/** Paragraphe du manuel PDF et sa page (7.F). */
export interface ManualRef { section: string; title: string; page: number }

export interface KbNote {
  path: string
  title: string
  markdown: string
  /** References du frontmatter `manuel`. */
  manual: ManualRef[]
  /** Tous les § resolus de la note (frontmatter + texte), par numero. */
  manual_index: Record<string, ManualRef>
}

export interface KbEntry { path: string; title: string; ordre: number; statut: string }
/** Lot du sommaire ; `group` = `fiches` (racine de digitakt/kb) ou sous-dossier (`theorie`), `hub` = son _index.md. */
export interface KbLot { number: number; name: string; notes: KbEntry[]; group: string; hub: string }

/** Candidat d'acquisition (7.I), miroir de grab.CandidateInfo. */
export interface Candidate {
  source: string
  url: string
  title: string
  uploader: string
  duration_s: number
  codec: string
  abr: number
  /** Debit pondere par codec, ou LOSSLESS. */
  quality: string
  match: number
  score: number
}

export interface GrabRequest {
  url: string
  analyze_quality: boolean
  stems: boolean
  bank: boolean
  folder?: string | null
}

export type JobStatus = 'queued' | 'running' | 'done' | 'error' | 'skipped'
export interface JobStep { name: string; label: string; status: JobStatus; detail: string }

/** Job d'acquisition + analyse, suivi par polling (jobs.Job). */
export interface Job {
  id: string
  request: GrabRequest
  status: JobStatus
  steps: JobStep[]
  slug: string | null
  created: boolean | null
  error: string
  created_at: string
  finished_at: string | null
}

/** Generateur acid (Phase 9, scripts/analyzer/acid.py et acid_midi.py). */
export type AcidLayer = 'notes' | 'velocity' | 'gate' | 'octave'
export type AcidDirection = 'forward' | 'backward' | 'pendulum'
export interface AcidParams {
  type: number; density: number; accent: number; gate: number
  root: number; scale: string; transpose: number
  octave_low: number; octave_high: number; base_note: number
  steps: number; offset: number; direction: AcidDirection; swing: number; tie_mode: boolean
  /** arp : notes = arpege des accords de `progression` (degres de la gamme), un accord tous les `chord_steps` pas. */
  mode: 'algo' | 'arp'; progression: number[]; chord_steps: 8 | 16; arp: 'up' | 'down' | 'updown' | 'random'
}
/** Un pas : accent 0-2, gate 0 court / 1 normal / 2 long, octave -1..+2. */
export interface AcidStep { on: boolean; degree: number; accent: number; gate: number; octave: number }
export interface AcidSequence { seed: number; params: AcidParams; steps: AcidStep[] }
export interface AcidScale { name: string; label: string; intervals: number[] }
export interface AcidProgression { name: string; degrees: number[] }
export interface AcidGenerateRequest { params: AcidParams; seed?: number | null; previous?: AcidSequence | null; locks?: AcidLayer[] }
export interface AcidPlayRequest {
  sequence: AcidSequence; target: 'dt2' | 'mac'; port: string; channel: number; bpm: number; slide_cc: number | null
  /** Arret apres N mesures (1-8), null = boucle. */
  bars: number | null
}
export interface AcidPlayerState {
  id: string; target: 'dt2' | 'mac'; port: string; channel: number; bpm: number; seed: number; bars: number | null
  status: 'idle' | 'waiting' | 'playing' | 'stopped' | 'done' | 'error'
  step: number; cycles: number; pending: boolean; detail: string; warning: string
}

/** Envoi d'une track a la DT2 (7.E, scripts/dt2_midi.py). */
export interface Dt2Ports { inputs: string[]; outputs: string[]; default: string | null; error: string | null }
export interface Dt2SendRequest { slug: string; slot: number; track: number; port: string; channel: number; octave: number }
export type Dt2SendStatus = 'waiting' | 'sending' | 'done' | 'cancelled' | 'error'
export interface Dt2SendState {
  id: string
  request: Dt2SendRequest
  role: string
  steps: number
  trigs: number
  status: Dt2SendStatus
  step: number
  detail: string
  warning: string
  created_at: string
  finished_at: string | null
}

/** Bibliotheque de samples DT2 (7.J2, 7.J4, 7.J5, scripts/samples.py). */
export type SampleStatus = 'pending' | 'keep' | 'drop'
export interface SampleEntry {
  source: string
  family: string           // genre (tag) ou SAMPLE (7.J8)
  code: string
  sub: string              // sous-categorie, '' = racine du code
  folder: string           // dossier final (case) : DRUMS/BD/HARD ; '' = non classe
  pack: string
  name: string
  duration: number | null
  rank: number
  status: SampleStatus
  selected: boolean
  flags: string[] | null
  bpm: number | null       // tempo mesure (boucle sans tempo dans le nom)
  bpm_est: boolean         // librosa seul, non confirme par la duree
  tags: string[]           // ceux du fichier et de son kit
  stars: number | null
  auto_tags: string[]      // inferes des dossiers (7.J6)
  note?: string | null     // classe de hauteur en dieses (7.J7)
  note_hz?: number | null  // fondamentale mesuree
  note_src?: 'nom' | 'mesure' | 'incertaine' | null
  overflow: boolean        // reserve hors plafond, vue par kit (7.J5)
}
/** Fichier hors des cases : non classe ou en corbeille. */
export interface LooseSample {
  source: string
  pack: string
  tags: string[]
  stars: number | null
  auto_tags: string[]
}
/** Barre de recherche (7.J6) : ET entre facettes, OU dans une facette. */
export interface RebuildStatus {
  status: 'idle' | 'running' | 'done' | 'error'
  started_at: string | null
  finished_at: string | null
  error: string
  candidates: number
  selected: number
  reserve: number
  unclassified: number
}

/** Tranche de tempo (borne basse, « <90 » pour la premiere) et fichiers (7.K). */
export interface FacetBpm { band: string; count: number }

export interface SampleFilter {
  q?: string
  tags?: string[]
  kits?: string[]
  section?: 'rhythm' | 'melodic'
  codes?: string[]
  kind?: 'oneshot' | 'loop'
  minStars?: number
  notes?: string[]         // classes de hauteur en dieses (7.J7)
  bpms?: string[]          // tranches de tempo (7.K, vue de droite)
}
/** Tag propose par la barre : groupe genre / instrument / mot (inferes) ou manuel. */
export interface FacetTag { tag: string; group: string; count: number }
/** Part de la roue chromatique (7.J7). */
export interface FacetNote { note: string; count: number }
/** Kit = prefixe de chemin (pack / sous-dossier), bilan pour les pads (7.J5). */
export interface SampleKit {
  kit: string
  pack: string
  label: string
  candidates: number
  selected: number
  keep: number
  reserve: number
  unclassified: number
  trashed: number
  trashed_kit: boolean
}
export interface SampleKits { kits: SampleKit[]; tags: Record<string, string[]> }
/** Bilan de l'export vers <MEDIA>/Live/samples (7.J3). */
export interface SampleExportReport {
  dest: string
  dry_run: boolean
  files: number
  bytes: number
  copied: string[]
  unchanged: number
  removed: string[]
  missing: string[]
  conflicts: string[]
}
/** Lives DT2 (7.L, analyzer/lives.py) : selection de la lib rangee par banque. */
export interface LiveItem {
  source: string
  code: string
  branch: string
  name: string
  /** banque du live, ou 0-KIT (kit par defaut) ; un sample peut etre dans plusieurs banques,
   *  un item par banque (7.L6) : nom, accordage et track propres a la banque */
  bank: string
  /** track 1-16 dans le kit (0-KIT seulement) */
  track: number | null
  ram: number | null
  /** note de la source (dieses), relevee a l'accordage */
  note: string | null
  /** demi-tons de varispeed appliques a l'export (accordage de la banque) */
  shift: number
  /** sample d'origine d'un rendu du sound design (8.L1) */
  parent: string | null
  /** preset du rumble genere pour la banque (8.L2) */
  rumble: string | null
}
export interface Live {
  name: string
  pack: string
  banks: string[]
  keys: Record<string, string>
  tempos: Record<string, number>
  /** presets de rumble par banque (8.L2) : un rumble par kick et par preset, au tempo de la banque */
  rumbles: Record<string, string[]>
  items: LiveItem[]
}
/** Bilan de la generation des rumbles d'une banque (8.L2, sounddesign.rumble_bank), noms DT2 par sort. */
export interface BankRumbleReport {
  bank: string
  bpm: number | null
  presets: string[]
  kicks: number
  dry_run: boolean
  rendered: string[]
  reused: string[]
  added: string[]
  unchanged: string[]
  replaced: string[]
  skipped: string[]
}
/** Export d'un live : les rumbles des banques a presets sont (re)generes d'abord, un bilan par banque. */
export interface LiveExportReport extends SampleExportReport { rumbles: BankRumbleReport[] }
/** Un dossier par banque (a plat) ; `branches` : fichiers par branche, filtre local du panneau. */
export interface LiveFolder { path: string; files: number; ram: number; over_cap: boolean; branches: Record<string, number> }
export interface LiveSummary { live: Live; folders: LiveFolder[]; ram: number; ram_limit: number; unknown_ram: number }
/** Case = dossier final du +Drive (7.J8) : DRUMS/BD/HARD, LOOPS/BR, FX/RISE, VX. */
export interface SampleCell {
  folder: string
  branch: string
  code: string
  sub: string
  quota: number | null
  candidates: number
  selected: number
  keep: number
  drop: number
  to_listen: number
  flagged: number
  reserve: number          // hors plafond
}

// --- Sound design (Phase 8) : miroir de analyzer/sounddesign.py -----------

export interface ParamSpec {
  name: string
  label: string
  min: number
  max: number
  default: number
  unit: string
  scale: 'lin' | 'log'
  step: number | null
  help: string
  /** Libelles des valeurs 0..n-1 : selecteur (type de filtre), pas potard. */
  choices: string[] | null
  /** Affiche seulement si un selecteur du device a l'une de ces valeurs (potards WS du Saturator). */
  active_when?: Record<string, number[]> | null
}
export interface DeviceSpec {
  type: string; label: string; help: string; params: ParamSpec[]
  /** Device pedalboard : ses potards acceptent une valeur de fin (8.G). */
  automatable: boolean
}
export interface SdDevice {
  type: string; params: Record<string, number>; bypass: boolean
  /** Automation (8.G) : valeur atteinte en fin de rendu, depuis `params`. */
  params_end?: Record<string, number>
}
export interface SdChain {
  name: string; mute: boolean; gain_db: number; devices: SdDevice[]
  /** Layering (8.J) : couche lue (0 = source, omis), decalage d'attaque, gain de fin (automation). */
  layer?: number
  offset_ms?: number
  gain_db_end?: number
}
export interface SdPreset {
  id: string
  treatment: string
  label: string
  description: string
  settings: Record<string, number>
  chains: SdChain[]
  master: SdDevice[]
  output_peak_db: number | null
}
export interface TreatmentSpec {
  id: string
  label: string
  summary: string
  source_hint: string
  settings: ParamSpec[]
  notebook: string
  code: string
  /** Sous-dossier fixe (riser : RISE) ; "" = herite de la source. */
  sub: string
  /** Sample requis seulement si settings[source_param] == source_sample ; "" = toujours. */
  source_param: string
  source_sample: number
  /** Automation sur la duree du rendu, ou d'une tranche a l'autre (variations, 8.I). */
  automation: 'time' | 'slices'
}
export interface RenderRecord {
  file: string
  source: string
  preset: SdPreset
  sr: number
  seconds: number
  created_at: string
  /** Nom DT2 (8.E) ; vide pour un rendu anterieur, a re-rendre avant de le verser. */
  name: string
  /** Sous-dossier herite de la source (DRUMS/RM/<sub>), "" = racine du code. */
  sub: string
  /** Cle du manifeste si verse dans le pack Samples/SoundDesign (8.D). */
  versed: string | null
  /** Dossier de rangement une fois verse (DRUMS/RM/CLEAN, FX/RISE). */
  folder: string
  /** Code DT2 du rendu ("" : rendu anterieur a 8.I, celui du traitement). */
  code: string
  /** Nombre de tranches GRID (variations, 8.I) ; 0 = un seul son. */
  slices: number
  /** Couches 1.. du rendu (8.J), absentes sans layering. */
  layers?: string[]
  /** Preset du rumble genere pour une banque de live (8.L2) ; "" = rendu a la main. */
  rumble: string
}

/** Nom DT2 propose et dossier de rangement d'un rendu (8.E). */
export interface SdTarget {
  name: string
  sub: string
  folder: string
}

/** URL du manuel PDF ouvert a une page (visionneuse du navigateur). */
export const manualUrl = (page = 1) => `/api/manual#page=${page}`
export const grilleUrl = '/api/kb/grille'

async function json<T>(res: Response): Promise<T> {
  if (!res.ok) {
    const body = await res.json().catch(() => ({}))
    // 422 de validation FastAPI : liste d'erreurs {loc, msg}
    const detail = Array.isArray(body.detail) ? body.detail.map((d: { msg: string }) => d.msg).join(' ; ') : body.detail
    throw new Error(detail ?? `${res.status} ${res.statusText}`)
  }
  return res.json() as Promise<T>
}

const enc = encodeURIComponent

/** Parametres de la barre de recherche, prefixes de `&` (vide sans filtre). */
function fq(f: SampleFilter = {}): string {
  const q = new URLSearchParams()
  if (f.q) q.set('q', f.q)
  for (const t of f.tags ?? []) q.append('tags', t)
  for (const k of f.kits ?? []) q.append('kits', k)
  for (const c of f.codes ?? []) q.append('codes', c)
  for (const n of f.notes ?? []) q.append('notes', n)
  for (const b of f.bpms ?? []) q.append('bpms', b)
  if (f.section) q.set('section', f.section)
  if (f.kind) q.set('kind', f.kind)
  if (f.minStars) q.set('min_stars', String(f.minStars))
  const s = q.toString()
  return s ? `&${s}` : ''
}

function samplePost(action: string, body: object): Promise<SampleCell[]> {
  return fetch(`/api/samples/${action}`, { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) })
    .then(r => json<SampleCell[]>(r))
}

function livePost(path: string, body: object): Promise<LiveSummary> {
  return fetch(`/api/lives${path}`, { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(body) })
    .then(r => json<LiveSummary>(r))
}

export const api = {
  tracks: () => fetch('/api/tracks').then(r => json<TrackSummary[]>(r)),
  track: (slug: string) => fetch(`/api/tracks/${enc(slug)}`).then(r => json<TrackDetail>(r)),
  bank: (slug: string) => fetch(`/api/tracks/${enc(slug)}/bank`).then(r => json<Bank>(r)),
  generateBank: (slug: string) =>
    fetch(`/api/tracks/${enc(slug)}/bank`, { method: 'POST' }).then(r => json<Bank>(r)),
  audioUrl: (slug: string) => `/api/tracks/${enc(slug)}/audio`,
  setRef: (slug: string, ref: boolean) =>
    fetch(`/api/tracks/${enc(slug)}/ref`, { method: 'PUT', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ ref }) })
      .then(r => json<TrackSummary>(r)),
  kbSearch: (q: string) => fetch(`/api/kb/search?q=${enc(q)}`).then(r => json<KbHit[]>(r)),
  kbNote: (path: string) => fetch(`/api/kb/note?path=${enc(path)}`).then(r => json<KbNote>(r)),
  kbToc: () => fetch('/api/kb/toc').then(r => json<KbLot[]>(r)),
  grabSearch: (query: string) =>
    fetch('/api/grab/search', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ query }) })
      .then(r => json<Candidate[]>(r)),
  grab: (req: GrabRequest) =>
    fetch('/api/grab', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(req) })
      .then(r => json<Job>(r)),
  job: (id: string) => fetch(`/api/jobs/${enc(id)}`).then(r => json<Job>(r)),
  dt2Ports: () => fetch('/api/dt2/ports').then(r => json<Dt2Ports>(r)),
  dt2Send: (req: Dt2SendRequest) =>
    fetch('/api/dt2/send', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(req) })
      .then(r => json<Dt2SendState>(r)),
  dt2SendStatus: () => fetch('/api/dt2/send').then(r => json<Dt2SendState | null>(r)),
  dt2SendCancel: () => fetch('/api/dt2/send', { method: 'DELETE' }).then(r => json<Dt2SendState | null>(r)),
  acidScales: () => fetch('/api/acid/scales').then(r => json<AcidScale[]>(r)),
  acidProgressions: () => fetch('/api/acid/progressions').then(r => json<AcidProgression[]>(r)),
  acidGenerate: (req: AcidGenerateRequest) =>
    fetch('/api/acid/generate', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(req) })
      .then(r => json<AcidSequence>(r)),
  acidPlay: (req: AcidPlayRequest) =>
    fetch('/api/acid/play', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(req) })
      .then(r => json<AcidPlayerState>(r)),
  acidState: () => fetch('/api/acid/play').then(r => json<AcidPlayerState | null>(r)),
  acidStop: () => fetch('/api/acid/play', { method: 'DELETE' }).then(r => json<AcidPlayerState | null>(r)),
  acidPanic: () => fetch('/api/acid/panic', { method: 'POST' }).then(r => json<AcidPlayerState | null>(r)),
  sampleCells: (f: SampleFilter = {}, kit = '') =>
    fetch(`/api/samples?${kit ? `kit=${enc(kit)}` : ''}${fq(f)}`).then(r => json<SampleCell[]>(r)),
  sampleCell: (folder: string, kit = '', overflow = false, f: SampleFilter = {}) =>
    fetch(`/api/samples/cell?folder=${enc(folder)}${kit ? `&kit=${enc(kit)}` : ''}${overflow ? '&overflow=true' : ''}${fq(f)}`).then(r => json<SampleEntry[]>(r)),
  sampleLoose: (which: 'unclassified' | 'trash', kit = '', f: SampleFilter = {}) =>
    fetch(`/api/samples/loose?which=${which}${kit ? `&kit=${enc(kit)}` : ''}${fq(f)}`).then(r => json<LooseSample[]>(r)),
  sampleKitTree: (kit: string, f: SampleFilter = {}) =>
    fetch(`/api/samples/kit/tree?kit=${enc(kit)}${fq(f)}`).then(r => json<{ entries: SampleEntry[]; unclassified: LooseSample[] }>(r)),
  /** Vue par type (7.K) : fichiers du filtre par case, reduits a un kit si donne. */
  sampleTree: (f: SampleFilter, kit = '') =>
    fetch(`/api/samples/tree?kit=${enc(kit)}${fq(f)}`).then(r => json<SampleEntry[]>(r)),
  sampleKits: (f: SampleFilter = {}) => fetch(`/api/samples/kits?${fq(f)}`).then(r => json<SampleKits>(r)),
  sampleFacets: () => fetch('/api/samples/facets').then(r => json<FacetTag[]>(r)),
  sampleBpms: (f: SampleFilter = {}, kit = '') =>
    fetch(`/api/samples/bpms?kit=${enc(kit)}${fq(f)}`).then(r => json<FacetBpm[]>(r)),
  sampleNotes: (f: SampleFilter = {}, kit = '') =>
    fetch(`/api/samples/notes?kit=${enc(kit)}${fq(f)}`).then(r => json<FacetNote[]>(r)),
  sampleKitTrash: (kit: string) => samplePost('kit/trash', { kit }),
  sampleKitRestore: (kit: string) => samplePost('kit/restore', { kit }),
  sampleKitTags: (kit: string, add: string[], remove: string[] = []) => samplePost('kit/tags', { kit, add, remove }),
  sampleTags: () => fetch('/api/samples/tags').then(r => json<string[]>(r)),
  // actions par lot : toutes renvoient la grille complete (sans filtre)
  sampleStatus: (sources: string[], status: SampleStatus) => samplePost('status', { sources, status }),
  sampleMove: (sources: string[], code: string, sub: string) => samplePost('move', { sources, code, sub }),
  sampleFolders: () => fetch('/api/samples/folders').then(r => json<string[]>(r)),
  /** Reanalyse de la bibliotheque de samples (7.K) : lancement puis suivi. */
  sampleRebuild: () => fetch('/api/samples/rebuild', { method: 'POST' }).then(r => json<RebuildStatus>(r)),
  sampleRebuildStatus: () => fetch('/api/samples/rebuild').then(r => json<RebuildStatus>(r)),
  /** Cree un sous-dossier manuel d'un code (7.K) ; renvoie les dossiers cibles. */
  sampleFolderAdd: (code: string, sub: string) =>
    fetch('/api/samples/folders', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ code, sub }) })
      .then(r => json<string[]>(r)),
  sampleStars: (sources: string[], stars: number | null) => samplePost('stars', { sources, stars }),
  sampleTagsEdit: (sources: string[], add: string[], remove: string[] = []) => samplePost('tags', { sources, add, remove }),
  sampleTrash: (sources: string[]) => samplePost('trash', { sources }),
  sampleRestore: (sources: string[]) => samplePost('restore', { sources }),
  sampleExport: (dryRun: boolean) =>
    fetch('/api/samples/export', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ dry_run: dryRun }) })
      .then(r => json<SampleExportReport>(r)),
  lives: () => fetch('/api/lives').then(r => json<string[]>(r)),
  live: (name: string) => fetch(`/api/lives/${enc(name)}`).then(r => json<LiveSummary>(r)),
  liveCreate: (name: string, banks: string[], pack: string) => livePost('', { name, banks, pack }),
  liveBanks: (name: string, banks: string[]) =>
    fetch(`/api/lives/${enc(name)}/banks`, { method: 'PUT', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ banks }) })
      .then(r => json<LiveSummary>(r)),
  liveAdd: (name: string, sources: string[], bank: string) => livePost(`/${enc(name)}/add`, { sources, bank }),
  /** `bank` null : retire du live entier. */
  liveRemove: (name: string, sources: string[], bank: string | null) => livePost(`/${enc(name)}/remove`, { sources, bank }),
  /** track d'un sample du kit (1-16), echangee si prise */
  liveTrack: (name: string, source: string, track: number) => livePost(`/${enc(name)}/track`, { source, track }),
  /** Tonalite d'une banque, texte libre ; vide : retiree. */
  liveKey: (name: string, bank: string, key: string) => livePost(`/${enc(name)}/key`, { bank, key }),
  /** Tempo d'une banque (30 a 300 BPM) ; null : retire. */
  liveTempo: (name: string, bank: string, bpm: number | null) => livePost(`/${enc(name)}/tempo`, { bank, bpm }),
  /** Accorde les one-shots tonals (BD, RM, BS, PD, ST) de chaque banque sur sa tonalite ; reset : hauteur d'origine. */
  liveTune: (name: string, reset = false) => livePost(`/${enc(name)}/tune`, { reset }),
  liveRumbles: (name: string, bank: string, presets: string[]) =>
    fetch(`/api/lives/${enc(name)}/rumbles`, { method: 'PUT', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ bank, presets }) })
      .then(r => json<LiveSummary>(r)),
  liveRumblesRun: (name: string, bank: string, dryRun = false) =>
    fetch(`/api/lives/${enc(name)}/rumbles`, { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ bank, dry_run: dryRun }) })
      .then(r => json<BankRumbleReport>(r)),
  liveRename: (name: string, source: string, newName: string, bank: string) =>
    livePost(`/${enc(name)}/rename`, { source, name: newName, bank }),
  liveExport: (name: string, dryRun: boolean) =>
    fetch(`/api/lives/${enc(name)}/export`, { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ dry_run: dryRun }) })
      .then(r => json<LiveExportReport>(r)),
  sampleAudioUrl: (source: string) => `/api/samples/audio?source=${enc(source)}`,
  /** Sample du live tel qu'exporte (transpose par l'accordage de sa banque) ; shift : cle de cache du navigateur. */
  liveAudioUrl: (name: string, source: string, bank: string, shift: number) =>
    `/api/lives/${enc(name)}/audio?source=${enc(source)}&bank=${enc(bank)}&shift=${shift}`,
  manualOutline: () => fetch('/api/manual/outline').then(r => json<Record<string, ManualRef>>(r)),
  sdTreatments: () => fetch('/api/sounddesign/treatments').then(r => json<TreatmentSpec[]>(r)),
  sdDevices: () => fetch('/api/sounddesign/devices').then(r => json<DeviceSpec[]>(r)),
  sdPresets: (treatment: string) => fetch(`/api/sounddesign/presets/${enc(treatment)}`).then(r => json<SdPreset[]>(r)),
  sdSavePreset: (p: SdPreset) =>
    fetch(`/api/sounddesign/presets/${enc(p.treatment)}/${enc(p.id)}`, { method: 'PUT', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify(p) })
      .then(r => json<SdPreset>(r)),
  /** Retire un preset du vault (pas le dernier du traitement : 409). */
  sdDeletePreset: (treatment: string, id: string) =>
    fetch(`/api/sounddesign/presets/${enc(treatment)}/${enc(id)}`, { method: 'DELETE' })
      .then(r => { if (!r.ok) return json(r) }),
  /** Boucle rendue en WAV, sans ecriture disque ; source "" = sans sample (bruit genere). */
  sdPreview: async (preset: SdPreset, source: string, layers: string[], signal?: AbortSignal): Promise<ArrayBuffer> => {
    const r = await fetch('/api/sounddesign/preview', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ preset, source, layers }), signal })
    if (!r.ok) await json(r)   // leve avec le detail de l'API
    return r.arrayBuffer()
  },
  /** `folder` : dossier de rangement choisi (vide : propose). */
  sdRender: (preset: SdPreset, source: string, layers: string[], name?: string, folder = '') =>
    fetch('/api/sounddesign/render', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ preset, source, layers, name: name || null, folder }) })
      .then(r => json<RenderRecord>(r)),
  sdTarget: (treatment: string, source: string, bpm?: number, slices?: number, folder = '') =>
    fetch(`/api/sounddesign/target?treatment=${enc(treatment)}${source ? `&source=${enc(source)}` : ''}${bpm ? `&bpm=${bpm}` : ''}${slices ? `&slices=${slices}` : ''}${folder ? `&folder=${enc(folder)}` : ''}`)
      .then(r => json<SdTarget>(r)),
  sdRenders: (treatment: string) => fetch(`/api/sounddesign/renders?treatment=${enc(treatment)}`).then(r => json<RenderRecord[]>(r)),
  sdRenderAudioUrl: (file: string) => `/api/sounddesign/renders/audio?file=${enc(file)}`,
  /** Copie le rendu dans le pack Samples/SoundDesign ; reanalyse a lancer ensuite. */
  sdVerse: (file: string) =>
    fetch('/api/sounddesign/verse', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ file }) })
      .then(r => json<RenderRecord>(r)),
  sdNotebook: (treatment: string) =>
    fetch(`/api/sounddesign/notebook/${enc(treatment)}`).then(r => json<{ path: string; markdown: string }>(r)),
}

/** Minuscules sans accents (meme regle que kb.normalize). */
export function normalize(s: string): string {
  return s.normalize('NFKD').replace(/\p{M}/gu, '').toLowerCase()
}

/** Ancre de titre (meme regle que kb.slugify). */
export function slugify(s: string): string {
  return normalize(s).replace(/[^a-z0-9]+/g, '-').replace(/^-+|-+$/g, '')
}

/** 0:00 */
export function mmss(s: number): string {
  const t = Math.max(0, Math.floor(s))
  return `${Math.floor(t / 60)}:${String(t % 60).padStart(2, '0')}`
}

/** Accord en cours a t (recherche dichotomique), null hors grille. */
export function chordAt(chords: BarChord[], t: number): BarChord | null {
  let lo = 0
  let hi = chords.length - 1
  while (lo <= hi) {
    const mid = (lo + hi) >> 1
    if (chords[mid].end_s <= t) lo = mid + 1
    else if (chords[mid].start_s > t) hi = mid - 1
    else return chords[mid]
  }
  return null
}

/** Couleurs de segments, alignees sur visualize.py (SPEC Phase 5). */
export const SEGMENT_COLORS: Record<string, string> = {
  intro: '#b0b0b0',
  build: '#f59e0b',
  peak: '#ef4444',
  main: '#3b82f6',
  breakdown: '#8b5cf6',
  outro: '#555555',
}
