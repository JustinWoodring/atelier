+++
title = "Slatron"
description = "Distributed TV scheduling and digital signage in Rust."
+++

Slatron lets me run a TV station from my own media. A central server manages schedules and libraries, edge players cache media and handle playback, and a dashboard ties them together. It grew out of a prototype in which competing processes kept locking one SQLite database.

- [Build notes](entry:blog/introducing_slatron) — how I designed, built, and packaged the distributed system.
- [Slatron v1.1](entry:blog/this_week_in_slatron_v1-1) — the later work on voice synthesis and scheduling.
- [Source and releases](https://github.com/JustinWoodring/slatron)
