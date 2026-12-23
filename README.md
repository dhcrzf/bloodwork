# Bloodwork

A system monitor in a window, for Linux: what `top`, `htop` and `btop` show, drawn on the GPU. Written in [Blood](https://github.com/anomalyco/blood).

- CPU use over time, and a row per thread showing which ones are busy and when
- Memory, swap, NVIDIA GPU load and VRAM, network, disks, free space, temperatures and fans
- Processes with their recent CPU use and VRAM: sort, filter, view as a tree, quit, force quit, pause and resume
- Colors from the current [Omarchy](https://omarchy.org) theme, changing when it does

## Build

Needs Linux on x86-64, [Blood](https://github.com/anomalyco/blood) 0.0.20, `clang`, `git`, `curl` and `unzip`.

    bin/build      # build/bloodwork; the first run downloads the dependencies into vendor/
    bin/install    # also adds it to ~/.local/bin and the app launcher

## Keys

| Key | Does |
|---|---|
| `↑` `↓` or `j` `k`, `Page Up` `Page Down` | Select a process |
| `/` or `Ctrl+F` | Filter by name, command, user or pid. `Enter` keeps it, `Esc` clears it |
| `c` `m` `g` `n` | Sort by CPU, memory, VRAM or name. Again to reverse |
| `t` | Tree |
| `x` or `Delete` | Quit the selected process, after asking |
| `p` | Pause the readings |
| `q` | Close |

A process's CPU is a share of one thread, so one busy on four threads reads 400.

## Code

`app/parse.blood` reads the text of `/proc` files, `sample.blood` takes a reading on its own thread, `state.blood` handles input, and `view.blood` draws. `app/native/host.c` asks NVIDIA's library about the GPU. Run the tests with `blood test app`.

## License

[MIT](LICENSE)
