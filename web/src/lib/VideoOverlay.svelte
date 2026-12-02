<script lang="ts">
  import { formatTime, type YoutubeRef } from './youtube'

  // Lecteur YouTube flottant du panneau KB : un seul lecteur, réutilisé. Un
  // autre horodatage de la même vidéo déplace la lecture (commande seekTo de
  // l'iframe) au lieu de recharger ; une autre vidéo remplace le lecteur.
  let { video, onclose }: { video: YoutubeRef & { n: number }; onclose: () => void } = $props()

  const ORIGIN = 'https://www.youtube-nocookie.com'
  let frame: HTMLIFrameElement | undefined = $state()
  // l'iframe n'est (re)chargée que si la vidéo change : `loaded` fige le départ du premier clic
  let loaded = $state<YoutubeRef | null>(null)
  let dx = $state(0)
  let dy = $state(0)
  let drag: { x: number; y: number } | null = null

  const src = $derived(loaded
    ? `${ORIGIN}/embed/${loaded.id}?start=${loaded.start}&autoplay=1&enablejsapi=1&rel=0`
    : '')
  const watchUrl = $derived(`https://youtu.be/${video.id}?t=${video.start}`)

  function command(func: string, args: unknown[] = []) {
    frame?.contentWindow?.postMessage(JSON.stringify({ event: 'command', func, args }), ORIGIN)
  }

  $effect(() => {
    void video.n   // chaque clic relance, même sur le même horodatage
    if (loaded?.id !== video.id) loaded = { id: video.id, start: video.start }
    else { command('seekTo', [video.start, true]); command('playVideo') }
  })

  function onkey(e: KeyboardEvent) {
    if (e.key === 'Escape') onclose()
  }
  function grab(e: PointerEvent) {
    if ((e.target as HTMLElement).closest('a, button')) return
    drag = { x: e.clientX - dx, y: e.clientY - dy }
    ;(e.currentTarget as HTMLElement).setPointerCapture(e.pointerId)
  }
  function move(e: PointerEvent) {
    if (drag) { dx = e.clientX - drag.x; dy = e.clientY - drag.y }
  }
</script>

<svelte:window onkeydown={onkey} />

<div class="video" style:transform="translate({dx}px, {dy}px)" role="dialog" aria-label="Lecteur vidéo">
  <!-- svelte-ignore a11y_no_static_element_interactions : barre de déplacement à la souris -->
  <div class="bar small" onpointerdown={grab} onpointermove={move} onpointerup={() => (drag = null)} onpointercancel={() => (drag = null)}>
    <span class="mono">{formatTime(video.start)}</span>
    <span class="grow"></span>
    <a href={watchUrl} target="_blank" rel="noopener" title="Ouvrir sur YouTube à cet horodatage">Nouvel onglet ↗</a>
    <button class="small" onclick={onclose} title="Fermer (Échap)">×</button>
  </div>
  {#if loaded}
    {#key loaded.id}
      <iframe bind:this={frame} title="Vidéo YouTube" {src} allow="autoplay; encrypted-media; picture-in-picture; fullscreen" referrerpolicy="strict-origin-when-cross-origin"></iframe>
    {/key}
  {/if}
</div>

<style>
  .video {
    position: fixed; right: 16px; bottom: 16px; z-index: 40; width: min(480px, calc(100vw - 32px));
    display: flex; flex-direction: column; background: var(--panel);
    border: 1px solid var(--border); border-radius: 6px; overflow: hidden;
    box-shadow: 0 8px 28px rgb(0 0 0 / 0.35);
  }
  .bar { display: flex; align-items: center; gap: 8px; padding: 4px 6px 4px 10px; cursor: grab; user-select: none; touch-action: none; }
  .bar:active { cursor: grabbing; }
  .grow { flex: 1; }
  iframe { width: 100%; aspect-ratio: 16 / 9; border: 0; display: block; background: #000; }
</style>
