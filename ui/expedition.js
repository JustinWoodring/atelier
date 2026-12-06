(() => {
  'use strict';
  const A = window.Dessendre, { storage } = A.util;
  const slatronStages = {
    sketch: {
      label: 'Sketch',
      line: 'A grid can tell you what ought to play. The next drawer shows what happens when two programs both think they are keeping that schedule.',
    },
    discarded: {
      label: 'Discarded attempt',
      line: 'Two programs were writing to one SQLite file. He kept SQLite in the rewrite. What changed was who did the writing.',
    },
    shipped: {
      label: 'Shipped',
      line: 'The screen can play what its own device has already cached. That is the distinction the last slide makes: a schedule is one thing, a copy of the programme another.',
    },
  };
  const observations = {
    slatron: {
      title: 'The Slatron workbench', room: 'Atelier', project: 'blog/introducing_slatron',
      line: 'The drawers at the window bench show three different things: a sketch of the problem, the first attempt, and what he kept.',
    },
    languages: {
      title: 'Languages by Affection', room: 'Atelier',
      line: 'There is no first place in that cabinet. The Lua shelf has a companion, if you want to try it: the journal lets you change one line and see what it does.',
    },
    now: {
      title: 'The keeper’s Now letter', room: 'Foyer',
      line: 'The letter on the hall table is dated for a reason. For work still being tried, the notebooks by the fire are a better record.',
    },
    doctoralFrame: {
      title: 'The third frame', room: 'Salon d’honneur',
      line: 'The empty seal socket is deliberate. The frame records work in progress, not a degree already granted.',
    },
  };
  const seen = new Map();
  const key = ({ id, stage }) => stage ? id + ':' + stage : id;
  const valid = ({ id, stage }) => Object.hasOwn(observations, id) &&
    (stage == null || (id === 'slatron' && Object.hasOwn(slatronStages, stage)));
  const stored = storage.get('expedition-discoveries', []);
  if (Array.isArray(stored)){
    for (const item of stored) if (item && valid(item)) seen.set(key(item), item);
  }
  let recent = null;
  const previous = storage.get('visited', null) ? Array.from(seen.values()).at(-1) : null;

  function discover(id, stage = null){
    const item = { id, stage };
    if (!valid(item) || seen.has(key(item))) return;
    seen.set(key(item), item);
    recent = item;
    storage.set('expedition-discoveries', Array.from(seen.values()));
  }
  window.addEventListener('atelier:discover', event => {
    if (event.detail?.id === 'slatron') discover('slatron', event.detail.stage);
  });

  // These are the existing presentation hooks: notice a plate or page only after it actually opens.
  const journal = window.JournalUI, bridge = window.JBridge;
  const openEntry = journal.open, examine = bridge.examineOpen;
  journal.open = entry => {
    openEntry(entry);
    if (entry?.file === 'languages' || entry?.file === 'now') discover(entry.file);
  };
  bridge.examineOpen = exhibit => {
    examine(exhibit);
    if (exhibit?.title === 'Doctoral Candidate') discover('doctoralFrame');
  };

  function discoveries(){
    const rows = new Map();
    for (const { id, stage } of Array.from(seen.values()).reverse()){
      if (!rows.has(id)){
        const { title, room, project } = observations[id];
        rows.set(id, { title, room, project, stages: [] });
      }
      if (stage) rows.get(id).stages.unshift(slatronStages[stage].label);
    }
    return Array.from(rows.values());
  }

  let manifest;
  async function projectLinks(id){
    if (!manifest){
      manifest = fetch('/atelier-content.json').then(response => {
        if (!response.ok) throw new Error('Content index unavailable');
        return response.json();
      }).catch(() => { manifest = null; return null; });
    }
    const index = (await manifest)?.entries;
    const entry = index && Object.hasOwn(index, id) ? index[id] : null;
    if (!entry?.path || !entry.exhibit_url) return null;
    try {
      const text = new URL(entry.path, location.href), room = new URL(entry.exhibit_url, location.href);
      if (text.origin !== location.origin || room.origin !== location.origin || room.pathname !== '/' || room.searchParams.get('exhibit') !== id) return null;
      return { textUrl: text.pathname, roomUrl: room.pathname + room.search };
    } catch { return null; }
  }
  window.AtelierExpedition = { discoveries, projectLinks };

  const campPointers = {
    'Where is the work?': 'Walk into the Foyer, then pass through the empty gilt frame. The Slatron drawers are on the workbench by the south window.',
    'Where is the writing?': 'Open the book on the lit reading stand in the Library for the index. Start with A First Visit on the lamplit table if you’d like a few things to look for.',
    'Where should I start with the keeper?': 'His portrait hangs beside Dahlia Alkadi’s over the Foyer hearth. His Now letter is on the hall table, and the Salon holds the degrees and papers.',
  };
  let consulted = false;
  A.guideContext = {
    open(){
      const first = !consulted;
      consulted = true;
      const camp = document.getElementById('zone')?.textContent === 'THE CAMP';
      const context = camp ? { suggestions: Object.keys(campPointers) } : {};
      if (recent){
        const { id, stage } = recent;
        recent = null;
        context.line = stage ? slatronStages[stage].line : observations[id].line;
      } else if (first && camp){
        if (previous && storage.get('expedition-recalled', null) !== key(previous)){
          storage.set('expedition-recalled', key(previous));
          context.line = `You made a note about ${observations[previous.id].title} last time. Shall I point you somewhere else?`;
        } else if (!storage.get('expedition-asked', false)){
          storage.set('expedition-asked', true);
          context.line = 'What brings you to the house: the work, the writing, or the keeper?';
        }
      }
      return context;
    },
    answer(text){ return Object.hasOwn(campPointers, text) ? campPointers[text] : null; },
  };
})();
