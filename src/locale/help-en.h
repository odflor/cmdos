#define HELP_COMMANDS \
    "Command-OS - CONSOLE AND DRIVES\r\n" \
    "\r\n" \
    "A: to D: select IEC devices 8 to 11. M: selects Expanded Memory.\r\n" \
    "Search current folder, then system root. A:COMPOSE limits lookup to A:.\r\n" \
    "The prefix selects the executable drive. The active drive stays the same.\r\n" \
    "DIR . lists the current folder. DIR B:. lists the current folder on B:.\r\n" \
    "DOS B: reads status. DOS B: I sends I to channel 15.\r\n" \
    "CD shows the current path. CD .. goes up. CD / goes to the root.\r\n" \
    "CD B:music changes B: only. CD /D B:music also selects B:.\r\n" \
    "Use B:/music/song.mus or B:music/song.mus. Paths change the drive's\r\n" \
    "current directory. Quote the full path after B: for spaces.\r\n" \
    "F3 recalls the last shell command so you can edit it.\r\n" \
    "\r\n" \
    "CLS clears the screen. VER shows the version.\r\n" \
    "MEM shows Bank 0. Enter shows Bank 1. Esc returns to the active manager.\r\n" \
    "F7 opens menus. Ctrl+W exits NAVI, EDIT and COMPOSE. Esc closes menus.\r\n" \
    "Unknown PRG in NAVI: Enter, choose CMDP/BASIC/C64/C128 or Esc to cancel.\r\n" \
    "NAVI Enter opens text and .bas in EDIT and .mus in PLAY. F3 views SEQ.\r\n" \
    "NAVI .bat: Enter runs the batch and returns to NAVI. F3 views, F4 edits.\r\n" \
    "CD .. or Left at an empty prompt goes up or leaves an image.\r\n" \
    "STATUS shows the last exit code.\r\n" \
    "HELP or the HELP key opens this guide.\r\n" \
    "EXIT checks for suspended sessions before shutdown.\r\n"

#define HELP_FILES \
    "Command-OS - FILES\r\n" \
    "\r\n" \
    "DIR [drive:][pattern] [/B] [/W] [/P]\r\n" \
    "  /B names only, /W columns, /P pause between pages.\r\n" \
    "COPY [drive:]source [[drive:]destination]\r\n" \
    "  Copies PRG, SEQ and USR. A drive-only destination keeps the name.\r\n" \
    "  Example: COPY *.txt M: copies matching files to M:.\r\n" \
    "  Existing destination files are preserved.\r\n" \
    "REN [drive:]source destination renames files on the same drive.\r\n" \
    "  Example: REN M:*.txt *.bak\r\n" \
    "DEL [drive:]pattern [/P] or ERASE [drive:]pattern [/P]\r\n" \
    "  Shows each filename and result. /P confirms each file.\r\n" \
    "  DEL * and DEL *.* ask for confirmation before deleting matches.\r\n" \
    "CHKDSK drive: checks and repairs IEC disks or M:. Use . for active drive.\r\n" \
    "  IEC DOS validation can discard files that were left open.\r\n" \
    "Names: 16 PETSCII characters. Quote spaces, underscores and symbols.\r\n" \
    "NAVI Disk > 1541U2+ (UCI): F1 drive, Enter mount, F3 eject, Esc close.\r\n" \
    "NAVI: Space marks/unmarks a file. Ctrl+A marks all. Ctrl+L clears marks.\r\n" \
    "Type to find. Ctrl+F filters files (* and ?). Empty clears. Ctrl+R refreshes.\r\n" \
    "F5 copies marked files. F6 deletes them after confirmation.\r\n" \
    "In Folders, F5 copies a tree to another IEC drive with folder support.\r\n" \
    "* matches several characters. ? matches one character.\r\n"

#define HELP_PROGRAMS \
    "Command-OS - PROGRAMS AND BATCH FILES\r\n" \
    "\r\n" \
    "RUN [drive:]name [args] or just type the name.\r\n" \
    "Without an extension, CMD-OS checks .bat, .cmd and .prg in that order.\r\n" \
    "A PRG with the CMD-OS BASIC header runs through BASRUN.\r\n" \
    "BASRUN [drive:]name[.prg] runs compiled BASIC. Esc stops it.\r\n" \
    "\r\n" \
    "Store batch files as SEQ with a .bat extension.\r\n" \
    "Batch commands include ECHO, REM, PAUSE, GOTO, CALL, IF and SHIFT.\r\n" \
    "Use %0 to %9 for arguments and @ to hide a line from the echo.\r\n" \
    "BAT allows VER, CHKDSK, PLAY, RUN64 and RUN128. COMPOSE is skipped.\r\n" \
    "NAVI replaces SHELL. Ctrl+W restores SHELL. Alt+Tab uses the active manager.\r\n" \
    "M: caches shell.cch and navi.cch. DEL removes them until needed again.\r\n" \
    "\r\n" \
    "RUN128 and RUN64 leave CMD-OS to launch a native PRG.\r\n" \
    "RUN128 [drive:]file [BASIC|decimal address] runs in C128 mode.\r\n" \
    "RUN64  [drive:]file [BASIC|decimal address] runs in C64 mode.\r\n" \
    "Quote native names with spaces, for example RUN64 B:\"my game.prg\".\r\n"

#define HELP_EDIT \
    "Command-OS - EDIT AND FILE DIALOGS\r\n" \
    "\r\n" \
    "EDIT [file] opens a SEQ file. Default extension: .txt. Limit: 27.5 KiB.\r\n" \
    "F7 opens menus. Use arrows, Enter to choose and Esc to close.\r\n" \
    "F1 Open and F3 Save. File > New clears the editor after confirmation.\r\n" \
    "File > Save as chooses a different name or drive.\r\n" \
    "F2/F4: document start/end. F6/F8: line start/end.\r\n" \
    "Ctrl+U/Ctrl+D: page up/down. Tab inserts four spaces.\r\n" \
    "CLR/HOME goes to the start in EDIT and COMPOSE.\r\n" \
    "Ctrl+F Find, Ctrl+R Replace, Ctrl+G Continue from the cursor.\r\n" \
    "Ctrl+Z undoes the last edit. Empty replacement deletes one match.\r\n" \
    "F5 marks the selection start. Esc clears it.\r\n" \
    "Ctrl+C/Ctrl+X/Ctrl+V: copy, cut and paste. Clipboard: 512 bytes.\r\n" \
    "\r\n" \
    "Enter opens /folders and @images. Left goes up or exits an image.\r\n" \
    "File dialogs: F1 Drive, F2 New folder, Tab Name/List.\r\n" \
    "Enter on an empty name also opens the list. Esc cancels.\r\n" \
    "Save suggests the current filename and drive.\r\n" \
    "Open and Save show a shared multicolor progress bar.\r\n"

#define HELP_BASIC \
    "Command-OS - EDIT, BASIMP, BASCOMP AND BASRUN\r\n" \
    "\r\n" \
    "EDIT file.bas enables the Basic menu. BASCOMP file.bas compiles from disk.\r\n" \
    "Save new files as .bas with F3. Compile and Run save changes first.\r\n" \
    "Ctrl+U/Ctrl+D move up/down one page in the source editor.\r\n" \
    "F7 > Basic > Compile (Ctrl+B) produces a p-code .prg.\r\n" \
    "F7 > Basic > Run (Ctrl+E) compiles, saves the .prg, then runs it.\r\n" \
    "The existing .prg is replaced once the new one has been saved.\r\n" \
    "Errors show a dialog. Closing it moves to the problem line.\r\n" \
    "\r\n" \
    "BASIMP [file.prg] or Basic > Import BASIC reads tokenized BASIC 2 and 7.\r\n" \
    "Enter detects the dialect. Keys 2 and 7 override it. Review unsupported code.\r\n" \
    "Strings accept [red], [up*3], [rvson], [rvsoff] and [petscii:163].\r\n" \
    "#target c128 or #target c64 builds a standalone 40-column PRG.\r\n" \
    "Ctrl+E on a native target exits CMD-OS via RUN128 or RUN64. Use IEC.\r\n" \
    "Default target: BASRUN name.prg, RUN name.prg or just name.\r\n" \
    "Esc stops execution. Enter or Esc returns to EDIT or the active manager.\r\n" \
    "Source: 27.5 KiB. P-code v2: 19.25 KiB. Recompile older PRGs.\r\n" \
    "CMD-OS dialect: DIM first. SINGLE (!), integer %, byte &, string $.\r\n" \
    "Optional line numbers. Labels stand alone. EXIT leaves the innermost loop.\r\n" \
    "Examples: EDIT circuit.bas and EDIT sky-arc.bas.\r\n"

#define HELP_MUSIC \
    "Command-OS - COMPOSE AND PLAY\r\n" \
    "\r\n" \
    "COMPOSE and PLAY run in Bank 1. PLAY loads up to 30.75 KiB per song.\r\n" \
    "COMPOSE [song.mus] opens a historic SIDPlayer tune on the active drive.\r\n" \
    "SID output: None uses 3 voices. Select an address before loading .str.\r\n" \
    "512 editable rows. Longer imports display the beginning of the tune.\r\n" \
    "F7 opens menus. F1 Open, F3 Save, F5 Preview. Esc stops playback.\r\n" \
    "F2/F4 seek the song ends. F6/F8 seek the first/last voice in a row.\r\n" \
    "Ctrl+U/Ctrl+D move back/forward 16 rows across song patterns.\r\n" \
    "Z S X D C V G B H N J M enter notes. < and > change octave.\r\n" \
    "Space cuts a note. DEL clears a cell. +/- changes BPM.\r\n" \
    "Ctrl+I extends a note. Ctrl+K removes empty rows below it.\r\n" \
    "Song menu: order, subtitle, waveform and second SID address.\r\n" \
    "During preview, press 1-6 to toggle voices.\r\n" \
    "\r\n" \
    "PLAY [drive:]song[.mus] [mono|SID address]\r\n" \
    "PLAY: 1-6 mute or restore voices. F7 selects SID output.\r\n" \
    "Example: PLAY B:canon-in-d D420. Esc or STOP ends playback.\r\n"

#define HELP_MEMORY \
    "Command-OS - EXPANDED MEMORY AND SESSIONS\r\n" \
    "\r\n" \
    "FORMAT M: initializes REU or GeoRAM/NeoRAM. /F allows reformatting.\r\n" \
    "M: selects Expanded Memory. It stores files and .swp sessions.\r\n" \
    "M: has one directory, no folders. Files use 512-byte blocks.\r\n" \
    "Alt+Tab or Ctrl+Y opens the session menu when M: is mounted.\r\n" \
    "Choose Shell or NAVI to suspend an app and return to the active manager.\r\n" \
    "Select a session with the arrow keys and press Enter to resume it.\r\n" \
    "Session names start with the executable name, for example compose0.\r\n" \
    "Discard removes a suspended session after confirmation.\r\n" \
    "Esc returns to the current screen. Close disk channels before switching.\r\n" \
    "If expanded memory survives a reset, sessions can be resumed.\r\n"

#define HELP_NEXT "\r\nEnter: next    Esc: return"
#define HELP_END "\r\nEnter or Esc: return"
