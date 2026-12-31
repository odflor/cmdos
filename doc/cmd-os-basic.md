# CMD-OS BASIC — provisional language reference

> **Historical draft.** “Current” refers to the baseline below. For p-code v2 see the [current manual](basic.md) and the [approved decisions](basic-aprobado.md).

Review draft 01 · 2026-12-27 · Source baseline `6b9a0cb`

Use this inventory to decide what to keep, merge or drop before implementation.
The approved specification will be a separate document. See [the current manual](basic.md)
for programs you can run today. The baseline was checked against
[the compiler](../src/apps/basic-compile.c). Examples illustrate syntax and have not been run.

**Current** means accepted by the baseline compiler, within the limits in §3.
**Draft** means proposed for review. **Later** reserves a capability for future design.
All unmarked entries and example fragments are draft. Names for new commands are working names.
In syntax descriptions, brackets enclose optional parts. In examples, quotes enclose literal strings.

## 1. Commands

### 1.1 Assignment, declarations and program text

| Form | Meaning | Short example |
|---|---|---|
| **Current** `[LET] target = expression` | Assign a scalar or array element. | `LET A(3)=7` |
| **Current** `REM` or `'` | Comment to end of line. | `REM Draw the board` |
| `DIM` | Allocate an array with inclusive upper bounds. | `DIM BOARD&(79,24)` |
| `DIM … AS type` | Alternative to a type suffix. Decide whether to keep both. | `DIM SCORE AS INTEGER` |
| `DEF FN` | Define a single-expression function. | `DEF FNSQ(X)=X*X` |
| `SUB … END SUB`, `CALL` | Named routine with parameters. | `CALL DRAWROW(4)` |
| `FUNCTION … END FUNCTION` | Named routine returning a value. | `FUNCTION SQUARE!(X!)` |

### 1.2 Branches, loops and termination

| Form | Meaning | Short example |
|---|---|---|
| **Current** `GOTO` | Jump to a numbered line. Symbolic targets are draft. | `GOTO 100` |
| **Current** `GOSUB`, `RETURN` | Save a return address, then resume after the call. | `GOSUB 500` |
| **Current** `IF … THEN line` | Branch when the condition is true. | `IF A>4 THEN 100` |
| `IF … THEN … ELSE` | Choose between statements. | `IF A THEN PRINT "Yes" ELSE PRINT "No"` |
| `BEGIN … BEND` | Group several statements in a conditional branch. | See below. |
| `ON … GOTO`, `ON … GOSUB` | Select a target by position, starting at 1. | `ON N% GOTO MENU,GAME,DONE` |
| `FOR … TO … [STEP …]`, `NEXT` | Count up or down using a numeric variable, including SINGLE. | See below. |
| `DO … LOOP`, `WHILE`, `UNTIL` | Test on entry or exit. WHILE repeats on true, UNTIL stops on true. | `LOOP UNTIL K%=13` |
| `EXIT` | Leave the innermost FOR, WHILE or DO loop. | `IF K%=27 THEN EXIT` |
| **Current** `END`, `STOP` | Both terminate execution. Decide whether STOP needs separate debugging behavior. | `END` |
| **Current** `WAIT frames` | Pause for video frames. This conflicts with a hardware-register WAIT. | `WAIT 5` |
| `SLEEP seconds` | Pause the foreground program. | `SLEEP 2` |

```basic
FOR T! = 0 TO 2 STEP 0.5
    PRINT T!
NEXT T!
```

This prints five values, including both endpoints. A zero step should raise an error.
Use an integer counter when the exact iteration count matters and the fractional step may round.

```basic
DO
    K% = KEY()
    IF K% <> 0 THEN BEGIN
        PRINT K%
        IF K% = 13 THEN EXIT
    BEND
LOOP
```

### 1.3 Programs, overlays and memory

| Form | Program started | Data retained |
|---|---|---|
| `RUN` | Current program from the beginning | None |
| `RUN "intro.prg"` | Named p-code program | None |
| `CHAIN "level-2.prg"` | Named p-code program | Scalars, strings and arrays |
| `CLEAR ALL` | Continue at the next statement | None |

CHAIN replaces the current program inside BASRUN. There is no automatic return.
The next program starts with fresh control stacks, error handlers and DATA position.
See §3.5 for binding rules and unresolved resource lifetimes.

| CLEAR selector | What it releases | Example |
|---|---|---|
| `ALL` | All variables and arrays | `CLEAR ALL` |
| `ARRAY` | All arrays, keeping scalars | `CLEAR ARRAY` |
| `BYTE`, `INTEGER`, `SINGLE`, `STRING` | Scalars of one type | `CLEAR STRING` |
| `NUMERIC` | BYTE, INTEGER and SINGLE scalars | `CLEAR NUMERIC` |
| `ARRAY type` | Only arrays of that type | `CLEAR ARRAY BYTE` |
| Comma-separated names | Named scalars and whole arrays | `CLEAR TEMP$,MAP&(),I%` |

A cleared scalar reads as zero or an empty string. Dimension a cleared array again before use.
CLEAR affects data. CLS affects the display.

**Two-file example.** The second program inherits the score and player name.
The first map is released before the next overlay loads.

```basic
REM level-1.bas
PLAYER$ = "Alex"
SCORE% = 250
DIM MAP&(79,24)
MAP&(0,0) = 42
CLEAR ARRAY
CHAIN "level-2.prg"
```

```basic
REM level-2.bas
PRINT PLAYER$; SCORE%
DIM MAP&(39,19)
END
```

### 1.4 Keyboard, output and embedded data

| Form | Meaning | Short example |
|---|---|---|
| **Current** `PRINT`, `?` | Print literals and numbers. A trailing semicolon suppresses the newline. | `PRINT "Score ";A` |
| `PRINT USING`, `PUDEF` | Format values and customize formatting characters. | `PRINT USING "###.##";X!` |
| `INPUT` | Read a line and convert fields to target types. | `INPUT "Name";N$` |
| `GET`, `GETKEY` | Read a key immediately or wait for one. | `GETKEY K$` |
| `DATA`, `READ`, `RESTORE` | Embed constants, consume them and reset the read position. | See below. |

```basic
RESTORE colors
READ FG%,BG%
PRINT FG%;BG%
END
colors: DATA 7,0
```

### 1.5 Files and drives

Use CMD-OS paths. Keep shell commands separate from statements inside BASIC.
The two channel families below are alternatives for review.

| Form | Meaning | Short example |
|---|---|---|
| `OPEN`, `CLOSE` | Open or close a logical IEC channel. | `OPEN 2,8,2,"notes,s,r"` |
| `DOPEN`, `DCLOSE` | Open or close by logical file number and path. | `DOPEN #2,"b:notes"` |
| `PRINT#`, `INPUT#`, `GET#` | Write fields, read fields or read one character. | `PRINT#2,SCORE%` |
| `CMD` | Redirect output to an open channel. Consider explicit PRINT# instead. | `CMD 2` |
| `APPEND`, `RECORD` | Append data or position a relative file. Device support needs review. | `APPEND #2,"scores"` |
| `DIRECTORY`, `CATALOG` | List directory entries. Candidate aliases. | `DIRECTORY "b:*.mus"` |
| `COPY`, `RENAME`, `SCRATCH` | Copy, rename or delete a file. | `COPY "a:map" TO "m:map"` |
| `CD`, `MKDIR`, `RMDIR` | Navigate or manage folders on capable drives. | `CD "b:games"` |
| `DOS` | Send a device command over IEC channel 15. | `DOS "i"` |
| `BLOAD`, `BSAVE` | Transfer binary resources. Allowed destinations and bounds remain open. | Syntax pending. |

### 1.6 Text display, windows and tiles

Only CLS and LOCATE are current here. The other entries are **Later**.
The display target is the 80-column VDC in character mode.

| Form | Proposed purpose | Short example |
|---|---|---|
| **Current** `CLS` | Clear the display. Window scope remains open. | `CLS` |
| **Current** `LOCATE row,column` | Move the cursor, counting from 1. | `LOCATE 4,10` |
| `WINDOW` | Set text bounds or restore the full display. Coordinate order needs review. | `WINDOW` |
| `COLOR`, `REVERSE`, `CURSOR` | Select text attributes and cursor visibility. | `CURSOR OFF` |
| `SCROLL` | Shift the active text window. | `SCROLL UP,1` |
| `CHARSET LOAD`, `CHARSET RESET` | Load custom glyphs or restore the system font. | `CHARSET LOAD "game.chr"` |
| `CHARDEF` | Redefine one glyph from row bytes. | `CHARDEF 65,GLYPH&()` |
| `TILE`, `TILE FILL` | Place a character cell or fill a rectangle. | `TILE 5,10,65` |
| `MAP DRAW` | Display a region of a two-dimensional array. | `MAP DRAW BOARD&()` |
| `SCREEN LOAD`, `SCREEN SAVE` | Exchange layouts with the future visual screen designer. | `SCREEN LOAD "intro.scr"` |

The extensions .chr and .scr are placeholders. Decide whether a screen includes glyphs,
attributes, window geometry or only cell data. No binary layout is implied.

### 1.7 Sound, system services and errors

| Form | Proposed purpose | Short example |
|---|---|---|
| `VOL`, `SOUND` | Set SID volume and play a tone. | `VOL 15` |
| `ENVELOPE`, `TEMPO`, `FILTER` | Configure synthesized notes. | `TEMPO 120` |
| `PLAY` | Play an inline musical expression. Grammar pending. | `PLAY M$` |
| `PLAY FILE` | Play a SIDPlayer MUS file in the foreground, with matching STR and WDS when available. | `PLAY FILE "b:theme.mus"` |
| `TRAP`, `RESUME` | Handle runtime errors and select a recovery point. | `TRAP failed` |
| `TRON`, `TROFF` | Enable or disable execution tracing. | `TRON` |
| `BANK`, `POKE`, `SYS`, `RREG` | Review low-level compatibility and safe access to CMD-OS services before defining these. | Syntax pending. |
| **Later** `DIALOG`, `MENU`, `PROGRESS` | Request standard text UI controls. | Syntax pending. |
| **Later** `CLIPBOARD` | Exchange text through the global clipboard. | Syntax pending. |

## 2. Functions

### 2.1 Numbers and conversion

| Function | Result | Example |
|---|---|---|
| `ABS(x)`, `SGN(x)` | Magnitude and sign. | `ABS(-4)` gives 4. |
| `INT(x)`, `FIX(x)` | Round down or truncate toward zero. | `INT(-1.5)` gives -2. `FIX(-1.5)` gives -1. |
| `SQR(x)` | Square root. | `SQR(81)` gives 9. |
| `EXP(x)`, `LOG(x)` | Natural exponential and natural logarithm. | `LOG(1)` gives 0. |
| `SIN(x)`, `COS(x)`, `TAN(x)`, `ATN(x)` | Trigonometry in radians. ATN returns an angle. | `COS(0)` gives 1. |
| **Current** `RND(n)` | Integer from 0 through n−1 for positive n. | `RND(6)+1` rolls a die. |
| `RND()` | Candidate fractional form in [0,1). Decide how to seed the generator. | `X!=RND()` |
| `MIN(a,b)`, `MAX(a,b)` | Smaller or larger value. | `X%=MAX(0,X%)` |
| `CINT(x)`, `CSNG(x)`, `CBYTE(x)` | Explicit conversion. Rounding and range errors need approval. | `X!=CSNG(N%)` |
| `DEC(s$)`, `HEX$(n)` | Convert between hexadecimal text and a number. | `DEC("FF")` gives 255. |
| `FNname(x)` | Evaluate a user-defined expression. | `FNSQ(3)` gives 9 with §1.1. |

### 2.2 Strings

| Function | Result | Example |
|---|---|---|
| `LEN(s$)` | Length in bytes. | `LEN("ABC")` gives 3. |
| `ASC(s$)`, `CHR$(n)` | First PETSCII byte or a one-byte string. | `CHR$(13)` is carriage return. |
| `LEFT$(s$,n)`, `RIGHT$(s$,n)` | First or last n bytes. | `RIGHT$("map.bas",3)` gives "bas". |
| `MID$(s$,p[,n])` | Slice starting at position p, counting from 1. | `MID$("ABCD",2,2)` gives "BC". |
| `INSTR(s$,part$[,p])` | Position of first match, or zero. | `INSTR("ABCD","BC")` gives 2. |
| `STR$(x)`, `VAL(s$)` | Convert numbers to text and back. | `VAL("3.5")` gives 3.5. |
| `SPACE$(n)`, `STRING$(n,s$)` | Build padding or repeat a character. | `STRING$(3,"-")` gives "---". |
| `UCASE$(s$)`, `LCASE$(s$)` | Change PETSCII letter case. Character set rules pending. | `LCASE$(N$)` |

### 2.3 Keyboard, controllers and display

| Function | Result | Example |
|---|---|---|
| **Current** `KEY()` | Consume one pending PETSCII key, or return zero. | `K=KEY()` |
| `INKEY$()` | Same read as KEY, returning an empty string when idle. | `K$=INKEY$()` |
| `JOY(port)`, `POT(input)` | Joystick state or paddle reading. Encoding pending. | `J%=JOY(2)` |
| `POS(0)`, `RCLR(source)`, `RWINDOW(item)` | Cursor column, color or window property. | `C%=POS(0)` |
| `TAB(n)`, `SPC(n)` | PRINT-only positioning and spacing. | `PRINT TAB(8);"Score"` |
| **Later** `TILEAT(row,col)`, `ATTRAT(row,col)` | Read a cell code or attribute. | `IF TILEAT(5,10)=42 THEN hit` |

### 2.4 Memory, files and diagnostics

| Function | Result | Example |
|---|---|---|
| `FRE(selector)` | Byte count for a memory category. | `PRINT FRE(0)` |
| `LBOUND(a(),d)`, `UBOUND(a(),d)` | Lower and upper bounds of dimension d, numbered from 1. | `UBOUND(MAP&(),1)` |
| `EOF(channel)` | Whether input has reached the end of a file. | `IF EOF(2) THEN done` |
| `ERR$(code)` | Error description. | `PRINT ERR$(ER)` |
| `PEEK(address)`, `USR(x)` | Read a byte or call a machine-language routine. Access policy pending. | Syntax under review. |

Proposed FRE selectors count **0** free bytes, **1** scalar storage, **2** array storage,
**3** dynamic string bytes and **4** current p-code bytes. Count a string descriptor
with its owner and its payload only once under 3. Counts above 32767 need a wider result than INTEGER.

## 3. Language definitions

### 3.1 Source, lines and labels

The v2 p-code limit is 19,712 bytes (19.25 KiB), including the header. Code and data share 21.5 KiB in BASRUN, 22 KiB on C128 and 27 KiB on C64. At maximum program size this leaves 2.25, 2.75 and 7.75 KiB for data respectively. In BASRUN, saved DIRECTORY rows also use that space. If memory runs out, reduce array dimensions or program size.

#dialect basic2 and #dialect basic7 allow implicit variables and use two significant name characters. Select the target independently. To migrate to CMD-OS, remove #target and adapt PEEK, POKE and hardware operations. In strings use [clear], [red], [up*3], [rvson], [rvsoff], [petscii:163] or [petscii:$A3]. Write [[ for a literal opening bracket.

See the [current manual](basic.md).

```basic
10 K=KEY()
20 IF K=0 THEN 10
30 PRINT K
40 END
```

**Draft.** Allow unnumbered statements, numbered lines and symbolic labels in one file.
A label ends in a colon and may appear alone or before a statement.
Resolve forward and backward references at compile time. Report duplicate or missing targets.
A label is local to its program. The compiler should report physical source lines even without numbers.

```basic
10 PRINT "Press a key"
teclado: K% = KEY()
IF K% = 0 THEN teclado
GOTO 100
100 END
```

Decide whether a colon can also separate statements. A label prefix alone covers
`teclado: GOTO teclado` without requiring multiple statements per line.

### 3.2 Variables, types and literals

**Current.** A through Z are signed 16-bit integers. Strings are printable literals.
A scalar and an array with the same letter occupy separate storage.

**Draft.** Use case-insensitive names beginning with a letter, followed by letters, digits
or underscores. A suffix selects the type. Maximum name length and keyword rules are open.

| Type | Suffix | Proposed storage | Range or representation | Example |
|---|---|---|---|---|
| BYTE | `&` | 1 byte | 0 to 255 | `CELL&=255` |
| INTEGER | `%` | 2 bytes | −32768 to 32767 | `DX%=-1` |
| SINGLE | `!` | 4 bytes | Floating point. Encoding and precision pending. | `T!=0.125` |
| STRING | `$` | Variable | PETSCII bytes. Maximum length pending. | `NAME$="Alex"` |

SINGLE is the proposed real-number type. REAL would duplicate it.
The proposed default for an unsuffixed name is SINGLE. This changes the meaning of
existing integer programs. Decide whether `A` and `A!` identify the same variable.
Decimal literals use a period. Exponential notation such as `1.5E-3` is a candidate.

### 3.3 Arrays

**Current.** Each letter has a separate integer array with indices 0 through 127.
**Draft.** Use DIM for each type, starting at zero and including the upper bound.

```basic
DIM MAP&(79,24)
DIM POINTS%(3)
DIM SPEED!(7)
DIM NAMES$(3)
MAP&(79,24)=42
```

MAP contains 80 × 25 cells, so its payload takes 2,000 bytes. POINTS and NAMES
each hold four elements. Check bounds at runtime. Maximum rank, repeated DIM and
the cost of string descriptors remain open.

### 3.4 Operators and expressions

| Group | Current | Draft additions or questions |
|---|---|---|
| Arithmetic | `+ - * / MOD` | Add power `^` and integer division `\`. Decide whether `/` always returns SINGLE. |
| Comparison | `= <> < <= > >=` return 1 or 0 | Decide whether true should remain 1 or become −1 for bit masks. |
| Logic | None | `NOT AND OR XOR`. Define integer bit operations and truth tests together. |
| Strings | None | Concatenate with `+`. Compare PETSCII bytes. |
| Grouping | Parentheses | Specify precedence, overflow and mixed-type promotion before implementation. |

Current integer division truncates toward zero. Under the draft split, `7/2` would
give 3.5 and `7\2` would give 3. Use parentheses where precedence is undecided.

### 3.5 Execution and overlay boundaries

- Source files are SEQ files ending in .bas. Executables are CMD-OS p-code in .prg files.
- The proposed EDIT workflow enables the Basic menu for .bas files. Ctrl+B invokes BASCOMP.
  Ctrl+E compiles first and invokes BASRUN only after successful compilation.
- BASCOMP and BASRUN are application names. RUN and CHAIN in §1.3 are language statements.
- Bind shared variables by name, type and scalar/array kind across independently compiled programs.
  Declaration order may differ. Decide how to handle incompatible array shapes and missing files.
- Changing overlays releases the old code. The incoming code and retained data must fit together.
  Decide what happens if loading fails, a live loop counter is cleared or a file is open during CHAIN.
- No auxiliary RAM manager, swap integration or new p-code layout is specified here.

### 3.6 Devices, system values and scope

Use quoted paths such as `"b:game files/level-1.prg"`. The path `b:.` refers to
the current folder on B. M: and mounted Commodore disk images have a flat directory.
A tile is a character cell with a glyph and display attributes. Screen coordinates
currently start at 1. Array indices start at 0. Decide whether tile commands follow
screen coordinates or map indices.

Candidate system values include `ST` for I/O status, `DS` and `DS$` for disk status,
`ER` and `EL` for the error code and source line, and `TI` and `TI$` for clock reads.
Clock reads do not schedule callbacks.

BASIC 7.0 is a reference for language design. This inventory makes no claim of full compatibility.
Sprites, bitmap graphics, background music, asynchronous timers and multitasking are outside scope.
ROM editor commands, hardware-specific commands and disk maintenance utilities need separate review
before any become compiled statements.

### 3.7 Review checklist

| ID | Decision to make | Possible simplification |
|---|---|---|
| R01 | Default numeric type, suffixes and AS | Use one spelling for each type. Keep SINGLE as the only floating type. |
| R02 | RUN, CHAIN and CLEAR ALL | Define RUN of another file as a fresh start. Keep CHAIN for shared data. |
| R03 | CLEAR selectors | Start with ALL, ARRAY, scalar types and named targets. Defer compound selectors. |
| R04 | END and STOP, PRINT and ?, REM and apostrophe | Treat equivalent spellings as compiler aliases. |
| R05 | DEF FN, FUNCTION, SUB and GOSUB | Decide which forms add enough value to justify separate syntax. |
| R06 | KEY, GET, GETKEY and INKEY$ | Choose one blocking read and one polling read. |
| R07 | OPEN and DOPEN, DIRECTORY and CATALOG | Choose one path-oriented interface and decide whether raw channels are needed. |
| R08 | WAIT, SLEEP and RND | Preserve existing frame and integer semantics or choose new names for incompatible behavior. |
| R09 | MAP, TILE, SCREEN and WINDOW | Choose a shared coordinate convention before defining file formats. |
| R10 | PLAY and PLAY FILE | Keep file playback explicit to distinguish a filename from a musical expression. |
| R11 | FRE, integer ranges and arithmetic | Specify how to represent byte counts and addresses above 32767. |
| R12 | BASIC statements versus CMD-OS services | Keep shell utilities outside the language unless programs need direct access. |
