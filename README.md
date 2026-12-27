# Norland Population Mod

Unofficial mod for [Norland](https://store.steampowered.com/app/1857090/). It adds a **Mod** button to the main menu, where you choose how strong the overpopulation penalty is, from none to much harsher than the normal game. A checkbox turns the mod on and off.

![The Mod window in the main menu](images/mod-window.jpg)

The picture shows it together with the [Family Mod](https://github.com/Shinebayr2005/norland-family-mod). Each works without the other.

Works only with game version **0.6157.10308.0** (Steam). On any other version it stays inactive.

Players: installation steps and all levels are in [README.txt](README.txt), in English and Mongolian.

## How it works

The mod is a `version.dll` placed next to `Norland.exe`. It passes the normal Windows calls on to the real `version.dll` and changes three game functions in memory while the game runs. No game file is changed, and it does not connect to the internet.

| File | Purpose |
|---|---|
| `src/mod.c` | The levels and the overpopulation rules |
| `src/common.h` | Shared code: the Mod button, the window, saving, and loading |
| `src/version.def` | The functions `version.dll` has to provide |

## Build

You need `clang`, `ld.lld` and `llvm-dlltool` (LLVM), and a shell such as Git Bash.

```sh
cd src
LLVM=/path/to/llvm/bin sh build.sh
```

The result is `dist/version.dll`.

## Adding another mod to the same window

Mods that include `common.h` share one Mod button and window. Each adds a title with a checkbox and its settings below it: `add_row(&TITLE,1,hint)`, then `add_row(&SETTING,2,hint)`. The hint is the text shown when the mouse is held over the line; its first line is the title. Every mod needs its own DLL name, because two files with the same name cannot be in the game folder. There is room for 8 lines in all. Do not change `Hub` or `Row` in `common.h` without also raising the number in `HUB_NAME`.

## After a game update

The addresses in the code are for one exact game version. After an update they have to be found again, and the version check in `supported()` changed. Do not just remove the check: the game could crash.

## Credits

The code was written with Claude (Anthropic). Norland is made by Long Jaunt. This project is not made or supported by them and includes no game code.

## License

[MIT](LICENSE)
