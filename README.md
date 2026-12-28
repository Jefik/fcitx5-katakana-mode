# fcitx5-katakana-mode

A [fcitx5](https://github.com/fcitx/fcitx5) addon that commits the hiragana you type as katakana, so you can stay in hiragana input and still write katakana. It works with any input method (Mozc, Anthy, SKK, …) and leaves kanji alone.

| Typed | `Full` (default) | `Half` | `NoSmall` |
|---|---|---|---|
| ちょっと待ってください | チョット待ッテクダサイ | ﾁｮｯﾄ待ｯﾃｸﾀﾞｻｲ | チヨツト待ツテクダサイ |
| ゐる・こゝろ | ヰル・コヽロ | ヰﾙ・ｺヽﾛ | ヰル・コヽロ |
| ちょっと, then F6 | ちょっと | ちょっと | ちょっと |

## Modes

**Ctrl+Shift+F6** cycles through the modes, in this order. Which ones it visits is configurable.

| Mode | Commits |
|---|---|
| `Hiragana` | everything unchanged |
| `Full` | fullwidth katakana |
| `Half` | halfwidth katakana |
| `NoSmall` | fullwidth katakana with small kana written full size, as before 1946 |

The mode is saved and shown in a short notification. The shortcut isn't passed on to the application. The preedit and candidates are shown converted too.

Only hiragana is changed: katakana you convert with F7 stays as it is. `ゟ` becomes `ヨリ`. `NoSmall` changes the script, not the spelling: type `けふ` to get `ケフ`.

### Halfwidth

Halfwidth katakana has no `ヰ ヱ ヽ ヾ`, which stay fullwidth, and no small `ヮ ヵ ヶ`, which become `ﾜ ｶ ｹ`. A `ー` after a converted kana becomes `ｰ`.

Voiced kana get the spacing marks `ﾞ ﾟ` (`ﾀﾞ`), as other IMEs write them. With [fcitx5-halfwidth-dakuten](https://github.com/Jefik/fcitx5-halfwidth-dakuten) installed, they become combining marks (`ﾀ゙`).

## Typing hiragana

Press **F6** or **Ctrl+U** (Mozc's *convert to hiragana*) and the next commit stays hiragana, whether you press Enter or keep typing. It is undone by F7-F10, Ctrl+I/O/P/T, Space, Henkan, Up/Down, Escape, BackSpace or a focus change, and if the key after F6 doesn't commit. Ctrl+Shift+F1-F12, which other addons such as [fcitx5-kyujitai](https://github.com/Jefik/fcitx5-kyujitai) use as shortcuts, don't count.

Mozc's F6 converts only the focused segment, but the whole commit is let through.

## Settings

In fcitx5-configtool: *Addons* → *Katakana Mode* → *Configure*. They are stored in `~/.config/fcitx5/conf/katakanamode.conf`. For Mozc's Kotoeri keymap, set the hiragana key to Ctrl+J.

## Install

Install the build dependencies:

| Distribution | Command |
|---|---|
| Arch, CachyOS, EndeavourOS, Manjaro | `sudo pacman -S --needed base-devel cmake fcitx5` |
| Debian, Ubuntu | `sudo apt install cmake g++ libfcitx5core-dev libfcitx5config-dev libfcitx5utils-dev fcitx5-modules-dev` |
| Fedora | `sudo dnf install cmake gcc-c++ fcitx5-devel` |

Build and install:

```sh
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr && cmake --build build && sudo cmake --install build
```

If you had the Lua version, delete `addon/katakanamode.conf` and `lua/katakanamode/` in `~/.local/share/fcitx5/`, which would take precedence.

Restart fcitx5 from its tray menu or with `fcitx5 -rd`. If KWin started it (Plasma Wayland, *Virtual Keyboard* setting), toggle that setting or log out and back in.

To check, type `ちょっと` and press Enter: you should get `チョット`.

To uninstall, delete the files listed in `build/install_manifest.txt` (and the settings file) and restart fcitx5. To disable it, untick *Katakana Mode* in fcitx5-configtool → *Addons*.

## Limitations

- Every commit is converted, including text from other fcitx5 addons such as the clipboard.
- The hiragana keys are guessed from the keys you press, so other keymaps may need different hiragana and cancel keys in the settings.

## Development

```sh
cmake -B build && cmake --build build && ctest --test-dir build
```
