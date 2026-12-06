# CONCEPT — The Atelier

*A Belle Époque house you can walk through, where every room is a section of justinwoodring.com and every text is one of Justin's markdown files.*

This is the original design brief, not the current build manual. See [the README](README.md) for the site
and controls, and [the engineering guide](docs/ENGINEERING.md) for the current engine integration and publishing
workflow. Historical notes about the first build are kept here to explain what changed and why.

The project asks what a website can communicate through place as well as pages. The house uses rooms
to group work, objects to give it context, and interactions to demonstrate ideas. Ordinary links and
text pages remain first-class: the spatial version adds another way to understand the work.

## 1. Premise

Night. A fire on a cliff. Behind it stands a small manor — the keeper's house. The keeper is away on his expedition (he is at his desk, in the real world); **the Curator keeps the house.** He meets you at the fire, shows you in, answers what he can, reads to you when you ask.

The house is a visual representation of justinwoodring.com: the foyer is the home page, each room is a section, each object a fact, each text a journal entry. One room is different — the **Atelier**, where the work is still wet. You leave the way you came: by the fire, to sleep.

Cozy, intimate, low-lit. Three references, braided:

| Reference | Take | Leave |
|---|---|---|
| **The Manor** (Expedition 33) | a foyer with checkerboard marble, columns, a grand fireplace in its alcove, a piano you may play, gilt frames — one of them empty; rooms that open one door at a time; journals lying on a nightstand, a desk, in the greenhouse; the Curator at the entrance | its emptiness and chill; locked doors; puzzles as locks |
| **The Atelier** (Renoir's, behind the gold frame) | work in progress: easels, canvases turned to the wall, pigment jars, the keeper's hand in everything | clutter without hierarchy |
| **The Camp** (Expedition 33) | night on a cliff, a bonfire with a circle of seats, the phonograph, *writing in the journal*, "go to sleep" to leave; the Curator at camp | party management, relationship levels |

How they blend:

- The Camp's fire ring comes indoors as the **hearth alcove**: two chairs and a rug turned to the fire, a log basket, the Curator's desk at its edge.
- The Manor is scaled down to a *petit manoir*: one grand room at 4.4 m, everything else 3.2–3.8 m.
- The Atelier's clutter enters the Manor through one door only. Ceremony (the Salon) and work (the Atelier) stay apart, which is what lets each feel like itself.

## 2. What it is, what it is not

**Is** — a first-person, single-page web world (C++23 → WebGL2), desktop-first, 8–12 minutes for a first visit. The site's structure in space:

| justinwoodring.com | In the house |
|---|---|
| `/` — hero: name, portrait, role, thesis, links | **Foyer** — portrait over the hearth, "From photons to syntax." engraved, calling-card tray |
| `/research` — 01 Selected Publications | **Salon d'honneur** — three bound mémoires in a vitrine; the QATT&CK affiche |
| `/` — 02 Selected Projects | **Atelier** — one machine per project, on benches |
| `/workshop` | **Atelier** — the workbench and the pigment shelf |
| `/now` | **Foyer** — the open letter on the hall table |
| `/blog` — 03 Selected Writing | **Library** — the Journal and the shelves |
| `/` — 04 Background: Education, Community, Talks | **Salon d'honneur** — diplomas, letters patent, the affiche |
| `/resume.pdf` | **Salon d'honneur** — the bound CV on a stand |
| PGP key, ORCID, GitHub, Scholar, LinkedIn, YouTube, mail | **Foyer** — the wax seal, the engraved tag, the card tray |

**Is not**

- **No Japanese flavoring.** The site's 守破離 mark, sumi-ink palette, `--font-jp` and Judo/Iaido framing appear nowhere in the house — not in props, labels, interface or the Curator's speech. (Journal text is an exception by rule: see §7.)
- No combat, stats, progression or party. No gates: every room is open from the start.
- No procedural stand-ins for authored things: no noise-shader "paintings", lathe trees, box crates.
- No single great hall.

## 3. The visitor's spine

1. **Arrival.** Black, then firelight. You stand at the edge of the camp: wind, crackle, a phonograph under a lean-to. The Curator is by the fire. First visit only, two lines as subtitles: *"You found the door. He's away — on the expedition. Come in. I keep the house."*
2. **The Foyer.** Marble checker, a crimson runner to the hearth, the portrait, three ways on: the west door (Salon), the east door set inside a large empty gilt frame (Atelier), a north arch with lamplight behind it (Library). The *Now* letter lies open on the hall table, dated.
3. **Salon d'honneur.** The self, in period forms (§5).
4. **The Atelier.** The work (§6).
5. **The Library.** The Journal (§7).
6. **Back at the fire.** Take a seat by the logs. The phonograph. Touch the bonfire → *go to sleep* → the end card: his name, the thesis line, the card tray, and "the house is justinwoodring.com; the work is on GitHub."

Wayfinding without a map: a room's name appears once on entry and fades (the existing `#zone` label); prompts only on hover; no persistent hint bar; the Curator answers "where is…?".

## 4. The house

```
                          N
              ┌──────────────────────┐
              │  LIBRARY   5 × 4 m   │   ceiling 3.2 · the Journal · the shelves
              └─────────arch─────────┘
   ┌──────────────┬───────────────────┬──────────────┐
   │  SALON       │      FOYER        │  ATELIER     │
   │  d'honneur   │      8 × 5 m      │  6 × 5 m     │
   │  6 × 5 m     │      ceiling 4.4  │  skylight    │
   │  ceiling 3.6 │  hearth · piano   │  ceiling 3.8 │
   └───door───────┴───────door────────┴──────────────┘   east door = the empty gilt frame
                     ┌──────┴───────┐
                     │  front door  │
                 ┌───┴──────────────┴────┐
                 │  CAMP · clearing r≈9  │   bonfire, log circle, two tents,
                 │  cliff · valley fog   │   lean-to with the phonograph,
                 └───────────────────────┘   lantern post, the flag
                          S
```

Four rooms, about 120 m² in all (today: one room of 252 m²). Every room has one warm source and one cool one, and every view has three planes — a prop near, the subject at mid-distance, light through a door or window far off.

| Room | Warm | Cool | What is in it |
|---|---|---|---|
| **Foyer** | the hearth; a candle chandelier | moon through the fanlight and two tall windows | portrait, hall table with the *Now* letter, card tray, seal; the piano; the Curator's desk in the alcove |
| **Salon d'honneur** | one picture light per cluster; a floor candelabra | a north window | the diplomas, the vitrine, the charter, the affiche; one settee facing the wall of frames; the centre left empty |
| **Atelier** | a green-shaded bench lamp; a candle at the easel | the skylight — the artist's north light, here the moon | the machines, the bench, the pigment shelf, the brevet wall, turned canvases |
| **Library** | the reading lamp over the Journal; two candles | an east window | floor-to-ceiling shelves on three walls; the reading stand in the centre |
| **Camp** | the bonfire (the key; it casts the shadows); the lantern post | sky, moon, fog | log circle, bedrolls, two tents, crates, the lean-to and phonograph, the flag; the dark face of the house; forest as painted silhouette |

## 5. Salon d'honneur — the keeper in Belle Époque forms

Principle: **period forms, the keeper's own words.** The room borrows how a French academy displayed a member's life — the illuminated diploma, the bound mémoire, letters patent, the affiche, calling cards, the wax seal — and fills those forms with the site's facts, in English. French only in the names of things.

| Fact (site) | Form in the room | On `E` |
|---|---|---|
| BS Computer Science, Southeastern Louisiana University, 2018–2022; minors Physics & Mathematics | an **illuminated diploma**, 0.9 × 0.68 m, heavy gilt frame, wax seal on a crimson ribbon, its own picture light | examine: the document full-screen; the Curator reads the plate |
| MS Computer Science, Louisiana State University, 2023–2025 | the second diploma | same |
| Doctoral candidate, Cybersecurity Lab, LSU, 2023– | the third frame, larger — **the seal socket empty, the ribbon uncut** | examine: the research statement (threat modeling, agent governance, orchestration layers) |
| Privacify — *Computers & Security* 145 (2024) | a **bound mémoire**, leather, gilt spine, open at its abstract in the vitrine | read the abstract; the DOI leaves the house |
| ROOMIE-3 — *American Journal of Physics* 91:708 (2023) | the second mémoire | same |
| QATT&CK — Q-NET Symposium 2025 (poster and talk) | the **affiche**: the poster itself, framed, 1.0 × 1.4 m | examine at reading size |
| quantumBR — founder | **letters patent** with a hanging seal | read the charter |
| CV | a bound folio on a stand | opens `resume.pdf` |

Hung on one eye line (centres at 1.55 m), each with its brass plate beneath. The Curator, on entry: *"Three frames. The third isn't finished — he'd want you to know."*

## 6. The Atelier — the work

You step through the empty gilt frame (in Expedition 33, Renoir's atelier opens behind the frame in the foyer). Inside: the machines and the bench, black and gold and legible.

| Project | Machine | Reads (journal) |
|---|---|---|
| Qubit Simulator | the **orrery** — keep the existing gimbal rings and chroma core; the best object in the build | Getting Started in Quantum Computing · Understanding Quantum Phase Kickback |
| Slatron | **the station**: a small optical theatre where a lit scene loops on schedule | Introducing Slatron · This Week in Slatron v1.1 |
| aipolctl | **the cipher bureau**: a tiered lock, three escutcheons in a column — executor, guardian, escalation — the top one lit | What It Means to Police AI Agency |
| Capibara | **the card index**: a library card-cabinet, one drawer open | In Praise of Shuttle |
| AutopilotV · Lorefire · MicroQubit · bad-qubits · kasa-rs · bulbbeat · Koi · laravel-qiskit | the **brevet wall**: framed patent sheets in a grid | — |

The bench (`/workshop`): the green-shaded lamp; a pegboard with the tools engraved on it (Helix, Zed, Kitty, Starship, bash); the **pigment shelf** — one labelled jar per language, in the site's order, "by affection"; a dusty shelf above for what he has stopped using. *Don Quixote* on a stool, from *Currently reading*. On the easel, the work in progress: a half-painted circuit.

## 7. The Library — the Journal

**The content contract: the journal is the site’s Markdown.** The Atelier now owns the source for both
the text pages and in-world journal; there is no build-time sync from a second website checkout.

```
content/
  journals/      canonical writing and research, with attachments
  honours/       the facts behind the Salon objects, one file each; front matter drives the plate text
  curator.md     the Curator’s house facts and spoken lines; character and rules of speech in docs/CURATOR.md
```

- **Front matter is authoritative.** Titles, dates, and descriptions come from each entry. The path decides the shelf: `blog` → Essays, `research` → Research, `now` and `workshop` → Journals.
- **Verbatim.** The house does not rewrite the body; edits are made once in the canonical Markdown.
- **Full Markdown.** The reader handles images, code fences, tables, blockquotes, and links.
- **Drop-in.** Add a journal entry and the next build gives it a new spine and a text page.

**The room.** 5 × 4 m, shelves on three walls by kind, a reading stand in the centre under a lamp: **the Journal**, open. Taking a spine opens the entry.

**The reader: a book, not a web panel.** Two pages and a gutter, a ribbon marker, the keeper's hand in the type (Cormorant and IM Fell as today — the current panel's typography is among the best things in the build).

- Read state: a wax stamp on finished spines; the Curator keeps the ledger (*"Five of the thirteen essays."*); your place survives a reload.
- Voice: the Curator reads aloud (the existing speech synthesis), the sentence lit as it is spoken.
- Links between entries stay in the book; external links leave the house with a toast.
- Ask, and it opens: *"Read the Slatron one."*
- To fix from today: the drop cap splits the first word ("P · oliced"), the archive link is browser-blue, and the `#` title is dropped.

## 8. The Curator

- **Who.** The house's keeper while its owner is away. Warm, dry, short. He knows what is in the house and says so when he does not.
- **Body.** Expedition 33's Curator is a tall, faceless figure in an elegant black suit. Ours speaks the same silhouette language: tall, dark, a smooth brass face without features — no facial rig, which is what makes him the right character for this project. He stands by the fire on arrival; afterwards at his desk in the hearth alcove. `C` calls him anywhere.
- **Voice.** One voice: the one that reads the journal.
- **Conversation, not a chat app.** Subtitles at the foot of the screen — name, line — with an input only when you ask for one, and three suggested questions that follow the room: *"What am I looking at?" · "Read me something" · "Who is Justin?"*
- **Knowledge.** The journals, by retrieval (the clerk that already works); `curator.md`; live GitHub, as today, optional. No fact lives in C++.
- **Without WebGPU:** the clerk answers with quotations and opens the entry they come from.

## 9. Light, air, sound — "similar lighting, a few more niceties"

Sandfall's lead environment artist describes the game as "built around the idea of contrast, between light and shadow", its environments as "living paintings", made on a small library of smart materials — obsidian, black and gold metals, black marble, dark wood, gold paint — with "highly contrasted roughness maps" and "wear, aging, or slight imperfections". The art director names Belle Époque and Art Deco, a background in theatre set design, and a UI made to "feel native to our world". That is the grammar. The niceties are ours.

**Light**

- One warm key per room from a visible practical (hearth, chandelier, lamp, candle) and one cool source (moon through a window, the fanlight, the skylight). Lit surfaces about 3 : 1, warm to cool.
- Pools, not floods: a candle's pool is about 3.5 m, a chandelier's about 6 m. Between pools the room goes dark; that darkness is the design.
- **The light is baked.** Diffuse light, soft shadows and occlusion are computed offline (Cycles) into lightmaps for walls, floors and ceilings; flames add only a flickering multiplier. This is the single largest step toward the reference (§10).
- Gold reflects the room: one reflection probe per room, baked with the light.
- Value plan (linear albedo): black marble 0.02–0.04 · lacquer 0.03–0.05 · gold inlay and gilt 0.6–0.8, metallic · white marble 0.55–0.7 · crimson runner 0.25–0.35 · parchment 0.75. The brightest surface stays at or below 0.9 before the tonemap; walls rest at 0.08–0.25; the checker reads black and white from every camera.

**Air.** A thin haze indoors, so the hearth and chandelier throw soft shafts; dust in the moonlight; embers at the fire; the snowing window stays. Outside: valley fog, stars, a low moon, the Monolith far off, and trees as painted silhouettes.

**Sound.** Fire, wind, the clock, page turns, the gramophone (keep; it already ducks under the voice) — and footsteps by material: marble clicks, boards creak, carpet hushes.

**Image.** One tonemap, in linear space. Grade: indigo shadows, gold highlights. No ink outlines. The Kuwahara brush on the far field only, so props stay crisp. A little depth of field while reading. Grain, vignette.

**Niceties** (the "more"): a seat by the fire; a candle you can light; snow gathering on the sill during a long visit; the piano, one chord to a key; the orrery slowing when you look at it; the Curator turning toward you.

## 10. Why the build as found did not read as Expedition 33 — and what changed

| # | Seen | Cause (where) | Change |
|---|---|---|---|
| 1 | **The diplomas, the charter and every engraved plate are blank grey.** | Branch order in the scene shader: the stone material test (`m < 38.5`, `main.cpp:346`) captures the atlas id 36 before the atlas branch at line 354. The atlas image itself is correct. | One line: `if (m > 37.5 && m < 38.5)`. Then one texture per document (1024 px or wider) and a picture light each; examine shows it full-screen. |
| 2 | The gold-star walls read as cartoon wallpaper. | `texLacquer`: one identical 1.2 m cell, synthesized at 1024², albedo only. | An authored panel set (albedo, normal, roughness), panel relief as geometry, gold on mouldings and inlay only; alternate panels of damask and mirror. |
| 3 | The "paintings" are flat vector shapes. | `art*()` in the fragment shader: noise functions. | Made images: one illustration per essay and per publication, 1024–2048 px, in frames with depth. |
| 4 | The camp reads as low-poly. | `tree()` lathed cones and sphere clusters, triangle grass tufts, box crates, a two-slope tent (`world.cpp:170–201`, `431–460`). | Scanned or kit props near; painted backdrop and silhouette cards far; no generated trees. |
| 5 | A hall, not a house. | One 18 × 14 × 5.2 m room with an 8.2 × 4.2 m opening in its north wall (`world.cpp:15–18`). From the front door the firelit tent, not the orrery, is the brightest warm thing in view. | §4: four rooms behind doors and windows; the outdoors seen through frames. |
| 6 | Flat light, no depth. | 14 point lights, ambient 0.003–0.011, no bounce, two 1024² shadow maps with 4-tap filtering; metals reflect a constant gradient (`lit()`, `main.cpp:357–378`). | Baked light and occlusion; a reflection probe per room; soft, shadowed keys. |
| 7 | Muddy color. | ACES is applied in the scene pass (`main.cpp:394`), again in the glTF pass (599), and again after the grade (450); the grade and the brush run on gamma-encoded data. | Tonemap once, in linear; grade after. |
| 8 | "Poorly textured." | `tools/painterize.py` rewrites every albedo in place: 512 px (384 for small props), a 5×5 or 7×7 median, desaturated, contrast flattened, values quantized to 48 steps — the 1k scans are gone. House surfaces are lit from vertex normals only, and the walnut, velvet, slate and floor normal and roughness maps (5.3 MB) ship unused. | Restore 1k–2k albedo, normal and roughness; normal-map the house; drop the flattening step — style comes from light and grade, not from deleting detail. |
| 9 | The armchairs are salmon. | A draw-time dye, `{0.28, 0.11, 0.11}`, over a lit scan. | One upholstery material (wine velvet), made once in Blender. |
| 10 | The chandelier's orbs read as balloons. | Emissive spheres 9–10 cm across. | Crystals 4–6 cm with sharp highlights; the real chandelier model stays; the "computer" becomes the slow motion of its prisms. |
| 11 | Dead weight. | 5 of 27 models are loaded and never placed: sofa, ottoman, rocking chair, round table, ceramic vase. | Place them or remove them. |

**What already works, and stays:** the journal's typography and its voice; the clerk; the gramophone; the orrery; the real furniture (the consoles, books, chess set, oil lamp); the label stands; the moulding profiles (`P_*` in `world.cpp`) — they are good, they only lack light to show them.

## 11. Production principles

1. Bake the light. A static house lit offline beats any number of point lights.
2. A small material library, used everywhere. Sandfall textured thousands of assets with about five.
3. Every surface that carries meaning gets a made image.
4. One kit family; what is missing is modelled in Blender to match (Blender and Cycles are on this machine).
5. Three planes in every view.
6. Post is seasoning. If a scene needs the filter to look right, the scene is wrong.
7. Copy lives in markdown. The engine never holds a sentence.

## 12. Constraints, and what changes

The original build used C++23. The current build uses C++26 via `em++`; WebGL2, static hosting, `./build.sh`, and asset attribution remain. See [Run the site locally](README.md#run-the-site-locally) for setup and [Package and publish](docs/ENGINEERING.md#package-and-publish) for deployment.

The house and its script-free reading pages publish together. Journal Markdown is authoritative; the light bake ships with the world; the Curator speaks in subtitles and can optionally narrate through browser-local voice.

Budget: data file at or below 60 MB (today 32 MB); 30 fps or better at 1280×800 on an integrated GPU.

## 13. Phases

| Phase | Delivers | Proof |
|---|---|---|
| 0 · Small fixes | the atlas branch; one tonemap; ink outlines removed | the three diplomas legible from 3 m |
| 1 · Light | the bake pipeline (Blender → lightmaps and probes); the existing room relit | the same nine cameras, before and after |
| 2 · House | four rooms, doors, windows; exhibits moved; the hall and the north opening deleted | the §4 plan seen from above; one deep view from the front door to the Library lamp |
| 3 · The self | the Salon's objects with made images; the examine view | a stranger can name the degrees and the papers after one visit |
| 4 · Journal | sync, front matter, the book reader, full markdown, read state | a test `.md` added to the site repo becomes a spine |
| 5 · Curator | the figure, subtitles, `curator.md`, room-aware suggestions | — |
| 6 · Camp | backdrop, props, the lean-to and phonograph, the flag; generated trees and grass deleted | the camp matches the foyer in finish |
| 7 · Niceties | footsteps, read-aloud highlighting, the candle, the piano, the sleep card | — |

Phase 1 comes first because it is the cheapest test of the whole thesis: if baked light does not move the present room toward the reference, the plan changes before anything is rebuilt.

## 14. Definition of done

A first-time visitor, unguided, in ten minutes: arrives at the fire, is greeted, finds the diplomas, has one essay read to them, asks one question and gets a true answer, and leaves able to say what Justin does. Five fixed cameras match the three reference frames in value and in palette. Nothing on screen looks generated.

## 15. Decisions for Justin

1. **Engine.** Keep the C++ engine and add baked light (recommended), or move the scene to an engine with global illumination built in and keep the bridges.
2. **Asset budget.** CC0 only, or allow made images for the paintings, diplomas and illustrations (recommended) — CC0 has no Belle Époque diplomas.
3. **The Curator's body.** A faceless figure by the fire (recommended), or the portrait alone.
4. **Language.** English interface, French for the names of things only (recommended) — today's `GRAMOPHONE : JOUÉ` goes.
5. **First rooms.** Foyer, Salon and Library first; Atelier and Camp second (recommended) — or all four at once.
6. **The two old-flavored texts.** Keep them verbatim in the journal (recommended), or remove them on the site.

## Sources

- [Manor — Clair Obscur Wiki](https://clair-obscur.fandom.com/wiki/Manor): rooms, the empty gold frame and Renoir's atelier, where journals are found.
- [The Manor — IGN guide](https://www.ign.com/wikis/clair-obscur-expedition-33/The_Manor): the foyer, the fireplace alcove, the piano.
- [Camp — Clair Obscur Wiki](https://clair-obscur.fandom.com/wiki/Camp): night on a cliff, the phonograph, writing in the journal, "go to sleep".
- [Renoir Dessendre / The Curator — Clair Obscur Wiki](https://clair-obscur.fandom.com/wiki/Renoir_Dessendre): the Curator's appearance and manner.
- [How Substance 3D powered the art of Clair Obscur: Expedition 33 — Adobe](https://blog.adobe.com/en/publish/2025/10/16/how-substance-3d-powered-art-clair-obscur-expedition-33): Carla Deveze on contrast, living paintings, the smart-material library.
- [Sandfall Interactive Clair Obscur: Expedition 33 Art Blast — ArtStation Magazine](https://magazine.artstation.com/2025/05/sandfall-interactive-clair-obscur-expedition-33-art-blast): Nicholas Maxson-Francombe on Belle Époque, theatre, and a UI native to the world.
