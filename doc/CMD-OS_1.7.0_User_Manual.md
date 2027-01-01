# CMD-OS 1.7.0 · User manual

## Getting started

Start with a copy of the system disk. Keep the original somewhere safe so you can always make another working copy.

![ver](manual-1.7.0/ver.png)

*VER shows the system release and the detected video memory.*

### 1   Commodore 128

Select 80 columns before starting. Connect the monitor to the RGBI output and insert the system disk in drive 8. Turn on the drive, then the computer. If BASIC appears, type BOOT and press Enter.

### 2   VICE

On Windows, run build.cmd in the project folder, then choose one launcher. All three attach the system disk to drive 8 and the music disk to drive 9.

- **run-vice.cmd** — Standard system without expansion.

- **run-vice-reu.cmd** — Adds a 16 MiB REU.

- **run-vice-georam.cmd** — Adds 4 MiB of GeoRAM.

> When A:> appears, type VER and press Enter. The version should read 1.7.0. Keep BOOT, KERNEL, SHELL and NAVI from the same release together.

## Your first commands

The prompt tells you where you are. In A:>, the letter A identifies the active drive. Type only what follows the prompt. Press Enter after each line.

### Read the system disk

```text
cls
dir /p
help
```

CLS clears the screen. DIR lists the contents of the disk. With /P the list pauses so you can read each page. HELP opens cmd-os.hlp. Try HELP EDIT or HELP BASIC PRINT. Press F6 for the index, Tab to select a link and Enter to follow it. Left goes back. Ctrl+F searches and Ctrl+G continues. Press HELP in EDIT, NAVI or COMPOSE and Esc to resume your work. Use F4 in NAVI to edit a .hlp file as SEQ text.

### Keys at the prompt

- **F3** — Recall the previous command. Edit it before pressing Enter.

- **HELP** — In a .bas file, place the cursor on PRINT and press HELP to look up the statement. Esc returns to EDIT.

- **MEM** — Read Bank 0 usage. Press Enter for Bank 1 or Esc to finish.

- **STATUS** — Read the exit code of the last command.

![mem](manual-1.7.0/mem.png)

*MEM   /   Bank 0*

Bank 0 keeps the kernel and active manager available. Bank 1 runs your application. The start and end addresses delimit each region. BSS holds variables that start at zero. Free memory in one bank does not increase the other bank's capacity.

> Inside NAVI, EDIT or COMPOSE, F7 opens the menu. Move with the arrows and choose with Enter. Esc closes a menu. Ctrl+W exits the application.

## Drives and filenames

A drive letter followed by a colon identifies a device. Each drive remembers its own current folder. You can inspect a second drive without leaving the first.

- **A:   B:   C:   D:** — IEC devices 8, 9, 10 and 11, respectively.

- **M:** — Optional expanded memory. It has a single directory.

### Try these one at a time

```text
dir .
dir b:.
dir b:*.mus /w
b:
dir /b
a:
```

A dot means the current folder. The first two commands list folders without switching drives. /W uses several columns and /B prints just the names.

### Choosing a name

Allow up to 16 PETSCII characters per filename, including its extension. Prefer lowercase words joined by hyphens. Put spaces, underscores and special characters inside double quotes. Keep the drive letter outside the quotes.

```text
edit b:"my notes.txt"
dir b:part?.txt
```

An asterisk matches a group of characters. A question mark matches one character, so part?.txt can find part1.txt and part2.txt.

> SEQ is a sequential file, often text. PRG identifies a program file. Its contents determine which system can run it.

## Folders and disk images

On a device with folders, such as an SD2IEC, CD changes the working folder. A disk image is a file that the device can open as a disk.

### Follow a path

Suppose B: contains a music folder with a demo.d64 image. Use the names you see in your own directory.

```text
cd /d b:/
dir
cd music
cd demo.d64
dir
cd ..
cd ..
```

The first CD selects B: and its root. The first CD .. leaves the image. The second returns to the root. At an empty prompt the left arrow also goes up.

- **CD B:music** — Change the folder on B: while keeping the active drive.

- **CD /D B:music** — Change the folder and select B:.

- **B:/music/demo.mus** — Start at the root. B:music/demo.mus starts in the current folder on B:.

- **DOS B:** — Read the device status. DOS B: I sends the initialize command on channel 15.

> A path can change the device's current folder. Check with DIR B:. Inside a mounted image or M: use a flat directory. SD2IEC and Pi1541 behavior still needs confirmation on physical devices.

## Copy, rename and delete

Practice on a spare writable disk in B:. Use a small file called notes.txt on A:. If you need to create it first, follow the EDIT exercise later in this guide.

### Make a copy and check it

```text
copy a:notes.txt b:
dir b:notes.txt
ren b:notes.txt draft.txt
dir b:draft.txt
```

COPY leaves the original on A:. If the destination already exists, choose another name. REN changes the name on the same drive. The new name goes after a space.

### Delete only the practice copy

```text
dir b:draft.txt
del b:draft.txt /p
```

The /P option asks before each deletion. Read the drive and filename before answering. ERASE is another name for DEL.

### Working with groups

```text
dir a:*.txt
copy a:*.txt b:
```

COPY handles PRG, SEQ and USR files. Check available space and use DIR with the same pattern to see which names will match.

> Deletion has no undo. Check that you can open the backup on the other disk before deleting any original.

## Explore with NAVI

Type NAVI and press Enter. Use the tree on the left for folders and the list on the right for files. The highlighted row is the current item.

NAVI replaces SHELL in Bank 0. Ctrl+W brings SHELL back. When a program ends, including a resumed session, it returns to the active manager. NAVI shows a multicolor bar while loading a CMDP, then rereads the directory on return, keeps the selection index and clears marks.

On a mounted M: with enough space, DIR M: lists shell.cch and navi.cch as each manager is cached. DEL can remove either file. The next load from the system drive recreates it. These files speed up switching managers. Discard appears only when there are saved sessions.

Type in the file list to find a name by prefix. Up and Down cycle through matches. DEL erases a character, Tab accepts, Enter opens and Esc restores the selection. Ctrl+R refreshes the directory.

Press Ctrl+F or choose F7 → File → Filter. Use `*` for any number of characters and ? for one, as in `*.bas` or `???.cmd`. Folders remain visible. Changing the filter clears marks. Ctrl+A marks only visible files. Clear the field or enter `*` or `*.*` to show all files. Esc cancels.

![navi](manual-1.7.0/navi.png)

*F7 opens the menu bar. File groups actions on selected items.*

- **Tab / Right** — Switch panes or move into the file list.

- **Up / Down** — Move one item. Ctrl+U and Ctrl+D move by page.

- **Enter / Left** — Open the selection or go up. Left also exits an image.

- **F1 / F2** — Change drive or create a folder where supported.

- **F3 / F4** — View a SEQ file or open it in EDIT.

### Read without editing

Select a text file and press F3. Space or Enter advances. Ctrl+U returns to the previous page and Ctrl+D moves forward. Esc closes the viewer.

> Use Disk for drive operations and Exit, File for file actions and Help for information about NAVI.

NAVI shows Parent in a known subfolder and Leave image for an image entered with CD. New folder (F2) is available when NAVI detects folder support, even at an empty SD2IEC or Pi1541 browser root. M:, conventional drives and floppy drives emulated by the Ultimate have flat directories.

### Changing images on the 1541 Ultimate II+

Enable **Command Interface** on the cartridge. Keep `1541u2.drv` in the system root. Open **NAVI → F7 → Disk → 1541U2+** to browse cartridge storage on the 80-column display. The menu item appears when NAVI detects the UCI signature. No REU or GeoRAM is required.

1. Press F1 to select a powered emulated drive. Check its CMD-OS letter and IEC address. An empty drive can receive an image. A powered-off drive cannot.
2. Use the arrows and Enter to open folders. Left goes up. Type a prefix to find a name. DEL shortens the search. Esc clears it.
3. Select a D64, D71, D81, G64 or G71 image supported by your drive and firmware. Press Enter to mount or F3 to eject. Verify the target, then press Y to confirm or N to cancel.
4. Esc returns to NAVI. If you replace the system disk, restore it before leaving NAVI or launching a program that needs it. The driver remains available while NAVI stays resident.

Try B: first if available. Last mount reports operations during the current visit. The browser holds up to 512 entries within a 26,000-byte name and attribute buffer. A message indicates an incomplete list. If the drive changes before confirmation, NAVI cancels the operation. Physical cartridge testing is pending.

![Ultimate II+](manual-1.7.0/ultimate.png)

*VICE with simulated UCI replies. B: is the selected target.*

## NAVI in practice

To copy several files, place the cursor on the first one. Press Space, move to the next file and press Space again. Check the marks before choosing an action.

- **Space** — Mark or unmark the current file.

- **Ctrl+A / Ctrl+L** — Mark visible files or clear all marks.

- **F5** — Copy the marked files. Choose the destination and check its directory afterward.

- **F6** — Delete. Confirm with Y only after checking the selection.

- **Ctrl+R** — Refresh the directory and clear the marks.

### Copy a folder tree

Select a folder in the tree and press F5. Choose another IEC drive with folder support. Use a new destination name. Existing trees are not merged. Keep paths within 63 characters.

### What happens when you press Enter?

- **Text / .bas** — EDIT opens the document or BASIC source.

- **.mus** — PLAY starts the song.

- **CMDP / BASIC** — Launch the command or run the compiled program with BASRUN.

- **Other PRG** — Choose CMDP, BASIC, C64 or C128 according to the program's origin.

> Save your work before choosing C64 or C128. Both options leave CMD-OS.

## Write and save in EDIT

Type EDIT and press Enter. Write a short message. Press F3, type notes.txt and press Enter. Wait for saving to finish before removing a disk.

### Open your note again

Press Ctrl+W to return to the prompt. Type EDIT notes.txt to reopen it. Check the filename on the status bar. F3 now suggests that name and drive.

### Open and Save dialogs

- **F1** — From the editor, open a file. Inside the dialog, cycle through detected drives.

- **Tab** — Switch between the name and list. Enter on an empty name shows the list too.

- **Enter** — Choose a file, enter a folder marked / or mount an image marked @.

- **Left / F2** — Go to the parent or create a folder on a compatible device.

- **Esc** — Cancel the dialog and return to your work.

### Keep two versions

Use F7 and File > Save as to choose a new name or another drive. File > New clears the document after confirmation. Save any changes you want to keep first.

> EDIT accepts SEQ text up to 27.5 KiB. Without an extension it uses .txt. Include .bas for BASIC programs.

## Find, replace and undo

Try this in a new document. Type red red. Move to the start with CLR/HOME. Press Ctrl+R, enter red as the search text and blue as the replacement.

![edit](manual-1.5.0/edit.png)

*Search shows the four editing shortcuts together.*

- **Ctrl+F / Ctrl+R** — Find text or replace a match. An empty replacement deletes the match.

- **Ctrl+G** — Repeat the last search or replacement from the cursor.

- **Ctrl+Z** — Undo the last edit. Try this after the second replacement.

- **F2 / F4** — Jump to the beginning or end of the document.

- **F6 / F8** — Jump to the beginning or end of the line.

- **Ctrl+U / Ctrl+D** — Move one page up or down. Tab inserts four spaces.

> Press F5 and move to select text. Ctrl+C copies, Ctrl+X cuts and Ctrl+V pastes. Esc clears the mark. The clipboard holds 512 bytes of text.

## Your first BASIC program

Type EDIT count.bas. The .bas extension makes the Basic menu appear. Enter these lines exactly, including the percent signs.

```text
DIM I%
FOR I% = 1 TO 3
PRINT I%
NEXT I%
END
```

![basic](manual-1.5.0/basic.png)

*In EDIT, Basic appears just before Help for .bas files.*

- **Ctrl+B** — Compile saves the source and calls BASCOMP to create count.prg. Check the name in the confirmation.

- **Ctrl+E** — Run saves, compiles and runs the new file with BASRUN. Look for 1, 2 and 3 on separate lines.

- **Esc** — Stop execution. At the end, Enter or Esc returns to the editor.

> A compiler error leaves the previous PRG intact. Close the message to reach the problem line. Returning to the source resets undo, search and selection.

## From source to program

The .bas file is the text you edit. The .prg contains instructions called p-code that BASRUN can execute. Keep the source so you can change or rebuild the program.

### Compile at the prompt

```text
bascomp count.bas
basrun count.prg
run count.prg
count
```

The last three lines are alternative ways to run the saved program. The short form works when there is no count.bat or count.cmd taking priority.

### Read a BASIC listing

- **DIM** — Declare variables before use. Numeric values start at zero and strings start empty.

- **A   A!   I%   B&   T$** — A and A! are SINGLE floating point. The other examples are integer, byte and text.

- **FOR / NEXT** — Repeat a block with a counter. EXIT leaves the innermost loop.

- **SLEEP** — Pause for a duration in seconds.

### Try the included programs

Open circuit.bas or sky-arc.bas in EDIT. Press Ctrl+E. In Circuit use W, A, S and D. In Sky Arc use A/D and W/S to adjust your shot and Space to launch.

### Migrating BASIC 2.0 and 7.0

Run `BASIMP` to pick a tokenized PRG or enter `BASIMP B:game.prg`. From a .bas file in EDIT, choose F7 → Basic → Import BASIC. Enter detects BASIC 2.0 at $0801 and BASIC 7.0 at $1C01. Press 2 or 7 to choose manually. F1 changes the output drive. Enter saves a copy as game-0.bas and opens it in EDIT. The importer keeps the original PRG and looks for a free suffix from 0 through 9. Esc cancels.

Review warnings. Binary data following the program is omitted. Recognized keywords survive import even when the compiler does not support them yet. Check [token:n] markers and machine code calls before running.

Open .bas files directly in EDIT. When importing a tokenized PRG, BASIMP distinguishes BASIC 2.0 and 7.0 input formats and writes `#dialect cbm` and `#target c128`. The default target for cbm is standalone C128. Ctrl+B builds a standalone 40-column PRG. Ctrl+E compiles and launches it from IEC through RUN128, leaving CMD-OS. To use BASRUN in 80 columns, switch to `#target cmdos` and adapt hardware-specific code. The cmdos dialect supports only this last target.

The v2 p-code limit is 19,712 bytes (19.25 KiB), including the header. Code and data share 21.5 KiB in BASRUN and 22 KiB on standalone C128. At maximum program size this leaves 2.25 and 2.75 KiB for data respectively. In BASRUN, saved DIRECTORY rows also use that space. If memory runs out, reduce array dimensions or program size.

## Listen with PLAY

With the music disk in B:, list the available titles and choose one. Replace canon-in-d with a name from your list if necessary.

```text
dir b:*.mus /p
play b:canon-in-d mono
```

Press Esc to stop. If a second SID sound chip is configured at D420, try the same title again with that address.

```text
play b:canon-in-d d420
```

### Files that belong together

- **.mus** — The main SIDPlayer tune contains three voices.

- **.str** — A companion file adds three voices for a second SID. Use the same base name and folder.

- **.wds** — Accompanying words or subtitles. Keep this file with the song too.

### During playback

- **1 - 6** — Toggle one voice at a time. Press the same number to restore it.

- **F7** — Choose the second SID output. Match the address to your hardware or emulator.

- **Esc / STOP** — End playback and return to the prompt.

> The colored bars show voice activity. A stereo address alone cannot add missing voices. Check for the matching .str. PLAY loads up to 30.75 KiB per song.

## Write music in COMPOSE

Type COMPOSE. Each voice has its own column. Time runs downward. In a 4/4 measure divided into 16 rows, four rows make one quarter note.

![compose](manual-1.5.0/compose.png)

*Use the row numbers to measure the distance between notes.*

### Try a sustained note

In the first voice press Z. Move to the row four places below the note and press Space. Leave the intervening cells empty. Return to the start with F2 and listen with F5. Esc stops playback.

- **Z S X D C V G B H N J M** — Enter notes. Use < and > to change octave.

- **Space / DEL** — Space stops the sound. DEL clears a cell and allows the previous note to continue.

- **Ctrl+I / Ctrl+K** — Insert a gap below the cursor or shorten a gap in this voice.

> Press F3 and save your exercise under a new .mus name. Use F1 to open a saved tune.

## Arrange and review a song

Press F7 and choose Song. Start with a single SID. Add the second only if you intend to use voices 4 to 6.

### Choose the output first

- **SID output** — Choose None for three voices. To use a companion .str, select the correct address before opening the tune.

- **Waveform** — Select the shape of the sound. Preview the same notes to compare the tone.

- **Order** — Set the sequence in which patterns play.

- **Subtitle** — Add text to follow the music. Keep the .wds file together with the song.

### Navigate the grid

- **F2 / F4** — Go to the beginning or end of the song.

- **F6 / F8** — Move to the first or last voice in a row.

- **Ctrl+U / Ctrl+D** — Move 16 rows backward or forward.

- **+ / -** — Raise or lower the tempo in beats per minute.

- **F5   1 - 6** — Listen, then mute individual voices to hear a part in isolation. Press the numbers again to restore them.

> Only 512 rows are editable. A longer SIDPlayer import shows the beginning. Keep the original and save experiments under a different name.

## Expanded memory and M:

With at least 128 KiB of expansion, CMD-OS checks for REU or GeoRAM-compatible memory, including NeoRAM Remix. Without expansion you can still run the applications and save to disk.

### Check before formatting

```text
ver
dir m:
```

If a directory appears, M: is ready. If the expansion is detected but has never been initialized, use the next command only when the memory contains nothing you need.

```text
format m:
```

Formatting erases the contents. The /F option permits reformatting an existing volume. Never reformat to recover a missing file.

### Practice with a temporary copy

```text
copy a:notes.txt m:
m:
dir
edit notes.txt
```

After editing, save and exit. Use a different filename when you copy the result back to disk so the first version stays safe.

```text
copy m:notes.txt a:notes2.txt
dir a:notes2.txt
a:
```

> M: uses 512-byte blocks and has no folders. Files and saved sessions share the same space. Power loss can erase both.

## Pause and resume work

A session preserves the state of an application on M:. Only one application runs at a time. While you use another program, the suspended one stays paused.

### Leave a note open

- **01** — With M: ready, open EDIT notes.txt. Save the document to disk and wait for disk activity to finish.

- **02** — Press Ctrl+Y or Alt+Tab. Choose the active manager (Shell or NAVI) and wait for the progress bar to finish.

- **03** — At the prompt, try DIR. Open the session menu again. Find the entry starting with edit.

- **04** — Move with the arrows and press Enter. Check that the note and cursor return. Esc cancels the menu.

### Manage saved sessions

Each saved session uses a .swp file. Names begin with the program name, for example compose0. Leave these files under the control of the session menu.

Discard removes a session after confirmation. To keep the contents, resume it first and save the document to a physical disk.

> A session may survive a reset if expansion memory is retained. Always keep a separate copy of important files on disk.

## Commands and classic programs

Type a command name to launch a program. CMD-OS searches the current folder first and then the configured system location, normally A:/.

### Choose a command explicitly

```text
run navi
navi
```

These lines start the same application. Exit it with Ctrl+W before trying the other form. A drive prefix limits the search without switching your active drive.

```text
a:edit b:notes.txt
```

- **.bat** — Command script. Checked first for a name without an extension.

- **.cmd** — CMDP application. Checked next.

- **.prg** — Compiled CMD-OS BASIC programs are recognized by their header and passed to BASRUN.

### Run a native Commodore file

If you know which computer the original program needs, use the corresponding command with a file on an IEC disk. The following names are examples.

```text
run64 b:"my game.prg"
run128 b:demo.prg
```

> Both commands leave CMD-OS. Save first. For C64 mode use the 40-column video output. Boot the system disk again to return to CMD-OS.

## Automate a routine

A batch file is a SEQ text document with the extension .bat. Each line runs as a command. Start with a script that only displays information.

### Create a disk report

At the prompt type EDIT report.bat. Enter the following lines, save with F3 and exit with Ctrl+W.

```text
@rem CMD-OS
rem Disk report
echo Files
dir %1
pause
ver
```

### Run it twice

```text
report a:.
report b:.
```

The first argument replaces %1. The two runs display different directories using the same script. At PAUSE, follow the on-screen prompt to continue.

- **REM / ECHO** — Leave a comment or display a message.

- **IF / GOTO** — Check a condition or jump to a label.

- **CALL / SHIFT** — Call another batch file or advance through the arguments.

> Keep each line within 79 characters.

In NAVI press Enter on a SEQ .bat file to run it in SHELL. F3 views it and F4 edits it. After the last nested script, press a key to return to NAVI. Batches accept internal commands and five external commands, VER, CHKDSK, PLAY, RUN64 and RUN128. SHELL reports and skips NAVI and interactive applications, including EDIT, COMPOSE and BASIC programs, then continues. Successful native launches leave CMD-OS.

## Troubleshooting and shutdown

Start with the smallest check. Note the exact error, the active drive and the last command before changing anything.

### If something goes wrong

- **01   Video** — Blank screen after boot? Check 80-column mode, RGBI input and the system disk in drive 8.

- **02   DIR** — File missing? Check DIR B:. and the current folder. Leave any mounted image with CD .. before looking outside.

- **03   DOS** — Read the device status with DOS B:. Check disk space, write protection and the destination name.

- **04   Basic** — Menu missing? Save the source with a .bas extension. Keep EDIT, BASIMP, BASCOMP, BASRUN, bas128.lib in the system root.

- **05   M:** — If VER shows no expansion, use a disk instead. FORMAT cannot add missing hardware.

### Repair only after backing up

CHKDSK B: checks and repairs the disk in B:. CHKDSK M: works on expanded memory. Repairs change the directory and may discard unclosed files. Close applications and copy readable files to another disk first.

> Before shutdown, resume sessions and save to disk. Exit applications with Ctrl+W. Type EXIT, review any session warning and wait for the drives to finish before powering off.
