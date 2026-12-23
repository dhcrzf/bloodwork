# Bloodwork

A system monitor written in [Blood](https://github.com/anomalyco/blood).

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

## License

[MIT](LICENSE)
