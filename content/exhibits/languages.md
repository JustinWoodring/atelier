+++
title = "Languages by Affection"
description = "Six favourites, from systems programming to browser interfaces."
+++

The cabinet holds six favourites, not a ranking. Some are represented by work in this house; others by a feature or idea worth a closer look.

## C++ — Drawing the house

The house and camp are drawn by Dessendre, a C++26 engine compiled to WebAssembly. The geometry and lighting code run in the browser rather than on a server. The C++26 notes in the writing archive look at which language features actually make the code clearer.

## Rust — Playback at the edge

Rust's ownership rules let the compiler check how values are shared and how long references can remain valid. In Slatron, the Rust player runs on the device connected to the screen: it caches media locally and controls playback through MPV.

## PHP — Circuits from Laravel

PHP can handle the web application without being the language that runs the scientific computation. **laravel-qiskit** puts a Laravel interface around work with quantum circuits, giving the framework a job beyond serving pages or database records.

## Swift — Absence in the type

Apple introduced Swift in 2014. A Swift `String?` can hold either a string or `nil`; code has to unwrap the optional or supply a default before using the value as a plain string. An absent value is part of the interface, not just a condition buried in the implementation.

## Lua — A language inside a host

Lua was created at PUC-Rio in Brazil in 1993. A host program can use Lua's C API to expose its own functions to scripts, or call back into a script. That makes it possible to change the rules of an application without rebuilding the application itself.

## React — Slatron’s dashboard

React is a JavaScript library, not a language. Components describe what the interface should show for given props and state. Slatron uses React for its management dashboard, separate from the Rust server that schedules media and the player that puts it on the screen.
