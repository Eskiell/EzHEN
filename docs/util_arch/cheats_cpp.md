# Cheat C++ architecture

## Target

Turn util cheats into extensible C++ modules: arrangement, memory writing strategy, format parsing strategy are expressed in C++; ShnExt heavy-duty crypto/deflate/keystone is still a C translation unit, accessed through **Adapter**.

## Design patterns (use with restraint)

| Pattern | Where to use | What to solve |
|------|--------|----------|
| **Facade** | `CheatService` | IPC only relies on one entry: export / toggle / flatten / ensureDir |
| **Strategy** | `IMemoryBackend` | mdbg vs kdirect replaceable write memory strategy |
| **Factory Method** | `MemoryBackendFactory::create()` | Press `util_system_fw_major()` to select the backend |
| **Strategy + Factory** | `ICheatParser` / `CheatParserFactory` | json / shn / mc4 / ShnExt / Illusion XML parsing path unification |
| **Adapter** | `ShnExtCheatParser` | Wrapper `ez_cheat_parse_shnext_buffer` |
| **RAII** | `std::mutex` + `lock_guard` | Lock and service status life cycle |
| **Singleton (process-level service)** | `CheatService::instance()` | Same life cycle as the original global service, thread-safe access |
| **Strategy** | `ICheatCatalog` / `ICheatMirror` / `IHttpTransport` | Repository identity, mirror host, HTTPS transport replaceable |
| **Factory Method** | `CheatCatalogRegistry` / `CheatMirrorFactory` | Register catalog; press `mirror` + language to select host |
| **Facade** | `CheatSyncService` | IPC only touches the synchronization entry; installation reuse flatten |

Not introduced: Observer, Command, Abstract Factory family bucket (currently there is no need for multiple product families).

## Module structure
```text
ez::cheats
├── i_memory_backend.hpp
│   ├── MdbgMemoryBackend
│   └── KdirectMemoryBackend
├── MemoryBackendFactory
├── i_cheat_parser.hpp
│   ├── JsonCheatParser
│   ├── XmlCheatParser          # .shn Trainer XML
│   ├── PsGamePatchXmlParser    # .xml Illusion direct-address and signature patches
│   ├── Mc4CheatParser          # AES-256-CBC → XML
│   └── ShnExtCheatParser       # Adapter → C parser
├── CheatParserFactory          # createByFormat / loadFile / loadBuffer
├── CheatApplier                # toggle / master-code / verify / code-cave
├── CheatRepository # Path analysis, hot reload signature, calling Factory
├── CheatFlatten # Repository flatten installation (C)
├── CheatService # Facade + mutually exclusive status
└── sync/ # Online repository (subdirectory with engine)
├── ICheatCatalog # What to download (HEN collection details are only in catalog_hen_collection.cpp)
├── ICheatMirror # Where to download (github/cnb.cool)
    ├── IHttpTransport          # PS5 SDK libcurl (HTTP/HTTPS)
├── zip_archive # miniz directed extraction cheats/
    └── CheatSyncEngine / Service
        │
        ▼
   C: cheat_engine_utils / ShnExt / third_party crypto
        │
        ▼
   util_platform + pt/mdbg/kernel
```
## Calling sequence
```text
IPC handleIPC
  → CheatService::instance()
       → exportList / toggle
            → Repository::refresh (path + file signature)
            → CheatParserFactory::loadFile
                 → ICheatParser::parse (by extension)
            → Applier::toggle
                 → MemoryBackendFactory
                 → util_find_module
                 → backend read/write (+ optional code cave)
```
## Online repository synchronization

Sync only accepts `https://` archive URLs. The image generates the GitHub codeload or CNB archive address; `CheatSyncEngine` downloads the ZIP through the SDK static libcurl, limits the response size, then uses miniz to extract only the `cheats/` subtree declared by the catalog, reuses the existing flatten installer, and finally cleans the ZIP and temporary directory. libcurl uses OpenSSL and embeds the Mozilla CA bundle from the SDK `target/user/homebrew/etc/ca-bundle.crt`; both peer and hostname verification are enabled and does not rely on the certificate path in the target machine's file system.

Download progress comes from libcurl's `XFERINFO` byte count and miniz's file extraction count; the current stage and percentage can be read when the LegacySettings page is reopened, and background downloads send system notifications at 25%, 50%, and 75%. If the archive fails, it will only switch to the backup mirror when there is a network/protocol error. If the decompression or installation fails, it will not be written repeatedly.

## Format analysis

| Extension | Parser | Description |
|--------|--------|------|
| `.json` | `JsonCheatParser` | GoldHEN/EzHEN JSON (cJSON) |
| `.shn` | `XmlCheatParser` | Trainer XML |
| `.mc4` | `Mc4CheatParser` | Base64 + AES-256-CBC → XML |
| `.ShnExt` | `ShnExtCheatParser` | deflate + AES + cJSON + optional keystone |
| `.xml` | `PsGamePatchXmlParser` | Illusion PS-Game-Patch direct-address and unique-signature patches (`mask` / `mask_jump32`); accepts upstream `<TITLE_ID>.xml` and local versioned filenames, with title/version checked from XML metadata; jump sources and caves are constrained to executable ranges; one-way toggles capture and restore original bytes |

Loading entry: `CheatParserFactory::loadFile` / `loadBuffer` (called by `CheatRepository`).

## Extension points

- **Newly written memory backend**: Implement `IMemoryBackend` and register firmware conditions in `MemoryBackendFactory`.
- **New file format**: Implement `ICheatParser`, register extension in `CheatParserFactory::createByFormat`; Repository path scan list synchronization expansion; add `source/util/tests` host use case.
- **New IPC operation**: Only expand `CheatService` public methods to avoid IPC directly touching Applier/Backend.

## Host unit test

The parser can be tested on macOS/Linux (without PS5 SDK), refer to kylin-core `tests/test_cheat_*`:
```bash
cd source/util/tests && make test
```
Covered: utils (hex/extract/brace), Factory routing, JSON/SHN/MC4 synthesis samples, real fixtures (json/shn/mc4/ShnExt), file name TITLE/VERSION/PROCESS/SOURCE_ID parsing and resolve.
Not covered: `CheatApplier` / write memory (requires target machine).
