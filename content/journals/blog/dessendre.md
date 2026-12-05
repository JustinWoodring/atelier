+++
title = "Dessendre: A Web You Can Walk Through"
description = "Why I built a C++26 engine for the browser, and what I want to learn by giving information a place."
date = 2026-12-05
[taxonomies]
tags = ["systems", "web", "rendering"]
+++

I built Dessendre to make a room I could send someone as a link. I wanted the link to open a place with a floor, a door, and a few things worth walking over to. I didn’t need a game, but I did need a lot of the work a game engine already knows how to do.

Dessendre is that engine. I write the engine and the worlds it runs in C++26 and compile them to WebAssembly for the browser. Dessendre handles the WebGL2 renderer, the baked light, first-person keyboard and touch controls, collision, and the interactions that turn a piece of scenery into something you can use. [The Atelier](https://justinwoodring.com/portfolio/projects/atelier/) is a separate project: it’s my personal site and one of the worlds I built with the engine. The workbench, the shelves, and the Curator belong to that house. The code that makes it possible to walk up to the bench and use it belongs to Dessendre.

## What do we lose when everything is a page?

The web owes a lot to the rectangular documents and overlapping windows of early graphical desktops. A rectangle works wonderfully for reading prose, comparing numbers, and finding a line you saw yesterday. I don’t want to give it up. I do want to know what we lose when we inherit that shape and barely consider other ways of arranging information.

For me, a room adds **adjacency**. I can see what someone put next to a thing and decide whether to follow the connection. In the Atelier, the quantum simulator is an orrery, and a painting of an orrery hangs on the wall. The painting doesn’t explain a qubit; it tells you something about why I reached for that object to represent one. At the Slatron bench, three drawers trace a TV scheduling project from sketch to release. The article can explain why the first design failed. The bench lets you hold the app’s SQLite write lock and watch the other writer get blocked in a reconstruction of that failure.

I also care about what a visitor can do without a page telling them where to go next. In [the Parlour](https://justinwoodring.github.io/dessendre/), the starter world, there’s a book to read, a light switch to try, and a rotary telephone that calls the Host. None of these needs a score or a quest. They borrow the same pieces a game uses—movement, lighting, and interaction—but the point is to show how a room works. I can imagine using the same pieces to teach the layout of a laboratory or to put a machine’s explanation beside the part it describes, rather than on the next slide.

## Keep the ordinary link

Walking is not the right way to find everything. If someone sends me a paragraph to read, I don’t want to download a house and find a shelf first. I keep canonical text routes for the Atelier’s writing so a browser without JavaScript or WebGL can read it, and so a link can still take you straight to the article. This article starts from the same Markdown in both places. The text page can point you to the north-wall display; the display opens the article in the Journal. Neither entrance has to pass through the other.

You can [read this article on the text site](https://justinwoodring.com/blog/dessendre/), [visit the Parlour](https://justinwoodring.github.io/dessendre/), or [browse the Dessendre source](https://github.com/JustinWoodring/dessendre). If you want to make a room, start with [Build a World](https://github.com/JustinWoodring/dessendre/blob/main/docs/BUILDING_A_WORLD.md) and the [world contract](https://github.com/JustinWoodring/dessendre/blob/main/docs/WORLD_CONTRACT.md). The [Atelier engineering guide](https://github.com/JustinWoodring/atelier/blob/main/docs/ENGINEERING.md) shows how I connect an in-world object to an ordinary page.
