# CMD-OS BASIC

EDIT es el editor de código fuente, BASCOMP es el compilador y BASRUN ejecuta el p-code. Cada aplicación se ejecuta por separado en el banco 1 y utiliza la pantalla de 80 columnas. Mantén los tres comandos en la raíz del sistema. No necesitas memoria expandida.

## Editar, compilar y ejecutar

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

Puedes mezclar líneas sin numerar con números de línea crecientes de 1 a 65535. Separa las instrucciones con dos puntos. Una etiqueta como `teclado:` ocupa una línea propia, sin número ni otra instrucción.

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
| `GOTO`, `GOSUB`, `IF … THEN` | Admiten un número de línea o una etiqueta. RETURN regresa de una subrutina. BEGIN puede seguir a THEN o ir en la línea siguiente. BEND cierra el bloque. |
| `FOR … TO … STEP … NEXT` | Contador numérico. El paso predeterminado es 1. Un paso cero produce un error. |
| `WHILE … WEND`, `DO … LOOP` | DO admite WHILE o UNTIL al inicio o al final. EXIT sale del ciclo más interno. Se admite IF … THEN EXIT. |
| `PRINT`, `?` | Imprimen texto y valores. El punto y coma final evita el salto de línea. |
| `KEY()`, `RND(10)` | Devuelven una tecla PETSCII pendiente o cero, y un entero entre 0 y 9, respectivamente. |
| `SLEEP 0.5` | Pausa de medio segundo. La unidad es el segundo. Esc interrumpe el programa. |
| `REM`, `'`, `END` | Las dos primeras formas introducen comentarios. END termina el programa. |
| `DIRECTORY`, `DIRECTORY D$()` | Muestra las filas de archivos de la unidad activa o redimensiona un arreglo declarado con DIM D$(0) y guarda una fila por entrada. UBOUND(D$()) vale −1 si está vacío. |
| `RUN "siguiente.prg"` | Sustituye el programa por otro PRG de CMD-OS BASIC que empieza desde el principio con datos nuevos. |
| `RUN64 "nombre"`, `RUN128 "nombre"` | Delegan en los comandos nativos de CMD-OS y salen del sistema si el lanzamiento tiene éxito. |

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

Fuente de hasta 27,5 KiB y p-code de hasta 8 KiB. Se admiten 256 destinos entre números y etiquetas, 256 referencias de salto, 32 bloques anidados y 32 retornos de subrutina. Hay 96 entradas de variables, 8 KiB para datos y hasta 255 dimensiones por arreglo si caben en memoria. Los nombres admiten hasta 31 caracteres. DIRECTORY conserva hasta 255 filas de directorio entre todos los arreglos y copias activas. SINGLE usa aritmética por software con precisión limitada. Aún no se implementaron CHAIN ni las operaciones de archivos abiertos desde BASIC. Las propuestas pendientes siguen en revisión.
