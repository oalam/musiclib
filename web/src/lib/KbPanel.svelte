<script lang="ts">
  import { tick } from 'svelte'
  import { createMarked, replaceWikilinks } from './markdown'
  import VideoOverlay from './VideoOverlay.svelte'
  import { parseYoutube, type YoutubeRef } from './youtube'
  import { api, grilleUrl, manualUrl, normalize, type KbHit, type KbLot, type KbNote } from './api'

  // page : vue Knowledge du panneau lateral, toujours ouverte ; sinon overlay
  // contextuel (aide de la facade DT2)
  let { page = false }: { page?: boolean } = $props()
  let open = $state(false)
  // sommaire par lot, fiche, ou manuel PDF (7.F)
  let view = $state<'toc' | 'note' | 'manual' | 'grille'>('toc')
  let toc = $state<KbLot[]>([])
  let manualPage = $state(1)
  let q = $state('')
  let hits = $state<KbHit[]>([])
  let note = $state<KbNote | null>(null)
  let error = $state('')
  let input: HTMLInputElement | undefined = $state()
  let body: HTMLDivElement | undefined = $state()
  let timer: ReturnType<typeof setTimeout> | undefined
  // lecteur YouTube en overlay ; `n` distingue deux clics sur le même lien
  let video = $state<(YoutubeRef & { n: number }) | null>(null)

  // notes locales du vault (lib/markdown.ts) ; wikilinks Obsidian rendus en lien ou en texte
  const marked = createMarked()
  const DOCTRINE = 'digitakt/doctrine.md'
  const known = $derived(new Set([DOCTRINE, ...toc.flatMap(l => [l.hub, ...l.notes.map(n => n.path)])].filter(Boolean)))

  // groupes du sommaire (7.M2), un onglet chacun (7.M3) : fiches machine, doctrine, théorie, tutos, guide mr-brain
  type Group = 'fiches' | 'doctrine' | 'theorie' | 'tutos' | 'mr-brain'
  const TABS: { key: Group; label: string }[] = [
    { key: 'fiches', label: 'Fiches machine' },
    { key: 'doctrine', label: 'Doctrine' },
    { key: 'theorie', label: 'Théorie' },
    { key: 'tutos', label: 'Tutos' },
    { key: 'mr-brain', label: 'mr-brain' },
  ]
  const GROUP_LABELS: Record<string, string> = { fiches: 'Fiches machine', doctrine: 'Doctrine', theorie: 'Théorie (notes de KT)', tutos: 'Tutos (sessions vidéo)', 'mr-brain': 'mr-brain' }
  const GROUP_HINTS: Record<string, string> = {
    fiches: "Le geste sur la machine, dans l'ordre de préparation d'un set.",
    doctrine: 'Les règles arbitrées : grille des 16 tracks, banks, mutes, grave, tonalité ; puis une doctrine par live.',
    theorie: 'Le pourquoi et le vocabulaire, style par style ; les fiches donnent le geste.',
    tutos: 'Des sessions vidéo complètes décortiquées : chaque trick avec sa track, ses pas et le chapitre.',
    'mr-brain': 'Guide utilisateur de la Maschine MK2 qui joue la DT2 : branchements, pads, encodeurs, écrans.',
  }
  let tab = $state<Group>('fiches')
  /** Onglet d'une note du corpus, d'après son chemin. */
  function groupOf(path: string): Group {
    if (path.startsWith('digitakt/doctrine')) return 'doctrine'
    if (path.startsWith('digitakt/kb/theorie/')) return 'theorie'
    if (path.startsWith('digitakt/kb/tutos/')) return 'tutos'
    if (path.startsWith('mr-brain/')) return 'mr-brain'
    return 'fiches'
  }
  const groups = $derived.by(() => {
    const out: { key: string; hub: string; lots: KbLot[] }[] = []
    for (const lot of toc) {
      const g = out.find(x => x.key === lot.group)
      if (g) g.lots.push(lot)
      else out.push({ key: lot.group, hub: lot.hub, lots: [lot] })
    }
    return out
  })

  /** Cible d'un wikilink Obsidian -> chemin du corpus, ou null.
   *  `[[../euclidien]]` et `[[theorie/_index]]` se résolvent depuis le dossier de la
   *  note ouverte ; `[[polymetrie]]` (chemin court Obsidian) par le nom de fichier. */
  function resolveWikilink(target: string): string | null {
    const clean = target.split('#')[0].replace(/\.md$/, '')
    const base = clean.split('/').pop() ?? ''
    if (!base) return null
    if (base === 'doctrine') return DOCTRINE
    if (clean.includes('/')) {
      const dir = (note?.path ?? 'digitakt/kb/_').split('/').slice(0, -1)
      for (const seg of clean.split('/')) {
        if (seg === '..') dir.pop()
        else if (seg && seg !== '.') dir.push(seg)
      }
      const path = dir.join('/') + '.md'
      if (known.has(path)) return path
    }
    return [...known].find(p => p.endsWith('/' + base + '.md')) ?? null
  }

  /** Wikilink Obsidian -> lien interne vers la fiche si elle est dans le corpus, texte sinon. */
  function wikilink(target: string, alias: string): string {
    const path = resolveWikilink(target)
    const label = alias || (target.split('#')[0].split('/').pop() ?? target)
    return path ? `[${label}](#kb:${path})` : label
  }
  /** Chemin relatif d'une note (`img/x.png`, `../SPEC.md`) -> chemin depuis la racine du vault. */
  function fromNote(rel: string): string {
    const dir = (note?.path ?? '').split('/').slice(0, -1)
    for (const seg of rel.split('/')) {
      if (seg === '..') dir.pop()
      else if (seg && seg !== '.') dir.push(seg)
    }
    return dir.join('/')
  }
  /** Liens markdown relatifs : images servies par /api/kb/asset (captures du guide
   *  mr-brain), notes du corpus en lien interne, autres `.md` en texte (sinon le
   *  clic remplacerait l'app). */
  function relativeLinks(md: string): string {
    const relative = (href: string) => !/^([a-z]+:|\/|#)/i.test(href)
    return md
      .replace(/!\[([^\]]*)\]\(([^)\s]+)\)/g, (all, alt: string, href: string) =>
        relative(href) ? `![${alt}](/api/kb/asset?path=${encodeURIComponent(fromNote(href))})` : all)
      .replace(/(?<!!)\[([^\]]*)\]\(([^)\s]+?\.md)(#[^)\s]*)?\)/g, (all, label: string, href: string, hash?: string) => {
        if (!relative(href)) return all
        const path = fromNote(href)
        return known.has(path) ? `[${label}](#kb:${path}${hash ?? ''})` : label
      })
  }
  const html = $derived(note
    ? marked.parse(relativeLinks(replaceWikilinks(note.markdown, wikilink)), { async: false })
    : '')

  // les § cites dans le texte deviennent des liens vers la page du manuel
  $effect(() => {
    void html
    const index = note?.manual_index ?? {}
    const inDoctrine = groupOf(note?.path ?? '') === 'doctrine'
    if (!body) return
    const walker = document.createTreeWalker(body, NodeFilter.SHOW_TEXT, {
      acceptNode: n => (n.parentElement?.closest('a, code, pre, button') ? NodeFilter.FILTER_REJECT
        : /§\d/.test(n.nodeValue ?? '') ? NodeFilter.FILTER_ACCEPT : NodeFilter.FILTER_SKIP),
    })
    const nodes: Text[] = []
    while (walker.nextNode()) nodes.push(walker.currentNode as Text)
    for (const node of nodes) {
      const frag = document.createDocumentFragment()
      let last = 0
      const text = node.nodeValue ?? ''
      // « [[../doctrine]] §1 » : le mot doctrine est dans le lien qui precede
      const before = node.previousSibling?.textContent ?? ''
      for (const m of text.matchAll(/§(\d+(?:\.\d+)*)/g)) {
        // meme regle que kb.is_doctrine_ref : « doctrine §3 » vise la doctrine
        const doctrine = (inDoctrine && !m[1].includes('.'))
          || /doctrine\]*\s*\(?\s*$/i.test((before + text.slice(0, m.index)).slice(-30))
        const ref = doctrine ? null : index[m[1]]
        if (!doctrine && !ref) continue
        frag.append(text.slice(last, m.index))
        const a = document.createElement('a')
        if (ref) {
          a.href = manualUrl(ref.page)
          a.className = 'man'
          a.dataset.page = String(ref.page)
          a.title = `Manuel : ${ref.title} · p${ref.page}`
        } else {
          a.href = `#kb:${DOCTRINE}#${m[1]}-`
          a.title = `Doctrine, section ${m[1]}`
        }
        a.textContent = m[0]
        frag.append(a)
        last = m.index + m[0].length
      }
      if (last === 0) continue
      frag.append(text.slice(last))
      node.replaceWith(frag)
    }
  })

  /** Clics dans la fiche : § -> manuel, wikilink -> autre fiche, lien YouTube -> lecteur en overlay. */
  function onNoteClick(e: MouseEvent) {
    const a = (e.target as HTMLElement).closest('a')
    if (!a) return
    if (a.classList.contains('man')) {
      e.preventDefault()
      openManual(Number(a.dataset.page))
    } else if (a.getAttribute('href')?.startsWith('#kb:')) {
      e.preventDefault()
      const [path, section] = a.getAttribute('href')!.slice(4).split('#')
      openPath(path, section)
    } else if (!(e.metaKey || e.ctrlKey || e.shiftKey || e.altKey || e.button !== 0)) {
      // clic simple : lecteur en overlay ; avec un modificateur, le lien garde son nouvel onglet
      const yt = parseYoutube(a.getAttribute('href') ?? '')
      if (!yt) return
      e.preventDefault()
      video = { ...yt, n: (video?.n ?? 0) + 1 }
    }
  }

  /** Ouvre une fiche ; `section` = debut d'ancre (ex. « 3- » pour « ## 3. Conseils »). */
  export async function openPath(path: string, section?: string) {
    open = true
    try {
      if (note?.path !== path) note = await api.kbNote(path)
      view = 'note'
      tab = groupOf(path)   // « ← Sommaire » revient sur l'onglet de la note
      error = ''
      await tick()
      const target = section ? body?.querySelector(`[id^="${CSS.escape(section)}"]`) : null
      if (target) target.scrollIntoView({ block: 'start' })
      else body?.scrollTo({ top: 0 })
    } catch (e) {
      error = e instanceof Error ? e.message : String(e)
    }
  }

  export function openManual(page = 1) {
    open = true
    manualPage = page
    view = 'manual'
  }

  async function loadToc() {
    if (toc.length) return
    try { toc = await api.kbToc() } catch (e) { error = e instanceof Error ? e.message : String(e) }
  }

  // « / » est gere par App (bascule sur la vue Knowledge)
  function onkey(e: KeyboardEvent) {
    if (!page && e.key === 'Escape' && open && e.target === input) open = false
  }

  export async function show() {
    open = true
    loadToc()
    await tick()
    input?.focus()
    input?.select()
  }

  $effect(() => {
    if (page && !open) { open = true; loadToc() }
  })

  function onInput() {
    clearTimeout(timer)
    timer = setTimeout(async () => {
      if (!q.trim()) { hits = []; return }
      try {
        hits = await api.kbSearch(q)
        error = ''
      } catch (e) {
        error = e instanceof Error ? e.message : String(e)
      }
    }, 150)
  }

  async function openHit(h: KbHit) {
    try {
      if (note?.path !== h.path) note = await api.kbNote(h.path)
      view = 'note'
      tab = groupOf(h.path)
      error = ''
      await tick()
      const target = h.anchor ? body?.querySelector(`#${CSS.escape(h.anchor)}`) : null
      if (target) target.scrollIntoView({ block: 'start' })
      else body?.scrollTo({ top: 0 })
    } catch (e) {
      error = e instanceof Error ? e.message : String(e)
    }
  }

  /** Decoupe l'extrait en morceaux surlignes (sans tenir compte des accents). */
  function highlight(text: string): { t: string; on: boolean }[] {
    const terms = normalize(q).split(/\s+/).filter(Boolean)
    const norm = normalize(text)
    const on = new Array(text.length).fill(false)
    for (const term of terms) {
      for (let i = norm.indexOf(term); i >= 0; i = norm.indexOf(term, i + 1)) {
        for (let k = i; k < i + term.length; k++) on[k] = true
      }
    }
    const parts: { t: string; on: boolean }[] = []
    for (let i = 0; i < text.length; i++) {
      const last = parts[parts.length - 1]
      if (last && last.on === on[i]) last.t += text[i]
      else parts.push({ t: text[i], on: on[i] })
    }
    return parts
  }
</script>

<svelte:window onkeydown={onkey} />

{#if open}
  <svelte:element this={page ? 'section' : 'aside'} class="kb" class:page class:wide={view === 'manual' || view === 'grille'} aria-label="Base de connaissance">
    <header>
      <input bind:this={input} bind:value={q} oninput={onInput} type="search"
        placeholder="Chercher dans la KB et la doctrine…" aria-label="Recherche" />
      <button class="small" class:on={view === 'toc'} onclick={() => { view = 'toc'; loadToc() }}>Sommaire</button>
      <button class="small" class:on={view === 'manual'} onclick={() => openManual(view === 'manual' ? manualPage : 1)}>Manuel</button>
      <button class="small" class:on={view === 'grille'} onclick={() => (view = 'grille')} title="Grille des 16 tracks (doctrine §1)">Grille</button>
      {#if !page}<button class="small" onclick={() => (open = false)} title="Fermer (Échap)">×</button>{/if}
    </header>
    {#if error}<p class="err">{error}</p>{/if}
    {#if q.trim()}
      <ul class="hits">
        {#each hits as h (h.path + h.anchor)}
          <li>
            <button class="hit" class:cur={note?.path === h.path} onclick={() => openHit(h)}>
              <span class="where small muted">{h.title}{h.heading ? ' › ' + h.heading : ''}</span>
              <span class="snip small">{#each highlight(h.snippet) as p}{#if p.on}<mark>{p.t}</mark>{:else}{p.t}{/if}{/each}</span>
            </button>
          </li>
        {:else}
          <li class="muted small none">Aucun résultat.</li>
        {/each}
      </ul>
    {/if}

    {#if view === 'toc'}
      <div class="toc">
        <nav class="tabs" aria-label="Groupes du sommaire">
          {#each TABS as t (t.key)}
            <button class="small" class:on={tab === t.key} onclick={() => (tab = t.key)}>{t.label}</button>
          {/each}
        </nav>
        <p class="muted small">Touche <kbd>/</kbd> pour chercher dans les fiches, la doctrine, la théorie et le guide mr-brain.</p>
        {#each groups.filter(g => g.key === tab) as g (g.key)}
          {#if g.hub}
            <h2 class="grp">
              <button class="hub" onclick={() => openPath(g.hub)} title="Ouvrir le hub du groupe">{GROUP_LABELS[g.key] ?? g.key}</button>
            </h2>
          {/if}
          {#if GROUP_HINTS[g.key]}<p class="muted small hint">{GROUP_HINTS[g.key]}</p>{/if}
          {#each g.lots as lot (lot.number)}
            {#if g.key !== 'doctrine'}<h3>Lot {lot.number} · {lot.name}</h3>{/if}
            <ul>
              {#each lot.notes as n (n.path)}
                <li>
                  <button class="hit row" class:cur={note?.path === n.path} onclick={() => openPath(n.path)}>
                    <span class="mono muted">{n.ordre}</span> <span>{n.title}</span>
                    {#if n.statut}<span class="st small" class:draft={n.statut !== 'vérifié'}>{n.statut}</span>{/if}
                  </button>
                </li>
              {:else}
                <li class="muted small none">Aucune note encore : voir le hub du groupe.</li>
              {/each}
            </ul>
          {/each}
        {:else}
          <p class="muted small none">Aucune note dans ce groupe.</p>
        {/each}
      </div>
    {:else if view === 'note' && note}
      <div class="note" bind:this={body} onclick={onNoteClick} role="presentation">
        <p class="path mono small muted">
          <button class="back small" onclick={() => (view = 'toc')}>← Sommaire</button> {note.path}
        </p>
        {#if note.manual.length}
          <div class="refs" aria-label="Pages du manuel">
            <span class="small muted">Manuel</span>
            {#each note.manual as r (r.section)}
              <button class="ref small" title={r.title} onclick={() => openManual(r.page)}>
                <span class="mono">§{r.section}</span> {r.title.toLowerCase()} <span class="mono muted">p{r.page}</span>
              </button>
            {/each}
          </div>
        {/if}
        <!-- eslint-disable-next-line svelte/no-at-html-tags : notes locales, HTML brut echappe -->
        {@html html}
      </div>
    {:else if view === 'manual'}
      <div class="manual">
        <div class="mbar small">
          {#if note}<button class="small" onclick={() => (view = 'note')}>← {note.title}</button>{/if}
          <span class="muted">Manuel Digitakt II (OS 1.17) · page {manualPage}</span>
          <a class="small" href={manualUrl(manualPage)} target="_blank" rel="noopener">Nouvel onglet ↗</a>
        </div>
        {#key manualPage}
          <iframe title="Manuel Digitakt II" src={manualUrl(manualPage)}></iframe>
        {/key}
      </div>
    {:else if view === 'grille'}
      <div class="manual">
        <div class="mbar small">
          {#if note}<button class="small" onclick={() => (view = 'note')}>← {note.title}</button>{/if}
          <span class="muted">Grille des 16 tracks · doctrine §1, §4 · séquenceur 16 pas</span>
          <a class="small" href={grilleUrl} target="_blank" rel="noopener">Nouvel onglet ↗</a>
        </div>
        <iframe class="grille" title="Grille des 16 tracks" src={grilleUrl}></iframe>
      </div>
    {/if}
  </svelte:element>
  {#if video}<VideoOverlay {video} onclose={() => (video = null)} />{/if}
{/if}

<style>
  .kb {
    position: fixed; top: 0; right: 0; bottom: 0; z-index: 20; width: min(440px, 100vw);
    display: flex; flex-direction: column; background: var(--panel);
    border-left: 1px solid var(--border); box-shadow: -8px 0 24px rgb(0 0 0 / 0.15);
  }
  .kb.wide { width: min(960px, 100vw); }
  .kb.page { position: static; z-index: auto; width: auto; height: 100%; border-left: 0; box-shadow: none; }
  .kb.page > :not(iframe, .manual) { width: 100%; max-width: 920px; margin: 0 auto; }
  .kb.page header { max-width: none; }
  header { display: flex; gap: 6px; padding: 10px; border-bottom: 1px solid var(--border); }
  header input { flex: 1; min-width: 0; }
  .hits { list-style: none; margin: 0; padding: 0; max-height: 38%; overflow-y: auto; border-bottom: 1px solid var(--border); }
  .hit { display: flex; flex-direction: column; gap: 2px; width: 100%; text-align: left; border: 0; border-radius: 0; padding: 6px 10px; background: none; }
  .hit:hover, .hit.cur { background: var(--bg); }
  .snip { line-height: 1.35; }
  mark { background: color-mix(in srgb, var(--accent) 30%, transparent); color: inherit; }
  .none { padding: 8px 10px; }
  .note { flex: 1; overflow-y: auto; padding: 4px 14px 24px; font-size: 13px; line-height: 1.5; }
  .note :global(h1) { font-size: 17px; }
  .note :global(h2) { font-size: 15px; scroll-margin-top: 8px; }
  .note :global(h3) { font-size: 13px; scroll-margin-top: 8px; }
  .note :global(table) { border-collapse: collapse; font-size: 12px; }
  .note :global(td), .note :global(th) { border: 1px solid var(--border); padding: 2px 6px; }
  .note :global(pre) { overflow-x: auto; font-size: 12px; }
  .note :global(img) { max-width: 100%; height: auto; display: block; margin: 6px 0; }
  .toc { flex: 1; overflow-y: auto; padding: 4px 4px 24px; }
  .toc > p { padding: 6px 10px 0; margin: 0 0 6px; }
  .toc h3 { font-size: 12px; text-transform: uppercase; letter-spacing: 0.04em; color: var(--muted); margin: 14px 10px 4px; }
  .tabs { display: flex; gap: 4px; padding: 8px 10px 4px; position: sticky; top: 0; background: var(--panel); z-index: 1; }
  .tabs button { flex: 1; }
  .toc h2.grp { font-size: 14px; margin: 10px 10px 2px; }
  .toc p.hint { padding: 0 10px; margin: 0 0 4px; }
  .hub { padding: 0; border: 0; background: none; font: inherit; color: inherit; cursor: pointer; }
  .hub:hover { color: var(--accent); }
  .toc ul { list-style: none; margin: 0; padding: 0; }
  .hit.row { flex-direction: row; align-items: baseline; gap: 8px; }
  .hit.row .mono { width: 18px; text-align: right; }
  .st { margin-left: auto; padding: 0 5px; border-radius: 3px; border: 1px solid var(--border); color: var(--muted); }
  .st.draft { border-color: color-mix(in srgb, var(--accent) 50%, transparent); }
  kbd { font-family: ui-monospace, Menlo, monospace; border: 1px solid var(--border); border-radius: 3px; padding: 0 4px; }
  .back { padding: 1px 6px; margin-right: 6px; }
  .refs { display: flex; flex-wrap: wrap; gap: 4px; align-items: center; margin: 4px 0 8px; }
  .ref { padding: 2px 6px; }
  .note :global(a.man) { color: var(--accent); text-decoration: underline dotted; }
  .manual { flex: 1; display: flex; flex-direction: column; min-height: 0; }
  .mbar { display: flex; gap: 10px; align-items: center; padding: 6px 10px; border-bottom: 1px solid var(--border); flex-wrap: wrap; }
  .mbar a { margin-left: auto; color: var(--accent); }
  iframe { flex: 1; width: 100%; border: 0; background: #525659; }
  iframe.grille { background: transparent; }
  .small { font-size: 12px; }
  .err { color: #dc2626; padding: 0 10px; font-size: 12px; }
</style>
