# CMD-OS BASIC · Roadmap

[Español](basic-roadmap-es.md) · [Current manual](basic.md) · [Approved decisions](../AGENTS.md#approved-basic-decisions)

Reviewed December 31, 2026 · CMD-OS 1.7.0 · p-code v2

This roadmap reflects the working tree, including the latest string functions. Use the manual when writing programs. Oscar Flor’s decisions in the guidelines take precedence over proposals on this page.

## Next steps

Suggested sequence for BASIC 2.0 and then BASIC 7.0. Unchecked items are outstanding work. Names under review are provisional.

- [x] **Measure loops in sim65.** Recorded three reproducible cases and executable headroom after compaction.
- [ ] **Compare full programs with ROM BASIC.** Use the same inputs and verify the output before comparing elapsed time on C128.
- [ ] **Measure BASIC 2.0 compatibility.** Import real programs with BASIMP, compile them and compare their output with the originals. Keep a minimal case for each failure and identify whether it occurs during import, compilation or execution.
- [ ] **Prioritize migration problems.** Review numeric functions, expressions, keyboard input and embedded program data first. Choose the next group based on the cases above.
- [ ] **Extend BASIC 7.0 and improve EDIT.** Repeat the migration process and check that errors return the editor to the correct source line.

## Implemented

- [x] **Editing and compilation.** EDIT enables Basic for `.bas` files. Ctrl+B compiles and Ctrl+E compiles and runs. BASCOMP produces `.prg` files for BASRUN or standalone programs with `#target c128` for cbm.
- [x] **Partial import support.** BASIMP converts tokenized BASIC 2.0 and 7.0 PRGs. The shared cbm dialect allows implicit variables. BASIMP defaults to `#target c128`. Programs adapted for BASRUN can use `#target cmdos`. Recognizing a token during import does not guarantee that BASCOMP can compile it.
- [x] **Data.** `DIM`, scalars and zero-based arrays, SINGLE, INTEGER, BYTE and STRING. `CLEAR ALL`, clearing by name and `UBOUND` for the first dimension. Optional `LET` in assignments.
- [x] **Control flow.** Jumps use labels in cmdos. CBM requires numbered program lines and rejects labels. Circuit and Sky Arc now use labels. `GOTO`, `GOSUB`, `RETURN`, `IF … THEN` with a jump, `EXIT` or a `BEGIN … BEND` block. SINGLE counters and STEP in `FOR … NEXT`, `WHILE … WEND` and `DO … LOOP` with WHILE or UNTIL. `SLEEP` in seconds and `END`.
- [x] **Expressions.** Parentheses, `+ - * / MOD`, number and string comparisons, `RND(n)`. Integer division truncates toward zero. Comparisons return 1 or 0.
- [x] **PETSCII strings.** `LEN`, `ASC`, `CHR$`, `LEFT$`, `RIGHT$`, `MID$` with optional length, `STR$` and `VAL`. Computed results reuse data memory.
- [x] **Console.** `PRINT`, `?`, `KEY()`, `CLS`, `LOCATE` and PETSCII controls. CMD-OS provides text windows with optional borders, `REVERSE`, `UNDERLINE` and `BLINK`.
- [x] **System.** CMD-OS supports `DIRECTORY` on screen or in an array and `RUN` of a PRG with fresh data. Standalone C128 supports `PEEK` and `POKE`.

## Under review

These proposals need review before implementation. CMD-OS shell commands and BASIC statements are evaluated separately.

- **Math.** `ABS`, `SGN`, `INT`, `FIX`, `SQR`, `EXP`, `LOG`, `SIN`, `COS`, `TAN`, `ATN`, `MIN`, `MAX`, `CINT`, `CSNG`, `CBYTE`, `DEC` and `HEX$`. Review rounding, overflow, explicit integer division, exponentiation and Commodore RND semantics.
- **Expressions and strings.** `NOT`, `AND`, `OR`, `XOR`, bit masks and true values by dialect. Concatenation, `INSTR`, `SPACE$`, `STRING$`, `UCASE$` and `LCASE$`.
- **Input and data.** `INPUT`, `GET`, `GETKEY`, `INKEY$`, `DATA`, `READ`, `RESTORE`, `TAB`, `SPC`, `PRINT USING` and `PUDEF`. Distinguish blocking reads from polling.
- **Control and procedures.** Statements after THEN, `ELSE`, `ON … GOTO/GOSUB`, `DEF FN`, `SUB`, `CALL` and `FUNCTION`. Review which forms provide distinct capabilities.
- **Memory.** Clearing by type or group with `CLEAR`, `FRE`, `LBOUND` and dimension selection in `UBOUND`. Decide how to represent counts above 32767.
- **Files and errors.** Evaluate `OPEN/CLOSE`, `DOPEN/DCLOSE`, `PRINT#`, `INPUT#`, `GET#`, `EOF`, `APPEND`, `RECORD`, paths and disk services. Review `TRAP`, `RESUME`, `ERR$`, `ST`, `DS`, `DS$`, `ER` and `EL`.
- **Display and games.** Color, cursor, scrolling, custom characters, tiles, maps and loading or saving screens with `SCREEN`. Agree on coordinates and formats with the future designer. Review `POS`, `RCLR`, `RWINDOW`, `JOY`, `POT`, `TILEAT` and `ATTRAT`.
- **Sound and services.** `VOL`, `SOUND`, `ENVELOPE`, `TEMPO`, `FILTER`, `PLAY` and foreground `.mus` playback. Evaluate clock reads, dialogs, menus, progress indicators and the text clipboard.

## Deferred work and dependencies

- **Binary files.** `BLOAD` and `BSAVE` are deferred.
- **CHAIN.** Before sharing state between programs, define how to preserve variables and open files, handle incompatible arrays and recover from a failed load. Evaluate streamed compilation, RAM under ROM and native banks.
- **Auxiliary RAM.** Wait for Oscar Flor to approve the Bank 1 model before implementing its management or integrating it with session swapping.

## Measurements on December 31, 2026

Run `.\tools\test-basic.ps1 -Benchmark` in PowerShell from the repository root with cc65 V2.19 (8d86ca7). In sim65 the same runtime executes each case with the FOR optimization disabled and enabled. Each case checks its output. Subtracting the cycles of one run from those of two excludes startup and compilation. Results include resetting variables and capturing test output.

| 1,000 iterations | Cycles without fast path | Cycles with fast path |
|---|---:|---:|
| Increment an INTEGER | 16,412,087 | 452,878 |
| Sum a SINGLE loop counter | 37,366,279 | 464,459 |
| Accumulate LEN(STR$(I%)) | 48,513,245 | 48,523,348 |

The third case uses the general execution path. These simulator results do not measure performance relative to ROM BASIC.

BASCOMP headroom increased from 10 to 1,287 bytes. BASRUN has 797 bytes left and the C128 library has 603 after stack reservations. These margins allow executable growth. The p-code limit remains 19,712 bytes.

## Verifying progress

From the repository root, run `build.cmd` and [the sim65 tests](../tools/test-basic.ps1). For each new feature, check the [compiler](../src/apps/basic-compile.c), [runtime](../src/apps/basic-vm.c) and [importer](../src/apps/basic-import.c) as applicable. Test affected targets in VICE and record observed limits. Update the manual and both roadmaps when status changes.
