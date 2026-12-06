# The Atelier

[![Atelier CI](https://github.com/JustinWoodring/atelier/actions/workflows/portfolio.yml/badge.svg?branch=main)](https://github.com/JustinWoodring/atelier/actions/workflows/portfolio.yml) · [Website](https://justinwoodring.com) · [Engineering guide](docs/ENGINEERING.md)

**The Atelier is my personal website and portfolio, built as a place you can walk through.** I’m Justin Woodring. My projects, research, and writing live here as ordinary web pages and as objects in a Belle Époque house. You can read an article directly, or find it on a shelf, at a workbench, or under a lamp.

The web inherited the early 1990s model of linked documents. It’s still a good way to read and share information, but it doesn’t have to be the only way to experience it. **What changes when information has a place?** In the Atelier, a room establishes context before you open a document, objects can sit alongside related work, and a workbench lets you try an idea instead of just reading about it.

The house uses [Dessendre](https://github.com/JustinWoodring/dessendre), a separate C++26/WebGL2 engine. It borrows the first-person language of games, but it’s a website first: you don’t have to walk through the house to follow a link. The 3D world is a proof of concept for representing information spatially alongside flat pages, not replacing them.

![The Atelier entrance card over a snowy camp and lamplit terrace](docs/screenshots/entry.webp)

## Two ways in

- **Read the site.** The text portfolio includes projects, essays, research, and my résumé. It works without JavaScript or WebGL and has normal, shareable URLs.
- **Enter the camp.** Start by the bonfire, explore the house, and stop wherever something catches your eye. The Slatron workbench, for example, turns [a systems article](content/journals/blog/introducing_slatron.md) into an interactive exhibit. If 3D cannot load, the landing card still links to the text site.

| If you go exploring | What to try |
| --- | --- |
| **Camp** | Start with *A First Visit* on the lamplit table, brew coffee with the Belgian balance siphon, or try Lua in the Rune Journal. |
| **Foyer** | See Justin and Dahlia’s portraits above the hearth, play the piano, or talk to the Curator at his desk. |
| **Salon d’honneur** | Look through degrees, a patent, research posters, and the résumé. |
| **Atelier** | Find the Dessendre engine exhibit, try the Slatron workbench, or explore the Qubit Simulator orrery. |
| **Library** | Open the Journal at the reading stand or pick a book from the shelves. |

Use **WASD** or the arrow keys to walk, click the view to look with the mouse (or use **Q/F** and **Page Up/Down**), and press **E** to interact. **R** opens Rooms & Settings, **C** calls the Curator, **N** opens the Rune Journal, and **Esc** goes back or releases mouse look. On touch, drag the movement pad to walk and the scene to look.

Lo-fi is on by default. Curator voice starts off on iOS and Android and on elsewhere; you can change either setting before entering. Voice runs locally and may download about **1.6 GB** on a WebGPU device. Subtitles and the text-based Clerk don’t need it. Lite mode and reduced-motion support are also available.

![The foyer’s gilt walls and checker-marble floor frame the library arch](docs/screenshots/foyer.webp)

The Camp and the Manor of *Clair Obscur: Expedition 33* inspired the setting. See the [design brief](CONCEPT.md) for how that idea became a portfolio.

## Run the site locally

Download `atelier-site` from a successful [GitHub Actions run](https://github.com/JustinWoodring/atelier/actions/workflows/portfolio.yml) to try the combined site without compiling. Unpack it and serve its root over HTTP.

To build from source, install **Emscripten** (6.0.13 in CI), **Clang** (LLVM 23 in CI), and **Python 3.11+**. On Linux, install Liberation Serif for document generation. From the Atelier checkout, point `DESSENDRE` at a current engine checkout:

```bash
export DESSENDRE=/path/to/dessendre
python3 -m pip install -r "$DESSENDRE/tools/requirements.txt" -r tools/requirements-publishing.txt numpy pillow pymupdf
./build.sh
python3 -m http.server 8099 --directory .build/site
```

Open [localhost:8099](http://localhost:8099) for the house or [localhost:8099/portfolio/](http://localhost:8099/portfolio/) for the text entrance. Both build from this checkout without the legacy site. The CI artifact also includes the legacy routes and Qubit Simulator. See [production publishing](docs/ENGINEERING.md#package-and-publish) for deploy setup.

## Use the Atelier as a reference

The [engineering guide](docs/ENGINEERING.md) follows a piece of content from Markdown to the browser and the world, shows how the Slatron exhibit is wired, and covers scene authoring, asset packing, and publication. Start there if you want to understand this project. If you want to **build your own world**, start with [Dessendre’s Parlour template and quickstart](https://github.com/JustinWoodring/dessendre#build-your-first-room), not a copy of this portfolio.

For C++ changes, run `./check_cpp.sh` with LLVM 23 and see [AGENTS.md](AGENTS.md) for conventions. GitHub Actions runs the C++ checks alongside the text and world builds; the full build job records which Dessendre revision it tested.

For an Atelier-specific bug, use [Atelier issues](https://github.com/JustinWoodring/atelier/issues). If it also happens in the Parlour or another world, report it to [Dessendre](https://github.com/JustinWoodring/dessendre/issues) with a small reproduction.

## License and credits

Atelier’s original software and associated documentation are [MIT-licensed](LICENSE). Portfolio essays, research, publications, and personal materials are not covered by the software license. Third-party assets retain their own terms; see the [asset credits](assets/SOURCES.md) and the [Lua license](vendor/LUA-LICENSE). Recorded footfalls are CC0: [Fantozzi / qubodup](https://opengameart.org/content/fantozzis-footsteps-grasssand-stone) and [TinyWorlds](https://opengameart.org/content/different-steps-on-wood-stone-leaves-gravel-and-mud).
