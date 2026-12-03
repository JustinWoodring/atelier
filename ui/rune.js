(() => {
  'use strict';
  const A = window.Dessendre, { el, ccall, assetUrl } = A.util;
  const expedition = window.AtelierExpedition;
  const book = document.createElement('dialog');
  book.id = 'rune-journal';
  book.setAttribute('aria-labelledby', 'rune-title');
  book.innerHTML = `
    <div class="rune-spread">
      <form class="rune-page rune-script">
        <header>
          <svg class="rune-seal" viewBox="0 0 64 64" aria-hidden="true" fill="none" stroke="currentColor" stroke-width="1.4">
            <circle cx="32" cy="32" r="29" stroke-dasharray="1 3"/>
            <path d="M32 7v50M13 32h38M32 12l15 20-15 20-15-20zM25 22h14M25 42h14"/>
          </svg>
          <div>
            <p class="rune-kicker">Lua 5.4</p>
            <h2 tabindex="-1" id="rune-title" autofocus>The Rune Journal</h2>
          </div>
          <button type="button" data-close>Close</button>
        </header>
        <textarea id="rune-code" aria-label="Lua code" maxlength="8192" spellcheck="false" autocapitalize="off" autocorrect="off" placeholder='print("Hello, Lua")'></textarea>
        <div class="rune-actions">
          <button class="rune-run" type="submit">Run Lua</button>
          <button type="button" data-reset>Reset</button>
          <button type="button" data-example>Lantern example</button>
        </div>
      </form>
      <section class="rune-page rune-results" aria-labelledby="rune-ink">
        <header>
          <h3 id="rune-ink">Output</h3>
        </header>
        <div class="rune-log" role="log" aria-label="Lua output" tabindex="0"></div>
        <p class="rune-status" role="status"></p>
        <details class="rune-notes" hidden>
          <summary>Notes</summary>
          <ul class="rune-findings"></ul>
        </details>
      </section>
    </div>`;
  document.body.append(book);

  const form = book.querySelector('form'), code = book.querySelector('textarea');
  const run = book.querySelector('.rune-run'), log = book.querySelector('.rune-log');
  const status = book.querySelector('.rune-status');
  const lantern = `local radius = 4
for y = -radius, radius do
  local row = {}
  for x = -radius, radius do
    local distance = math.abs(x) + math.abs(y)
    row[#row + 1] = distance == radius and "*"
      or distance < radius and "." or " "
  end
  print(table.concat(row, " "))
end`;
  book.querySelector('[data-example]').onclick = () => {
    if (code.value.trim()) return;
    code.value = lantern;
    updateExample();
    code.focus();
  };
  const example = book.querySelector('[data-example]');
  function updateExample(){ example.disabled = !!code.value.trim(); }
  code.addEventListener('input', updateExample);
  const notes = book.querySelector('.rune-notes');
  const findings = book.querySelector('.rune-findings');
  function showFindings(saved){
    findings.replaceChildren();
    for (const {title, room, project, stages} of saved){
      const item = el('li', {}, el('strong', {}, title), ` · ${room}`);
      if (stages.length) item.append(el('p', {}, `Slides seen: ${stages.join(', ')}.`));
      if (project) expedition.projectLinks(project).then(links => {
        if (links && item.isConnected) item.append(el('p', {},
          el('a', { href: links.textUrl }, 'Read the build notes'), ' · ', el('a', { href: links.roomUrl }, 'Find it in the house')));
      });
      findings.append(item);
    }
  }
  expedition.open = () => {
    if (book.open) return;
    if (A.state.started) ccall('open_control_panel', 'number', ['string'], [book.id]);
    else book.showModal();
  };
  notes.addEventListener('toggle', () => { if (notes.open) showFindings(expedition.discoveries()); });
  new MutationObserver(() => {
    if (!book.open) return;
    notes.hidden = expedition.discoveries().length === 0;
    notes.open = false;
  }).observe(book, { attributes: true, attributeFilter: ['open'] });
  for (const button of document.querySelectorAll('[data-expedition-journal]')) button.onclick = expedition.open;
  let worker, timer, pending = null;
  function stop(){
    worker?.terminate();
    worker = null;
    clearTimeout(timer);
    pending = null;
    run.disabled = false;
  }
  function write(text, failed = false){
    const line = document.createElement('pre');
    line.classList.toggle('rune-error', failed);
    line.textContent = text;
    log.append(line);
    while (log.childElementCount > 16) log.firstElementChild.remove();
    log.scrollTop = log.scrollHeight;
  }
  function fail(message){
    stop();
    write(message, true);
    status.textContent = 'Session ended.';
  }
  function execute(){
    status.textContent = 'Running…';
    timer = setTimeout(() => fail('Time limit reached. The Lua session was reset.'), 1500);
    worker.postMessage(pending);
  }
  function start(){
    const url = assetUrl('/assets/runework/worker.js');
    if (!url) throw new Error('The Lua runtime is missing from this build.');
    const instance = worker = new Worker(url);
    status.textContent = 'Starting Lua…';
    timer = setTimeout(() => fail('The Lua runtime did not start.'), 10000);
    instance.onmessage = ({ data }) => {
      if (worker !== instance) return;
      clearTimeout(timer);
      if (data.fatal){ fail(data.fatal); return; }
      if (data.ready){ execute(); return; }
      write(data.text || (data.ok ? '✓  Done' : 'Lua evaluation failed.'), !data.ok);
      status.textContent = data.ok ? '' : 'Lua error.';
      pending = null;
      run.disabled = false;
    };
    instance.onerror = event => {
      if (worker === instance){ event.preventDefault(); fail('The Lua worker stopped unexpectedly.'); }
    };
  }
  form.addEventListener('submit', event => {
    event.preventDefault();
    if (pending !== null || !code.value.trim()) return;
    pending = code.value;
    run.disabled = true;
    try { worker ? execute() : start(); }
    catch (error) { fail(error.message); }
  });
  form.addEventListener('keydown', event => {
    if (event.key === 'Enter' && (event.metaKey || event.ctrlKey)){
      event.preventDefault(); form.requestSubmit();
    }
  });
  book.querySelector('[data-reset]').addEventListener('click', () => {
    stop();
    log.replaceChildren();
    status.textContent = 'Session reset.';
    code.focus();
  });
  book.querySelector('[data-close]').onclick = () => {
    if (A.state.started) ccall('close_overlay');
    else book.close();
  };
})();
