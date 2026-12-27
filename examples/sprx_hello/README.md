# EzHEN PS5 PRX Example (`ez_example.prx`)

A minimal, complete, PRX plug-in example that can be directly compiled and tested for loading in PS5 native games, without the need for a proprietary SDK and relying only on `clang`, `ld.lld` and `python3`.

## Sample function

After loading into the target game process, the plug-in will perform the following safe and non-intrusive demonstration operations (without hooking game rendering or memory addresses):

1. **`module_start`**:
   - Call `getpid()` to get the target game PID;
   - Pop up the PS5 system notification through `sceKernelSendNotificationRequest()` (showing successful loading and current PID);
   - Output logs to `klog` (port 3232) through `sceKernelDebugOutText()`, and append to `/data/EzHEN/sprx/ez_example.log` when writable;
   - Start the background thread `EzExamplePrx` through `scePthreadCreate()`, print a heartbeat every 5 seconds (3 times in total) and then exit automatically.
2. **`module_stop`**:
   - Notify the background thread to exit early and use `scePthreadJoin()` to recycle thread resources.

## Directory structure
```text
examples/sprx_hello/
├── Makefile # Compile and package into PS5 FSELF (.prx)
├── prx.ld # 16 KiB aligned PS5 PRX linker script
├── catalog.ini.example # EzHEN SPRX catalog configuration example
├── src/
│ ├── crtprx.c # _init/_fini entry and PS5 PT_SCE_MODULE_PARAM
│ └── main.c # Plug-in main logic (only depends on libkernel.prx)
├── stubs/
│ └── libkernel_stub.c # Link phase libkernel.prx stub symbol
└── tools/
└── elf2ps5prx.py # ELF64 -> PS5 ET_SCE_DYNAMIC OELF -> PS5 FSELF packaging script
```
## Compile
```bash
cd examples/sprx_hello
make
```
Default output: `examples/sprx_hello/build/ez_example.prx`.

### About SDK version and `0x80020063` (`SCE_KERNEL_ERROR_ESDKVERSION`)

The PS5 kernel will verify in `dynlib_load_prx` whether the SDK version in the module `PT_SCE_MODULE_PARAM` is compatible with the target game. Default parameters align to PS5 SDK 7.00 (`SDK_VER=0x10590001`, `PPR_SDK=0x07000038`, `SDK_UNK=0x00000411`).

If the target game returns `0x80020063`, it can be overwritten to the SDK version of the target game `eboot.bin` / `libc.prx` during compilation:
```bash
make clean && make SDK_VER=0x10590001 PPR_SDK=0x07000038 SDK_UNK=0x00000411
```
## Deployment and testing

1. Upload to `/data/EzHEN/sprx/ez_example.prx` on PS5:
```bash
make deploy PS5_IP=192.168.31.48
```
2. Enter the game on PS5 (it is recommended to let the game complete initialization and enter the title interface or game screen first), open **EzHEN Toolbox → SPRX plug-in**, bind `ez_example.prx` to the current game (or refer to `catalog.ini.example` to configure `/data/EzHEN/sprx/catalog.ini`) and click Manual Load.

3. Verify the phenomenon:
   - A notification pops up in the upper right corner of the PS5 screen: `EzHEN Example PRX loaded! PID: ...`
   - `module_start ok` and 3 `worker heartbeat` logs appear in `klog` (port 3232) and `/data/EzHEN/sprx/ez_example.log`.
   - The game screen continues to run normally without lagging or crashing.
