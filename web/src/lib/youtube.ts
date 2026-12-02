// Liens YouTube des notes (sections « Vidéos », tutos horodatés) : extraction
// de l'identifiant et de l'horodatage pour le lecteur en overlay.

export type YoutubeRef = { id: string; start: number }

const ID = /^[\w-]{11}$/

/** `304`, `304s`, `5m4s`, `1h2m3s` -> secondes (0 si illisible). */
export function parseTime(t: string | null): number {
  if (!t) return 0
  if (/^\d+s?$/.test(t)) return parseInt(t, 10)
  const m = /^(?:(\d+)h)?(?:(\d+)m)?(?:(\d+)s)?$/.exec(t)
  if (!m || !m[0]) return 0
  return Number(m[1] ?? 0) * 3600 + Number(m[2] ?? 0) * 60 + Number(m[3] ?? 0)
}

/** Vidéo et départ d'un lien `youtu.be/ID`, `youtube.com/watch?v=ID`, `/live/ID`, `/embed/ID`, `/shorts/ID` ; null sinon. */
export function parseYoutube(href: string): YoutubeRef | null {
  let u: URL
  try { u = new URL(href) } catch { return null }
  const host = u.hostname.replace(/^(www|m|music)\./, '')
  let id = ''
  if (host === 'youtu.be') id = u.pathname.slice(1).split('/')[0]
  else if (host === 'youtube.com' || host === 'youtube-nocookie.com') {
    if (u.pathname === '/watch') id = u.searchParams.get('v') ?? ''
    else id = /^\/(?:live|embed|shorts)\/([^/]+)/.exec(u.pathname)?.[1] ?? ''
  }
  if (!ID.test(id)) return null
  return { id, start: parseTime(u.searchParams.get('t') ?? u.searchParams.get('start')) }
}

/** `3725` -> `1:02:05`, `304` -> `5:04`. */
export function formatTime(s: number): string {
  const h = Math.floor(s / 3600), m = Math.floor((s % 3600) / 60), sec = s % 60
  const mm = h ? String(m).padStart(2, '0') : String(m)
  return `${h ? `${h}:` : ''}${mm}:${String(sec).padStart(2, '0')}`
}
