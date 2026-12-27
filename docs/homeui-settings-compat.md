# HomeUI / Settings compatibility handoff

This guide describes how maintainers can connect the `NPXS40002` HomeUI top
navigation entry and the `NPXS40008` Settings DebugSettings entry to EzHEN on
new firmware while preserving the current profile and strategy tables.

Keep firmware checks in the compatibility tables, byte strategies, and tests
rather than spreading them across hooks.

## Runtime offsets on 14.x

For 14.00, 14.10, 14.20, 14.22, 14.23, 14.40 and 14.42, an unknown Hermes 89
bundle can use the offset resolution published by
[nexHEN revision c8c04e5](https://github.com/ItsJokerZz/nexHEN/tree/c8c04e5f5341e568cd44eaf33918e67bade279f9/source/shellui/hbc).
Existing fixed profiles remain the first choice.

The reference defines Hermes layout offsets, then resolves the actual locations
inside the loaded bundle. It does not publish an absolute 14.23 HomeUI address
table. The adapted layout fields include:

| Header field | Offset or size |
|---|---:|
| Header size | `0x80` |
| File length | `0x20` |
| Function count | `0x28` |
| String-kind count | `0x2c` |
| Identifier count | `0x30` |
| String count | `0x34` |
| Overflow-string count | `0x38` |
| String-storage size | `0x3c` |
| Array-buffer size | `0x50` |
| Object-key-buffer size | `0x54` |
| Object-value-buffer size | `0x58` |
| Function-header size | `0x10` |

HomeUI resolves the unique AppError factory, navigation-order array, string-table
entries and object-property operands. It validates the expected 77-byte factory
shape and stages every write before applying the existing EzHEN navigation slot.
Settings resolves the stock label referenced by the unique
`id_debug_settings` / `debug-settings` row. The existing routing remains in the
ShellUI hooks. Successful patches log their resolved bundle-relative offsets.

The resolver checks the magic, Hermes version, declared file length, section
bounds and unique matches. Unsupported, malformed or ambiguous bundles remain
unchanged. Older firmware continues to use its fixed compatibility profiles.

The versions above are the exact release whitelist in
`rnps_compatibility_policy.hpp`; a new release is added there on purpose so the
resolver only runs where it has been exercised. The parser and relocated
synthetic fixtures are covered by host tests; this does not establish execution
on every physical firmware variant.

## Input file

Each firmware dump requires at least two decrypted RNPS files:

| App | Function | Typical files |
|-----|------|----------|
| `NPXS40002` | HomeUI top navigation entrance | `NPXS40002.bin` |
| `NPXS40008` | Settings / DebugSettings bundle | `NPXS40008.bin` |

Recommended directory format:
```text
/path/to/12.02DUMP/
  NPXS40002.bin
  NPXS40008.bin
```
If the file comes from a PS5 machine, first use FTP / ftpsrv with decryption function to export the decrypted file.
`NPXS*.bin`. Do not use undecrypted files directly for profiling.

## Known reuse

- `NPXS40002.bin` of `2.30` and `2.50` are completely consistent (SHA-256
  `3a50628e07431ae4eadfbda45cfc6882a4558c6f548382bc6bab81d769cccf4b`).
  These two HomeUIs do not have `Fps` / `ApplicationErrorEventTrigger` for subsequent firmware
  Navigate the host, so reuse the debugging-specific `StartupAnimation` slot and retain Search, Settings,
  Profile. `NPXS40008.bin` in both archives is 0 bytes, and there is no adaptable
  Settings dump.
- HomeUI and Settings dump of `3.00`, `3.10`, `3.20`, `3.21` are completely
  consistent. HomeUI payload size is `0x150130`, SHA-256 is
  `21c91c7044c0d36ee26827260e956db085096fd93264f6d5cb5c0255fc8dcf6f`;
  Settings payload size is `0x457210`, use standard route.
- The entire `NPXS40002.bin` file of `4.03`, `4.50`, `4.51` is completely consistent (SHA-256
  `6db944372cfe8b7d50328ed4bd47c8cae6917821fb30f20004e7f85c673fe00a`).
  `4.00`, `4.02` are also consistent with them. These versions use the old RNPS JavaScript bundle,
  Not Hermes HBC, sharing a legacy HomeUI profile.
- **OTA** `NPXS40002` (`NPXS40002.mnt_OTA.bin`) of `4.03` is another legacy
  bundle, do not share it with the above one: payload size `0x152750`, whole file SHA-256
  `ca2deb5158e1fc0ae95b86622b777c402a3df862d53ffea91ae494a7b45ab1b6`
  (file size `0x153270`). It is the same as the 4.00-4.51 `/system_ex` version
  4x minified form, so reusing `kLegacy4xSourceStrategy`, just offsets
  The whole is moved forward by dozens to more than 300 bytes, with a single line of `4.03 OTA NPXS40002 legacy HomeUI`
  profile. This is the same as the case where `5.50` OTA and `13.600.007` OTA require separate profiles.
- `NPXS40002.bin` of `5.00` and `5.02` are exactly the same, and the payload size is
  `0x17a690`, SHA-256 is
  `a0be894ce20f2769f43715b0ac75c135d9d0811d6d26d061d311671505b3d66f`;
  The Settings dumps of the two are also exactly the same, and the payload size is `0x4b8770`.
- `NPXS40002` of `5.10` is a standalone legacy RNPS JavaScript bundle, payload size
  is `0x185c30`, SHA-256 is
  `bfa53c6bd1fd4c468ebf7ee44955db0cf8286f116a8ab1870b756de0efbfc5fb`.
  `/system_ex` HomeUI of `5.50` is completely consistent with it, and both share the HomeUI profile;
  The AppError component source code form is consistent with 6.x/7.x.
- **OTA** of `5.50` `NPXS40002` (`NPXS40002.mnt.bin`) is another legacy
  bundle, do not share it with the above: payload size `0x185ad0`, whole file SHA-256
  `42d215cb7f7dee9700f5e05c838be58668d9756728fbe0bcb5f53d11aa90cae3`
  (file size `0x1865f0`). It is the same as the 5.10/5.50 `/system_ex` version
  5x/7x minified form, so reuse `kLegacy5x7xSourceStrategy`, just offsets
  The whole is moved forward by dozens to more than two hundred bytes, with a single line of `5.50 OTA NPXS40002 legacy HomeUI`
  profile. This has the same origin as `13.600.007` which requires a separate OTA profile.
- `NPXS40002.bin` of `6.00` and `6.02` are completely consistent (SHA-256
  `b376f7ead9140636beac99354a7d958fc18ea4da40580dda590927be936e0a18`),
  It is a legacy RNPS JavaScript bundle with payload size `0x185d00`, sharing one
  HomeUI profile. The source code form of its AppError component is consistent with 7.40/7.61, but the overall offset is different.
- `NPXS40002.bin` of `7.40` and `7.61` are exactly the same (SHA-256
  `1f884701ec9a490b8149f9873ead915fc2d2d5ee95f55363beff39cc5872e93e`),
  Is the legacy RNPS JavaScript bundle with payload size `0x19dc10`, sharing HomeUI
  profile.
- `NPXS40002` of `8.00` and `8.40` is an RNPS that directly stores minified JavaScript
  payload, size is `0x158070`. The two contents are consistent before `payload+0x157ef0`.
  The difference is only in the tail signature area, so they share a plain-JS HomeUI profile.
- `NPXS40002` of `9.00` uses Hermes v89, `hbc_file_length=0x1846e0`,
  `source_hash=587635687e0a190e38425232c39092888da5adbe`, use independent HomeUI
  profile.
- `NPXS40008` of `4.03` uses legacy bundle, payload size is `0x483280`;
  The corresponding files of `4.50` and `4.51` are exactly the same, and the payload size is `0x483fc0`. All three
  Use the standard route, identified by a known payload size and target bytes.
- `NPXS40008` of `5.10` uses legacy bundle with payload size `0x4b8ac0`,
  SHA-256 is
  `f6fd5f1aba8de0ee3f56e821c69dcea795dec461998db6082a4f58a33ba88ad7`,
  Use standard route and independent fixed-point profile.
- `NPXS40008.bin` of `6.00` and `6.02` are completely consistent (SHA-256
  `2acc1cfc8421c6cb24c25ad29b8433040f79043a068dd941cbf29e2e7daabc0d`),
  The payload size is `0x5524a0`, sharing the standard-route legacy Settings profile.
- `NPXS40008.bin` of `7.40` and `7.61` are completely consistent (SHA-256
`469f723359ec07ab6ab72089328401301eb6f32dbc4a6776bf1421c7195ce853`),
  Use legacy bundle with payload size `0x5e9d20`, sharing standard-route
  Fixed point profile.
- Settings dump of `5.50`, `6.50` and `7.20` use their respective legacy profiles;
  The Settings dumps of `7.00`, `7.01`, and `7.01.01` are exactly the same and share the same profile.
  `7.60` reuses `7.40/7.61` profile, `8.20`, `8.20.02` reuses `8.40`
  profile.
- `NPXS40008` of `8.00` and `8.40` still use the legacy bundle, and the payload size is respectively
  `0x64bb80`, `0x654af0`, both use standard route and their respective fixed-point profiles.
- `NPXS40008` of `9.00` uses Hermes bundle, `hbc_file_length=0x4b1934`,
  `source_hash=72188b52b12bad6af90c90a848b7fd76e5af102d`, route is standard.
- `NPXS40002` and `NPXS40008` of `10.2DUMP` are corresponding to the entire files of 10.4 respectively
  Completely consistent, directly reuse `10.4/10.6` HomeUI profile and 10.4 Settings
  fingerprint; Settings route is standard.
- `NPXS40002` for `11.2DUMP` is exactly the same as 11.4/11.6; `NPXS40008`
  Use independent old-route fingerprint: `hbc_file_length=0x4f45b8`,
  `source_hash=d03462a912c4b5b8db4a98d044b9d488a2dffc7a`.
- `NPXS40002` HBC of `11.40DUMP` is exactly the same as 11.6 and reused
  `11.4/11.6` HomeUI profile. `NPXS40008` uses independent Settings fingerprint:
  `hbc_file_length=0x4f45c4`、
  `source_hash=a7b731571f84b6cdaf7c4227a980ba5ee20004a8`, route is old.
- `NPXS40009` does not contain `debug_settings` / `debug_settings_old` and cannot be used as
  Settings profile fingerprint source.
- `NPXS40002` and 12.7 of `12.4DUMP`, `NPXS40008` and 12.20 separate files
  Exactly the same, reuse corresponds to HomeUI profile and Settings fingerprint; route is old.
- `NPXS40002` for `12.6DUMP` is exactly the same as 12.7; `NPXS40008` uses standalone
  old-route fingerprint: `hbc_file_length=0x4e9028`,
  `source_hash=75747bb5fa7e3a4e22d557882f5281e4d1f12959`.
- `NPXS40002.bin` of five dumps of `13.0`, `13.2`, `13.4`, `13.42`, `13.6`
  **The entire file is completely consistent** (SHA-256
  `6f9ee7f274d286a6d2edf38e9379c149c9a8938ca0036fbb2e268cbb80698284`,
  Both are 1798704 bytes), so **No new HomeUI profile** is added, and the five are shared.
  `13.0/13.2/13.4/13.42/13.6 NPXS40002 HomeUI`, nav offset is exactly the same.
- `13.600.007` The real machine ShellUI reads
`/mnt/rnps/apps/NPXS40002/application.ps.bundle` (OTA, `rnps-home`
  `13.2.0+23527`). The decrypted `NPXS40002.mnt.bin` is another HBC:
  `file_length=0x1b6594`、
  `source_hash=f73c3e0102be92a4558baa510bd00c17f6fe5f96`. it is used alone
  `13.600.007 OTA NPXS40002 HomeUI`, do not change the `0x1b6584` profile above.
  `requires_image_source_object` remains false.
- 13.x's `NPXS40008` is divided into three branches, each requiring an old-route fingerprint:

  | Firmware | `hbc_file_length` | `source_hash` |
  |------|-------------------|---------------|
  | `13.0` | `0x4eb9b4` | `5fb007c00f7ba34541032b2997bdabd19d534e78` |
  | `13.2`, `13.4`, `13.42` | `0x4ebe08` | `fb05751464291761de1fdcd9576fc26a02930e10` |
  | `13.6` | `0x4ebc8c` | `a400a5ca932efc80cb6512610903100fa03a8717` |

  The `☆Debug Settings` (UTF-16LE, including `0x2605` prefix) in the three Hermes HBCs are only
  Appears once, `icon_setting` also only appears once, satisfying
  `settings_bundle_patch.cpp` fixed-point equal-length replacement condition of Hermes branch without additional
  label/icon offset. Note that the difference between the three `hbc_file_length` is only tens to hundreds of bytes.
  Must match `source_hash` at the same time, not just the length.
- `13.42DUMP` and `13.4DUMP` in `NPXS40002` / `NPXS40003` / `NPXS40008` /
  `NPXS40009` is consistent with each of the four apps, indicating that 13.42 just uses the HomeUI and
  Settings bundle, the difference is not in these components.

## First round of identification

First use the repository script to identify the RNPS payload and extract the fingerprint and key string:
```sh
python3 scripts/analyze_rnps_dump.py /path/to/DUMP --allow-unsupported
```
Hermes bundle will output:

- HBC offset within RNPS
- HBC version
- `hbc_file_length`
- `source_hash`
- Known whether the profile is hit
- key string offset
- Settings route inference: `standard` / `old`

3.x/4.x/5.x/6.x/7.x/8.x legacy Settings and 2.x/3.x/4.x/5.x/6.x/7.x
HomeUI will instead output: payload offset, old bundle magic,
payload size, whole file SHA-256, matching legacy profile and key source string
offset; Settings will also output the route corresponding to the profile.

8.x plain-JS HomeUI will output payload offset, payload size, whole file SHA-256,
Matching plain-JS profile and key source string offset.

If you only want to consume other tools:
```sh
python3 scripts/analyze_rnps_dump.py /path/to/DUMP --json --allow-unsupported
```
Judgment branch:

- `NPXS40002` has hit HomeUI profile: usually there is no need to add a new navigation profile.
- `NPXS40002` Miss: Need to add HomeUI profile and byte set.
- `NPXS40008` Miss: Need to add Settings fingerprint.
- Settings route inference must be consistent with profile route.

12.0/12.02 Adaptation Record: Two versions of `NPXS40002` dump vs. existing 12.20
HomeUI profile is completely the same and can be reused directly; `NPXS40008` also uses the same bundle
Fingerprint and old route:
`hbc_file_length=0x4e7bec`、
`source_hash=fc7c4f15af42929e1d52420c2d174944b4a88043`.

## Settings compatible

Related documents:

- `source/include/ez/debug_settings_route_policy.hpp`
- `source/shellui/src/settings_bundle_patch.cpp`
- `source/util/tests/test_debug_settings_route_policy.cpp`
- `scripts/analyze_rnps_dump.py`

Current rules:

| firmware scope | route | URI |
|----------|-------|-----|
| `3.00` to `8.60` | `standard` | `function=debug_settings` |
| `9.00` to `10.6` | `standard` | `function=debug_settings` |
| `11.x` and above | `old` | `function=debug_settings_old` |

Hermes Settings bundle `9.00` and above use `hbc_file_length` and
`source_hash` fingerprint. Hermes string entry will share the underlying storage area and cannot be
`icon_setting` does global replacement of bare bytes, otherwise it will destroy `_settingInstance` and adjacent
asset path. The Hermes branch only performs label equal-length replacement, and then recalculates HBC footer SHA-1;
The `icon_setting` resource file maintains the Sony original file and is hooked by `SettingsPlugin.CxmlUri`
Temporarily intercept this URI to
`/system_ex/vsh_asset/ezhen.png`. No icon changes will be left when the plug-in is not running.

`3.x/4.x/5.x/6.x/7.x/8.x` Settings is a pre-Hermes RNPS JavaScript bundle and cannot be added to the Hermes fingerprint table;
It consists of the legacy profile of `settings_bundle_patch.cpp` by payload size and target offset raw bytes
Recognition, only perform fixed-point equal length replacement of menu labels; icon ID remains `icon_setting`, by the same
`SettingsPlugin.CxmlUri` hook runtime interception:
```text
★Debug Settings -> ★EzHEN Tools
icon_setting     --(runtime URI interception)--> /system_ex/vsh_asset/ezhen.png
```
If the old version has overwritten the `icon_setting.png` on the system with the EzHEN icon, the new version can only block
Subsequent coverage will continue, and the lost original Sony image cannot be pushed back from the binary; such machines need to download the corresponding firmware
The stock resource restores the file.

The legacy tag has multiple text hits within the bundle and only the categoriesList menu item must be modified
The offset specified by profile cannot globally replace the text of the same name in the error message. Repeat patch execution
, the new tag should also be accepted by the profile, but the bundle must not be modified again; the icon resource and icon ID
None may be written back to system files or bundles.

When adding Hermes Settings for compatibility, don't just look at `hbc_file_length`. Must match both:

- `hbc_file_length`
- HBC `source_hash`

This avoids mismatching other Settings bundles.

Add steps:

1. Copy `hbc_file_length` and `source_hash` from `analyze_rnps_dump.py` output.
2. Press route and put:
   - `kStandardSettingsBundles`
   - `kOldRouteSettingsBundles`
3. Add the same entry in `KNOWN_SETTINGS_PROFILES` in `scripts/analyze_rnps_dump.py`.
4. Add bundle hash test in host test.
5. If the version boundary changes, adjust the `{min, max, route}` range of `kCompatibilityProfiles`,
   And add a new version routing test.

Note: `debug_settings_old` contains the `debug_settings` substring, so the script sees
Just because the `debug_settings` count is not 0 does not mean that the route is standard. to
Whether `debug_settings_old` exists is the priority.

## HomeUI Compatible

Related documents:

- `source/shellui/src/homeui_top_nav_patch.cpp`
- `source/shellui/src/homeui_top_nav_profiles.inc`
- `scripts/analyze_rnps_dump.py`
- `scripts/verify_homeui_top_nav_fixes.py`

HomeUI has three types of bundles:

- 9.00 and currently known new firmware use Hermes HBC, offset is described by the firmware profile
  and bytes.
- 2.30/2.50, 3.00-3.21, 4.00-4.51, 5.00-7.61 using old RNPS JavaScript
  bundles, consisting of respective legacy
  profile performs equal-length source code replacement; it cannot be treated as an HBC profile.
- 8.00-8.60 Use plaintext minified JavaScript within RNPS, by plain-JS profile
  Identified by payload size, fixed marker and target raw bytes.

Hermes compatibility consists of two layers:

- `HomeUiPatchProfile`: Firmware HBC fingerprint and all patch offsets.
- `HomeUiPatchBytes`: The byte replacement strategy corresponding to this firmware.

When adding new firmware, do not write `if (version == ...)` directly in the patch process, but add
`HomeUiPatchBytes` and table entries.

The safe navigation structure is unified as:
```text
[Search, ApplicationErrorEventTrigger, Settings, Profile]
```
EzHEN uses the original 77-byte `ApplicationErrorEventTrigger` button function as
Host, `Fps` maintains the original implementation. Don't hijack the `Fps` function body anymore; it is used when the game exits, HomeUI
It will participate in the recovery process when remounting. The old solution caused the RN JS executor to crash.

### Old RNPS JavaScript bundle (2.x to 7.x)

The old bundle magic is `e5 d1 0b fb`, located at RNPS payload offset (current HomeUI
dump are all `0xb20`). The source code variables and offsets from 3.x to 7.x are different, but the compatibility strategy is the same.
Three equal-length replacements are used:
```text
["Fps","Search","Settings","Profile"]
→ ["Search","App","Settings","Profile"]

t.Fps=P
→ t.App=h
```
At the same time, change the 383-byte source code block of AppError to
`useInteractivePress({link:"EzHEN?NavUI=1"})` button, settings
`iconId:{uri:"/system_ex/vsh_asset/ezhen.png"}`, empty title, and fill the rest with spaces
Bytes. 4.x's `SystemIcon` will pass the `iconId` to `PUI Button.icon` as it is, a local file
The ImageSource object must be used, and the path string cannot be passed directly.
The old bundle does not have Hermes footer SHA-1 and cannot call the HBC footer update logic.

2.30/2.50 are exceptions: they don't have `Fps` / `ApplicationErrorEventTrigger`, use
`StartupAnimation` debug button is used as the host, and the navigation order is changed to
`[EzHEN, Search, Settings, Profile]`. Replacement remains fixed-point, equal-length modification, and retains the rest
Navigation items.

The same firmware may have two legacy bundles, `/system_ex` and OTA. In this case, they must be
A profile (e.g. `5.50` and `5.50 OTA`). Identification relies on `payload_size` +
`file_size` + SHA-256 of the entire file, offset cannot be reused across bundles.

### Plain text minified JavaScript bundle (8.x)

The payload of 8.00/8.40 starts with `/*! For license information` without
`e5 d1 0b fb` magic. The patch keeps the bundle length unchanged and performs three equal-length replacements:
```text
["Fps","Search","Settings","Profile"]
→ ["Search","App","Settings","Profile"]

t.Fps=I
→ t.App=b
```
The original 328-byte `ApplicationErrorEventTrigger` source code block is replaced by
`useInteractivePress({link:"EzHEN?NavUI=1"})` button, use
`iconId:{uri:"/system_ex/vsh_asset/ezhen.png"}`, fill in the remaining space with ASCII spaces.
The `Fps` component implementation must remain unchanged.

### 1. Extract HBC

The analysis script will tell you the HBC offset. HBC can be temporarily extracted when disassembly is needed:
```sh
python3 - <<'PY'
from pathlib import Path

src = Path("/path/to/DUMP/NPXS40002.bin")
out = Path(".tmp/hbc/new_fw.hbc")
magic = bytes([0xc6, 0x1f, 0xbc, 0x03, 0xc1, 0x03, 0x19, 0x1f])
data = src.read_bytes()
off = data.find(magic)
if off < 0:
    raise SystemExit("HBC magic not found")
out.parent.mkdir(parents=True, exist_ok=True)
out.write_bytes(data[off:])
print(f"HBC offset=0x{off:x} out={out}")
PY
```
Disassembly:
```sh
/Users/chenpy/.local/bin/hbc-disassembler .tmp/hbc/new_fw.hbc .tmp/hbc/new_fw.dis
```
`.tmp/` is the temporary analysis directory, do not submit it.

### 2. Fill in HomeUiPatchProfile

Fill in the results from the analysis script and disassembly:

| Field | Source |
|------|------|
| `hbc_version` | HBC header offset `0x08` |
| `file_length` | HBC header offset `0x20` |
| `source_hash` | HBC header offset `0x0c`, 20 bytes |
| `title_id` | String `NPXS40002` offset |
| `app_error_event_trigger` | String `ApplicationErrorEventTrigger` offset |
| `navigate_to_home` | String `pshomeui:navigateToHome` first offset |
| `download_error_string` | String `download_error` offset |
| `custom_icon_uri` | String `homeui ApplicationErrorEvent test` offset |
| `top_nav_link_uri` | String `Trigger AppError` offset |

The remaining fields require binary/disassembly location:

| Field | Positioning method |
|------|----------|
| `home_icon_order` | Find top nav array bytes, usually the old order is `Fps, Search, Settings, Profile` |
| `fps_factory` | Fps factory / export related bytes in top-nav module |
| `custom_icon_value` | 2-byte value of `download_error` string id in AppError object buffer |
| `custom_title_value` | 2-byte value of `Trigger AppError` string id in AppError object buffer |
| `fps_body` | Fps function bytecode starting offset |
| `app_error_body` | 77-byte function starting offset of `ApplicationErrorEventTrigger` |
| `app_error_props_helper_body` | Only required by old PUI; AppError `onPress` function offset that is no longer used after being replaced, otherwise fill in `0` |

### 3. Export string ID

Find top nav module and related functions in the disassembly:
```sh
rg -n -C 8 "ApplicationErrorEventTrigger|PutById.*Fps|Function #|useInteractivePress|Object: \\{'iconId'" .tmp/hbc/new_fw.dis
```
Commonly used string ids:

- `ApplicationErrorEventTrigger`
- `Fps`
- `Search`
- `Settings`
- `Profile`
- `homeui ApplicationErrorEvent test`
- `Trigger AppError`
- `useInteractivePress`
- `link`
- `jsx`
- `default`
- `onPress`

These IDs determine icon order, object table replacement values, and Fps body replacement.

### 4. Position home icon order

The goal is to put `ApplicationErrorEventTrigger` after `Search` as EzHEN
Entry, and retain the original implementation of `Fps`.

The old form is generally:
```text
[Fps, Search, Settings, Profile]
```
New form:
```text
[Search, ApplicationErrorEventTrigger, Settings, Profile]
```
Use string id to form `NewArrayWithBuffer` byte sequence search in HBC. For example, a certain firmware:
```text
54 <Fps id le16> <Search id le16> <Settings id le16> <Profile id le16>
```
Search command example:
```sh
python3 - <<'PY'
from pathlib import Path
h = Path(".tmp/hbc/new_fw.hbc").read_bytes()
patterns = {
    "old": bytes.fromhex("54 e3 1b 4d 1c 4e 15 85 16"),
    "new": bytes.fromhex("54 4d 1c 3e 16 4e 15 85 16"),
}
for name, pat in patterns.items():
    print(name, hex(h.find(pat)))
PY
```
Only write profile when unique offset hits.

### 5. Locate AppError object buffer

Find in the disassembly:
```text
Object: {'iconId': 'download_error', 'onPress': null, 'title': 'Trigger AppError'}
```
Then find the string id near the object table in the HBC raw bytes:
```text
... 51 <download_error id le16> 01 51 <Trigger AppError id le16> ...
```
`custom_icon_value` points to `<download_error id le16>`, replacement points to
The string id of `homeui ApplicationErrorEvent test`. After that, the content of the same string will be
Replaced with `/system_ex/vsh_asset/ezhen.png`.

`custom_title_value` points to `<Trigger AppError id le16>`, replacement is
`ff 00`, used to display an empty title.

Don't rely solely on your naked eye. You must use Python to check whether the old bytes at the current position are as expected.

### 6. Write AppError body replacement

Use the full 77-byte function of `ApplicationErrorEventTrigger` as the button host:

- `useInteractivePress({ link: "EzHEN?NavUI=1" })`
- `jsx(default, { iconId, onPress, title })`

These locations in body bytes need to be modified according to the new firmware string id:

- `useInteractivePress`
- `Trigger AppError` string ID, then the content of the string is replaced by
  `EzHEN?NavUI=1`
- `link`
- `jsx`
- `default`
- object buffer pair
- `onPress`

The replacement must be the same length as the stock AppError body. Currently, each profile is 77 bytes.
Fixed array lengths are verified by the compiler. `old_fps_body_prefix` is only used to repair the remnants of historical versions
Fps-body hijacking; new profile cannot write EzHEN body to `fps_body`.

`11.4/11.6` uses the proven single function form: AppError main function is called directly
`useInteractivePress`, the icon value remains the raw path and does not overwrite the adjacent `onPress` helper.
9.00 Also use this form to avoid regression caused by executing the second handwritten Hermes function after reload.

`requires_image_source_object=true` is reserved only as a controlled fallback for future firmware. It will replace the original
AppError `onPress` function (no caller after replacing the main function) is reused as props factory, dynamic
Generate:
```text
{iconId: {uri: "/system_ex/vsh_asset/ezhen.png"}, onPress, title: ""}
```
The main function keeps 77 bytes, and the helper keeps 76 bytes. When there is no real machine verification and complete disassembly evidence,
Do not enable this flag.

### 7. Temporary patch and disassembly verification

Before writing the source code, make a temporary patch to `.tmp/hbc/new_fw.hbc` and update the HBC footer SHA1.
Disassemble again.

Verification includes at least:
```sh
rg -n "Array: \\['Search', 'ApplicationErrorEventTrigger', 'Settings', 'Profile'\\]" .tmp/hbc/new_fw_patched.dis
rg -n "Object: \\{'iconId': '/system_ex/vsh_asset/ezhen.png', 'onPress': null, 'title': ''\\}" .tmp/hbc/new_fw_patched.dis
rg -n "String: 'EzHEN\\?NavUI=1'" .tmp/hbc/new_fw_patched.dis
```
For the profile with `requires_image_source_object=true`, change the second line to confirm the helper in order
`NewObject`, `uri`, `iconId`, `onPress`, `title` appears and confirm
`LoadConstString` references `/system_ex/vsh_asset/ezhen.png`.

If disassembly fails, or the object/route does not appear as expected, do not write the byte set into the source code.

## Script synchronization

Every time a new compatible profile is added, `scripts/analyze_rnps_dump.py` is synchronized:

- `KNOWN_HOMEUI_PROFILES`
- `KNOWN_LEGACY_HOMEUI_PROFILES`
- `KNOWN_SETTINGS_PROFILES`

This script is both an extraction tool and a regression verification tool. Only when HomeUI is within the scope of this adaptation,
`--allow-unsupported` can be used to retain the diagnosis of unsupported Settings; after both Apps are completed,
The script should return PASS without this parameter.

## Test matrix

Minimum verification checklist:
```sh
python3 scripts/analyze_rnps_dump.py /path/to/new/DUMP --allow-unsupported
python3 scripts/analyze_rnps_dump.py /path/to/known/10.01DUMP
python3 scripts/analyze_rnps_dump.py /path/to/known/10.6DUMP
python3 scripts/analyze_rnps_dump.py /path/to/known/11.6DUMP
python3 scripts/verify_settings_bundle_patch.py
python3 scripts/verify_homeui_top_nav_fixes.py
python3 scripts/analyze_rnps_dump.py /path/to/known/12.7DUMP

python3 -m py_compile scripts/analyze_rnps_dump.py \
  scripts/verify_settings_bundle_patch.py \
  scripts/verify_homeui_top_nav_fixes.py
git diff --check
make -C source/util/tests test
cmake --build build --target shellui -j 8
cmake --build build --target bootstrapper -j 8
cmake --build build --target daemon -j 8
```
If a new HomeUI byte set is added, the disassembly check record of the temporary patch should also be kept in the handover instructions.
Or in the PR/commit description.

## Common pitfalls

- `debug_settings_old` contains the `debug_settings` substring, and route inference will give priority to old.
- The file size of `NPXS40002` and the HBC `file_length` are not the same field, use profile
  HBC `file_length`.
- HomeUI string offset is an offset within HBC, not an offset within RNPS files.
- 4.x legacy offset is the starting point of the relatively old JavaScript payload, not the starting point of the RNPS file;
  Old bundles do not update Hermes footer SHA-1.
- `custom_icon_value` / `custom_title_value` is 2-byte in object buffer
  String id position, not string content offset.
- Replacement strings must be of equal length:
  - `homeui ApplicationErrorEvent test`
  - `/system_ex/vsh_asset/ezhen.png`
  - `Trigger AppError`
  - `EzHEN?NavUI=1`
- Runtime patch will update HBC footer SHA1; temporary HBC verification will also update footer.
- Top navigation buttons use `ApplicationErrorEventTrigger` as host; do not rehijack
  `Fps` function body.
- `.tmp/hbc/*`, disassembly output, and candidate HBC are all analysis products and will not be submitted.

## Handover template

Minimum handover message to the next AI:
```text
Firmware version:
Dump directory:

NPXS40002:
- hbc_version:
- hbc_file_length:
- source_hash:
- Whether to reuse known HomeUI profile:
- If a new profile is added, offsets are listed:

NPXS40008:
- hbc_file_length:
- source_hash:
- route: standard / old

HomeUI temporary patch disassembly check:
- nav order:
- icon object:
- EzHEN?NavUI=1:

Verification run:
- analyze_rnps_dump.py new dump:
- known dump regressions:
- host tests:
- shellui build:
- daemon build:
```
