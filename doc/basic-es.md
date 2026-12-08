# CMD-OS BASIC

`BASIC` abre el editor y compilador del banco 1. `BASRUN` carga el p-code resultante en otra aplicación del banco 1. Ambos usan la pantalla de 80 columnas de la Commodore 128.

1. Escribe `basic circuit.bas` desde el disco del sistema, o escribe `basic` y usa **F1** para abrir un archivo fuente. En el diálogo, **F2** recorre las unidades disponibles. **Enter** con el nombre vacío abre la lista de archivos. **Esc** cancela.
2. Edita el código y presiona **F3** para guardarlo como archivo SEQ con extensión `.bas`. Elige **F7 → Run → Compilar** o presiona **Ctrl+B**. El compilador usa el contenido actual del editor y escribe un `.prg` junto al archivo fuente. Guarda por separado si quieres conservar los cambios en el código.
3. Elige **F7 → Archivo → Salir**. Escribe `basrun circuit.prg`. Puedes indicar la unidad del programa con un prefijo, como en `basrun b:circuit.prg`. **Esc** detiene el programa. Al terminar, presiona **Enter** o **Esc** para volver a CMD-OS.

Al compilar, BASIC muestra primero el nombre de la fuente y luego el del PRG que está generando. Un diálogo confirma el nombre del archivo creado o indica el error de compilación o escritura. Al cerrar un aviso de error de compilación, el cursor va al inicio de la línea con problemas. Si el documento todavía carece de nombre, guárdalo con **F3** antes de compilar.

`circuit.prg` ejecuta el programa desde la unidad activa al detectar la cabecera de p-code. También puedes escribir `CIRCUIT.PRG` o usar `RUN B:circuit.prg` para indicar otra unidad. CMD-OS carga BASRUN desde el disco del sistema.

Puedes usar solo `circuit` en el prompt o como comando en un archivo `.bat`. CMD-OS busca `circuit.bat`, `circuit.cmd` y `circuit.prg` en ese orden. Tras cerrar el aviso de BASRUN, el lote continúa con la siguiente instrucción.

`circuit.bas` es un juego de serpiente en el que recoges relés con W/A/S/D. En `sky-arc.bas`, dos jugadores compiten por abastecer una baliza meteorológica. A/D ajusta la velocidad horizontal, W/S ajusta la elevación y Espacio lanza. Gana el primer equipo en abastecer tres balizas.

**Ctrl+R** o **F7 → Run → Ejecutar** compilan el contenido actual, guardan el `.prg` y lo ejecutan directamente. Si ya existe el `.prg`, BASIC lo reemplaza automáticamente al guardar el nuevo. Si falla la compilación o la escritura, aparece un aviso. Puedes probar cambios en una fuente que ya tiene nombre antes de guardarla. Para volver al editor, pulsa **Esc** durante la ejecución o **Enter** al terminar. La ejecución desde el editor admite hasta siete arreglos por programa. Usa `BASRUN` para programas que usen más.

En **F7 → Edición**, **F6** y **F8** van al inicio y al fin de la línea. **F2** y **F4** van al inicio y al fin del programa. **Ctrl+U** retrocede una página y **Ctrl+D** avanza una página. **F5** marca el inicio de una selección.

## Lenguaje

Escribe una instrucción por línea con números estrictamente ascendentes del 1 al 65535. Puedes dejar líneas en blanco. Esta versión implementa el siguiente subconjunto de BASIC de enteros.

| Sintaxis | Comportamiento |
| --- | --- |
| `A=4`, `LET X(A)=7` | Variables A–Z y arreglos independientes A–Z con índices 0–127. Todos comienzan en cero. |
| `+ - * / MOD` | Aritmética de enteros con signo de 16 bits. La división trunca hacia cero. |
| `= <> < <= > >=` | Las comparaciones valen 1 o 0. Los paréntesis agrupan expresiones. |
| `IF A>4 THEN 100`, `GOTO 100` | Saltan a un número de línea existente. |
| `GOSUB 100`, `RETURN` | Llaman a una subrutina y regresan. Hay hasta 32 llamadas anidadas. |
| `PRINT "Puntos ";A` | Muestra texto y números y pasa a la columna 0 de la fila siguiente. Un punto y coma al final mantiene el cursor en la misma línea. |
| `CLS`, `LOCATE 4,10` | Limpia la pantalla o coloca el cursor en la fila 4, columna 10. Las coordenadas comienzan en 1. |
| `K=KEY()`, `R=RND(10)`, `WAIT 5` | Consume una tecla pendiente en PETSCII o devuelve 0, genera un número del 0 al 9 o espera cinco cuadros de video. |
| `REM comentario`, `END` | Añade un comentario o termina la ejecución. Un apóstrofo también inicia un comentario. |

La fuente admite hasta 12 KiB, 256 líneas numeradas y 256 referencias de salto. El archivo compilado admite hasta 8 KiB. CMD-OS BASIC guarda un p-code propio y versionado dentro de un archivo CBM PRG y lo ejecuta con `BASRUN`. Los programas de QuickBASIC pueden requerir adaptaciones a este subconjunto.
