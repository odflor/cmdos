# CMD-OS 1.7.0 developer guidelines

[Project README](README.md) · [Español](AGENTS-es.md)

Oscar Flor owns CMD-OS and approves architectural decisions. Read these rules before design changes. Consult Oscar on conflicts. Inspect code, respect scope, preserve unrelated work and protect secrets. Build and test code changes. Report changes, tests, results and gaps.

Edit `AGENTS-es.md` in Spanish first. Translate into `AGENTS.md` in the same revision. Codex reads this English edition automatically. Reconcile differences against the Spanish original. Current rules supersede history.

## Current architecture

- Target the Commodore 128 in native mode with the 8502 and cc65. Keep the original KERNAL in use throughout normal operation. Use RAM under ROM.
- The CMD-OS kernel and active manager stay resident in Bank 0. All CMDP applications run exclusively in Bank 1 and statically link the high-level TUI. Do not relocate executables or lend unused conventional Bank 0 RAM to applications.
- Run one application at a time. Suspend and restore sessions. Multitasking, background music and timers are out of scope.
- Clipboard is text-only. Exchange other data via temporary IEC or M: files.
- No cross-version compatibility layers.
- Auxiliary Bank 1 RAM for CMDP and CMD-OS BASIC is undecided. Defer its manager and swap integration until Oscar Flor approves the model.

### GitHub publishing

Use Oscar Flor <oflor@yahoo.com> as both author and committer for CMD-OS changes. `subir-cambios` sets both identities when committing on any machine.

## Language

Since 1.5.0 the system, apps and HELP ship in English. Maintain the README (README.md and readme-es.md), guidelines and user manual in English and Spanish. cc65 maps `src/locale/en.h` to PETSCII. The build converts help/*.hlp to PETSCII SEQ with CR. Retain SHELL and CMDP language IDs. Accept English or neutral CMDPs and compatible sessions.

## Versioning after production release

Ship components as one matched release. ABI, CMDP headers, drivers and internal formats including swap may change without adapters or migrations. To run, port or inspect an older component, use its [release and source](https://github.com/odflor/cmdos/releases).

1.0.0 was the first production release. The first release changing the kernel, application ABI, M: format, CMDP headers or compiled CMD-OS BASIC headers is **1.5.0**. ABI and file format numbers follow their own contracts.

## Continuing on another machine

Record decisions, verified state and next steps in both guides. Clone or run `git pull --ff-only origin main` on main. Open in Codex, review guides, history and Git status. Adjust paths, run `.\build.ps1` then `.\run-vice.ps1`. Regenerate ignored `build/cmd-os.d71` and `build/music.d71` locally.

Check `DIR`, `HELP`, `MEM` and `EDIT circuit.bas`. Compile, exit EDIT and run `circuit` at the prompt. Test `PLAY B:canon-in-d D420` with the music disk in B:. Match names on disk. PRG execution accepts both PETSCII letter forms.

## Platform, boot and sessions

### Physical C128 validation

CMD-OS worked on a C128 with a 1541 Ultimate II+ emulating a 1571. Adjust keyboard mappings as issues are reproduced. Oscar Flor found REU session switching acceptably fast. Physical GeoRAM testing is pending.

### Private M: volume and Bank 1 sessions

Alt+Tab (Ctrl+Y in VICE) opens the centered kernel picker. Select a session or the active manager from EDIT or COMPOSE to switch. Esc preserves context including shell input and cursor. Discard has its own picker and confirmation.

- Require mounted M:. Explain failures. REU and GeoRAM show BOOT colors over page % when known. Name swaps by executable and index, e.g. `compose0.swp`. Free 512-byte blocks on resume. Recover from save errors.

- Save the CMDP-declared length, that many Bank 1 bytes starting at `$1000`, and execution context including cc65 zero page, CPU stack, MMU map and application drive. Verify CRC before restoring. EDIT repaints fully after resume.
- Close loader before entry. Block switching with open API, M: or KERNAL IEC disk channels. EXIT confirms shutdown with suspended sessions. N or Esc returns.
- After reboot announce persistent sessions matching ABI, context size, language and build ID. Recheck CRC and context. Real Ultimate II+ REU recovery works. NeoRAM Remix uses GeoRAM.

## Current platform and startup

- Use `-t c128`, C for the shell and ca65 for application startup. Use the 80-column VDC and cc65/KERNAL screen, keyboard and disk routines.
- Target a 1571 on device 8. `build.ps1` uses `c1541` to package `boot`, `kernel`, `shell`, `navi`, `ramprobe`, `reu.drv`, `geo.drv` and the CMDPs hello, mem, ver, chkdsk, help, run128, run64, edit, basic, basrun, navi, compose and play.
- `tools/make-boot-sector.ps1` installs and reserves track 1, sector 0. The sector loads BOOT through the KERNAL and jumps to `$B380`. BOOT displays the centered cyan PETSCII half-block logo and a centered 46-character progress bar on row 22. Repeat three-character runs of white, light gray, dark gray, light blue, dark blue, light red, dark red and yellow. Load KERNEL at `$1400`. The kernel invokes the loader for the first SHELL while the animation continues. Boot bypasses BASIC 7.0.
- Map RAM at `$4000–$BFFF` while retaining KERNAL, screen editor and I/O. Select 80 columns, disable 40-column output and run at 2 MHz.
- Launchers use two 1571 drives, music in B: and SID 2 at `$D420`. `run-vice` disables expansions, `run-vice-reu` selects 16 MiB REU and `run-vice-georam` selects 4 MiB GeoRAM.
- On Windows, `build.cmd`, `run-vice.cmd`, `bajar-cambios.cmd` and `subir-cambios.cmd` invoke their PowerShell counterparts with process-local `-NoProfile -ExecutionPolicy Bypass`.

## Console and disks

| Input | Contract |
| --- | --- |
| `A:` through `D:` | Select IEC 8 through 11. Default prompt is `CMD-OS A:>`. |
| `DIR [drive:][pattern] [/B] [/W] [/P]` | List without switching. /B names, /W columns, /P paging. Detail shows blocks, right-aligned KiB in parentheses, type and name. Estimate 254 useful bytes per IEC block. Show allocated 512-byte blocks and actual KiB on M:. |
| `RUN name` or `name` | Built-ins win. Try .bat, .cmd, .prg in order for bare names. Preserve arguments. Delegate BASIC p-code to BASRUN. |
| `[drive:]name` | An explicit executable drive preserves the active drive for arguments. |
| `HELP [file [topic]]` or HELP key | Load help.cmd from the system root. No arguments opens cmd-os.hlp. |
| `CLS`, `VER`, F3 | Clear to the top left, show version or recall the last submitted command for editing. History survives application returns. |
| `EXIT` | List suspended sessions, confirm if present and signal safe power-off. |
| `M:`, `FORMAT M: [/F]` | Select mounted expanded memory or initialize with confirmation. /F permits reformatting a mounted volume, deleting files and sessions. |
| `COPY source [destination]` | Copy PRG, SEQ or USR. Default to the active drive. Drive-only targets keep the name. Preserve existing destinations. |
| `CHKDSK drive:` | Bank 1 utility for A:–D:, mounted M:, . or .: for current. Return an error on incomplete checks or persistent read errors. |
| `REN source destination` | Rename on one drive, including `REN M:*.txt *.bak`. |
| `DEL [drive:]pattern [/P]` | ERASE is an alias. /P confirms each file. Confirm `*` and `*.*` as a group. |
| `CD [/D] [drive:][path]` | Query or change IEC folder. /D also selects the drive. |
| `DOS [drive:] [command]` | Send to IEC channel 15 and display the reply. Omit the command to read status. |
| `STATUS` | Show the last CMDP exit or DOS status code. |

Dot means the specified drive's current folder. `dir b:.`, `copy notas.txt b:.` and `navi b:.` issue no CD or active drive change. `.:` means active drive. M: has only root.

Use `*` and `?` patterns. Close directory channels before acting. Ignore ASCII case in commands. Preserve PETSCII names, `\r\n` and prompt recovery after errors.

### SD2IEC and Pi1541

Use Pi1541 browser mode for folders. Inside images, emulated DOS applies. Default boot and system root is `A:/`. Configure A–D with e.g. `build.cmd -SystemDrive B`. Start at the chosen root or mount the system image. For unqualified external commands, search the working folder then system root without changing the working drive. Test .bat, .cmd and .prg in each location. Honor explicit drives and paths. CALL stays local. Navigating the system device requires absolute opens such as `0//:name`. Use `DOS B:`, `DOS B: CD//` or `DOS B: "CD:mis temas"`. M: accepts `M:name` and `M:.` without subfolders or image mounts.

Colons mark drives only. Use / between components. Keep IEC syntax inside kernel and DOS. CD precedes leaf access and persists on failure. Examples include `PLAY B:/music/enola-gay.mus`, `B:docs/notas.txt`, `B:/docs/notas.txt`, `B:"/mis temas/tema 1.mus"` and `DIR B:docs/`. Limits are 16 PETSCII characters per leaf, 79 per line and 38 per dialog. Wildcards only in leaf. REN targets omit paths. COPY supports target paths across drives. Stage via M: for same-drive folder changes. Retain folders for batches and resumed sessions.

ABI 1 adds `KRNL_IEC_COMMAND` ($46) with device in device, command/reply in data and status in result. `KRNL_PATH` ($4B) takes drive in y, flags in style and argument in data. Success returns result=1, drive and leaf. Rebuild all components. VICE with 4 MiB GeoRAM verified 1571 status, I, error 31 on CD and STATUS. VICE's directory device handled wildcard DIR and COPY from a spaced path with matching SHA-256. Physical SD2IEC, Pi1541 and NeoRAM Remix checks remain pending.

### DOS and CD

Use DOS instead of CMD for channel 15. CD and `CD B:` query tracked paths. `CD B:docs` changes B: alone. `CD /D B:/docs` activates B: on success. `CD ..` or `CD..` ascends. `CD /` requests root via CD//. On error 30 climb known levels. Accept / or PETSCII $5C. Quote special paths. `CD disco.d64` mounts an image.

Four 64-byte paths start at `$BB32`. KRNL_CWD ($4E) returns root-relative paths. Assume root initially. ? marks abbreviation. Track each successful component only. External changes are invisible.

### Shared IEC navigation

DIR, NAVI and Open/Save share per-drive paths. KRNL_DIR_NEXT preserves type and returns x as / for folder, @ for image or space for file. Filter only files. Enter opens folders or mounts images. Left in lists, NAVI or empty shell input acts like CD .. including leaving an image. Otherwise preserve editing. Images and M: are flat.

## Memory and kernel services

The kernel loads SHELL from the system drive, retains active drive and exit code and starts CMDPs after SHELL returns. Files and sessions share M:.

Rebuild kernel, SHELL and CMDPs together on contract changes. Link required `src/lib/` modules statically. They swap with the app. Read menu definitions in Bank 1. Fit groups on screen. Return selected index or zero on cancel. Keep console and session picker in kernel. Alt+Tab works via keyboard services without TUI.

### Bank 0 residency policy

Keep frequent operations resident and share routines. Reorganize Bank 0, including RAM under ROM, while respecting MMU, vectors, zero page, common area, I/O and active reservations. Separate utilities as CMDPs based on function, frequency or size, e.g. VER, MEM and HELP.

COPY, DEL, ERASE, REN and RENAME are resident. Enumerate up to 255 names of 17 bytes under KERNAL ROM, then close the directory channel. Never persist application data there. `ver.cmd` gets VRAM through the count field of `KRNL_ARGS`.

Link SHELL against stateless cc65 kernel routines using `kernel.lbl`. BOOT checks kernel and SHELL build IDs against its own. Distribute these files with the matching NAVI. The internal SHELL header has a language byte and four little-endian build ID bytes. CMDP and BASIC headers remain unchanged.

### Bank 0 map and limits

BOOT runs `ramprobe` at the shell address. Probe REU and GeoRAM, restoring test bytes. Load only the matching driver. Without hardware, reserve the 256 bytes shown in MEM but load neither driver. SHELL replaces the probe. GeoRAM uses a `$DE00` window with selectors at `$DFFE` and `$DFFF`.

| Range | Use |
| --- | --- |
| `$0002–$001B` | cc65 zero page |
| `$0400–$05F6` | Common area backup in VIC-II memory |
| `$1300–$13FF` | Optional M: driver |
| `$1400` through BSS end | Resident kernel |
| $763C–$B93B | SHELL / NAVI (16.75 KiB, stack of 896 bytes for SHELL or 640 for NAVI) |
| $B93C–$B98B / $B98C–$B9FF | History / unassigned |
| $BA00–$BB31 | Three batch frames |
| `$BB32–$BC31` | IEC paths |
| `$BC32–$BC51` | Unassigned |
| `$BC52–$BFFF` | Kernel C stack grows down from `$C000`. BOOT temporarily uses part. SHELL can reclaim BOOT STARTUP and COLD but must end before _boot_live. |
| `$C000–$C1FF` | Clipboard under ROM |
| `$C200–$CFFF` | Temporary manager backup |
| `$D000–$DFFF` | 50-row cache in RAM behind I/O, accessed only with the RAM map. |
| `$E000–$F0EE` | SHELL matches or manager backup |
| `$F0EF–$FEFF` | Temporary manager backup |

Use kernel labels to place the probe and shell and generate MEM. `__APP_STACK_TOP__` determines each CMDP reservation within Bank 1. MEM clears the display and shows Bank 0 totals and color RAM. Esc returns. Enter clears and shows Bank 1, common RAM and expanded memory. Place the prompt below the second map.

### Shared Bank 0 viewer

KRNL_VIEW ($59) takes a terminated name in data and drive in y. Set style to 0 for literal SEQ, 1 for literal HLP, 2 for system-root help 3 for HELP arguments or 4 for the BASIC word at the cursor. Close files before calling. Redraw the application on return. Keep About local.

The kernel exchanges the first 45 pages of SHELL or NAVI with RAM under ROM, validates viewer.ovl and restores the manager even after a load failure. Optional viewer.cch on M: follows SHELL cache rules. Bank 0 auxiliary RAM is scratch. Preserve Bank 1 and the clipboard. Never switch sessions inside the viewer. BOOT hands the kernel its loader and status pointers before SHELL reclaims cold code. Check overlay and live BOOT bounds at build time.


### M: and memory status

Boot reports VDC VRAM and expansion capacity. M: v3 uses a directory, FAT and chained 512-byte blocks shared by sessions and files. Maximum file length is 65,535 bytes. DIR reports logical size, allocated and free totals. Usable REU space is 126.5 KiB at 128 KiB and 16,312 KiB at 16 MiB. Initialize old volumes with `FORMAT M:`.

### CMDP v1 header

Follow the 16-byte header with the raw executable, without a PRG address or BASIC stub. Two-byte values are little-endian. Compare signature bytes directly because cc65 character literals can map to different PETSCII values. Write lowercase names on the image and preserve RUN input.

| Hex offset | Field | Rule |
| --- | --- | --- |
| `00–03` | Signature | `43 4D 44 50` (CMDP) |
| `04` | Format | `01` |
| `05` | Bank and console | `02` for Bank 1 or `06` to retain console output on return |
| `06–07` | Load address | `$1000` in Bank 1 |
| `08–09` | Entry offset | Relative to load address, packaged as zero, must lie within payload |
| `0A–0B` | Payload size | Bytes read and copied from load address |
| `0C` | Required API | Loader requires 1. Rebuild for interface changes. |
| `0D–0E` | Total RAM | Contiguous bytes from load address including code, data, BSS, stack and workspace. Cover the payload and fit in 44 KiB. |
| `0F` | Language | 0 neutral, 1 English, 2 Spanish. Accept active language or neutral. |

Default C stack is `$0400` bytes inside the reservation. Swap saves and restores the declared range. Recompile older executables. Old .swp formats are incompatible.

### Bank 1 and TUI API

| Range | Use |
| --- | --- |
| `$0000–$0FFF` | Temporary common RAM during loading and execution. Bridge at `$0E00`, ABI request at `$0F70`. Preserve and restore the sprite area used by the bridge. |
| `$1000–$BFFF` | 44 KiB CMDP window including C stack and workspace |

ABI 1 uses a common 128-byte request buffer. Save cc65 zero page, switch to Bank 0, run services on the kernel C stack with IRQs enabled and restore CMDP context and mapping. Services cover console, keyboard, files, directories, expanded memory, arguments and shell requests.

Use `src/kernel/cmdosk-abi.h` colors, cyan on black and yellow for menus and dialogs. F7 opens application menus such as File, Edit and Help. HELP and Help → Help open the SEQ guide through KRNL_VIEW. About shows the program name above the Crazy Retro Boy credit. VER shows the boot logo, version, machine, CPU, VDC, VRAM, M: capacity, active drive and palette below. Restore cyan on return. Branding lives in `src/runtime/cmdos-branding.h`.

Separate Exit with a horizontal line connected to both sides. Use yellow frames. Dialog titles span the first interior row in reverse video with at least one space at each edge. Show keys in normal video below a blank row. Session switch and discard pickers also leave a blank row between title and list.

EDIT keys: F1/F3 open/save, F2/F4 document bounds, F6/F8 row bounds, Ctrl+U/D pages, Tab four spaces. F5 marks to cursor in reverse. Esc clears. Ctrl+C/X/V share 512 bytes. Show shortcuts. Frame mark/copy/cut/paste with PETSCII separators. File has Save As. Search has Ctrl+F Find, Ctrl+R Replace, Ctrl+G Continue (one exact match from cursor), Ctrl+Z Undo last edit.

### Multichannel disk API

Two simultaneous channels shared by IEC and M: retain device, mode and position. EDIT uses ABI requests. COPY opens source and destination together using the same resident routines.

CHKDSK runs native IEC VALIDATE to rebuild the BAM. Reserve track 1 sector 0 again if it contains a C128 boot sector. DOS can discard unclosed files. Read validly named PRG, SEQ and USR files and compare against directory block counts. Other files receive native DOS validation.

On mounted M:, check directory and FAT chains. Cut cycles and excess chains, recover orphan blocks and retain reachable data. First directory entry wins shared blocks. Rename invalid or duplicate names to an unused `lost-N.chk`. Invalidate cached chain position and allocation pointer. Repair requires a mountable header.

| Operation | Input | Result |
| --- | --- | --- |
| `KRNL_DISK_READ_OPEN`, `KRNL_DISK_WRITE_OPEN` | y = 0 for M: or 8–11 for IEC, style = PRG/SEQ/USR, data = NUL-terminated name | x = handle 1 or 2. On failure x = 0 and result carries the error. |
| `KRNL_DISK_READ` | x = handle, count up to 128 | data holds bytes. result is count, zero at EOF or `KRNL_DISK_ERROR`. |
| `KRNL_DISK_WRITE` | x = handle, count and data | result = 0 for a complete write |
| `KRNL_DISK_CLOSE` | x = handle, count = 0 to finish or nonzero to abort | Release channel. M: leaves aborted writes unpublished. IEC callers must clean up partial files. |

Block session switching with an open API channel or KERNAL IEC disk channel.

### Main menus and navigation

In EDIT, COMPOSE and NAVI, F7 opens the menu, Esc closes it and Ctrl+W exits. Keep Exit last in the first menu (Disk in NAVI, File in editors) and confirm unsaved changes. Always place Help last on the menu bar. In EDIT, show Basic immediately before Help only for .bas files. Main pull-downs have no title or footer. Dialogs and lists retain key hints.

NAVI displays 19 rows and Disk, File, Help, F7 MENU. Help includes Help and About. File contains file and navigation actions, Disk contains drive and directory actions. Reserve the footer for counts and messages. Within one page, reuse the directory in memory and redraw only the old and new selection.

EDIT navigates locally, skips redraw for plain cursor moves and scrolls in blocks. Preserve 80-column wrapping.

### Filename and dialog rules

Names are case-sensitive. Generate lowercase hyphenated names such as `mi-documento.txt`. Preserve user and disk spelling. Accept up to 16 printable PETSCII characters including spaces, underscores and extended graphics. In the shell and BAT files, double-quote names containing spaces, underscores or special characters. Leave drive prefixes outside, e.g. `COPY B:"mi_archivo.txt" M:"mi archivo.txt"`. Letters, digits, hyphens, periods and wildcard patterns may be unquoted. Dialogs accept literal directory names. Never store syntax quotes. Exclude double quotes, colons, commas, equals signs and control characters. Reserve `*` and `?` for patterns. Use the last dot for extensions and append lowercase .cmd when appropriate. VICE verified matching SHA-256 after copying `"test name.cmd"` to `B:"target_file.cmd"`.

Enter on an empty name opens the active drive's filtered picker. Up/Down navigate and Enter selects or accepts an existing suggestion. Esc cancels from input, list or confirmation without losing the proposal. EDIT filters SEQ and confirms replacing a different existing destination.

In EDIT and COMPOSE, F1 cycles drives from either field or list using `KRNL_NEXT_DRIVE` ($4C). Tab switches focus. F2 creates folders in either view and in NAVI, except on M: or inside mounted images. F2 removes text in COMPOSE's subtitle dialog. Show folders with / even under filters. Enter descends and Left ascends on IEC. Open and Save use the shared multicolor progress bar.

EDIT reads SEQ with CR, LF or CRLF and writes PETSCII with CR. Enforce 27.5 KiB after normalization. Suggest the current drive and filename. Append .txt to extensionless typed names within 16 characters. Preserve explicit extensions, picker names and quoted literal arguments. For replacements, write and close `cmdos-edit.tmp`, retain the original as `cmdos-edit.bak` through rename and remove the backup after success. Allow room for the temporary file. Redraw changed characters only and avoid scanning the viewport when wrapping is unchanged.

## External applications

### Memory model

`src/cmdos.c` retains shell state including the active drive. RUN validates the header and requirements, copies directly to the linked address and closes channels before entry. Execution is synchronous. The kernel reenters the shell on return. Flags declare compatibility and never relocate code.

### SID music and karaoke

COMPOSE and PLAY run in Bank 1, share an engine and use ABI screen, keyboard and file services. `KRNL_KEY_POLL` is nonblocking. Time rows against VIC raster and account for PAL/NTSC. Mono uses `$D400`. Stereo assigns three tracks per SID after selecting the second address.

COMPOSE starts with SID output None, exposes three voices, skips .str import and saves .mus and .wds. If a .str exists, Save As under a different name. Select an address before opening for six-voice import, editing and export. None hides secondary notes in memory. Write historical SIDPlayer PRGs. Each .mus and .str holds a load address, voice lengths and three command streams. WDS holds PETSCII synchronized by lyric commands in .mus.

COMPOSE fits 512 rows and 12 KiB combined. Import the first 512 rows of longer songs. F5 previews the original until edited. PLAY fits 30.75 KiB. Historical decoding is partial and grid import simplifies timbre. Enhanced Sidplayer audio parity and graphical WDS remain pending.

F7 opens menus. Put Extend and Shorten last in Song below a separator after page commands. Match EDIT shortcuts and keep messages and filename in the status bar. PLAY shows distinct colored meters per voice and one lyric line. Keep code, state and music within the CMDP window. Set flag `$04` to retain console output. See the [COMPOSE and PLAY manual](doc/compose-play.md). VICE verified grid import, .mus/.str/.wds export and playback, stereo meters and lyrics.

### Approved BASIC decisions

These rules govern the default CMD-OS BASIC dialect. Only cbm can target standalone C128. The `#dialect cbm` directive allows implicit declarations and treats `STOP` as `END`.

- **Variables.** Declare scalars and arrays with `DIM` before reading or assigning them. Use type suffixes. Exclude `DIM … AS type`. `A` and `A!` denote the same SINGLE variable. Declaration requires no explicit initial assignment. Reads return zero or an empty string until the first assignment. An undeclared variable causes a compile error. After `CLEAR` removes a variable, using it before another `DIM` causes a runtime error.
- **Arrays.** Allow up to 255 dimensions. Repeating `DIM` on the same array resizes it and discards its data.
- **Jumps and blocks.** `GOTO`, `GOSUB` and `IF … THEN` use only labels as jump destinations in the cmdos dialect, including when the directive is omitted. Reject numbered lines. In cbm reject labels and require line numbers as jump destinations, even with #target cmdos. Number every program line in strictly increasing order, including comments and blocks. Only directives and blank lines remain unnumbered. When migrating to the cmdos dialect, review the jumps and replace numbers with descriptive labels. Each label occupies its own line to distinguish it from the statement separator `:`. After `IF … THEN`, a block may start with `BEGIN` on the next line and closes with `BEND`. `EXIT` leaves the innermost `FOR … NEXT`, `WHILE … WEND` or `DO … LOOP`.
- **Pausing and termination.** `SLEEP` takes seconds. Terminate with `END`. Exclude `STOP` and all forms of `WAIT` in the default dialect.
- **Execution from BASIC.** `RUN` requires a `.prg` file and starts it at the beginning with fresh data. Reject bare `RUN`, line numbers and labels as targets. Keep `RUN64` and `RUN128` as independent shell commands outside the BASIC language. When open file handling is implemented, `CHAIN` may preserve open files and `RUN` must close them. Both `CHAIN` and open file handling remain pending.
- **Disk.** Use `DIRECTORY` to list files and `DIRECTORY D$()` to resize the declared string array and store one row per directory entry. Exclude `CATALOG` and `CMD`. Defer `BLOAD` and `BSAVE`.
- **Display.** The sixth `WINDOW` parameter controls the border. When enabled, draw the border at the requested coordinates first, then set the writing area inside it. Keep `REVERSE`, `UNDERLINE` and `BLINK`.
- **Debugging and hardware.** Exclude `TRON`, `TROFF`, `BANK`, `POKE`, `SYS` and `RREG` during normal CMD-OS execution. Preserve separate `POKE` support for standalone C128.

### BASIC compiler and runtime

`A:COMPOSE musica` selects the executable drive while arguments use the active drive. RUN recognizes the full p-code header and invokes system BASRUN. Prefer .cmd over .prg.

EDIT is the sole editor. For .bas SEQ files show Basic. Ctrl+B saves edits and chains BASCOMP. BASCOMP streams up to 27.5 KiB normalized. Recompile old PRGs. Require DIM in the default dialect. EXIT leaves the innermost loop. Test with tools/test-basic.c in sim65. See the approved BASIC decisions in this guide and the manual in doc/basic.md.

Run `BASIMP` to pick a tokenized PRG or enter `BASIMP B:game.prg`. From a .bas file in EDIT, choose F7 → Basic → Import BASIC. Enter detects BASIC 2.0 at $0801 and BASIC 7.0 at $1C01. Press 2 or 7 to choose manually. F1 changes the output drive. Enter saves a copy as game-0.bas and opens it in EDIT. The importer keeps the original PRG and looks for a free suffix from 0 through 9. Esc cancels.

Review warnings. Binary data following the program is omitted. Recognized keywords survive import even when the compiler does not support them yet. Check [token:n] markers and machine code calls before running.

Open .bas files directly in EDIT. When importing a tokenized PRG, BASIMP distinguishes BASIC 2.0 and 7.0 input formats and writes `#dialect cbm` and `#target c128`. The default target for cbm is standalone C128. Ctrl+B builds a standalone 40-column PRG. Ctrl+E compiles and launches it from IEC through RUN128, leaving CMD-OS. To use BASRUN in 80 columns, switch to `#target cmdos` and adapt hardware-specific code. The cmdos dialect supports only this last target.

The v2 p-code limit is 19,712 bytes (19.25 KiB), including the header. Code and data share 21.5 KiB in BASRUN and 22 KiB on standalone C128. At maximum program size this leaves 2.25 and 2.75 KiB for data respectively. In BASRUN, saved DIRECTORY rows also use that space. If memory runs out, reduce array dimensions or program size.

Keep basimp.cmd, bascomp.cmd, basrun.cmd, bas128.lib alongside EDIT and both native launchers in the system root. BASCOMP checks library size and checksum. Rebuild together with build.cmd. The basic-fast.s path reuses the empty expression stack for FOR loops with exact integral addition and subtraction. On precision loss resume at the pending operation. Run tools/test-basic.c, tools/test-basic-import.c and tools/test-basic-fast.c in sim65. VICE ran 19,712 bytes on both C128 targets. The 1,000-iteration microbenchmarks measured 9.2× to 13.5× against ROM BASIC. The 2–3× goal for complete programs remains unverified.

BASIC, 31 December 2026. LEN and ASC read PETSCII bytes. CHR$ encodes one byte in references $5000–$50FF, separate from p-code and DIRECTORY. Keep basic-fast.s offsets aligned with basic_scratch.fast. Fast FOR metadata uses the expression stack only while empty. All three sim65 suites passed, including all 256 PETSCII values. VICE confirmed all three functions in BASRUN. Test PRGs built from the same p-code and bas128.lib gave matching results in x128 (VIC-II). Before extending string support BASRUN ended at $BFF4 with 12 bytes to spare.

LEFT$, RIGHT$, MID$, STR$ and VAL work on both C128 targets. Multi-byte results use reusable blocks at the start of the data area. Values from $9000 up are internal references rather than physical addresses. Stack and variable references keep results live. CLEAR ALL resets the area. No auxiliary RAM is used. build.ps1 runs tools/basic-outline.ps1 to share repeated cc65 sequences. This build ends BASRUN at $BCE3 with 797 bytes left below $C000. Code and data limits are unchanged. Run tools/test-basic.ps1 from PowerShell with cc65, cl65 and sim65 on PATH. The migration test compiles BASIC 2.0 and 7.0 for both targets. VICE x128 displayed 128 when running the $0801 import with BASRUN and as a standalone PRG. VICE produced matching output for the same p-code in BASRUN and test PRGs using bas128.lib, including 200 STR$ assignments. BASCOMP uses one target namespace per dialect and preserves all 16 bits of the line number. The compiler for the two C128 targets leaves 1,287 bytes of headroom. Run tools/test-basic.ps1 -Benchmark to reproduce the sim65 results in the roadmap. Full program comparisons with ROM BASIC remain pending.

[BASIC roadmap](doc/basic-roadmap.md). Optimize the runtime and maintain reproducible benchmarks. Complete BASIC 2.0, migrate real programs, extend BASIC 7.0 and improve EDIT. Evaluate streamed output, RAM under ROM and both native banks before adding overlays with shared state. The auxiliary memory model still needs approval.

Separate Bank 1 CMDPs return to the active manager. EDIT reloads the source at the cursor or error offset without expansion. Undo resets. Keep circuit.bas and sky-arc.bas. See [manual](doc/basic.md).

### Batch and native execution

SEQ .bat supports ECHO, @, REM, GOTO, IF [NOT] with ERRORLEVEL, EXIST or string comparison, CALL, SHIFT, PAUSE and %0–%9. The kernel preserves up to three active batch frames across programs. Limit lines to 79 characters and close the channel before each command. Earlier bilingual VICE tests covered both banks, exit codes and CALL returns. FOR, pipes and redirection remain pending.

RUN128 and RUN64 validate IEC PRGs on A:–D: and check suspended sessions like EXIT. RUN128 restores BASIC 7 at 1 MHz. RUN64 uses KERNAL mode switching to initialize C64 BASIC V2 or enter machine code. Accept BASIC or a decimal entry address. Default BASIC load addresses are `$1C01` and `$0801` respectively. Apply common filename rules and reject leading dollar signs that request directories. VICE tested BASIC, machine code on IEC 9 and cancellation with suspended sessions. Oscar verified RUN64 on hardware. Physical RUN128 and end-to-end quoted native names remain pending. Configurable shell selection is a future option.

`src/apps/hello.c` demonstrates cputs, KRNL_ARGS, KRNL_KEY_READ and returning from main with output still visible. Shell startup in `src/runtime/cmdos-app-crt0.s` selects the Bank 0 cc65 map, saves shared zero page and initializes BSS and its own C stack. Restore zero page including the kernel C stack pointer, CPU stack pointer, INIT_STATUS and MMU mapping. Set STATUS and RTS. The kernel retains the result for STATUS. Cooperative native execution preserves the CPU call chain.

### NAVI and application return

Keep navi, edit.cmd, basimp.cmd, bascomp.cmd, basrun.cmd, play.cmd, run64.cmd and run128.cmd at system root. Start on the active drive. F1 changes drive, F2 creates a folder, F3 views SEQ, F4 edits, F5 copies, F6 confirms deletion and F7 opens menus. Esc cancels. Show the last seven levels and children. Read up to 1,024 entries.

NAVI replaces SHELL in Bank 0. Ctrl+W brings SHELL back. When a program ends, including a resumed session, it returns to the active manager. NAVI shows a multicolor bar while loading a CMDP, then rereads the directory on return, keeps the selection index and clears marks.

On a mounted M: with enough space, DIR M: lists shell.cch and navi.cch as each manager is cached. DEL can remove either file. The next load from the system drive recreates it. These files speed up switching managers. Discard appears only when there are saved sessions.

Type in the file list to find a name by prefix. Up and Down cycle through matches. DEL erases a character, Tab accepts, Enter opens and Esc restores the selection. Ctrl+R refreshes the directory.

Press Ctrl+F or choose F7 → File → Filter. Use `*` for any number of characters and ? for one, as in `*.bas` or `???.cmd`. Folders remain visible. Changing the filter clears marks. Ctrl+A marks only visible files. Clear the field or enter `*` or `*.*` to show all files. Esc cancels.

In NAVI press Enter on a SEQ .bat file to run it in SHELL. F3 views it and F4 edits it. After the last nested script, press a key to return to NAVI. Batches accept internal commands and five external commands, VER, CHKDSK, PLAY, RUN64 and RUN128. SHELL reports and skips NAVI and interactive applications, including EDIT, COMPOSE and BASIC programs, then continues. Successful native launches leave CMD-OS.

Check CMDP byte 5, even for renamed files. $02 selects Bank 1, $08 allows batch execution and $10 pauses output in NAVI independently of $04. Use KRNL_BATCH_PUSH for BAT, KRNL_RUN_EXACT for literal names and KRNL_CHAIN for EDIT → BASCOMP → BASRUN → EDIT. KRNL_ARGS.style identifies NAVI when nonzero.

Link both managers against kernel.lbl. Rebuild BOOT, KERNEL, SHELL, NAVI and CMDPs together. Validate CCH ($81) size and checksum before use. On failure load from the system drive. Protect other file types.

Reserve $05F7–$0713 for swap, $0714–$0793 for NAVI state and $0794–$07F4 for launch parameters. NAVI borrows Bank 1 $1000–$63FF for 1024 × 21 bytes only while no CMDP runs. The viewer uses the Bank 0 scratch ranges listed above.

Right-align NAME/CMD-OS F7 Menu with one trailing space. Use BASIC for .bas in EDIT. Keep Filter and New folder on the current drive without a drive selector. Redraw only changed cells or rows within a page.

Run automated VICE checks only on an isolated desktop with `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/test-vice.ps1 -Monitor build/test.mon`. Supply a monitor script ending in quit. Reserve visible launchers for explicit user requests.

- KRNL_PATH reports quoting in x. EDIT honors literal names. Read SEQ in blocks without executing screen controls.
- After successful CD into D64, D71, D81, D80, D82, G64, G71 or NIB, show a flat disk. Enter mounts IMG, Left leaves it. B:. refers to the mounted disk. KRNL_CD_SUFFIX ($4D) returns the tracked IEC path suffix. External changes are invisible.

### PRG dispatch in NAVI

Enter recognizes CMDP and BASIC p-code by header regardless of extension. Only unidentified PRGs offer Run as with CMDP, BASIC (BASRUN), C64 (RUN64) or C128 (RUN128). Preserve name and device. Esc cancels. Native launches require IEC.

Prioritize .mus PRG or SEQ for PLAY. Open .bas SEQ in EDIT, compiled BASIC in BASRUN and other SEQ in EDIT. F3 views SEQ. Ctrl+U/D page back/forward. Esc closes. Cache 50 rows and reread earlier ones. Enter opens .hlp as help. PLAY shares COMPOSE's SID output list. F7 pauses for address selection or None. Esc cancels. Keys 1–6 toggle voices and M indicates mute. Menu and SID 2 state use 2 KiB formerly allocated to music.

### NAVI file marks and operations

Space toggles a file. Ctrl+A marks all loaded files and Ctrl+L clears. Discard index-based marks on reload. F5 copies marked files to another drive's current folder. F6 confirms once per group. Without marks operate on the current item.

In Folders, F5 copies the selected tree including empty folders to another directory-capable IEC drive. Preserve existing files and never merge folders. Support PRG, SEQ and USR. M: and mounted images accept files only. F6 removes only empty folders.

Reuse directory storage in blocks of 32 entries per level. Close directories before copying. Respect each drive's 63-character path limit. Restore both working folders on success, failure or cancellation. Esc stops between items. Completed operations stand.

On 2026-12-26 VICE copied two marked PRGs between temporary D71 images, verified contents and deleted both with one confirmation. sim65 mocked disk services for empty folders, over 32 entries, conflicts, copy failure, cancellation and flat targets. Test on real SD2IEC and Pi1541.

## Repository references

`examples/` holds standalone VDC demos, PRGs, disks and archives. lorem128 and vdc_real_40_columns test 40 columns, spotlight128 scrolls, vdc_blink, vdc_blink2 and vdc_random_art exercise attributes and VRAM, mandala128 draws patterns. Use individual .bat files or `cl65 -t c128 -O -o example-vdc.prg examples/example.c` for the [80-column demo](examples/example.c). KeystoneKapers.prg is absent. crazy-lander, lander-c128 and quad build separately. common contains VDC routines. CMD-OS builds from src/ and generates its own sector despite the archived 256-byte bootsect.128 in c128 bootsect.7z.

MIT LICENSE. Git ignores build/ and .o. On main, bajar-cambios.ps1 pulls with rebase. subir-cambios.ps1 stages everything before committing and pushing.

## Integration on 2026-12-30

1.7.0 keeps ABI 1, CMDP and M: formats. BASIC uses p-code v2. SHELL's internal header grew. Resident file commands live in `src/apps/dos-files.h`. Exclude legacy copy.c and fileops.c. VICE tested DOS, CD, drive directories, NAVI, EDIT/HELLO returns, folder creation, wildcards and mismatched SHELL rejection. Image simulation used a D64-suffixed folder.

## NAVI in 1.7.0

Keep Ultimate support private to NAVI. Probe $DF1D without writing. Only load 1541u2.drv on selection. Build it as a padded SEQ file and verify its linked size and checksum. Cache the original under Bank 1 ROM at $E000–$F77F (47 × 128 bytes in this build). Execute a working copy at $1000 and rebuild the directory on return. Reserve the cache while NAVI is resident. Never rely on M: for this operation.

Use UCI Control $29 with effective addresses, exclude duplicate IDs, non-drives and powered-off units. Recheck before DOS $23/$24 and always send an explicit ID from 8 to 11. Keep UCI filenames in ASCII. Convert only for display. VICE simulated directory packets, target selection, mount, eject and a disappearing drive. Verify on hardware at 2 MHz, including recovery after replacing A: without expanded memory.

For IEC folders use the Pi1541 browser header or SD2IEC G-P native partition response after closing the directory. Never infer host filesystem access from an Ultimate emulated floppy.

## Proposed priorities

1. Fix reproducible physical keyboard issues.
2. Evaluate more statically linked CMDP libraries.
3. Test more Bank 1 batch workflows before optimization.
4. Measure physical GeoRAM session switching.
5. Verify NeoRAM Remix detection and M: on hardware and actual image mounts on SD2IEC/Pi1541. Earlier VICE tests covered both languages without expansion, GeoRAM 512 KiB/2 MiB and REU 128 KiB/16 MiB.
6. Test physical RUN128 and quoted native names with spaces and symbols.
7. Compare PLAY event timing, modulation and SID writes with historical playback. Preserve originals for preview and document grid export losses.

## Historical context

Earlier figures and designs below apply only to their respective builds.

### Development history

1. `3c6e15a` and `aa08ad1` established D64 boot, VDC and CMDP. `92c5b9b` consolidated sources.
2. Early RUN shared one API across small Bank 0 and large Bank 1 programs.
3. Separate visible stacks fixed overlap and ROM mapping.
4. MEM derived inclusive ranges and KiB totals from boot.prg.
5. VICE confirmed DIR showed `"cmd-os" co 2a`.
6. HELLO and MEM ran at `$5000–$AFFF` with stacks at `$B000–$B7FF` and `$B800–$BFFF`. That build reported 36.44 KiB used and 4.70 free at `$3D32–$4FFF`.
7. Bank 1 EDIT introduced MMU bridging and resident TUI. VICE verified a 33,792-byte SEQ grew by one byte.
8. BASIC 7 colors, single borders, menus, filename status, safe replacement and incremental drawing followed.
9. EDIT gained 80×21 visual wrapping without stored breaks.
10. F7 New and Exit confirmed dirty changes.
11. Implicit CMDP launch retained built-in priority.
12. Empty Enter opened the reusable SEQ picker.
13. VICE checked D71 autoboot, 2 MHz console, HELLO, MEM, EDIT and EXIT. DIR gained totals and CMDP launches became quiet.
14. ABI 1 split SHELL and added declared RAM for swap. VICE preserved unsaved text.
15. M: adopted 512-byte blocks. Tests covered ten files plus a session on 128 KiB, 16 MiB capacity and DEL recovery.
16. Wildcards, editing, clipboard, About and three HELP screens were tested.
17. English and Spanish builds tested boot, format, help, language rejection and English resume.
18. Windows reached 44 and 17.25 KiB with `$7300` alignment. VICE checked 31 KiB resume, MEM and reverse selection.
19. Separate BOOT/KERNEL/SHELL enabled animated progress, IEC probing and VRAM/REU reporting. DIR alignment was checked.

### December 7, 2026 publication

BASIC shared compile/save paths, replaced PRGs after successful writes and located errors. Shell lookup, BASRUN, native launchers, per-match DEL output and Expanded Memory labeling were in place. Bilingual HELP had seven pages. Bank 1 PLAY then held 33 KiB. VICE covered meters, BASIC, batches, prefixes, wildcards and HELP. Resource lending was then undecided.

### Release 1.0.0 and follow-up

Both editions shipped CHKDSK, optional drivers and six launchers. VICE checked detection, formatting, round-trip hashes, repairs and Alt+Tab with unsaved text. Retain CLR/HOME for start, Ctrl+U/D for pages across editors and patterns, an Edit menu separator above paging and F5 first in the clipboard group. BASIC Ctrl+E compiles, saves and runs without success notice. Ctrl+B confirms success. PRINT returns to column zero unless terminated with a semicolon. Keep the [English illustrated manual](doc/CMD-OS_1.0.0_User_Manual.pdf) as historical reference.
