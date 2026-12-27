# EzHEN

See the [detailed guide](README_DETAILED.md) for features, configuration, and runtime usage.

## Build requirements

- [PS5 Payload SDK](https://github.com/ps5-payload-dev/sdk), including the target C++ runtime (`libc++`, `libc++abi`, and `libunwind`)
- CMake 3.20 or newer, Ninja, and Clang/LLVM
- Python 3 with `lzma` support, or an `lzma`/`xz` command
- `rsvg-convert` or ImageMagick for SVG icon conversion
- Git and network access for dependencies fetched by the build scripts

The build downloads and verifies the pinned kstuff-ng-p2k v1.06.1 ELF (unified
build covering PS5 firmware 1.00 through 14.42), then embeds it in `EzHEN.elf`. The corresponding source revision is pinned as `third_party/kstuff-ng`. At startup, an existing kstuff instance is kept; otherwise the embedded ELF is launched through the external loader on port 9021.

Set `PS5_PAYLOAD_SDK` to the SDK directory, then run the build script from the repository root:

```sh
export PS5_PAYLOAD_SDK=/path/to/ps5-payload-sdk
./scripts/build.sh --release --jobs 8
```

The script configures the PS5 targets, stages required external dependencies and the verified kstuff-ng-p2k payload, and builds the payloads in dependency order. Run `./scripts/build.sh --help` for build type, directory, cache, and partial-build options. Dependency details are in [third_party/README.md](third_party/README.md).

For a container build with the SDK and toolchain supplied by the Docker image:

```sh
docker compose build ezhen-build
docker compose run --rm ezhen-build
```

The final payload is `build/bin/EzHEN.elf`. Intermediate ELFs are in `build/bin/`, static libraries are in `build/lib/`, and downloaded dependencies are cached in `.cache/dependencies/`.

## Manual release

Open **Actions → Manual release → Run workflow** on GitHub. Select `main`, enter
a new tag such as `v1.0.0` (or `v1.0.0-rc.1`), and choose whether it is a
pre-release. The workflow builds the Release payload, runs host tests, and then
creates a GitHub release with `EzHEN.elf`, generated release notes, and its
SHA-256 checksum. It rejects tags that already exist. A failed build or test
does not publish a release.

## Project structure

| Path | Contents |
| --- | --- |
| `source/bootstrapper/` | Startup and embedded payload chain |
| `source/daemon/` | Main daemon and Toolbox injection |
| `source/util/` | Utility daemon, IPC, and cheat support |
| `source/shellui/` | Toolbox UI and ShellUI hooks |
| `source/ez_elfldr_server/` | Private runtime ELF loader |
| `source/unpacker/` | Final payload wrapper |
| `source/libez_*/`, `source/libNineS/` | Internal libraries |
| `source/common/`, `source/include/`, `source/platform/` | Shared implementations, headers, and platform code |
| `source/i18n/` | Locale catalogs |
| `scripts/` | Build and dependency scripts |
| `third_party/` | External source and prebuilt inputs |
| `tools/` | Repository generators |
| `docs/` | Technical documentation |
| `examples/` | Example projects |

The CMake target definitions are under `source/`. See [source/README.md](source/README.md) for a more detailed source map.
