+++
title = "The drawing engine"
description = "3D engineering · the Atelier"
+++

Most websites ask you to scroll. This one asks you to walk through a door. The Atelier is an experiment in using a 3D space as a personal website, without making visitors give up actual pages, readable text, or links.

Dessendre is the engine underneath. It builds the rooms in C++, bakes the light natively, and renders the house with WebGL2 in the browser. The things on the workbench are as much about engineering as pictures: keeping the walking surface and its sound in agreement, making a room read in one glance, and leaving the brushwork where it helps.

## A clean-room Battlefield 1942 engine

I’m also building a modern engine as a drop-in replacement for Battlefield 1942. This is a clean-room compatibility project: the goal is to work with the original game’s data and observable behavior, not to reuse its engine code. I’m using it to learn modern C++, 3D systems and hardware acceleration. Compatibility is the target, not a claim that the replacement is ready.

[An earlier interactive experiment: the Qubit Simulator](https://github.com/JustinWoodring/qubit-simulator).
