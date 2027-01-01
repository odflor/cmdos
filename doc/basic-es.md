# CMD-OS BASIC

[Hoja de ruta y propuestas](basic-roadmap-es.md)

EDIT es el editor de código fuente, BASCOMP es el compilador y BASRUN ejecuta el p-code. Cada aplicación se ejecuta por separado en el banco 1 y utiliza la pantalla de 80 columnas. Mantén EDIT, BASIMP, BASCOMP, BASRUN, RUN128 y bas128.lib en la raíz del sistema. No necesitas memoria expandida.

| Dialecto | CMD-OS (80 columnas) | C128 autónomo (40 columnas) |
|---|---|---|
| `cmdos` o sin directiva | Sí | No |
| `cbm` | Sí, con adaptación | Predeterminado |

RUN64 y RUN128 siguen disponibles en el intérprete para programas externos. No son instrucciones de BASIC. Un programa que los usaba como instrucciones debe trasladar ese lanzamiento al intérprete.

## Migración de BASIC 2.0 y 7.0

Ejecuta `BASIMP` para elegir un PRG tokenizado o escribe `BASIMP B:juego.prg`. Desde un archivo .bas en EDIT, abre F7 → Basic → Import BASIC. Enter identifica BASIC 2.0 en $0801 y BASIC 7.0 en $1C01. Pulsa 2 o 7 para elegir manualmente. F1 cambia la unidad de destino. Enter guarda una copia como juego-0.bas y la abre en EDIT. El importador conserva el PRG y busca un sufijo libre de 0 a 9. Esc cancela.

Revisa los avisos. Los datos binarios posteriores al programa no se importan. Las palabras reconocidas se conservan aunque el compilador todavía no las admita. Revisa los marcadores [token:n] y las llamadas a código máquina antes de ejecutar.

Los archivos .bas se editan directamente en EDIT. Al importar un PRG tokenizado, BASIMP distingue los formatos BASIC 2.0 y 7.0 y escribe `#dialect cbm` y `#target c128`. El destino predeterminado de cbm es C128 autónomo. Ctrl+B genera un PRG autónomo de 40 columnas. Ctrl+E compila y lo inicia desde IEC mediante RUN128, saliendo de CMD-OS. Para ejecutar el programa en BASRUN a 80 columnas, cambia la directiva a `#target cmdos` y adapta los accesos al hardware. El dialecto cmdos solo admite este último destino.

```basic
#dialect cbm
#target c128
10 print "[clear][red]HELLO"
20 for i=1 to 1000
30 a=a+i
40 next i
50 print a
```

En fuentes anteriores, sustituye `#dialect basic2` o `#dialect basic7` por `#dialect cbm`. El dialecto cbm permite variables implícitas y nombres con dos caracteres significativos. Para pasar al dialecto cmdos, declara las variables con DIM y adapta el código específico de hardware. BASIMP no traduce automáticamente las direcciones de C64. Sustituye el antiguo #target c64 por #target cmdos o #target c128 según corresponda. En cadenas, usa [clear], [red], [up*3], [rvson], [rvsoff], [petscii:163] o [petscii:$A3]. Escribe [[ para un corchete izquierdo literal.

El máximo de p-code v2 es 19.712 bytes (19,25 KiB), incluido el encabezado. El código y los datos comparten 21,5 KiB en BASRUN y 22 KiB en C128 autónomo. Al máximo quedan respectivamente 2,25 y 2,75 KiB para datos. En BASRUN, las filas guardadas por DIRECTORY también consumen ese espacio. Si faltan datos disponibles, reduce las dimensiones de los arreglos o el tamaño del programa.

## Flujo estándar de CMD-OS

### Editar, compilar y ejecutar

1. Escribe `edit circuit.bas` o inicia `edit` y pulsa **F1**. En el cuadro de archivos, **F1** cambia de unidad, **Tab** alterna entre el nombre y la lista y **F2** crea una carpeta en los dispositivos que lo permiten. **Enter** con el nombre vacío abre la lista. **Enter** selecciona un archivo, entra en una carpeta o monta una imagen marcada con `@`. La **flecha izquierda** sube un nivel o sale de la imagen. **Esc** cancela.
2. Para empezar un programa nuevo, escribe `edit demo.bas` o guarda un documento nuevo con **F3** e incluye la extensión `.bas`. EDIT muestra el menú **Basic** solo para archivos con esa extensión. Si omites la extensión en EDIT, se agrega `.txt`.
3. **F7 → Basic → Compile** (**Ctrl+B**) guarda los cambios pendientes en el fuente SEQ e invoca BASCOMP. El compilador genera un archivo `.prg` de p-code junto al fuente y confirma su nombre. Si falla la compilación, el PRG anterior se conserva. Cierra el mensaje de error para regresar a la línea afectada.
4. **F7 → Basic → Run** (**Ctrl+E**) guarda y compila primero. Si la escritura termina correctamente, BASRUN ejecuta el PRG nuevo sin pedir confirmación. **Esc** detiene la ejecución. Al finalizar, pulsa **Enter** o **Esc**.

EDIT vuelve a abrir el fuente guardado y sitúa el cursor donde estaba o en la línea del error. Al reabrir el documento se reinician la selección, la búsqueda y el historial de deshacer. Si quieres conservar una versión anterior del fuente, guarda una copia antes de compilar. **Ctrl+W** o **F7 → File → Exit** cierra EDIT.

**F6/F8** llevan el cursor al inicio o al final de la fila. **F2/F4** van al inicio o al final del documento. **Ctrl+U/D** retroceden o avanzan una página. **F5** inicia una selección. **Ctrl+F** busca texto, **Ctrl+R** reemplaza una coincidencia, **Ctrl+G** continúa y **Ctrl+Z** deshace la última edición.

## Desde el intérprete de comandos

```text
edit circuit.bas
bascomp circuit.bas
basrun circuit.prg
```

BASCOMP también acepta `bascomp circuit`. Para utilizar otra unidad, escribe `bascomp b:circuit.bas` y `basrun b:circuit.prg`. Utiliza comillas para los nombres especiales, por ejemplo `bascomp b:"my game.bas"`.

CMD-OS reconoce la cabecera de p-code al escribir `circuit.prg` o `RUN B:circuit.prg`. También puedes escribir `circuit` en la línea de comandos o dentro de un archivo `.bat`. CMD-OS busca `circuit.bat`, `circuit.cmd` y `circuit.prg` en ese orden. Una vez cerrado el mensaje de BASRUN, el lote continúa.

En `circuit.bas` controlas una serpiente con las teclas W/A/S/D para recoger relés. En `sky-arc.bas` dos jugadores compiten por realizar el mantenimiento de balizas meteorológicas. A/D ajustan la velocidad horizontal, W/S regulan la sustentación y la barra espaciadora inicia el lanzamiento. Gana el primer equipo que complete el mantenimiento de tres balizas.

## Lenguaje y migración al p-code v2

Vuelve a compilar los PRG antiguos a partir de sus archivos .bas. El compilador y BASRUN deben pertenecer a la misma versión. Los ejemplos de la imagen ya incluyen las declaraciones y las pausas nuevas.

### Datos

Declara cada variable con `DIM` antes de asignarle un valor o leerla. Una variable numérica recién declarada vale cero y una cadena está vacía. Declarar y asignar son operaciones distintas. Una referencia sin declaración produce un error de compilación. El uso de una variable eliminada con `CLEAR` produce un error de ejecución hasta que se vuelva a ejecutar su DIM.

| Declaración | Tipo | Uso |
|---|---|---|
| `DIM A` o `DIM A!` | SINGLE, 4 bytes | Ambos nombres identifican la misma variable de coma flotante. |
| `DIM DX%` | INTEGER, 2 bytes | Entero con signo entre −32768 y 32767. |
| `DIM TILE&` | BYTE, 1 byte | Entero de 0 a 255. |
| `DIM TITLE$` | STRING | Cadena PETSCII. Se admiten literales, asignación, comparación y salida. |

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

El último PRINT muestra cero porque un nuevo DIM descarta el contenido anterior. Cada dimensión comienza en cero e incluye el límite superior. Un escalar y un arreglo pueden compartir nombre. `CLEAR A, MAP&()` elimina variables concretas y `CLEAR ALL` elimina todas. `UBOUND(MAP&())` devuelve el límite superior de la primera dimensión.

### Instrucciones y funciones

El dialecto `cmdos` rechaza las líneas numeradas. Para migrar, identifica los destinos de salto, dales nombres y actualiza cada referencia antes de quitar la numeración. Por ejemplo, cambia `GOTO 100` por `GOTO teclado` y coloca `teclado:` en una línea anterior a la instrucción que tenía el número 100. El dialecto `cbm` rechaza las etiquetas y exige un número al inicio de cada línea de programa, incluso con `#target cmdos`. Los números deben aumentar sin repetirse. Numera también los comentarios y los bloques. Deja sin numerar las directivas y las líneas en blanco. Separa las instrucciones con dos puntos. En `cmdos`, una etiqueta como `teclado:` ocupa una línea propia, sin número ni otra instrucción.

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

| Forma | Comportamiento |
|---|---|
| `LET A=4`, `A=4` | Asignación. Los nombres ignoran mayúsculas y minúsculas. |
| `+ - * / MOD`, `= <> < <= > >=` | La división entre enteros trunca hacia cero. Usa un operando decimal para obtener un resultado fraccionario. Las comparaciones devuelven 1 o 0. |
| `GOTO`, `GOSUB`, `IF … THEN` | En CMD-OS BASIC los saltos requieren etiquetas. RETURN regresa de una subrutina. BEGIN puede seguir a THEN o ir en la línea siguiente. BEND cierra el bloque. |
| `FOR … TO … STEP … NEXT` | Contador numérico. El paso predeterminado es 1. Un paso cero produce un error. |
| `WHILE … WEND`, `DO … LOOP` | DO admite WHILE o UNTIL al inicio o al final. EXIT sale del ciclo más interno. Se admite IF … THEN EXIT. |
| `PRINT`, `?` | Imprimen texto y valores. El punto y coma final evita el salto de línea. |
| `LEN(A$)` | Cantidad de bytes PETSCII. Una cadena vacía mide 0 y `LEN(CHR$(0))` devuelve 1. |
| `ASC(A$)` | Código del primer byte, de 0 a 255. Comprueba que la cadena tenga contenido antes de llamar a ASC. Una cadena vacía provoca un error. |
| `CHR$(N)` | Cadena de un byte. Se trunca la parte decimal y se exige un valor de 0 a 255. `PRINT ASC(CHR$(255))` muestra 255. |
| `LEFT$(A$,N)` | Primeros N bytes. `LEFT$("ABC",2)` devuelve "AB". |
| `RIGHT$(A$,N)` | Últimos N bytes. `RIGHT$("ABC",2)` devuelve "BC". |
| `MID$(A$,P,N)` | Lee desde la posición P, comenzando en 1. Sin N lee hasta el final, con un máximo de 255 bytes. |
| `STR$(X)` | Convierte un número en texto. Los valores positivos y el cero llevan un espacio inicial. |
| `VAL(A$)` | Lee el prefijo numérico con signo opcional, punto decimal y exponente E. Si no hay número, devuelve cero. |
| `KEY()`, `RND(10)` | Devuelven una tecla PETSCII pendiente o cero, y un entero entre 0 y 9, respectivamente. |
| `SLEEP 0.5` | Pausa de medio segundo. La unidad es el segundo. Esc interrumpe el programa. |
| `REM`, `'`, `END` | Las dos primeras formas introducen comentarios. END termina el programa. |
| `DIRECTORY`, `DIRECTORY D$()` | Muestra las filas de archivos de la unidad activa o redimensiona un arreglo declarado con DIM D$(0) y guarda una fila por entrada. UBOUND(D$()) vale −1 si está vacío. |
| `RUN "siguiente.prg"` | Sustituye el programa por otro PRG de CMD-OS BASIC que empieza desde el principio con datos nuevos. |

### Separar texto y números

```basic
DIM A$,N
A$="ITEM-125"
N=VAL(MID$(A$,6))
PRINT LEFT$(A$,4)
PRINT RIGHT$(A$,3)
PRINT STR$(N+1)
```

Verás ITEM, 125 y 126 en líneas separadas. N indica una longitud de 0 a 255 en las funciones de extracción y P una posición de 1 a 255. Las fracciones se truncan. Si la posición supera la longitud del texto, el resultado es vacío. Si pides más bytes de los disponibles, recibes los que quedan. Se conservan los bytes PETSCII de valor cero.

Las cadenas calculadas de varios bytes comparten la memoria de datos con las variables. El motor reutiliza bloques sin referencias y conserva las copias activas. CLEAR ALL libera los bloques y las variables. Usa el compilador y los motores de la misma compilación.

### Ventanas de texto

```basic
WINDOW 5,3,64,15,1,1
LOCATE 2,3
UNDERLINE ON
PRINT "CMD-OS"
UNDERLINE OFF
WINDOW
```

WINDOW recibe izquierda, arriba, derecha y abajo en coordenadas absolutas de 0 a 79 y de 0 a 24. Los parámetros quinto y sexto son opcionales. Usa 1 para limpiar el interior y 1 para dibujar el marco antes de delimitar el área de escritura. WINDOW sin parámetros restaura la pantalla completa. LOCATE recibe fila y columna desde 1 dentro de la ventana. CLS limpia el área activa. REVERSE, UNDERLINE y BLINK admiten ON y OFF.

### Límites de esta etapa

Fuente de hasta 27,5 KiB y p-code de hasta 19,25 KiB. Se admiten 256 destinos entre números y etiquetas, 256 referencias de salto, 32 bloques anidados y 32 retornos de subrutina. Hay 96 entradas de variables, espacio variable para datos y hasta 255 dimensiones por arreglo si caben en memoria. Los nombres admiten hasta 31 caracteres. DIRECTORY conserva hasta 255 filas de directorio entre todos los arreglos y copias activas. SINGLE usa aritmética por software con precisión limitada. Aún no se implementaron CHAIN ni las operaciones de archivos abiertos desde BASIC. Las propuestas pendientes siguen en revisión.
