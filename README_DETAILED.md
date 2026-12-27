<p align="center">
  <img src="assets/logo.png" alt="EzHEN" height="128" width="128"/>
</p>

<p align="center">
  <b>EzHEN</b><br/>
  All-in-one HEN and Toolbox for PlayStation 5
</p>

<p align="center">
  <b>Detailed guide</b>
  ·
  <a href="README.md">Quick start</a>
</p>

<p align="center">
  <b><a href="#features">Features</a></b>
  ·
  <b><a href="#running">Running</a></b>
  ·
  <b><a href="#building">Building</a></b>
  ·
  <b><a href="#configuration">Configuration</a></b>
  ·
  <b><a href="#sponsorship">Sponsorship</a></b>
  ·
  <b><a href="#acknowledgments">Acknowledgments</a></b>
</p>

---

<p align="center">
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg" alt="license"/></a>
  <img src="https://img.shields.io/badge/Platform-PlayStation%205-003791?style=flat&logo=playstation" alt="PlayStation 5"/>
  <img src="https://img.shields.io/badge/C-00599C?style=flat&logo=c&logoColor=white" alt="C"/>
  <img src="https://img.shields.io/badge/C++-00599C?style=flat&logo=cplusplus&logoColor=white" alt="C++"/>
  <img src="https://img.shields.io/badge/Build-CMake-064F8C?style=flat&logo=cmake" alt="CMake"/>
</p>

<p align="center">
  EzHEN is a modular set of PS5 payloads. Its entry ELF prepares the system and injects<br/>
  the ShellUI Toolbox, which provides monitoring, cheats, user payloads, and background services.
</p>

<p align="center">
  <img src="assets/screenshot_01.png" alt="EzHEN main interface entrance"/>
</p>

<p align="center">
  <img src="assets/screenshot_02.png" alt="EzHEN game monitor bar"/>
</p>

<p align="center">
  <img src="assets/screenshot_03.png" alt="EzHEN Toolbox"/>
</p>

<br>

# Features

For jailbroken PS5, EzHEN provides a self-made environment that can be used daily and is easy to maintain.

- **ShellUI Toolbox** — Injects the settings page of PS5 ShellUI
- **System preparation** — Elevate privileges, remount file system, block system update partition
- **fSELF / fPKG** — use your own loaded kstuff; EzHEN is no longer embedded and no longer pulls it up on startup
- **Plugin Runtime** — discover, verify, start, stop and delete plugins with descriptors ELF
- **PS5 FTP Server** — provided by the optional external `ezHEN-ftpsrv-plugin`
- **ShadowMount+** — provided by optional external `ezHEN-shadowmountplus-plugin`
- **Remote Play Matchmaking** — Enable the PS5 native Remote Play service in the network menu, generate a matchmaking PIN and register the client
- **User Payload Management** — Start and stop normal `.elf` payloads added by users, optionally start automatically
- **Game Monitor Bar** — Displays FPS, CPU, GPU, memory, temperature and network information in-game
- **Cheats** — Local JSON, SHN, MC4 and ShnExt files located in `/data/EzHEN/cheats/`, which can be switched on and off while the game is running
- **Game Patch (XML)** — Independent of the cheat menu and life cycle, the `PS-Game-Patch` XML file for `/data/EzHEN/patches/xml/` persists the switch state in `/data/EzHEN/patches/state/` and automatically takes effect when starting the game
- **Force 120Hz Output** — Optional global switch (off by default), unlocks `kHFR`/`kVRR` application properties in `SceShellCore` and forces `120Hz` VideoOut output when the game starts (this technical solution is not original to EzHEN, derived from [illusionyy/ps-patch-system](https://github.com/illusionyy/ps-patch-system))
- **Console Tools** — account activation, external hard drive, Title ID, fans, shortcuts and game options
- **DPI v2** — provided by the optional external `ezHEN-dpiv2-plugin`
- **Application Jailbreaking** — Whitelisted homebrew software can request privilege escalation through the daemon sandbox FIFO
- **Resumable Runtime** — Key daemons and tool daemons are separated; the main process can pull up tool processes
- **Unified configuration** — Toolbox and daemon process share a version numbered `config.ini`

EzHEN does not have built-in kernel vulnerabilities. First boot still requires `elfldr` on external **9021**.
It will then start its own private **9020** loader to load subsequent ELF and user payloads.

<br>

# Running

### Running requirements

1. A jailbroken PS5
2. A listener **9021**, external [PS5 `elfldr`](https://github.com/ps5-payload-dev/elfldr) for first boot

### Load EzHEN

1. Run the kernel exploit and start the external `elfldr` service.
2. Send `EzHEN.elf` using the loader provided by the vulnerability loader.
3. Load kstuff yourself first, and then send EzHEN. It will stop and prompt when no kstuff is detected.
4. Open PS5 settings and enter the EzHEN toolbox.

Startup occurs in a fixed sequence. After the first boot, EzHEN uses its own
`ez_elfldr.elf` (port **9020**), **9021** only as compatibility fallback.
```text
EzHEN.elf → bootstrapper → ez_elfldr.elf (:9020) → util.elf → daemon.elf → Toolbox
```
External plugins are discovered and started by the daemon. You have to load kstuff yourself first, EzHEN will not load it for you. If it is not detected when starting, it will stop here and no longer go down.

### FTP server

FTP by independent
FTP plugin
provided. After installing it as `/data/EzHEN/plugins/FTPS00001.elf`, EzHEN will automatically discover
and start; the plug-in dynamic settings page provides activation, port and restart control. The plugin retains the upstream `ftpsrv`
`KILL`, `SELF`, `SCHK`, `MTRW`, `AUTHID` and other commands (subject to firmware support).

### ShadowMount+

ShadowMount+ consists of optional external
ShadowMount+ plugin
provided. After installing ELF with descriptor to `/data/EzHEN/plugins/`, the daemon will be responsible
Discover, start, stop, replace and delete; plug-in dynamic page provides immediate scanning operations. it depends on
Your own `kstuff`, with own options stored in `/data/shadowmount/config.ini`.

### DPI (Network Package Installer)

DPI v2 consists of an optional external
DPI v2 plugin
provided. After installing it as `/data/EzHEN/plugins/DPIV00001.elf`, EzHEN will automatically discover
and start; the plug-in dynamic settings page provides activation, API port, WebUI port and restart control. The browser is still
Installation operation interface, retaining multi-part upload, queue management, temporary file reuse and SSE real-time progress. Default WebUI
The address is `http://<console>:12800`.

### Remote play

Remote Play pairing is located in **Toolbox → Network → Remote Play**.
The current account must have been activated; if it is not activated, EzHEN will prevent entry to the remote play page and prompt you to go
**Toolbox → Account → Account Activation**. After the account is activated, EzHEN will enable remote play registry settings and display
Pairing PIN. Keep the page open and enter the PIN into the official Remote Play client; EzHEN will call the PS5
Native Remote Play service confirms registered devices.

This feature is only responsible for pairing and device registration. Video streaming and client transfers are still handled by Sony's native Remote Play service.

### Payload

Put the independent payload into:
```text
/data/EzHEN/payloads/
```
Only plain `.elf` is supported. Automatic startup can be turned on in the toolbox; EzHEN will write a
The `.auto_start` file of the same name remembers this selection.

All `.elf` filenames use the same payload page, loader and autostart process. Already has a valid PID
The recorded user payload will remain running, and subsequent startup and auto-start requests will be skipped directly.
EzHEN plugins are a separate category and should be placed in `/data/EzHEN/plugins/`.

### Cheat

Put the cheat files in the same directory. The file name is `TITLEID_VERSION`, the process name and the 8-digit hexadecimal `SOURCE_ID` can be omitted:
```text
/data/EzHEN/cheats/<TITLE_ID>_<VERSION>[_<PROCESS>][_<SOURCE_ID>].json
/data/EzHEN/cheats/<TITLE_ID>_<VERSION>[_<PROCESS>][_<SOURCE_ID>].shn
/data/EzHEN/cheats/<TITLE_ID>_<VERSION>[_<PROCESS>][_<SOURCE_ID>].mc4
/data/EzHEN/cheats/<TITLE_ID>_<VERSION>[_<PROCESS>][_<SOURCE_ID>].ShnExt
```
`SOURCE_ID` is used only to identify the physical source. Files without `PROCESS` are universal sources; files with process names only match the corresponding process. Multiple JSON, SHN, MC4, ShnExt sources for the same game, version and process are loaded simultaneously.

Cheatfinger loads from disk. When the file is changed, it will be reloaded without restarting the entire process.

`DOWNLOAD_CHEATS` will download the cheat repository ZIP through HTTPS, decompress the `cheats/` subtree, and then copy the files in `json/`, `shn/`, `mc4/` into the above directory according to their original names; the temporary ZIP will be cleaned after the synchronization is completed. The mirror is controlled by `[cheats] mirror`: `auto` uses cnb.cool for Simplified Chinese and GitHub for other regions.

### Game Patch (XML)

The life cycle of game patches and cheats are different (cheats only take effect when the game is running, while patches need to be pre-configured by the game and automatically take effect every time the game is started), so they are split into independent menus and independent storage directories:
```text
/data/EzHEN/patches/xml/<TITLE_ID>.xml
/data/EzHEN/patches/xml/<TITLE_ID>_<VERSION>.xml
```
- **Import and state persistence**: Supports directly placing `.xml` in `PS-Game-Patch` format into the above directory or importing it through the built-in file manager (online synchronization is not available for the time being). The switch state of each game is saved in `/data/EzHEN/patches/state/<TITLE_ID>.json`.
- **Operation entrance**: You can view and preset patches in **Toolbox → Games and cheats → Game patches (XML)**, or select the game icon on the PS5 main interface and press `Options` to enter **★ EzHEN game patches**; patches that are enabled when the game is not running will be automatically applied the next time the game is launched (`BigAppStarted`), and can also be switched on and off in real time while the game is running.
- **Format support**: Match metadata by `TitleID` and `AppVer` of the current game (supports comma-separated version list and `mask` wildcard version). Direct address types support `byte`, `bytes16/32/64`, `bytes` (up to 1024 bytes), `float32/64`, `utf8` and `utf16`; feature code types `mask` and `mask_jump32` support two-digit hexadecimal byte pairs, `?`/`??` wildcards and signed `Offset`, where `mask_jump32` requires that the source signature uniquely matches the exact `Target` code hole within the executable scope and `Size >= 5`. Integer values ​​support decimal, `0x`/`#`/`$` prefixes, and `PS-Game-Patch` common unprefixed hex. When the patch is turned off, the original bytes saved before enabling it will be restored; if the target bytes in the memory have been modified by other means, overwriting will be refused.

<br>

# Building

### Dependencies

| Dependencies | Usage |
| --- | --- |
| [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) | Prospero compiler, target header files, runtime library and CMake packaging |
| CMake 3.20+ and Ninja | Configure and build the entire payload |
| Clang/LLVM | Compile `x86_64-sie-ps5` target |
| Python 3 | Generate i18n directory and LZMA package bootstrapper |
| `rsvg-convert` or ImageMagick | Rasterize SVG menu icons |
| Git | Check out the source code |

### Complete build
```shell
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
./scripts/build.sh --jobs 8
```
The script configures the project and builds the entire embedding chain in the desired order. kstuff will not be downloaded or included in the payload.

Use Docker for reproducible builds:
```shell
docker compose build ezhen-build
docker compose run --rm ezhen-build
```
### Common options

| Options | Description |
| --- | --- |
| `--build-type Debug\|Release` | Select CMake build type |
| `--build-dir <path>` | Override the default `build/` directory |
| `--cache-dir <path>` | Override `.cache/dependencies/` |
| `--stub-missing` | Reserved for compatibility; no external ELF will be put in |
| `--skip-unpacker` | Stop after building bootstrapper |

Run `./scripts/build.sh --help` to see the full list of options.

### Build product

| Path | Description |
| --- | --- |
| `build/bin/EzHEN.elf` | The final payload sent to the host |
| `build/bin/bootstrapper.elf` | Uncompressed bootstrapper |
| `build/bin/bootstrapper.elf.lzma` | bootstrapper embedded in the final payload |
| `build/bin/daemon.elf` | Key daemon process |
| `build/bin/util.elf` | Tool daemon |
| `build/bin/shellui.elf` | Toolbox injection payload |
| `build/lib/*.a` | Static library in this repository |

Build products are in `build/`. Downloaded dependencies are cached in `.cache/dependencies/`.
Products will not be written to `source/`.

### Test

Host-side testing covers configuration, IPC, payload auxiliary logic, cheat analysis, relocation, toolbox routing and shared platform code:
```shell
make -C source/util/tests clean
make -C source/util/tests test -j8
```
Keystone needs to be found when testing on the link host side (automatically detected through `pkg-config` or `/opt/homebrew`, `/usr/local`, `/usr` by default, or `KEYSTONE_PREFIX=...` can be passed in manually). On Linux, run `scripts/install-libkqueue.sh` first. The `libkqueue` that comes with the distribution version can be compiled, but the newly created files will not be reported when the directory is monitored, and the directory monitoring test will fail.

<br>

# Configuration

EzHEN reads and writes the same configuration in the following two places:
```text
/data/EzHEN/config.ini
/user/data/EzHEN/config.ini
```
Most options can be changed in the toolbox. The configuration format is `schema_version=1`.
If there is no configuration file yet, EzHEN will press [`config.ini.example`](config.ini.example)
Write an annotated default file.

The custom PKG installer saves configuration in the `[pkg]` section as comma-separated `pkg.search_paths` (scan directories) and `pkg.quick_paths` (commonly used shortcut directories). Installation progress is displayed by the PS5 system installer. Support for packages with different firmware still needs to be verified on the host machine.

| Configuration items | Default values | Available values |
| --- | --- | --- |
| `meta.schema_version` | `1` | `1` |
| `toolbox.language` | `system` | `system`, `zh-Hans`, `zh-Hant`, `en`, `ja`, `ko`, `fr`, `de`, `it`, `es`, `pt-BR`, `pt-PT`, `pl`, `ru`, `ar`, `th`, `nl`, `fi`, `sv`, `da`, `no`, `tr`, `cs`, `hu`, `el`, `ro`, `vi`, `id`, `uk` |
| `pkg.search_paths` | `/data/EzHEN/pkgs` | Comma-separated `/data` or `/mnt` absolute paths (max 8) |
| `pkg.quick_paths` | `/data/EzHEN/pkgs,/data/pkg,/data,/data/downloads` | Commonly used shortcut directories separated by commas (up to 8; leave blank to disable) |
| `startup.open_after_load` | `none` | `none`, `home_menu` |
| `home_screen.show_title_ids` | `false` | `true`, `false` |
| `game_menu.show_ezhen_options` | `true` | `true`, `false` |
| `display.force_120hz` | `false` | `true`, `false` |
| `rest_mode.resume_reinject_delay_seconds` | `10` | `0` to `255` seconds |
| `cheats.mirror` | `auto` | `auto`, `github`, `cnb` |
| `app_jailbreak.debug_notifications` | `false` | `true`, `false` |
| `cooling.fan_control` | `automatic` | `automatic`, `temperature_threshold` |
| `cooling.temperature_threshold_celsius` | `77` | `0` to `100` |
| `overlay.enabled` | `true` | `true`, `false` |
| `overlay.background` | `true` | `true`, `false` |
| `overlay.edge` | `top` | `top`, `bottom` |
| `overlay.align` | `center` | `left`, `center`, `right` |
| `overlay.font_size` | `medium` | `small`, `medium`, `large` |
| `overlay.order` | `fps,cpu,gpu,memory,ip,fan` | Comma separated list of `fps`, `cpu`, `gpu`, `memory`, `ip`, `fan` |
| `overlay.show_cpu` / `overlay.show_gpu` / `overlay.show_memory` / `overlay.show_fps` | `true` | `true`, `false` |
| `overlay.cpu_usage_mode` | `average` | `average`, `per_core` |
| `overlay.show_ip_address` | `false` | `true`, `false` |
| `shortcuts.cheats_menu` | `off` | `off`, `r3_l3`, `l2_triangle`, `long_options`, `long_share`, `share` |
| `shortcuts.toolbox` | `off` | `off`, `l2_r3`, `long_share`, `share` |

### Runtime data

| Path | Purpose |
| --- | --- |
| `/data/EzHEN/payloads/` | User payload ELF |
| `/data/EzHEN/plugins/` | EzHEN plug-in ELF with descriptor |
| `/data/EzHEN/cheats/` | cheat file |
| `/data/EzHEN/cheats_tmp/` | HTTPS ZIP and unzipped temporary files (clean after synchronization) |
| `/data/EzHEN/EzHEN.log` | Main operation log |
| `/data/EzHEN/EzHEN_crash.log` | Retained daemon crash signal and traceback log |
| `/data/EzHEN/EzHEN_util_daemon.log` | Utility daemon log |

<br>

# Host side tools

| Tools | Purpose |
| --- | --- |
| [`scripts/daemon_log.py`](scripts/daemon_log.py) | Pull daemon process logs from the host |
| [`scripts/shutdown_ez.py`](scripts/shutdown_ez.py) | Close the EzHEN user mode process, but do not end `kstuff` |
| [`scripts/sync_dependencies.sh`](scripts/sync_dependencies.sh) | Get or build external payload input |

<br>

# Repository structure
```text
.
├── assets/ project image resources
├── docs/ Architecture and technical documentation
├── scripts/ Build, dependency and host-side auxiliary scripts
├── source/ PS5 source code in this repository
│ ├── bootstrapper/ startup and embedded payload chain
│ ├── daemon/ Key daemon and toolbox injection
│ ├── util/ tool daemon, IPC and cheats
│ ├── shellui/ toolbox hooks up with ShellUI
│ ├── i18n/ Shared Toolbox / Notification Multilingual Catalog
│ ├── unpacker/ final EzHEN payload packaging
│ ├── libez_*/ Shared libraries in this repository
│ ├── common/ shared underlying implementation
│ └── platform/ps5/stubs/ PS5 system library link stub
├── third_party/ external source code and precompiled libraries
├── tools/ repository side generation tools
├── build/ generated build product (ignore commit)
└── .cache/dependencies/ downloaded external input (ignore submission)
```
For the complete module and IPC relationship, see [Architecture Document](docs/arch.md).

<br>

# Troubleshooting

1. Before loading EzHEN, confirm that the external `elfldr` can be connected from **9021**.
2. Confirm that this payload is built with the complete PS5 Payload SDK and the current firmware.
3. When the toolbox does not appear, first confirm that kstuff has been loaded manually. If not EzHEN will stop. If so, wait until `util → daemon` is started and check the log.
4. When reporting a problem, please attach the firmware, vulnerability loader, SDK version, build type, logs and reproduction steps.

<br>

# Participate and contribute

See [CONTRIBUTING.md](CONTRIBUTING.md).

<br>

# Sponsorship

<a href="https://ko-fi.com/0xp0co"><img src="https://img.shields.io/badge/Ko--fi-Support-FF6433?style=for-the-badge&logo=kofi&logoColor=white" alt="Support EzHEN on Ko-fi"/></a>

Domestic users can also scan the QR code below to donate:

| Alipay (domestic) | WeChat (domestic) |
| --- | --- |
| <img src="assets/donation_alipay_cn.JPG" width="200" alt="Alipay"/> | <img src="assets/donation_wechat_cn.JPG" width="200" alt="WeChat"/> |

If EzHEN is useful to you, you are welcome to support subsequent development. Thanks.

<br>

# Acknowledgments

EzHEN would not be possible without the PS5 homebrew and reverse engineering community.

### Contributors

<p align="center">
  <a href="https://github.com/Eskiell/EzHEN/graphs/contributors">
    <img src="https://contrib.rocks/image?repo=Eskiell/EzHEN" alt="EzHEN Contributor"/>
  </a>
</p>

- [bobrass](https://github.com/bobrass)
- [Eskiell](https://github.com/Eskiell)
- [kvnhrt](https://github.com/kvnhrt)
- [Firat17aze](https://github.com/Firat17aze)
- [Modmycon](https://github.com/Modmycon)

### Source

- [etaHEN](https://github.com/LightningMods/etaHEN) — LightningMods and contributors; source code baseline for this repository
- [GoldHEN](https://github.com/GoldHEN/GoldHEN) — SiSTR0 and contributors; PS4 integrated HEN, this project follows this path

### Reference

- [kstuff-lite](https://github.com/EchoStretch/kstuff-lite) - EchoStretch, sleirsgoevy and contributors; Rest mode Toolbox resumes using its SceSysCore `NOTE_EXEC` to monitor `NPXS40087` and wait for `libSceNpTrophy.sprx` / `libSceNpTrophy2.sprx`
- [ps5-payload-manager](https://github.com/itsplk/ps5-payload-manager) — itsplk; listen for socket rebinding after a break (Unix IPC and TCP `accept` failure self-healing) refers to this project
- [HEN-Cheats-Collection](https://github.com/TeeKay87/HEN-Cheats-Collection) — TeeKay87; community cheat collection used for built-in cheat synchronization download
- [PHU Games Tools](https://github.com/ArkSama) — ArkSama; in-game FPS count follows PHU Games Tools' skip-hook sampling (`/dev/dce` scanout and DMAP read of `libSceAgcDriver`)
- [PS-Game-Patch](https://github.com/illusionyy/PS-Game-Patch) — **illusionyy** and contributors; XML game patch format and community patch specifications
- [ps-patch-system](https://github.com/illusionyy/ps-patch-system) — **illusionyy**; Force 120Hz output functionality (including `kHFR`/`kVRR` attribute unlocking for `SceShellCore`, `libSceVideoOut` 120Hz output configuration and `libSceVideodec2` for Uncharted Collection Cut scene frame rate repair) is not original to EzHEN. The complete idea, feature code and implementation are all derived from the `ps-patch-system` project of the original author illusionyy.

### Actual use or embedded

- [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk) — Prospero tool chain and header files
- [elfldr](https://github.com/ps5-payload-dev/elfldr) — First time boot loader for port 9021; does not enter payload
- [kstuff-lite](https://github.com/EchoStretch/kstuff-lite) — EchoStretch, sleirsgoevy and contributors; no longer embedded, please load it yourself
- FTP plugin — Optional external FTP plugin based on drakmor/ftpsrv
- ShadowMount+ plugin — Optional external ShadowMount+ scanning/mounting plugin based on the Drakmor project
- [libhijacker](https://github.com/astrelsky/libhijacker) — astrelsky; process hijacking and kernel reading and writing
- [NineS](https://github.com/buzzer-re/NineS) — buzzer-re; injected into ShellUI
- [cJSON](https://github.com/DaveGamble/cJSON) — JSON parsing
- [7-Zip LZMA SDK](https://www.7-zip.org/sdk.html) — unpacker decompression
- [miniz](https://github.com/richgel999/miniz) — cheat file decompression

### Tester

Instant Noodles, Sound of Rain, Big Pie Video Game, Anding District, Sui Feng, Qilin, Nick Coleman, Yun, Ah Fan, Xiao Xiao Cai, Station B Xie Xiyu, Jing Feng, Soda Xiansen, Oh, Tian Tian Shang Shang

Thanks also to others who participated in testing, research and gave useful feedback.

<br>

# License

This project is released under [GNU General Public License v3.0](LICENSE).
Third-party components retain their own licenses and notices.

> EzHEN is an unofficial homebrew project and has nothing to do with Sony Interactive Entertainment.
> Please only use on your own host at your own risk. This project does not provide any guarantee.
