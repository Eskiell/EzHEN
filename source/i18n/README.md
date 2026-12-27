# Shared UI strings

User-facing text lives in one JSON file per locale and is compiled into the
ELF. The console does not load locale files at runtime.

Locale files cover the PS5 console languages (`SCE_SYSTEM_SERVICE_PARAM_ID_LANG`
0–30). All catalogs currently contain English UI text while retaining their
locale identifiers and key sets for compatibility.
English UK (18), Spanish LatAm (20), and French Canada (22) reuse the
matching existing catalog. Hebrew / Hindi / Malay / Slovak are not PS5
console languages and have no system language ID.
The generator scans every `*.json` in this directory. Each locale is
selectable in Toolbox and via `toolbox.language`. The Settings XML is
still LTR.

## File layout

Each locale file has exactly two sections:

| Section | Keys | Runtime |
|---|---|---|
| `toolbox` | dotted ids such as `fan.enable` | `toolbox_i18n::tr("fan.enable")` |
| `notifications` | `notify.*` ids such as `notify.fan.open_failed` | `ez_notify(true, "notify.fan.open_failed")` |

`en-US.json` is the fallback locale (`meta.fallback: true`). Every other
locale file must contain the same keys and the same `printf` conversions.

The build runs `generate_catalog.py` and rejects:

- missing keys in any locale
- empty keys or embedded NUL
- mismatched `printf` conversions (`%s`, `%d`, `%i`, `%u`, `%X`, …)

Generated tables are embedded in `shellui` (toolbox) and
`libez_platform` (notifications).

## How to add a Toolbox string

1. Add the same key to **every** locale JSON file under `toolbox`.
2. Prefer one complete sentence with `printf` placeholders when values are
   inserted. Do not split a sentence across several keys and concatenate
   them in C++.

   ```json
   "cheats.enable_fmt": "Enable/disable %s for %s"
   ```

3. Format with the shared helper, not a local `snprintf` wrapper:

   ```cpp
   toolbox_i18n::format("cheats.enable_fmt", game, cheat);
   ```
4. Rebuild. Missing the key in one locale fails the catalog step.
5. Switch Toolbox language, leave the page, and reopen it. XML is built
   when the page opens. The same save path used by log level
   (`settings_commit` → `BREW_RELOAD_SETTINGS` → `load_settings`) tells
   daemon and util to apply the new language. That is a config reread,
   not a SceShellUI inject.

Missing toolbox keys render as the key itself (visible in the menu).

## How to add a notification

1. Add a stable `notify.<area>.<name>` key to **every** locale JSON file
   under `notifications`. Never use the English sentence as the key.
2. Keep `printf` placeholders identical in every catalog.
3. Pass the key, not the English text:

   ```c
   ez_notify(true, "notify.fan.open_failed");
   ez_notify(true, "notify.payload.loading", name);
   ez_notify_rich("notify.brand", "notify.boot.starting", ...);
   ```

4. Do not pass a raw format string. Unknown keys are shown unchanged.

ShellUI's `notify("…")` helper forwards to the same catalog. Unpacker
has its own `notify()` and does **not** use this catalog.

## How to add a language

Catalog compilation already scans this directory. A new JSON file is
embedded automatically. To make the language selectable you still need
the runtime mapping:

1. Add `<locale>.json` with the same keys as `en-US.json`, plus
   `meta.id` (the config.ini value), `meta.bcp47`, and
   `meta.fallback: false`.
2. Add `lang.<id>` to every locale file (the Toolbox list label).
3. Add a `kUiLanguage*` value, parse/serialize it in settings, and add
   a Toolbox list item with that integer.
4. Add the matching `Lang` / `EZ_NOTIFY_LANG_*` values and map
   `meta.id` in `notify_i18n.c` / `toolbox_i18n.cpp`.
5. If the PS5 system language should pick it when Toolbox language is
   `system`, add that id in `ez_notify_resolve_language`
   (`0` → `ja`, `2`/`22` → `fr`, `3`/`20` → `es`, `4` → `de`, `5` → `it`,
    `6` → `nl`, `7` → `pt-PT`, `8` → `ru`, `9` → `ko`, `10` → `zh-Hant`,
    `11` → `zh-Hans`, `12` → `fi`, `13` → `sv`, `14` → `da`, `15` → `no`,
    `16` → `pl`, `17` → `pt-BR`, `19` → `tr`, `21` → `ar`, `23` → `cs`,
    `24` → `hu`, `25` → `el`, `26` → `ro`, `27` → `th`, `28` → `vi`,
    `29` → `id`, `30` → `uk`; everything else is `en`).

## Intentional exclusions

These user-visible strings are **not** in the JSON catalogs on purpose:

| Surface | Why |
|---|---|
| Settings menu label `★EzHEN Tools` | Equal-length binary patch of `★Debug Settings`. Length is fixed. |
| HomeUI top-nav `EzHEN` | Brand token, same in every language. |
| Notification watermark `[EzHEN]` | Brand prefix in `ez_notify_format`. |
| About names, handles, Ko-fi URL, project URLs | Proper nouns / addresses. |
| Unpacker start-failure toasts | First-stage loader; no language setting and its own `notify()`. English only until it is wired to `ez_notify`. |
| Cheat names / descriptions from cheat files | Come from the cheat JSON, not EzHEN. |

Logs (`LOG_*`) are developer-facing and stay English.

## Current coverage

Checked against call sites (not just the JSON files):

- Toolbox menus, game-options cheat entry, PKG `GetString` hooks, and
  About donor/WeChat labels go through `toolbox_i18n::tr()`.
- Daemon / util / shellui / bootstrapper toasts go through `notify.*`
  keys. Host tests cover locale selection and English string lookup.
- Four toolbox keys are unused leftovers from an older menu grouping:
  `group.lang`, `group.lang.sub`, `group.shortcuts`, `group.shortcuts.sub`.
  They are present in the catalogs but not shown.
- Welcome toast displays `notify.boot.made_by` as a fixed credit.
- External plugins own their dynamic UI and service-specific strings;
  the EzHEN catalog contains only host-owned strings.

All selectable locales currently show English text.
