# CMD-OS BASIC · Hoja de ruta

[English](basic-roadmap.md) · [Manual vigente](basic-es.md) · [Decisiones aprobadas](../AGENTS-es.md#decisiones-aprobadas-de-basic)

Revisión del 31 de diciembre de 2026 · CMD-OS 1.7.0 · p-code v2

La hoja de ruta refleja el código del árbol de trabajo, incluidas las últimas funciones de cadenas. Para programar, consulta el manual. Las decisiones de Oscar Flor registradas en los lineamientos tienen prioridad sobre las propuestas de esta página.

## Próximos pasos

Orden sugerido para avanzar hacia BASIC 2.0 y luego BASIC 7.0. Las casillas indican trabajo pendiente. Los nombres de las funciones en evaluación son provisionales.

- [x] **Medir ciclos en sim65.** Se registraron tres casos reproducibles y los márgenes de los ejecutables tras la compactación.
- [ ] **Comparar programas completos con el BASIC de ROM.** Usar las mismas entradas y comprobar el resultado antes de comparar tiempos en C128.
- [ ] **Medir la compatibilidad con BASIC 2.0.** Importar programas reales con BASIMP, compilar y comparar sus resultados con los originales. Guardar un caso mínimo por cada fallo y distinguir importación, compilación y ejecución.
- [ ] **Priorizar los obstáculos de migración.** Revisar primero las funciones numéricas, las expresiones, la entrada por teclado y los datos incluidos en el programa. Elegir el siguiente grupo según los casos anteriores.
- [ ] **Ampliar BASIC 7.0 y mejorar EDIT.** Repetir el proceso de migración y comprobar que los errores lleven a la línea de origen correcta al volver al editor.

## Implementado

- [x] **Edición y compilación.** EDIT activa Basic para archivos `.bas`. Ctrl+B compila y Ctrl+E compila y ejecuta. BASCOMP genera `.prg` para BASRUN o programas autónomos con `#target c128` para el dialecto cbm.
- [x] **Importación parcial.** BASIMP convierte PRG tokenizados de BASIC 2.0 y 7.0. El dialecto común cbm admite variables implícitas. BASIMP escribe `#target c128` por defecto. Para BASRUN se puede elegir `#target cmdos` y adaptar el programa. Reconocer un token al importar no garantiza que BASCOMP pueda compilarlo.
- [x] **Datos.** `DIM`, escalares y arreglos desde cero, SINGLE, INTEGER, BYTE y STRING. `CLEAR ALL`, borrado por nombre y `UBOUND` para la primera dimensión. Asignación con `LET` opcional.
- [x] **Flujo.** Los saltos usan etiquetas en cmdos. En cbm cada línea de programa requiere un número y se prohíben las etiquetas. Circuit y Sky Arc ya usan etiquetas. `GOTO`, `GOSUB`, `RETURN`, `IF … THEN` con salto, `EXIT` o bloque `BEGIN … BEND`. Ciclos `FOR … NEXT` con SINGLE y STEP, `WHILE … WEND` y `DO … LOOP` con WHILE o UNTIL. `SLEEP` en segundos y `END`.
- [x] **Expresiones.** Paréntesis, `+ - * / MOD`, comparaciones numéricas y de cadenas, `RND(n)`. La división entre enteros trunca hacia cero. Las comparaciones devuelven 1 o 0.
- [x] **Cadenas PETSCII.** `LEN`, `ASC`, `CHR$`, `LEFT$`, `RIGHT$`, `MID$` con longitud opcional, `STR$` y `VAL`. Los resultados calculados reutilizan memoria de datos.
- [x] **Consola.** `PRINT`, `?`, `KEY()`, `CLS`, `LOCATE` y controles PETSCII. En CMD-OS, ventanas de texto con marco opcional, `REVERSE`, `UNDERLINE` y `BLINK`.
- [x] **Sistema.** En CMD-OS, `DIRECTORY` en pantalla o en un arreglo, `RUN` de un PRG con datos nuevos. El destino autónomo C128 admite `PEEK` y `POKE`.

## En evaluación

Las propuestas de esta sección requieren revisión antes de implementarse. Los comandos del intérprete de CMD-OS y las instrucciones del lenguaje se evalúan por separado.

- **Matemáticas.** `ABS`, `SGN`, `INT`, `FIX`, `SQR`, `EXP`, `LOG`, `SIN`, `COS`, `TAN`, `ATN`, `MIN`, `MAX`, `CINT`, `CSNG`, `CBYTE`, `DEC` y `HEX$`. Revisar redondeo, desbordamiento, división entera explícita, potencia y la semántica de RND de Commodore.
- **Expresiones y cadenas.** `NOT`, `AND`, `OR`, `XOR`, máscaras de bits y valor lógico verdadero por dialecto. Concatenación, `INSTR`, `SPACE$`, `STRING$`, `UCASE$` y `LCASE$`.
- **Entrada y datos.** `INPUT`, `GET`, `GETKEY`, `INKEY$`, `DATA`, `READ`, `RESTORE`, `TAB`, `SPC`, `PRINT USING` y `PUDEF`. Distinguir espera de tecla y consulta inmediata.
- **Control y procedimientos.** Instrucciones después de THEN, `ELSE`, `ON … GOTO/GOSUB`, `DEF FN`, `SUB`, `CALL` y `FUNCTION`. Revisar qué formas agregan capacidades distintas.
- **Memoria.** Borrado por tipo o grupo con `CLEAR`, `FRE`, `LBOUND` y selección de dimensión en `UBOUND`. Definir cómo representar cantidades mayores de 32767.
- **Archivos y errores.** Evaluar `OPEN/CLOSE`, `DOPEN/DCLOSE`, `PRINT#`, `INPUT#`, `GET#`, `EOF`, `APPEND`, `RECORD`, manejo de rutas y servicios de disco. Revisar `TRAP`, `RESUME`, `ERR$`, `ST`, `DS`, `DS$`, `ER` y `EL`.
- **Pantalla y juegos.** Color, cursor, desplazamiento, caracteres redefinidos, tiles, mapas y carga o guardado de pantallas con `SCREEN`. Acordar coordenadas y formatos con el futuro diseñador. Revisar `POS`, `RCLR`, `RWINDOW`, `JOY`, `POT`, `TILEAT` y `ATTRAT`.
- **Sonido y servicios.** `VOL`, `SOUND`, `ENVELOPE`, `TEMPO`, `FILTER`, `PLAY` y reproducción de archivos `.mus` en primer plano. Evaluar lectura del reloj, diálogos, menús, progreso y portapapeles de texto.

## Pospuesto y dependencias

- **Archivos binarios.** `BLOAD` y `BSAVE` quedan pospuestos.
- **CHAIN.** Antes de compartir estado entre programas, definir cómo conservar variables y archivos abiertos, resolver arreglos incompatibles y recuperarse de una carga fallida. Evaluar compilación por bloques, RAM bajo ROM y bancos nativos.
- **RAM auxiliar.** Esperar la aprobación de Oscar Flor sobre el modelo del banco 1 antes de implementar su administración o integrarla con el intercambio de sesiones.

## Mediciones del 31 de diciembre de 2026

Desde la raíz, ejecutar `.\tools\test-basic.ps1 -Benchmark` en PowerShell con cc65 V2.19 (8d86ca7). En sim65, el mismo motor se ejecuta con la optimización de FOR desactivada y activada. Cada caso verifica su salida. Restar los ciclos de una ejecución a los de dos excluye el arranque y la compilación. Los resultados incluyen el reinicio de las variables y la captura de salida del ensayo.

| 1.000 iteraciones | Ciclos sin vía rápida | Ciclos con vía rápida |
|---|---:|---:|
| Incrementar un INTEGER | 16.412.087 | 452.878 |
| Sumar el contador SINGLE | 37.366.279 | 464.459 |
| Acumular LEN(STR$(I%)) | 48.513.245 | 48.523.348 |

El tercer caso ejecuta el camino general. Estas cifras corresponden al simulador y no miden la velocidad respecto del BASIC de ROM.

El margen de BASCOMP aumentó de 10 a 1.287 bytes. Quedan 797 bytes en BASRUN y 603 en la biblioteca C128 después de reservar las pilas. Son márgenes para ampliar los ejecutables. El límite de p-code sigue en 19.712 bytes.

## Cómo verificar los avances

Desde la raíz del repositorio, ejecutar `build.cmd` y [las pruebas de sim65](../tools/test-basic.ps1). Para cada función nueva, comprobar el [compilador](../src/apps/basic-compile.c), el [motor](../src/apps/basic-vm.c) y el [importador](../src/apps/basic-import.c) cuando corresponda. Probar los destinos afectados en VICE y registrar los límites observados. Actualizar el manual y las dos hojas de ruta al cambiar el estado.
