# Working on the Atelier

The Atelier is Justin Woodring’s site and portfolio, not the engine. Read the [engineering guide](docs/ENGINEERING.md) for the route from one Markdown source to a text page and an in-world exhibit. Keep the text routes useful without JavaScript, WebGL, voice, or a visit to the house.

## Where a change belongs

- `src/dessendre_world.cpp` connects the house to Dessendre’s `World` and `Host`. Put geometry and placement with the corresponding room or grounds, and keep article identity and date ordering in `src/content.cpp`.
- Reusable engine behavior belongs in [Dessendre](https://github.com/JustinWoodring/dessendre), not in a parallel Atelier implementation. Engine-independent exhibit UI stays in `ui/`. Shared article text lives in `content/journals/`, not copies in the website and world.
- Observe the existing scene’s metres, orientation and asset IDs. Keep visuals, collision, interaction bounds, and seats together when possible. Don’t hand-edit generated authoring exports or published HTML.

## C++ style and safety

Use C++26 with descriptive `snake_case` locals, fields and new functions. Preserve existing engine and scene interfaces where changing names offers no benefit. Spell out a domain type such as `World&`, `Host&` or `V3` if it helps a reader understand the expression; infer obvious iterator and result types with `auto`. Write one declaration per line and make units clear where readers might guess wrong.

Prefer initialized value types, RAII ownership, bounded views for parameters, and `std::optional`/`std::expected` for outcomes a caller needs to distinguish. Don’t keep views across a container mutation, use unchecked indices from input, or add a macro when a `constexpr` value or ordinary function works. Use named standard algorithms when they make the intent clearer; avoid extra passes and copies in the frame loop. Separate content conversion from world setup so each has a clear input and output.

## Checks

Use `./check_cpp.sh` with LLVM 23 and `DESSENDRE` pointing to a compatible engine checkout. Apply `.clang-format` to maintained files; don’t mix unrelated legacy reformatting with feature work. Use `./lint.sh --plan` for spatial changes and inspect the actual world in a browser. The [engineering guide](docs/ENGINEERING.md) gives the text-only publication check and the full site build. For a new exhibit, check the in-world and text links in both directions and keyboard focus after closing the panel.
