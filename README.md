# holdscroll

A tiny Linux x86_64 program: **hold the middle mouse button to scroll down continuously, at high speed.**

Useful when you need fast, repeated scroll-wheel inputs, for example in games or tools where a manual wheel is too slow.

## Features

- Hold the middle button to scroll down, release to stop
- Adjustable speed, from 1 to 5000 scrolls per second (default 200)
- Doesn't touch pointer movement or your other buttons
- One small C file, no dependencies
- Works on X11 and Wayland, since it works at the input-device level

## Requirements

- Linux (the ready-made binary is for x86_64; other architectures can build from source)
- A mouse with a middle button and a scroll wheel
- Root access (`sudo`), to read the mouse and create a virtual device

## Build

```bash
gcc -O2 -o holdscroll holdscroll.c
```

Or download the ready-made `holdscroll` from the Releases page.

## Use

```bash
chmod +x holdscroll
sudo ./holdscroll            # 200 scrolls per second
sudo ./holdscroll 500        # faster
sudo ./holdscroll 200 /dev/input/event5   # pick a specific mouse
```

Keep the terminal open while it runs. Press **Ctrl+C** to stop.

If it picks the wrong device, find yours with `sudo evtest` and pass it as the second argument.

## How it works

It watches your mouse (without taking it over) for the middle button. While the button is held, it sends scroll-down events through a separate virtual device called `holdscroll virtual mouse`. When it exits, the virtual device disappears.

## Limitations

- **The middle click still reaches other programs.** Holding it may start a browser's auto-scroll, or releasing it may paste on some desktops.
- **Scroll down only.**
- **Very high rates** may be too fast for some programs to keep up with.
- If `/dev/uinput` is missing, run `sudo modprobe uinput`.

## Fair play

Many games, speedrun leaderboards and anti-cheat systems treat macros and turbo inputs as cheating. Check the rules before using this anywhere that counts, because a ban is a real risk. You use it at your own risk.

## Safety

It runs with root privileges, so read the source (about 100 lines) before running it. It only reads the mouse and creates a scroll-only virtual device, and it doesn't use the network.

## Problems

Open an issue with your distribution, your desktop (X11 or Wayland), your mouse model and the exact message you see.

## Credits and license

The code was written with Claude, an AI model made by Anthropic.

Licensed under the [MIT License](LICENSE). Provided as is, without warranty.
