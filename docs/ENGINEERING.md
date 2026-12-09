# Engineering the Atelier

[Back to the Atelier README](../README.md)

The Atelier is Justin Woodring’s personal site and an experiment in representing information spatially. The same release contains conventional portfolio pages and a first-person house and camp. The house can give an article context or turn it into something you can try, while the article keeps its own URL and remains readable without the world.

This guide shows how those two forms fit together so other Dessendre authors can reuse the patterns without copying the portfolio. For the design intent, see [the concept brief](../CONCEPT.md); for a new world, start with [the engine’s authoring tutorial](https://github.com/JustinWoodring/dessendre/blob/main/docs/BUILDING_A_WORLD.md).

## What belongs where

| Layer | Owns | Start here |
| --- | --- | --- |
| **Dessendre** | Rendering, baked lighting, first-person input, overlays, journal reader, audio, and static web packaging. | [Engine architecture](https://github.com/JustinWoodring/dessendre/blob/main/docs/ARCHITECTURE.md) · [world contract](https://github.com/JustinWoodring/dessendre/blob/main/docs/WORLD_CONTRACT.md) |
| **Atelier world** | The camp and rooms, colliders and interactions, Curator, scene assets, arrival poses, and exhibit UI. | [`src/dessendre_world.cpp`](../src/dessendre_world.cpp), [`src/world.cpp`](../src/world.cpp), [`src/rooms.cpp`](../src/rooms.cpp), [`world.yaml`](../world.yaml), [`ui/`](../ui/) |
| **Atelier text site** | Canonical routes, portfolio pages, publishing metadata, and the reading page layout. It uses no engine runtime. | [`content/publishing.toml`](../content/publishing.toml), [`portfolio/`](../portfolio/), [`tools/publish_portfolio.py`](../tools/publish_portfolio.py) |

Start at `dessendre_world.cpp` when changing what the world does. Its `World` value names every hook:
`init` loads content, `buildStatic` places the house, `onAction` handles interaction IDs, and `tick` advances
live state. Keep conversions like `make_exhibit` separate from those hooks so they can be read without
holding the whole lifecycle in mind. For a new live data exhibit, see [Dessendre’s browser API](https://github.com/JustinWoodring/dessendre/blob/main/docs/BROWSER.md);
keep the ordinary text route independent of any optional service.

## One article, two entrances

Write an essay or research entry under [`content/journals/`](../content/journals/). Use its front matter for title, description, date, and tags. `blog/` entries go to the Essays shelf and `research/` entries to Research; `now.md` and `workshop.md` are separate journals. Put attachments next to the relevant entry and use relative links. The `portfolio/pages/` and `portfolio/projects/` directories are for the text site’s navigation and project summaries, not extra copies of articles.

The journal’s **stable ID** is its source path below `content/journals/`, without `.md`. Its **canonical URL** is separate and can use a different slug. Use `entry:ID` links in portfolio Markdown when linking to a journal. The publisher emits `atelier-content.json` for the correspondence, plus the Atom feed and sitemap. The world uses the same article source for the in-world Journal; the book adds saved reading position, a read ledger, and optional narration.

For a copy-only change, you don’t need the engine or a new light bake. From the Atelier checkout, with Python 3.11+:

```bash
python3 -m pip install -r tools/requirements-publishing.txt PyYAML==6.0.2
python3 tools/publish_portfolio.py --text-only --output .build/portfolio
python3 tools/check_portfolio.py .build/portfolio
python3 -m http.server 8099 --directory .build/portfolio
```

Open [localhost:8099/portfolio/](http://localhost:8099/portfolio/). `--text-only` omits links to the 3D entrance; use the [full build](../README.md#run-the-site-locally) to test handoffs between the house and text site.

## Worked example: the Slatron bench

The [Slatron article](../content/journals/blog/introducing_slatron.md) has ID `blog/introducing_slatron` and URL `/blog/introducing-slatron/`. Here’s how the bench connects to it:

1. [`src/rooms.cpp`](../src/rooms.cpp) places the physical bench and an `AC_CUSTOM` interaction with ID `HA_SLATRON`. [`src/dessendre_world.cpp`](../src/dessendre_world.cpp) handles it with `host.openPanel("slatron-workbench")`.
2. [`ui/slatron.js`](../ui/slatron.js) implements the interactive walkthrough and uses the article ID for its text link. The text publisher’s `[exhibits]` table in [`content/publishing.toml`](../content/publishing.toml) adds the reciprocal **Find it in the Atelier** link.
3. [`world.yaml`](../world.yaml) maps the same ID under `navigation.exhibits` to an authored approach pose. Opening `/?exhibit=blog%2Fintroducing_slatron` and choosing **Enter the Camp** brings the visitor to the workbench when the needed assets are ready.

For another exhibit, keep the article readable on its own. Give the room a clear approach, then test both directions: the text link reaches the intended object after Enter, and the object’s panel reaches the canonical article. Test closing the panel by button and Escape; the view should regain focus.

## Author and audit a room

- **Geometry and interaction:** [`src/world.cpp`](../src/world.cpp) owns the grounds, terrace, camp, and light rig; [`src/rooms.cpp`](../src/rooms.cpp) fits out the rooms. [`src/builders.h`](../src/builders.h) has reusable shapes for walls, openings, furniture, and fittings. Place visuals, colliders, seats, and interaction bounds together so the audit can catch misalignment.
- **Materials and lighting:** [`src/materials.cpp`](../src/materials.cpp) registers world materials. Dessendre’s bake reads the same scene and writes `assets/bake/probes.bin`. Fires and other selected lights are evaluated at runtime; polished marble and gilt lacquer can use screen-space reflections, which Lite mode skips.
- **Furnishings:** use metre-scale geometry, UVs and baked texture maps. For a static Blender prop, export to a fresh `assets_src/models/NAME` directory and pack it for the web:

  ```bash
  blender -b authoring/NAME.blend --python-exit-code 1 \
    --python "$DESSENDRE/tools/export_prop.py" -- assets_src/models/NAME
  python3 tools/pack_assets.py --model NAME
  ```

  Register the model in [`src/world.h`](../src/world.h), place it with `Room::inst`, and add it to `loading.bootModels` only if it’s needed at initial entry. Commit the packed model and record external sources in [the asset credits](../assets/SOURCES.md).
- **Curator:** edit skin and actions in [`authoring/curator.blend`](../authoring/curator.blend) (Blender 5.2). Keep the existing named bind joints and match the endpoints of looping actions. `blender -b authoring/curator.blend --python-exit-code 1 --python tools/export_curator.py` re-exports the checked-in skinned glTF and the runtime mesh and clips. Normal builds don’t need Blender. [`content/curator.md`](../content/curator.md) supplies the Curator’s lines, said verbatim, and the facts the engine retrieves by keyword for the text-based clerk and the browser-local model, which receives at most three records. A rule under `## From the brief` puts the paragraph holding its needle first, so map the questions visitors are offered to their paragraph there. Keep one topic per paragraph and leave out anything the Curator need not say; the model is shown that paragraph’s opening sentences and, for any other record, only the sentence that best matches the visitor’s words, so name the subject in the sentence that should answer. The character notes and rules of speech are kept in [`CURATOR.md`](CURATOR.md), where they are not indexed.
- **Documents:** edit [`content/honours/`](../content/honours/), then run `python3 tools/make_documents.py` to regenerate the Salon’s printed exhibits and label atlas. `build.sh` prepares these when their sources change. The Rune Journal’s worker is built separately and requested only when code is run.

Run `./lint.sh --plan` after moving scenery; the plans in `.build/lint/` show where collision and interaction bounds actually land. Run `./build.sh --bake` when geometry, furniture, or baked lighting changes. For runtime diagnosis, `window.__dessendre.info()` reports the current view and renderer information, and `window.__dessendre.view(n)` switches rendering debug views (`0` restores the lit view).

## Package and publish

`./build.sh` merges the versioned Dessendre bundle and the text build into `.build/site/`, then checks local links, entry routes, and assets. A link to a page the release stages later, such as `/qubit-simulator/`, passes only when that page is listed as `staged_routes` in [`content/publishing.toml`](../content/publishing.toml). The camp can start without the deferred model pack; the rest of the world starts loading when the visitor enters. The voice model is a separate download on supported browsers, and the text pages don’t request either pack.

The [Atelier workflow](../.github/workflows/portfolio.yml) checks the text routes, runs C++ formatting
and static analysis, checks catalog ordering, and builds against Dessendre `main` (or the optional
`DESSENDRE_REF` repository variable). The run summary records the actual engine revision. Its
`atelier-site` artifact contains the complete release: the Atelier at `/`, the text portfolio, the
older site routes that Atelier does not replace, and `/qubit-simulator/`. `/atelier/` redirects to `/`.

Production publishing runs only after both checks pass on `main`. Add `JUSTINWOODRING_ATELIER_SSH_KEY`
as an Actions repository secret in **JustinWoodring/atelier**. It must be the private key whose public
key is authorized for `justinwoodring@justinwoodring.com`; copying a rejected key will not work.
Main pushes publish automatically once the secret exists. To publish without another push, run
**Check and package the Atelier** on `main` with **Publish the checked build** selected. Pull requests
and ordinary manual runs only build a preview and do not need the secret.

The publisher uploads the checked artifact, including `.well-known/`, to a staging directory beside
`~/public/justinwoodring_site`. After unpacking succeeds, it replaces that entire directory, removing
stale files from older releases. It can also publish to an empty or missing site directory. It then
checks public pages against the artifact and checks the WASM MIME type. Keep HTTPS and directory indexes
enabled, revalidate HTML and the route manifest, and preserve the `v` query in the asset cache key.
