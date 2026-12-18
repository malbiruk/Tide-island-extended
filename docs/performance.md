# Performance

At rest, with nothing playing:

| | Memory (PSS) | CPU time per minute | Wakeups per second |
| --- | --- | --- | --- |
| flotsam 0.1.0 | 140 MiB | 28 ms | 2 |
| waybar 0.14.0 | 32 MiB | 13 ms | 1 |
| noctalia 5.8.0 | 213 MiB | 77 ms | 7 |
| Dux Modular Shell 2.1.2 | 461 MiB | 154 ms | 37 |
| Quickshell 0.3.2 with one empty window | 87 MiB | 0 | 0 |

- Opening the panels adds about 30 MiB, which stay after they close. It doesn't grow further: 168 MiB after the first round of panels, 172 MiB after the sixth.
- An hour with a track playing and notifications coming in ended at 158 MiB.
- While sound plays and the bars next to the track move, flotsam uses 13 % of one core. That is without a GPU.
- noctalia and Dux Modular Shell also have a lock screen, idle handling, an app launcher and wallpapers, which flotsam leaves to other programs. `swayidle` adds 1.4 MiB and no
  CPU time. `swaylock` runs only while the screen is locked, and takes 3.4 MiB then. Both were measured in a Fedora 43 container with sway.

Measured in December 2026 in a virtual machine (4 cores of a Ryzen AI 9 HX 370, 4 GiB) with Fedora 43, driftwm 0.23.0 and one 1920x1080 display. It has no GPU, so everything is
drawn by the CPU, and the memory for that counts too. Each program ran alone in a fresh session with its default settings, noctalia offline and without telemetry. Memory is the PSS of all its processes, which splits shared memory among the programs that use it. noctalia and
Dux Modular Shell ran on Arch's newer libraries (Qt, Mesa), where the empty Quickshell window takes 154 MiB.
