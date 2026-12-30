# CMD-OS BASIC

EDIT is the source editor, BASCOMP is the compiler and BASRUN is the p-code runtime. Each runs separately in Bank 1 on the 80-column display. Keep all three commands in the system root. No memory expansion is required.

## Edit, compile and run

1. Type `edit circuit.bas` or start `edit` and press **F1**. In the file dialog, **F1** cycles drives, **Tab** switches between the name and list, and **F2** creates a folder on supported devices. **Enter** on an empty name opens the list. **Enter** selects a file, enters a folder or mounts an image marked with `@`. **Left** goes up or leaves the image. **Esc** cancels.
2. To start a new program, use `edit demo.bas` or save a new document with **F3** and include the `.bas` extension. EDIT shows the **Basic** menu only for files with that extension. Names without an extension default to `.txt` in EDIT.
3. **F7 → Basic → Compile** (**Ctrl+B**) saves pending changes to the SEQ source and calls BASCOMP. The compiler writes a p-code `.prg` alongside the source and confirms the filename. A compilation error leaves the previous PRG intact. Dismiss the error to return to the affected line.
4. **F7 → Basic → Run** (**Ctrl+E**) saves and compiles first. After a successful write, BASRUN executes the new PRG without a success prompt. **Esc** stops execution. At the end press **Enter** or **Esc**.

EDIT reopens the saved source at the previous cursor position or the error offset. Reopening resets the selection, search and undo history. Save a separate copy before compiling if you want to keep an earlier version of the source. **Ctrl+W** or **F7 → File → Exit** closes EDIT.

**F6/F8** move to the start/end of a row. **F2/F4** move to the start/end of the document. **Ctrl+U/D** move one page up/down. **F5** starts a selection. **Ctrl+F** finds text, **Ctrl+R** replaces a match, **Ctrl+G** continues and **Ctrl+Z** undoes the last edit.

## From the shell

```text
edit circuit.bas
bascomp circuit.bas
basrun circuit.prg
```

BASCOMP also accepts `bascomp circuit`. To use another drive, type `bascomp b:circuit.bas` and `basrun b:circuit.prg`. Quote special names, for example `bascomp b:"my game.bas"`.

CMD-OS recognizes the p-code header in `circuit.prg` and `RUN B:circuit.prg`. You can also use `circuit` at the prompt. CMD-OS checks `circuit.bat`, `circuit.cmd` and `circuit.prg` in that order. BASRUN is interactive. A batch reports the skipped program and continues with the next command.

`circuit.bas` is a snake game about collecting relays with W/A/S/D. `sky-arc.bas` is a two-player contest to service a weather beacon. A/D adjusts horizontal speed, W/S adjusts lift, and Space launches. The first team to service three beacons wins.

## Language and migration to p-code v2

Recompile old PRGs from their .bas files. Use a matching compiler and BASRUN release. The disk examples already include declarations and the new delays.

### Data

Declare every variable with `DIM` before assigning or reading it. Newly declared numbers read as zero and strings are empty. Declaration and assignment are separate operations. A missing declaration is a compile error. After `CLEAR`, accessing the variable raises a runtime error until its DIM executes again.

| Declaration | Type | Use |
|---|---|---|
| `DIM A` or `DIM A!` | SINGLE, 4 bytes | Both names identify the same floating-point variable. |
| `DIM DX%` | INTEGER, 2 bytes | Signed integer from −32768 to 32767. |
| `DIM TILE&` | BYTE, 1 byte | Integer from 0 to 255. |
| `DIM TITLE$` | STRING | PETSCII string. Supports literals, assignment, comparison and output. |

```basic
DIM A, MAP&(79,24), NAME$(2)
NAME$(0)="Ana"
MAP&(4,2)=42
FOR A!=0 TO 2 STEP 0.5
    PRINT NAME$(0);" ";A
NEXT A
DIM MAP&(9,9)
PRINT MAP&(4,2)
```

The final PRINT shows zero because repeating DIM discards the old contents. Each dimension starts at zero and includes the upper bound. A scalar and an array may share a name. `CLEAR A, MAP&()` removes individual variables and `CLEAR ALL` removes all variables. `UBOUND(MAP&())` returns the upper bound of the first dimension.

### Statements and functions

Mix unnumbered lines with increasing line numbers from 1 to 65535. Use a colon between statements. A label such as `teclado:` occupies its own line, without a line number or another statement.

```basic
DIM K%
teclado:
K%=KEY()
IF K%=0 THEN teclado
IF K%>7 THEN
BEGIN
    GOSUB mostrar
BEND
END
mostrar:
PRINT K%
RETURN
```

| Form | Behavior |
|---|---|
| `LET A=4`, `A=4` | Assignment. Names are case-insensitive. |
| `+ - * / MOD`, `= <> < <= > >=` | Integer division truncates toward zero. Use a decimal operand for fractional division. Comparisons return 1 or 0. |
| `GOTO`, `GOSUB`, `IF … THEN` | Accept a line number or label. RETURN resumes after a subroutine call. BEGIN can follow THEN or start on the next line. BEND closes the block. |
| `FOR … TO … STEP … NEXT` | Numeric counter. The default step is 1. A zero step raises an error. |
| `WHILE … WEND`, `DO … LOOP` | DO accepts WHILE or UNTIL at entry or exit. EXIT leaves the innermost loop. IF … THEN EXIT is supported. |
| `PRINT`, `?` | Print text and values. A trailing semicolon suppresses the newline. |
| `KEY()`, `RND(10)` | Consume one pending PETSCII key or return zero, and generate an integer from 0 to 9, respectively. |
| `SLEEP 0.5` | Pause for half a second. Delays use seconds. Esc stops the program. |
| `REM`, `'`, `END` | The first two forms start comments. END terminates the program. |
| `DIRECTORY`, `DIRECTORY D$()` | Print file rows from the current drive or resize an array declared with DIM D$(0) to store one row per entry. UBOUND(D$()) returns −1 for an empty result. |
| `RUN "siguiente.prg"` | Replace the program with another CMD-OS BASIC PRG starting at its first instruction with fresh data. |
| `RUN64 "nombre"`, `RUN128 "nombre"` | Delegate to the native CMD-OS launchers and leave CMD-OS on successful launch. |

### Text windows

```basic
WINDOW 5,3,64,15,1,1
LOCATE 2,3
UNDERLINE ON
PRINT "CMD-OS"
UNDERLINE OFF
WINDOW
```

WINDOW takes left, top, right and bottom in absolute coordinates from 0 to 79 and 0 to 24. Optional arguments five and six select clearing the interior and drawing a border. Use 1 to enable each option. The window lies inside the frame. WINDOW alone restores the entire screen. LOCATE takes row and column starting at 1 within the window. CLS clears the active area. REVERSE, UNDERLINE and BLINK take ON or OFF.

### Limits in this implementation

Source up to 27.5 KiB and p-code up to 8 KiB. The compiler accepts 256 targets across numbered lines and labels, 256 jump references and 32 nested blocks. BASRUN supports 32 subroutine returns, 96 variable slots, an 8 KiB data pool and up to 255 dimensions per array if space permits. Names can contain up to 31 characters. DIRECTORY retains up to 255 rows across live arrays and copies. SINGLE uses limited-precision software arithmetic. CHAIN and open file handling from BASIC are pending. Other proposals remain under review.
