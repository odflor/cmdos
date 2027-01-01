# CMD-OS 1.7.0

[Español](readme-es.md) · [Developer guidelines](AGENTS.md) · [Lineamientos en español](AGENTS-es.md)

**CMD-OS 1.7.0** · [Illustrated user manual (PDF)](doc/CMD-OS_1.7.0_User_Manual.pdf) · [Manual ilustrado del usuario (PDF)](doc/CMD-OS_1.7.0_Manual_del_usuario.pdf)

Markdown · [English](doc/CMD-OS_1.7.0_User_Manual.md) · [Español](doc/CMD-OS_1.7.0_Manual_del_usuario.md)

Archive · [1.5.0 English](doc/CMD-OS_1.5.0_User_Manual.pdf) · [1.5.0 Español](doc/CMD-OS_1.5.0_Manual_del_usuario.pdf) · [Illustrated user manual for release 1.0.0 (PDF)](doc/CMD-OS_1.0.0_User_Manual.pdf) · [HTML source](doc/CMD-OS_1.0.0_User_Manual.html)

**CMD-OS BASIC · p-code v2** · [English manual (PDF)](doc/basic.pdf) · [Manual en español (PDF)](doc/basic-es.pdf)

**COMPOSE + PLAY** · [English manual (PDF)](doc/compose-play.pdf) · [Manual en español (PDF)](doc/compose-play-es.pdf)

[BASIC roadmap](doc/basic-roadmap.md) · [Hoja de ruta de BASIC](doc/basic-roadmap-es.md)

## 1. Overview

Version 1.7.0 adds an optional Ultimate II+ image browser to NAVI. Use **DOS** for IEC channel 15, **CD** to navigate folders and **NAVI** to browse files. COPY, DEL and REN run from memory. Install BOOT, KERNEL, SHELL and NAVI together from the same disk image. Physical SD2IEC and Pi1541 testing is still pending.

Command-OS is a DOS-style working environment for the Commodore 128 in native mode. It boots from a D71 disk image on a 1571 at IEC device 8, uses the 80-column VDC display, and runs the CPU at 2 MHz. At startup, it reports installed video memory and the detected REU or GeoRAM-compatible expansion.

Command-OS includes the NAVI file manager, a command shell with batch files, one editor for SEQ text and BASIC sources, a p-code compiler and runtime, the COMPOSE SID tracker, and the PLAY music player. EDIT, BASCOMP, BASRUN, COMPOSE and PLAY run in Bank 1. `RUN128` and `RUN64` launch native programs outside CMD-OS. With a supported REU or GeoRAM-compatible expansion of at least 128 KiB, `M:` provides Expanded Memory storage and lets you suspend and resume Bank 1 applications. The interface and help are in English.

## 2. User guide

In VICE, mount `build/cmd-os.d71` on the 1571 at device 8 and use the 80-column display. The project launcher sets both up for you. At the prompt, type `HELP` or press the physical **HELP** key. HELP opens `cmd-os.hlp`. Press F6 for the index or Esc to return. Keep the boot image mounted at device 8 so the kernel can load the shell and system commands.

| Command | What it does |
| --- | --- |
| `A:`, `B:`, `C:`, `D:` | Select IEC devices 8, 9, 10, and 11, respectively. |
| `DIR [drive:][pattern] [/B] [/W] [/P]` | Lists files on the specified drive without changing the active drive. `/B` shows names only, `/W` uses columns, and `/P` pauses between pages. |
| `RUN [drive:]name [arguments]` | Runs a program on the selected drive. A bare name searches `.bat`, then `.cmd`, then `.prg`. The same search applies when you omit `RUN`. |
| `COPY source [destination]` | Copies PRG, SEQ, or USR files. Omitted drive letters default to the active drive. A drive-only destination keeps the original filename. For example, `COPY *.txt M:` copies matching files into `M:`. Existing destination files are preserved. |
| `CHKDSK drive:` | Checks and repairs an IEC disk or the mounted Expanded Memory volume. For example, use `CHKDSK B:`, `CHKDSK M:`, or `CHKDSK .` for the active drive. |
| `REN source destination` | Renames files on the same drive. For example, `REN M:*.txt *.bak`. |
| `DEL [drive:]pattern [/P]` | Deletes matching files and displays each filename with its result. `ERASE` is an alias. `/P` asks before deleting each file. `DEL *` and `DEL *.*` ask for confirmation before deleting all matches. |
| `FORMAT M: [/F]`, `M:` | Format the expanded-memory drive or select the mounted Expanded Memory volume, respectively. `/F` allows reformatting a mounted volume. Formatting asks for confirmation and erases files and suspended sessions. |
| `CD [/D] [drive:][path]` | Show or change the current IEC folder. Use /D to select the drive too. |
| `DOS [drive:] [command]` | Show the IEC drive status or send a DOS command on channel 15. |
| `STATUS`, `MEM`, `VER` | Show the last CMDP exit code or DOS status, the memory map, and the system version, respectively. MEM opens Bank 0 first. Enter clears the screen and shows Bank 1. Esc returns to the prompt. |
| `CLS` | Clears the screen and returns to the prompt. |
| **F3** | Recalls the last shell command for editing. |
| `EXIT` | Tells you when you can switch the machine off. If sessions are suspended, it lists them and asks for confirmation. |

### Online help and SEQ viewer

Try `HELP`, `HELP EDIT`, `HELP BASIC WINDOW` or `HELP B:"my guide.hlp"`. HELP adds .hlp if omitted. A bare name searches the current folder before the system root. Press HELP inside NAVI, EDIT or COMPOSE without closing your work. In NAVI use F3 to read a SEQ, Enter to open a .hlp guide and F4 to edit it.

Use Up/Down to scroll, Ctrl+U/D to change pages, F2/F4 for beginning/end and Ctrl+L for a display row. Ctrl+F finds and Ctrl+G continues. F7 opens menus. In guides Tab selects links, Enter opens them and Left goes back. Esc or Ctrl+W closes the viewer. See `HELP VIEWER` for writing guides in EDIT.

Keep `viewer.ovl`, `help.cmd` and the `.hlp` files at the system root. The viewer loads temporarily into Bank 0. It runs without expansion and can cache `viewer.cch` on M:.

### NAVI file manager

Type `navi` or `navi .` for the current folder, or `navi B:.` for the current folder on B:. Keep NAVI and its associated applications in the system root. The left pane shows the current branch and its child folders. The right pane shows files and their sizes in disk blocks (bytes on M:). Use Tab or Right to switch panes, Up/Down to select, Ctrl+U/D to page, Enter to open and Left to go up. F7 opens Disk, File and Help. Disk → Exit closes NAVI. Use Left/Right to switch menus and Esc to close them. Ctrl+W exits NAVI, EDIT and COMPOSE.

NAVI replaces SHELL in Bank 0. Ctrl+W brings SHELL back. When a program ends, including a resumed session, it returns to the active manager. NAVI shows a multicolor bar while loading a CMDP, then rereads the directory on return, keeps the selection index and clears marks.

On a mounted M: with enough space, DIR M: lists shell.cch and navi.cch as each manager is cached. DEL can remove either file. The next load from the system drive recreates it. These files speed up switching managers. Discard appears only when there are saved sessions.

Type in the file list to find a name by prefix. Up and Down cycle through matches. DEL erases a character, Tab accepts, Enter opens and Esc restores the selection. Ctrl+R refreshes the directory.

Press Ctrl+F or choose F7 → File → Filter. Use `*` for any number of characters and ? for one, as in `*.bas` or `???.cmd`. Folders remain visible. Changing the filter clears marks. Ctrl+A marks only visible files. Clear the field or enter `*` or `*.*` to show all files. Esc cancels.

| Key | Action |
| --- | --- |
| F1 | Cycle through detected drives. Each device keeps its working directory. |
| F2 | Create a folder on a device that supports MD. |
| F3 | View a SEQ file. Ctrl+U goes back one page, even at the end. Ctrl+D, Space or Enter advances. Esc closes the viewer. |
| F4 | Open the selected SEQ file in EDIT. Use File → Exit to return. |
| Space | Toggle the asterisk on the current file. The bottom line shows the marked count. |
| Ctrl+A / Ctrl+L | Mark all visible files / clear all marks. |
| F5 | Copy the marked files or the current file. In the folder pane, copy the selected folder and its contents. F1 changes the destination drive. |
| F6 | Delete marked files with one Y confirmation. Without marks, delete the current file. In the folder pane, remove only an empty folder. |
| F7 | Open Disk for drives, folders and Exit, File for file actions and navigation, or Help for shortcuts and About. |
| Ctrl+W | Exit NAVI. |

NAVI shows Parent in a known subfolder and Leave image for an image entered with CD. New folder (F2) is available when NAVI detects folder support, even at an empty SD2IEC or Pi1541 browser root. M:, conventional drives and floppy drives emulated by the Ultimate have flat directories.

**Copy a group.** In Files, mark the files with Space, press F5, select another drive with F1 and press Enter. NAVI keeps the filenames and uses the destination drive's current directory. To copy a single file under a new name on the same drive, clear all marks first. Refreshing or reloading a directory clears its marks.

**Copy a folder.** Use Tab to select the folder pane, highlight a folder and press F5. Choose another IEC drive that supports directories. NAVI creates a new folder with the same name and copies its PRG, SEQ and USR files, subfolders and empty folders. M: and mounted disk images can receive individual files and groups of files but cannot contain folders. The folder tree must fit the 63-character path limit on both drives.

Esc cancels before confirmation or stops between items. A conflict or error stops the operation. Existing files are preserved and existing folders are not merged. Completed copies and deletions remain in effect. Check the bottom line for the result.

Enter opens .mus files (PRG or SEQ) in PLAY, .bas sources and ordinary SEQ text in EDIT. Compiled BASIC programs run through BASRUN. NAVI recognizes CMDP and CMD-OS BASIC by their headers, even without an extension. For other PRG files, choose **CMDP**, **BASIC** (BASRUN), **C64** (RUN64) or **C128** (RUN128) with Up/Down and Enter. Esc cancels. Choosing a format does not convert the file. CMD-OS programs return to NAVI without requiring expanded memory. Native programs require an IEC drive and leave CMD-OS.

Folder and image navigation is shared across CMD-OS. Press **Left** at an empty shell prompt or type `CD ..` to go up one level or leave an image. On IEC drives, Enter on an IMG entry in NAVI or an `@` entry in an Open or Save list requests a mount with CD. File filters keep folders and mountable images visible. After a successful CD to a recognized image (including D64, D71 and D81), the kernel exposes a flat directory to DIR, NAVI and the file dialogs. Left requests a return to the parent. B:. refers to the mounted disk while it is selected. Detection uses the last successful CD through CMD-OS and cannot track external image changes.

NAVI lists up to 1,024 entries and displays the last seven levels visited on the current branch. It reads folders on demand. Changing drives clears the visible trail. The device must support CD, MD and RD for directory operations. M: and regular floppy images have flat directories.

### System drive and command lookup

The default system root is `A:/` (IEC 8). Start with the system disk mounted or the system root selected. To build for another drive, use `build.cmd -SystemDrive B` (A through D). The C128 must still read the boot sector. The selected device supplies BOOT, the kernel, the shell and system utilities.

For an unqualified external command, the shell checks the current folder first, then the system root. In each location a bare name tries `.bat`, `.cmd` and `.prg` in that order. A drive or path restricts the lookup. For example, from B: use `hello` to allow fallback or `B:hello` to require a local copy. The working drive stays on B:. CALL targets a batch file in its specified or current location. After navigating on the system device, root lookup requires native `0//:filename` support.

### SD2IEC and Pi1541

Keep the system image on A: and use B: (IEC 9) for these examples. Use Pi1541 browser mode for folder navigation. Inside a mounted image the emulated drive determines which commands are available.

```text
DOS B:
CD B:/music
DIR B:*.mus
CD B:/
PLAY B:/music/enola-gay.mus
PLAY B:"/music/my song.mus" D420
COPY B:docs/notes.txt M:
EDIT B:"/my docs/notes.txt"
```

`CD` displays the current path. `CD B:` displays the path on B:. `CD B:"my docs"` changes the directory on B: without switching drives. `CD /D B:/music` changes both. Use `CD ..` or `CD..` to go up, `CD /` to return to the root and `CD disk.d64` to request a mount. A slash or PETSCII $5C separates components. Use double quotes around paths with spaces or underscores. Components are selected in order. If a step fails, the device remains at the last successful folder.

Each IEC path starts at the assumed root at boot. CMD-OS tracks changes sent through the kernel, including NAVI and file dialogs. Changes made on the device itself are invisible. A question mark marks a shortened path when the 63-character record is full.

`DOS` defaults to the active IEC device. It prints the drive reply and sets `STATUS` to the numeric DOS code. Enclose a complete raw command in double quotes to preserve spaces, for example `DOS B: "CD:my docs"`. The drive interprets the command. See the [SD2IEC commands](https://github.com/rkrajnc/sd2iec/blob/master/README) and [Pi1541 IEC commands](https://github.com/pi1541/Pi1541/blob/master/docs/IEC%20Commands.md).

Each IEC device has its own current folder. A single dot refers to that folder on the specified device, defaulting to the active drive. `DIR B:.`, `COPY notes.txt B:.` and `NAVI B:.` leave the active drive and the selected folder on B: unchanged. The prefix `.:` still selects the active drive.

In CMD-OS paths, only the drive prefix takes a colon. Use / between folders and the filename. Paths select a directory on the device using CD before accessing the final name. The directory stays selected, even after the application exits. Use `docs/file` for a relative path, `/docs/file` from the root, and a trailing slash to list a folder, as in `DIR B:docs/`. File dialogs accept up to 38 characters including the path. The shell accepts 79 characters per line. Wildcards apply to the final component. Keep the directory of an active batch file or suspended document selected when returning to it.

`M:` has one directory for all files and sessions. Use `M:filename` or `DIR M:.`. Subfolders and image mounting are unavailable on M:. For REN, give the new name in the source directory. For COPY, specify a destination folder only on a different device. To copy between folders on one device, stage the file on M: or another drive.

Names may contain up to 16 printable PETSCII characters, including spaces, underscores and extended graphic characters. On the command line, enclose names with special characters (including spaces and underscores) in double quotes, with the drive prefix outside, for example `COPY B:"my_file.txt" M:"my file.txt"`. Letters, digits, hyphens, periods and wildcard patterns may be entered without quotes. File dialogs take the literal name displayed by the directory. Quotes are command syntax and are not stored. IEC DOS delimiters (double quote, colon, comma, equals) and control characters are excluded; * and ? are reserved for matching. Match the spelling shown by `DIR`. PRG execution also matches shifted and unshifted PETSCII letters.

### Changing images on the 1541 Ultimate II+

Enable **Command Interface** on the cartridge. Keep `1541u2.drv` in the system root. Open **NAVI → F7 → Disk → 1541U2+** to browse cartridge storage on the 80-column display. The menu item appears when NAVI detects the UCI signature. No REU or GeoRAM is required.

1. Press F1 to select a powered emulated drive. Check its CMD-OS letter and IEC address. An empty drive can receive an image. A powered-off drive cannot.
2. Use the arrows and Enter to open folders. Left goes up. Type a prefix to find a name. DEL shortens the search. Esc clears it.
3. Select a D64, D71, D81, G64 or G71 image supported by your drive and firmware. Press Enter to mount or F3 to eject. Verify the target, then press Y to confirm or N to cancel.
4. Esc returns to NAVI. If you replace the system disk, restore it before leaving NAVI or launching a program that needs it. The driver remains available while NAVI stays resident.

Try B: first if available. Last mount reports operations during the current visit. The browser holds up to 512 entries within a 26,000-byte name and attribute buffer. A message indicates an incomplete list. If the drive changes before confirmation, NAVI cancels the operation. Physical cartridge testing is pending.

### Running batches, BASIC and native programs

BASIC supports typed variables, multidimensional arrays, standalone labels and structured loops. Use `EXIT` to leave the innermost loop. The [English reference](doc/basic.md) and [Spanish reference](doc/basic-es.md) cover p-code v2 and migration.

Store a batch file as SEQ with a `.bat` extension and run it by name or with `RUN task.bat argument`. It supports built-in commands, plus `ECHO`, `@`, `REM`, `GOTO`, `IF`, `CALL`, `SHIFT`, `PAUSE`, and arguments `%0` through `%9`. Lines may contain up to 79 characters, and up to three batch files can be active.

In NAVI press Enter on a SEQ .bat file to run it in SHELL. F3 views it and F4 edits it. After the last nested script, press a key to return to NAVI. Batches accept internal commands and five external commands, VER, CHKDSK, PLAY, RUN64 and RUN128. SHELL reports and skips NAVI and interactive applications, including EDIT, COMPOSE and BASIC programs, then continues. Successful native launches leave CMD-OS.

- `RUN128 A:program.prg` exits CMD-OS and starts a native PRG in C128 mode with BASIC 7.
- `RUN64 B:program.prg` exits CMD-OS, switches to C64 mode, and starts the PRG with BASIC V2 available. Use the 40-column video output for this mode.
- `COMPOSE [song]` opens the Bank 1 tracker with a 512-row grid and three voices by default. Select a second SID address under **F7 → Song → SID output** before opening a stereo song with F1. `PLAY [drive:]song[.mus] [sid]` plays historical SIDPlayer files from Bank 1 with synchronized subtitles and one meter per voice. Press 1–6 to toggle voices and F7 to select the second SID during playback. See the [COMPOSE and PLAY manual](doc/compose-play.md) for stereo SID setup and editing controls.
- **Migrate Commodore BASIC**. Open .bas files directly in EDIT. When importing a tokenized PRG, BASIMP distinguishes BASIC 2.0 and 7.0 input formats and writes `#dialect cbm` and `#target c128`. The default target for cbm is standalone C128. Ctrl+B builds a standalone 40-column PRG. Ctrl+E compiles and launches it from IEC through RUN128, leaving CMD-OS. To use BASRUN in 80 columns, switch to `#target cmdos` and adapt hardware-specific code. The cmdos dialect supports only this last target.
- The v2 p-code limit is 19,712 bytes (19.25 KiB), including the header. Code and data share 21.5 KiB in BASRUN and 22 KiB on standalone C128. At maximum program size this leaves 2.25 and 2.75 KiB for data respectively. In BASRUN, saved DIRECTORY rows also use that space. If memory runs out, reduce array dimensions or program size.
- For the CMD-OS target, `EDIT circuit.bas` enables **Basic → Compile** (Ctrl+B) and **Basic → Run** (Ctrl+E). Both save pending changes and invoke BASCOMP. Run launches BASRUN only after a successful build. EDIT then reopens the source. From the shell, use `BASCOMP circuit.bas` and `BASRUN circuit.prg`. Recompile older PRGs for p-code v2. Declare variables with DIM and replace WAIT with SLEEP in seconds. See the [BASIC manual](doc/basic.md).
- `RUN` recognizes CMD-OS BASIC p-code and launches it through BASRUN while staying in CMD-OS. From `B:`, `A:COMPOSE song` launches COMPOSE from `A:` and leaves `B:` as the active drive. Prefixes also work with explicit commands such as `RUN B:program.prg`.
- `RUN128` and `RUN64` accept `BASIC` to force BASIC or a decimal machine-code entry address. Put native filenames with spaces in quotes, as in `RUN64 B:"my game.prg"`. If sessions are suspended, press Esc to cancel the exit.

### Editing documents

`EDIT` opens a blank document. `EDIT notes` opens `notes.txt` on the active drive. The editor adds `.txt` when you omit the extension and keeps any extension you provide. If the file does not exist, the editor starts a blank document and suggests that name when you save. It supports SEQ documents of up to 27.5 KiB on IEC drives or `M:`.

- **F1** opens the file dialog. In Open and Save, **F1** cycles through available drives. **Tab** switches between the filename and the list. **F2** creates a folder on supported drives. Enter on an empty name opens the list. Select a `/folder` with the arrows and press **Enter** to open it. **Left** goes up one level or exits a mounted image. Press **Tab** to type a new name in the selected folder. **Esc** cancels.
- **F3** saves. **F7** opens the File, Edit, and Help menus. **HELP** or **Help → Help** opens edit.hlp or basic.hlp for the current document. In a .bas file place the cursor on a keyword such as PRINT to look it up. **Help → About** shows the program name and the credit “Made by Crazy Retro Boy”.
- **F2/F4** move to the start/end of the document. **F6/F8** move to the start/end of the current screen line. **Ctrl+U/Ctrl+D** move up/down a page and are also available in **F7 → Edit**. **Tab** inserts four spaces.
- **Ctrl+F** finds and selects the next exact match from the cursor. **Ctrl+R** replaces one match. Enter up to 40 characters in each field. Leave the replacement empty to delete the match. **Esc** cancels a prompt.
- **Ctrl+G** continues the last Find or Replace from the cursor, one match at a time. Searches are case-sensitive and stop at the end. Press **F2** and then **Ctrl+G** to restart at the beginning.
- **Ctrl+Z** undoes the most recent edit, including a replacement, cut, paste, deletion, Tab or single typed character. Moving the cursor and copying text preserve undo. New and Open reset it. All four commands are in **F7 → Search** in EDIT.
- **F5** marks the beginning of a selection. Move the cursor, then use **Ctrl+C**, **Ctrl+X**, or **Ctrl+V** to copy, cut, or paste. The clipboard holds 512 bytes. **Esc** cancels the selection.

### Using M: and switching sessions

`M:` allocates 512-byte blocks for files and sessions. A 128 KiB REU provides 126.5 KiB of usable space, while a 16 MiB REU provides 16,312 KiB. Each file can hold up to 65,535 bytes. `DIR` shows each file's size along with allocated and free space. Run `FORMAT M:` to initialize a volume that uses the previous format.

The kernel and active manager stay resident in Bank 0 while applications run in Bank 1. COPY, DEL and REN share a list of up to 255 filenames in RAM under the KERNAL ROM (`$E000–$F0EE`). MEM distinguishes this temporary workspace from the clipboard and unused auxiliary RAM. Returning to the prompt requires no disk reload.

With `M:` mounted, press **Alt+Tab** from EDIT, COMPOSE, or the shell to open **Switch session**. Use **Ctrl+Y** in VICE if the host captures Alt+Tab. From either application, choose the active manager (**Shell** or **NAVI**) or another suspended session. Session slots use the executable name and an index, such as `compose0`. From the shell, you can resume a session or select **Discard** and confirm its removal. The session dialogs show the available keys in their footers. On both REU and GeoRAM, saving and restoring a session shows a 46-character bar in the boot color sequence. The percentage below it tracks the memory pages transferred. If the total is unknown, the line stays blank. **Esc** returns to the active screen. Close open disk channels before switching sessions. If expanded memory retains its contents across a restart, Command-OS announces sessions compatible with the running build and language.

## 3. Architecture for developers

The kernel starts at `$1400` in **Bank 0**. The separate `shell` binary shares stateless cc65 routines with the kernel. Always install `boot`, `kernel`, `shell` and `navi` from the same build. Startup checks their build identifiers. The shell parses commands and requests services through ABI 1. The kernel keeps the active drive and the last exit code. `src/apps/` contains the shell and applications. `src/kernel/` contains the service dispatcher, console, file services, and session manager.

- **Application loading.** Bank 0 keeps the active manager resident in a 16.75 KiB window after the kernel BSS. Bank 1 provides 44 KiB at `$1000–$BFFF`. Each CMDP divides its window among code, data, and stack and declares its total RAM requirement and on-disk payload size in its v1 header.
- **ABI 1.** CMDPs call services through a gateway at `$0E00` and a mailbox at `$0F70` with a 128-byte buffer. The gateway saves the Bank 1 context, switches the MMU map to service the call, and restores the application's map. See the [C interface](src/kernel/cmdosk-abi.h).
- **Menus.** EDIT has a single Edit menu, with separate groups for line and document navigation, paging, selection and clipboard operations, and deletion. Applications can send definitions of up to 1024 bytes in chunks of up to 128 bytes.
- **Disk I/O.** The kernel provides two concurrent channels shared by IEC and expanded memory. An open operation returns a handle for reads, writes, and close. `EDIT` uses the mailbox, and `COPY` uses the same file services inside the kernel. `CHKDSK` runs in Bank 1 and writes filesystem repairs. On IEC drives, DOS validation can discard improperly closed files. On `M:`, a damaged chain may require shortening the file to the blocks that can be recovered.
- **Sessions.** The kernel saves the Bank 1 range declared by the CMDP and its execution context in a `.swp` file. It verifies the snapshot before restoring it and frees its blocks after resuming.

Development uses a single ABI. When the contract changes, rebuild the kernel, shell, and CMDPs together and update any application copies stored on `M:`. The [developer guidelines](AGENTS.md) describe the memory map, mailbox fields, and CMDP format. The [examples directory](examples/) contains source code, programs, disk images, and archives.

## 4. Building and running

The build scripts run in PowerShell on Windows. The `build.cmd` and `run-vice.cmd` launchers can also be called directly from PowerShell.

1. Install **cc65** with the Commodore 128 libraries. Its `bin` directory must contain `cl65.exe`. [cc65 project](https://cc65.github.io/)
2. Install **VICE for Windows**. Its `bin` directory must contain `c1541.exe` for packaging the D71 and `x128.exe` for emulating the C128. The example below uses VICE 3.9. [Official VICE downloads](https://vice-emu.sourceforge.io/#download)
3. Open PowerShell in the repository root and set the two paths to match your installation. The scripts accept the `bin` directories directly.

```powershell
$cc65Bin = 'D:\Program Files (x86)\cc65\bin'
$viceBin = 'D:\Program Files (x86)\GTK3VICE-3.9-win64\bin'

.\build.ps1 -Cc65Bin $cc65Bin -ViceBin $viceBin
.\run-vice.ps1 -ViceBin $viceBin
```

`build` generates the English system disk and the music disk. All three launchers mount the music disk on device 9 and enable a second SID at `$D420`.

| Expansion | Launcher |
|---|---|
| None | `run-vice` |
| REU, 16 MiB | `run-vice-reu` |
| GeoRAM, 4 MiB | `run-vice-georam` |

Use `-ReuSize` or `-GeoRamSize` to select capacity in KiB. The GeoRAM launcher accepts 512, 1024, 2048 and 4096 KiB. Use 512, 1024 or 2048 KiB to match a physical NeoRAM Remix. At boot, a temporary probe tests REU DMA first, then GeoRAM. The OS loads neither driver when no supported cartridge responds.

With either expansion active, `FORMAT M:`, a file copy to and from `M:`, and `CHKDSK M:` were verified. The NeoRAM Remix cartridge still needs a physical C128 test.

The build creates `build/cmd-os.d71` with the boot sector, `boot`, `kernel`, `shell`, and `navi`. Keep `1541u2.drv`, `ver.cmd`, `mem.cmd` and `help.cmd` in the system root. COPY, DEL, ERASE, REN and RENAME are resident. All CMDPs run in Bank 1, including the shell utilities and native launchers. The system disk contains `circuit.bas` and `sky-arc.bas` as SEQ files. Musical examples go on `build/music.d71` at B:.

The build recreates its target images. Keep working files on a separate disk or use `-ImageName test.d71` to build a separate system image. Intermediate files and the linker map go in `build/`. The launchers use 1571 drives, 80 columns and 16 KiB of VDC RAM.

## 5. Project philosophy

Command-OS makes the Commodore 128 a comfortable machine for working with files, writing text, and trying your own applications. The shell keeps common tasks within reach, and the kernel implements shared operations such as opening a file or displaying a menu.

The available RAM, IEC drives, and the VDC shape the design. A REU makes features such as resuming an unsaved document possible, while the shell remains usable on a C128 without an expansion. If you want to understand a routine or try a different approach, start with the examples and follow their code to the services they use.

This project was developed with assistance from Codex.
