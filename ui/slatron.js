(() => {
  'use strict';

  const projectId = 'blog/introducing_slatron';
  const bench = document.createElement('dialog');
  bench.id = 'slatron-workbench';
  bench.setAttribute('aria-labelledby', 'slatron-title');
  bench.setAttribute('aria-describedby', 'slatron-intro');
  bench.innerHTML = `
    <header class="slatron-header">
      <div>
        <p class="slatron-label">Atelier · South window</p>
        <h2 id="slatron-title">The Slatron Workbench</h2>
      </div>
      <button type="button" class="slatron-close">Close bench</button>
    </header>
    <p id="slatron-intro">Three slides trace a TV scheduling system from idea to release. These are reconstructions from the build notes, not original drawings or hardware.</p>
    <div class="slatron-drawers" role="group" aria-label="Slides in the reader">
      <button type="button" data-slide="sketch" aria-controls="slatron-sketch" aria-pressed="true" autofocus><span aria-hidden="true">I</span> Sketch</button>
      <button type="button" data-slide="discarded" aria-controls="slatron-discarded" aria-pressed="false"><span aria-hidden="true">II</span> Discarded attempt</button>
      <button type="button" data-slide="shipped" aria-controls="slatron-shipped" aria-pressed="false"><span aria-hidden="true">III</span> Shipped</button>
    </div>
    <section class="slatron-slide" id="slatron-sketch" aria-labelledby="slatron-sketch-title">
      <div class="slatron-scope">
        <svg viewBox="0 0 420 220" aria-hidden="true">
          <rect class="slatron-draft-edge" x="22" y="21" width="376" height="178" rx="2"/>
          <g class="slatron-draft-ink">
            <path d="M55 66h127v85H55zM55 86h127m-103 0v65m0-45h103m-103 23h103"/>
            <path d="M188 110c29 0 54-6 82-6m-10-8 10 8-10 8" stroke-dasharray="4 5"/>
            <path d="M283 57h98v93h-98zM292 66h80v62h-80zM298 157h68m-53-7-7 7m44-7 7 7"/>
            <path d="m294 118 15-18 14 11 19-27 28 34"/>
            <circle cx="319" cy="86" r="6"/>
          </g>
          <g class="slatron-draft-text">
            <text x="67" y="59">Programme grid</text>
            <text x="89" y="104">09:00</text>
            <text x="89" y="125">09:30</text>
            <text x="89" y="147">10:00</text>
            <text x="282" y="179">Remote display</text>
            <text x="168" y="179">what airs next?</text>
          </g>
        </svg>
      </div>
      <div class="slatron-note">
        <p class="slatron-label">Slide I · The brief</p>
        <h3 id="slatron-sketch-title">Give a screen a schedule</h3>
        <p>A programme grid says what should air. A screen elsewhere has to act on that schedule. This is a sketch of the problem, not a plan the first prototype followed: the author recalls starting with code and little upfront design.</p>
      </div>
    </section>
    <section class="slatron-slide" id="slatron-discarded" aria-labelledby="slatron-discarded-title" hidden>
      <div class="slatron-scope">
        <svg viewBox="0 0 420 220" aria-hidden="true">
          <path class="slatron-trace" d="M106 79v36h64m-9-5 9 5-9 5"/>
          <path class="slatron-trace slatron-untripped" d="M314 79v36h-64m9-5-9 5 9 5"/>
          <path class="slatron-alert slatron-tripped" d="M314 79v36h-40m-17-7 14 14m0-14-14 14"/>
          <rect class="slatron-channel" x="34" y="30" width="144" height="49" rx="4"/>
          <rect class="slatron-channel" x="242" y="30" width="144" height="49" rx="4"/>
          <rect class="slatron-bank" x="171" y="91" width="78" height="49" rx="4"/>
          <g class="slatron-instrument-text" text-anchor="middle">
            <text x="106" y="60">React app</text>
            <text x="314" y="60">Python script</text>
            <text x="210" y="122">SQLite</text>
          </g>
          <path class="slatron-trace" d="M35 166h350"/>
          <g class="slatron-display-text">
            <circle class="slatron-lamp" cx="47" cy="188" r="5"/>
            <text x="61" y="193" class="slatron-untripped">WRITE SLOT AVAILABLE</text>
            <text x="61" y="193" class="slatron-tripped slatron-warning">PYTHON WRITE BLOCKED</text>
          </g>
        </svg>
      </div>
      <div class="slatron-note">
        <p class="slatron-label">Slide II · The bottleneck</p>
        <h3 id="slatron-discarded-title">Two writers, one slot</h3>
        <p>A React app and a separate Python script shared one SQLite database. SQLite allows only one writer at a time. The prototype kept hitting lock errors and race conditions.</p>
        <button type="button" class="slatron-switch" aria-pressed="false">Hold the app’s write lock</button>
      </div>
    </section>
    <section class="slatron-slide" id="slatron-shipped" aria-labelledby="slatron-shipped-title" hidden>
      <div class="slatron-scope">
        <svg viewBox="0 0 420 220" aria-hidden="true">
          <path class="slatron-trace" d="M105 54h52m-9-5 9 5-9 5"/>
          <path class="slatron-trace slatron-untripped" d="M279 54h36m-9-5 9 5-9 5"/>
          <path class="slatron-alert slatron-tripped" d="M279 54h8m20 0h8m-22-5 9 10m0-10-9 10"/>
          <rect class="slatron-channel" x="27" y="31" width="78" height="46" rx="4"/>
          <rect class="slatron-bank" x="158" y="31" width="120" height="46" rx="4"/>
          <rect class="slatron-channel" x="316" y="31" width="77" height="46" rx="4"/>
          <g class="slatron-instrument-text" text-anchor="middle">
            <text x="66" y="60">UI</text>
            <text x="218" y="60">Server</text>
            <text x="354" y="60">Node</text>
          </g>
          <path class="slatron-trace" d="M354 77v39h-43m9-5-9 5 9 5"/>
          <rect class="slatron-channel" x="151" y="95" width="158" height="41" rx="4"/>
          <text class="slatron-instrument-text" x="230" y="122" text-anchor="middle">Cache + MPV</text>
          <path class="slatron-trace" d="M151 116h-22m7-4-7 4 7 4"/>
          <rect class="slatron-channel" x="29" y="87" width="97" height="58" rx="4"/>
          <g class="slatron-trace">
            <path d="M36 137l21-21 13 13 20-25 29 33M57 152h42m-32-7-5 7m26-7 5 7"/>
            <circle cx="55" cy="104" r="5"/>
          </g>
          <path class="slatron-trace" d="M35 166h350"/>
          <g class="slatron-display-text">
            <circle class="slatron-lamp slatron-lamp-live" cx="47" cy="188" r="5"/>
            <text x="61" y="193">CLIP PLAYING</text>
            <text x="385" y="193" text-anchor="end" class="slatron-untripped">LINK ONLINE</text>
            <text x="385" y="193" text-anchor="end" class="slatron-tripped slatron-warning">LINK OFFLINE</text>
          </g>
        </svg>
      </div>
      <div class="slatron-note">
        <p class="slatron-label">Slide III · The release</p>
        <h3 id="slatron-shipped-title">Move playback to the edge</h3>
        <p>The Axum/SQLite server owns the library, schedules and nodes. The React dashboard manages the system. Each Rust node caches content and controls MPV locally, so a cached clip can play without the server connection.</p>
        <button type="button" class="slatron-switch" aria-pressed="false">Disconnect the server</button>
      </div>
    </section>
    <p class="slatron-readout" role="status" aria-atomic="true">Slide I loaded. Follow the programme grid to the remote display.</p>
    <footer class="slatron-footer">
      <span class="slatron-label">Source · Project build notes</span>
      <a class="slatron-source" hidden>Read “Building Slatron” →</a>
      <span class="slatron-source-unavailable" hidden>Build notes link unavailable.</span>
    </footer>`;
  document.body.append(bench);

  const slides = [...bench.querySelectorAll('[data-slide]')].map(button => ({
    id: button.dataset.slide,
    button,
    panel: document.getElementById(button.getAttribute('aria-controls')),
  }));
  const readout = bench.querySelector('.slatron-readout');
  const captions = {
    sketch: ['Slide I loaded. Follow the programme grid to the remote display.'],
    discarded: ['Write slot free. Hold the lock to test a competing Python write.',
      'Write slot busy: the app holds the lock, so the Python write can’t go through.'],
    shipped: ['Server link online. This clip is already cached at the node.',
      'Server link offline: MPV keeps playing the cached clip at the node.'],
  };

  function inspect(slide) {
    const tripped = slide.panel.classList.contains('slatron-tested');
    readout.textContent = captions[slide.id][Number(tripped)];
    window.dispatchEvent(new CustomEvent('atelier:discover', { detail: { id: 'slatron', stage: slide.id } }));
  }

  for (const slide of slides) {
    slide.button.addEventListener('click', () => {
      for (const item of slides) {
        item.button.setAttribute('aria-pressed', String(item === slide));
        item.panel.hidden = item !== slide;
      }
      inspect(slide);
    });
    const probe = slide.panel.querySelector('.slatron-switch');
    probe?.addEventListener('click', () => {
      const tripped = slide.panel.classList.toggle('slatron-tested');
      probe.setAttribute('aria-pressed', String(tripped));
      inspect(slide);
    });
  }
  bench.querySelector('.slatron-close').addEventListener('click', () => window.Dessendre.util.ccall('close_overlay'));

  async function loadSource() {
    const links = await window.AtelierExpedition.projectLinks(projectId);
    if (!links) {
      bench.querySelector('.slatron-source-unavailable').hidden = false;
      return;
    }
    const source = bench.querySelector('.slatron-source');
    source.href = links.textUrl;
    source.hidden = false;
  }
  // The manifest need not delay either boot or the world-entry prompt.
  new MutationObserver((_, observer) => {
    if (!bench.open) return;
    observer.disconnect();
    inspect(slides.find(slide => !slide.panel.hidden));
    loadSource();
  }).observe(bench, { attributes: true, attributeFilter: ['open'] });
})();
