# CMD-OS BASIC — Referencia provisional del lenguaje

> **Borrador histórico.** Las marcas «Actual» corresponden a la revisión indicada abajo. Para p-code v2 consulta el [manual vigente](basic-es.md) y las [decisiones aprobadas](basic-aprobado.md).

Borrador de revisión 01 · 2026-12-27 · Versión de referencia del código fuente `6b9a0cb`

Esta lista sirve para decidir qué conservar, combinar o descartar antes de implementar el lenguaje. La especificación aprobada se redactará en un documento aparte. Consulta el [manual actual](basic-es.md) para ver qué programas puedes ejecutar hoy. Se verificó la sintaxis actual en el [código del compilador](../src/apps/basic-compile.c). Los ejemplos ilustran la sintaxis y no se han ejecutado.

**Actual** indica que el compilador de referencia acepta esa sintaxis dentro de los límites del apartado 3. **Propuesta** identifica las opciones en revisión. **Futuro** señala funciones cuyo diseño se abordará más adelante. Las entradas sin marca y los fragmentos de ejemplo forman parte de la propuesta. Los nombres de los comandos nuevos son provisionales. En las descripciones de sintaxis, los corchetes indican elementos opcionales. En los ejemplos, las comillas delimitan cadenas literales.

## 1. Comandos

### 1.1 Asignaciones, declaraciones y texto del programa

| Sintaxis | Significado | Ejemplo breve |
|---|---|---|
| **Actual** `[LET] destino = expresión` | Asigna un valor a una variable escalar o a un elemento de un arreglo. | `LET A(3)=7` |
| **Actual** `REM` o `'` | Introduce un comentario hasta el final de la línea. | `REM Draw the board` |
| `DIM` | Reserva un arreglo con límites superiores incluidos. | `DIM BOARD&(79,24)` |
| `DIM … AS tipo` | Alternativa al sufijo de tipo. Decidir si se conservan ambas formas. | `DIM SCORE AS INTEGER` |
| `DEF FN` | Define una función mediante una sola expresión. | `DEF FNSQ(X)=X*X` |
| `SUB … END SUB`, `CALL` | Declara e invoca una rutina con parámetros. | `CALL DRAWROW(4)` |
| `FUNCTION … END FUNCTION` | Define una rutina que devuelve un valor. | `FUNCTION SQUARE!(X!)` |

### 1.2 Saltos, ciclos y finalización

| Sintaxis | Significado | Ejemplo breve |
|---|---|---|
| **Actual** `GOTO` | Salta a una línea numerada. Los destinos simbólicos son una propuesta. | `GOTO 100` |
| **Actual** `GOSUB`, `RETURN` | Guarda la dirección de retorno y permite continuar después de la llamada. | `GOSUB 500` |
| **Actual** `IF … THEN línea` | Salta si se cumple la condición. | `IF A>4 THEN 100` |
| `IF … THEN … ELSE` | Elige entre dos instrucciones. | `IF A THEN PRINT "Yes" ELSE PRINT "No"` |
| `BEGIN … BEND` | Agrupa varias instrucciones en una rama condicional. | Véase el ejemplo siguiente. |
| `ON … GOTO`, `ON … GOSUB` | Elige un destino por su posición, empezando en 1. | `ON N% GOTO MENU,GAME,DONE` |
| `FOR … TO … [STEP …]`, `NEXT` | Cuenta en sentido ascendente o descendente con una variable numérica, incluso SINGLE. | Véase el ejemplo siguiente. |
| `DO … LOOP`, `WHILE`, `UNTIL` | Comprueba la condición al entrar o salir. WHILE repite mientras sea verdadera. UNTIL termina cuando se cumple. | `LOOP UNTIL K%=13` |
| `EXIT` | Sale del ciclo FOR, WHILE o DO más interno. | `IF K%=27 THEN EXIT` |
| **Actual** `END`, `STOP` | Ambos terminan la ejecución. Decidir si STOP tendrá una función específica de depuración. | `END` |
| **Actual** `WAIT cuadros` | Espera una cantidad de cuadros de video. Este uso entra en conflicto con el WAIT que consulta un registro de hardware. | `WAIT 5` |
| `SLEEP segundos` | Pausa el programa en primer plano. | `SLEEP 2` |

```basic
FOR T! = 0 TO 2 STEP 0.5
    PRINT T!
NEXT T!
```

Este ciclo imprime cinco valores, incluidos ambos extremos. Un paso de cero debería producir un error. Si necesitas un número exacto de iteraciones y el paso fraccionario puede sufrir redondeos, utiliza un contador entero.

```basic
DO
    K% = KEY()
    IF K% <> 0 THEN BEGIN
        PRINT K%
        IF K% = 13 THEN EXIT
    BEND
LOOP
```

### 1.3 Programas, módulos de carga sucesiva (overlays) y memoria

| Sintaxis | Programa que se inicia | Datos conservados |
|---|---|---|
| `RUN` | El programa actual desde el principio | Ninguno |
| `RUN "intro.prg"` | El programa en p-code indicado | Ninguno |
| `CHAIN "level-2.prg"` | El programa en p-code indicado | Escalares, cadenas y arreglos |
| `CLEAR ALL` | Continúa en la instrucción siguiente | Ninguno |

CHAIN sustituye el programa actual dentro de BASRUN. No hay retorno automático. El programa siguiente comienza con las pilas de control vacías, sin manejadores de errores heredados y con la lectura de DATA al inicio. El apartado 3.5 describe cómo se identifican las variables y qué recursos quedan por definir.

| Selector de CLEAR | Qué libera | Ejemplo |
|---|---|---|
| `ALL` | Todas las variables y arreglos. | `CLEAR ALL` |
| `ARRAY` | Todos los arreglos. Conserva los escalares. | `CLEAR ARRAY` |
| `BYTE`, `INTEGER`, `SINGLE`, `STRING` | Los escalares de un tipo. | `CLEAR STRING` |
| `NUMERIC` | Los escalares BYTE, INTEGER y SINGLE. | `CLEAR NUMERIC` |
| `ARRAY tipo` | Solo los arreglos del tipo indicado. | `CLEAR ARRAY BYTE` |
| Nombres separados por comas | Escalares concretos y arreglos completos por nombre. | `CLEAR TEMP$,MAP&(),I%` |

Al leer una variable escalar eliminada se obtiene cero o una cadena vacía. Antes de volver a utilizar un arreglo eliminado hay que dimensionarlo de nuevo. CLEAR actúa sobre los datos. CLS limpia la pantalla.

**Ejemplo con dos archivos.** El segundo programa hereda el puntaje y el nombre del jugador. El primer mapa se libera antes de cargar el módulo siguiente.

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

### 1.4 Teclado, salida y datos incorporados al programa

| Sintaxis | Significado | Ejemplo breve |
|---|---|---|
| **Actual** `PRINT`, `?` | Imprime literales y números. Un punto y coma al final evita el salto de línea. | `PRINT "Score ";A` |
| `PRINT USING`, `PUDEF` | Da formato a los valores y personaliza los caracteres de formato. | `PRINT USING "###.##";X!` |
| `INPUT` | Lee una línea y convierte cada campo al tipo de su variable. | `INPUT "Name";N$` |
| `GET`, `GETKEY` | Lee una tecla de inmediato o espera hasta que se pulse una. | `GETKEY K$` |
| `DATA`, `READ`, `RESTORE` | Incorpora constantes, las lee y restablece la posición de lectura. | Véase el ejemplo siguiente. |

```basic
RESTORE colors
READ FG%,BG%
PRINT FG%;BG%
END
colors: DATA 7,0
```

### 1.5 Archivos y unidades

Utiliza rutas de CMD-OS. Los comandos del intérprete de CMD-OS se distinguen de las instrucciones de BASIC. Las dos familias de comandos para manejar canales que aparecen a continuación son alternativas en revisión.

| Sintaxis | Significado | Ejemplo breve |
|---|---|---|
| `OPEN`, `CLOSE` | Abre o cierra un canal lógico IEC. | `OPEN 2,8,2,"notes,s,r"` |
| `DOPEN`, `DCLOSE` | Abre o cierra un archivo mediante su número lógico y su ruta, según corresponda. | `DOPEN #2,"b:notes"` |
| `PRINT#`, `INPUT#`, `GET#` | Escribe campos, lee campos o lee un carácter. | `PRINT#2,SCORE%` |
| `CMD` | Redirige la salida a un canal abierto. Considerar el uso explícito de PRINT#. | `CMD 2` |
| `APPEND`, `RECORD` | Agrega datos al final o se sitúa en un registro de un archivo relativo. Verificar qué dispositivos lo admiten. | `APPEND #2,"scores"` |
| `DIRECTORY`, `CATALOG` | Muestra el contenido del directorio. Podrían ser sinónimos. | `DIRECTORY "b:*.mus"` |
| `COPY`, `RENAME`, `SCRATCH` | Copia, cambia el nombre o elimina un archivo. | `COPY "a:map" TO "m:map"` |
| `CD`, `MKDIR`, `RMDIR` | Cambia, crea o elimina carpetas en unidades que lo admiten. | `CD "b:games"` |
| `DOS` | Envía un comando al dispositivo por el canal IEC 15. | `DOS "i"` |
| `BLOAD`, `BSAVE` | Transfiere recursos binarios. Quedan por definir los destinos permitidos y sus límites. | Sintaxis pendiente. |

### 1.6 Pantalla de texto, ventanas y mosaicos de caracteres (tiles)

En este apartado solo CLS y LOCATE son **actuales**. Las demás entradas corresponden al **futuro**. El objetivo es utilizar el VDC en modo de texto de 80 columnas.

| Sintaxis | Uso propuesto | Ejemplo breve |
|---|---|---|
| **Actual** `CLS` | Limpia la pantalla. Falta definir su alcance en una ventana. | `CLS` |
| **Actual** `LOCATE fila,columna` | Mueve el cursor contando desde 1. | `LOCATE 4,10` |
| `WINDOW` | Delimita la ventana de texto o restaura la pantalla completa. Revisar el orden de las coordenadas. | `WINDOW` |
| `COLOR`, `REVERSE`, `CURSOR` | Selecciona los atributos del texto y la visibilidad del cursor. | `CURSOR OFF` |
| `SCROLL` | Desplaza el contenido de la ventana de texto activa. | `SCROLL UP,1` |
| `CHARSET LOAD`, `CHARSET RESET` | Carga caracteres personalizados o restaura la tipografía del sistema. | `CHARSET LOAD "game.chr"` |
| `CHARDEF` | Redefine un carácter a partir de los bytes de sus filas. | `CHARDEF 65,GLYPH&()` |
| `TILE`, `TILE FILL` | Coloca un carácter en una celda o rellena un rectángulo. | `TILE 5,10,65` |
| `MAP DRAW` | Muestra una región de un arreglo bidimensional. | `MAP DRAW BOARD&()` |
| `SCREEN LOAD`, `SCREEN SAVE` | Intercambia diseños con el futuro diseñador visual de pantallas. | `SCREEN LOAD "intro.scr"` |

Las extensiones .chr y .scr son provisionales. Queda por decidir si una pantalla incluye las formas de los caracteres, los atributos y la geometría de las ventanas o solo los datos de las celdas. El formato binario sigue abierto.

### 1.7 Sonido, servicios del sistema y errores

| Sintaxis | Uso propuesto | Ejemplo breve |
|---|---|---|
| `VOL`, `SOUND` | Ajusta el volumen del SID y reproduce un tono. | `VOL 15` |
| `ENVELOPE`, `TEMPO`, `FILTER` | Configura las notas sintetizadas. | `TEMPO 120` |
| `PLAY` | Reproduce una expresión musical incluida en el programa. Gramática pendiente. | `PLAY M$` |
| `PLAY FILE` | Reproduce en primer plano un archivo MUS de SIDPlayer con sus archivos STR y WDS asociados cuando estén disponibles. | `PLAY FILE "b:theme.mus"` |
| `TRAP`, `RESUME` | Captura errores de ejecución y selecciona un punto de recuperación. | `TRAP failed` |
| `TRON`, `TROFF` | Activa o desactiva el seguimiento de la ejecución. | `TRON` |
| `BANK`, `POKE`, `SYS`, `RREG` | Revisar la compatibilidad de bajo nivel y el acceso seguro a los servicios de CMD-OS antes de definir estos comandos. | Sintaxis pendiente. |
| **Futuro** `DIALOG`, `MENU`, `PROGRESS` | Solicita controles estándar de la interfaz de texto. | Sintaxis pendiente. |
| **Futuro** `CLIPBOARD` | Intercambia texto mediante el portapapeles global. | Sintaxis pendiente. |

## 2. Funciones

### 2.1 Números y conversiones

| Función | Resultado | Ejemplo |
|---|---|---|
| `ABS(x)`, `SGN(x)` | Valor absoluto y signo. | `ABS(-4)` devuelve 4. |
| `INT(x)`, `FIX(x)` | Redondeo hacia abajo o truncamiento hacia cero. | `INT(-1.5)` devuelve -2. `FIX(-1.5)` devuelve -1. |
| `SQR(x)` | Raíz cuadrada. | `SQR(81)` devuelve 9. |
| `EXP(x)`, `LOG(x)` | Exponencial de base e y logaritmo natural. | `LOG(1)` devuelve 0. |
| `SIN(x)`, `COS(x)`, `TAN(x)`, `ATN(x)` | Funciones trigonométricas en radianes. ATN devuelve un ángulo. | `COS(0)` devuelve 1. |
| **Actual** `RND(n)` | Entero de 0 a n−1 para n positivo. | `RND(6)+1` simula el lanzamiento de un dado. |
| `RND()` | Variante fraccionaria propuesta en el intervalo [0,1). Decidir cómo inicializar el generador. | `X!=RND()` |
| `MIN(a,b)`, `MAX(a,b)` | El menor o el mayor de dos valores. | `X%=MAX(0,X%)` |
| `CINT(x)`, `CSNG(x)`, `CBYTE(x)` | Conversión explícita. Quedan por aprobar el redondeo y los errores de rango. | `X!=CSNG(N%)` |
| `DEC(s$)`, `HEX$(n)` | Conversión entre texto hexadecimal y números. | `DEC("FF")` devuelve 255. |
| `FNname(x)` | Evalúa una expresión definida por el usuario. | `FNSQ(3)` devuelve 9 con la definición del apartado 1.1. |

### 2.2 Cadenas de caracteres

| Función | Resultado | Ejemplo |
|---|---|---|
| `LEN(s$)` | Longitud en bytes. | `LEN("ABC")` devuelve 3. |
| `ASC(s$)`, `CHR$(n)` | Primer byte PETSCII o cadena de un byte. | `CHR$(13)` representa el retorno de carro. |
| `LEFT$(s$,n)`, `RIGHT$(s$,n)` | Primeros o últimos n bytes de la cadena. | `RIGHT$("map.bas",3)` devuelve "bas". |
| `MID$(s$,p[,n])` | Subcadena a partir de la posición p, contando desde 1. | `MID$("ABCD",2,2)` devuelve "BC". |
| `INSTR(s$,part$[,p])` | Posición de la primera coincidencia o cero si no existe. | `INSTR("ABCD","BC")` devuelve 2. |
| `STR$(x)`, `VAL(s$)` | Conversión de números a texto y viceversa. | `VAL("3.5")` devuelve 3.5. |
| `SPACE$(n)`, `STRING$(n,s$)` | Genera espacios de relleno o repite un carácter. | `STRING$(3,"-")` devuelve "---". |
| `UCASE$(s$)`, `LCASE$(s$)` | Convierte entre mayúsculas y minúsculas en PETSCII. Reglas pendientes para el juego de caracteres. | `LCASE$(N$)` |

### 2.3 Teclado, controles de juego y pantalla

| Función | Resultado | Ejemplo |
|---|---|---|
| **Actual** `KEY()` | Lee y retira una tecla PETSCII pendiente o devuelve cero. | `K=KEY()` |
| `INKEY$()` | Equivale a KEY, pero devuelve una cadena vacía cuando no hay tecla pendiente. | `K$=INKEY$()` |
| `JOY(port)`, `POT(input)` | Estado del joystick o lectura de un control giratorio. Codificación pendiente. | `J%=JOY(2)` |
| `POS(0)`, `RCLR(source)`, `RWINDOW(item)` | Columna del cursor, color o propiedad de la ventana. | `C%=POS(0)` |
| `TAB(n)`, `SPC(n)` | Posicionamiento y espaciado exclusivos de PRINT. | `PRINT TAB(8);"Score"` |
| **Futuro** `TILEAT(row,col)`, `ATTRAT(row,col)` | Código del carácter o atributo de una celda. | `IF TILEAT(5,10)=42 THEN hit` |

### 2.4 Memoria, archivos y diagnóstico

| Función | Resultado | Ejemplo |
|---|---|---|
| `FRE(selector)` | Cantidad de bytes de una categoría de memoria. | `PRINT FRE(0)` |
| `LBOUND(a(),d)`, `UBOUND(a(),d)` | Límites inferior y superior de la dimensión d, numerada desde 1. | `UBOUND(MAP&(),1)` |
| `EOF(channel)` | Indica si se alcanzó el final del archivo de entrada. | `IF EOF(2) THEN done` |
| `ERR$(code)` | Descripción del error. | `PRINT ERR$(ER)` |
| `PEEK(address)`, `USR(x)` | Lee un byte o invoca una rutina en lenguaje de máquina. Política de acceso pendiente. | Sintaxis en revisión. |

Los selectores propuestos para FRE devuelven cantidades en bytes. **0** indica memoria libre, **1** espacio ocupado por escalares, **2** espacio ocupado por arreglos, **3** contenido de cadenas dinámicas y **4** p-code del programa actual. El descriptor de una cadena se contabiliza junto con la variable o el arreglo al que pertenece. Su contenido se cuenta una sola vez con el selector 3. Para devolver cantidades superiores a 32767 se necesita un tipo de mayor rango que INTEGER.

## 3. Definiciones del lenguaje

### 3.1 Código fuente, líneas y etiquetas

El máximo de p-code v2 es 19.712 bytes (19,25 KiB), incluido el encabezado. El código y los datos comparten 21,5 KiB en BASRUN, 22 KiB en C128 y 27 KiB en C64. Al máximo quedan respectivamente 2,25, 2,75 y 7,75 KiB para datos. En BASRUN, las filas guardadas por DIRECTORY también consumen ese espacio. Si faltan datos disponibles, reduce las dimensiones de los arreglos o el tamaño del programa.

#dialect basic2 y #dialect basic7 permiten variables implícitas y nombres con dos caracteres significativos. El destino se elige por separado. Para migrar a CMD-OS, elimina #target y adapta PEEK, POKE y las operaciones de hardware. En cadenas, usa [clear], [red], [up*3], [rvson], [rvsoff], [petscii:163] o [petscii:$A3]. Escribe [[ para un corchete izquierdo literal.

Consulta el [manual actual](basic-es.md).

```basic
10 K=KEY()
20 IF K=0 THEN 10
30 PRINT K
40 END
```

**Propuesta.** Permitir que un mismo archivo combine instrucciones sin numerar, líneas numeradas y etiquetas simbólicas. Una etiqueta termina con dos puntos y puede aparecer sola o delante de una instrucción. El compilador resolverá las referencias hacia adelante y hacia atrás, informará de etiquetas duplicadas o inexistentes e indicará la línea física del archivo aunque no esté numerada. Cada etiqueta pertenece a su programa.

```basic
10 PRINT "Press a key"
teclado: K% = KEY()
IF K% = 0 THEN teclado
GOTO 100
100 END
```

Queda por decidir si los dos puntos también podrán separar instrucciones. Para admitir `teclado: GOTO teclado` basta con permitir una etiqueta delante de la instrucción, sin exigir que se admitan varias instrucciones por línea.

### 3.2 Variables, tipos y literales

**Actual.** Las variables de A a Z son enteros con signo de 16 bits. Las cadenas son literales que se pueden imprimir. Un escalar y un arreglo con la misma letra ocupan espacios independientes.

**Propuesta.** Los nombres comienzan con una letra y pueden continuar con letras, dígitos o guiones bajos. No se distingue entre mayúsculas y minúsculas. El sufijo indica el tipo. Quedan por definir la longitud máxima de los nombres y las reglas para las palabras reservadas.

| Tipo | Sufijo | Espacio propuesto | Rango o representación | Ejemplo |
|---|---|---|---|---|
| BYTE | `&` | 1 byte | 0 a 255 | `CELL&=255` |
| INTEGER | `%` | 2 bytes | −32768 a 32767 | `DX%=-1` |
| SINGLE | `!` | 4 bytes | Coma flotante. Codificación y precisión pendientes. | `T!=0.125` |
| STRING | `$` | Variable | Bytes PETSCII. Longitud máxima pendiente. | `NAME$="Alex"` |

SINGLE es el tipo propuesto para números reales de coma flotante. REAL duplicaría su función. Se propone SINGLE como tipo predeterminado para nombres sin sufijo. Esto cambia el significado de los programas actuales que trabajan con enteros. Queda por decidir si `A` y `A!` representan la misma variable. Los literales decimales utilizan punto. Se está considerando la notación exponencial, por ejemplo `1.5E-3`.

### 3.3 Arreglos

**Actual.** Cada letra dispone de un arreglo independiente de enteros con índices de 0 a 127.
**Propuesta.** Declarar los arreglos de cualquier tipo con DIM. Los índices comienzan en cero e incluyen el límite superior.

```basic
DIM MAP&(79,24)
DIM POINTS%(3)
DIM SPEED!(7)
DIM NAMES$(3)
MAP&(79,24)=42
```

MAP contiene 80 × 25 celdas, por lo que sus datos ocupan 2000 bytes. POINTS y NAMES contienen cuatro elementos cada uno. Se propone comprobar los límites durante la ejecución. Quedan por definir el número máximo de dimensiones, el efecto de repetir DIM y el espacio que ocupan los descriptores de cadenas.

### 3.4 Operadores y expresiones

| Grupo | Actual | Propuestas y dudas |
|---|---|---|
| Aritmética | `+ - * / MOD` | Agregar potencia `^` y división entera `\`. Decidir si `/` siempre devuelve SINGLE. |
| Comparación | `= <> < <= > >=` devuelven 1 o 0 | Decidir si el valor verdadero seguirá siendo 1 o pasará a −1 para trabajar con máscaras de bits. |
| Lógica | Ninguno | `NOT AND OR XOR`. Definir conjuntamente las operaciones sobre bits de enteros y la evaluación de condiciones. |
| Cadenas | Ninguno | Concatenar con `+`. Comparar bytes PETSCII. |
| Agrupación | Paréntesis | Especificar la precedencia, el tratamiento del desbordamiento y la conversión entre tipos antes de implementar. |

La división entera actual trunca hacia cero. Si se separan los operadores como se propone, `7/2` dará 3,5 y `7\2` dará 3. Utiliza paréntesis cuando la precedencia aún no esté definida.

### 3.5 Ejecución y transferencia entre módulos

- Los archivos fuente son de tipo SEQ y tienen extensión .bas. Los ejecutables contienen p-code de CMD-OS en archivos .prg.
- Se propone que EDIT habilite el menú Basic para los archivos .bas. Ctrl+B invoca BASCOMP. Ctrl+E compila primero e invoca BASRUN solo si la compilación termina correctamente.
- BASCOMP y BASRUN son nombres de aplicaciones. RUN y CHAIN son instrucciones del lenguaje descritas en el apartado 1.3.
- Al pasar de un programa a otro compilado por separado, se identifican las variables compartidas por nombre, tipo y condición de escalar o arreglo. El orden de declaración puede variar. Queda por decidir cómo tratar dimensiones incompatibles y archivos inexistentes.
- El cambio de módulo libera el código anterior. El código entrante y los datos conservados deben caber juntos en la memoria. Falta definir qué ocurre si falla la carga, si se elimina el contador de un ciclo activo o si hay un archivo abierto al ejecutar CHAIN.
- Este borrador deja fuera el administrador de RAM auxiliar, la integración con el intercambio de sesiones (swap) y el diseño de un nuevo formato de p-code.

### 3.6 Dispositivos, valores del sistema y alcance

Utiliza rutas entre comillas, por ejemplo `"b:game files/level-1.prg"`. La ruta `b:.` representa la carpeta actual de B. Tanto M: como las imágenes de disco de Commodore montadas tienen un directorio sin subcarpetas. Un mosaico o tile es una celda de texto con la forma de un carácter y sus atributos de visualización. Las coordenadas de pantalla actuales comienzan en 1 y los índices de los arreglos en 0. Hay que decidir qué convención seguirán los comandos de mosaicos.

Se consideran los siguientes valores del sistema. `ST` indica el estado de entrada/salida, `DS` y `DS$` el estado del disco, `ER` y `EL` el código de error y la línea de origen, y `TI` y `TI$` permiten consultar el reloj. Leer el reloj no programa la ejecución de rutinas.

BASIC 7.0 sirve de referencia para el diseño del lenguaje. Esta lista no garantiza compatibilidad total. Quedan fuera del alcance los sprites, los gráficos de mapa de bits, la música en segundo plano, los temporizadores asíncronos y la multitarea. Los comandos del editor en ROM, las instrucciones específicas del hardware y las utilidades de mantenimiento de discos requieren una revisión aparte antes de incorporarlos al lenguaje compilado.

### 3.7 Lista de decisiones para revisar

| ID | Decisión pendiente | Posible simplificación |
|---|---|---|
| R01 | Tipo numérico predeterminado, sufijos y AS | Usar una sola forma de indicar cada tipo. Conservar SINGLE como único tipo de coma flotante. |
| R02 | RUN, CHAIN y CLEAR ALL | Hacer que RUN inicie el otro programa desde cero. Conservar CHAIN para compartir datos. |
| R03 | Selectores de CLEAR | Empezar con ALL, ARRAY, tipos escalares y nombres concretos. Posponer los selectores compuestos. |
| R04 | END y STOP, PRINT y ?, REM y apóstrofo | Tratar las formas equivalentes como sinónimos en el compilador. |
| R05 | DEF FN, FUNCTION, SUB y GOSUB | Decidir qué formas aportan suficiente valor para justificar una sintaxis propia. |
| R06 | KEY, GET, GETKEY e INKEY$ | Elegir una lectura que espere una tecla y otra que consulte el teclado sin esperar. |
| R07 | OPEN y DOPEN, DIRECTORY y CATALOG | Elegir una interfaz basada en rutas y decidir si hace falta acceso directo a los canales. |
| R08 | WAIT, SLEEP y RND | Conservar el uso actual de cuadros de video y números enteros o elegir nombres nuevos para comportamientos incompatibles. |
| R09 | MAP, TILE, SCREEN y WINDOW | Elegir una convención común para las coordenadas antes de definir los formatos de archivo. |
| R10 | PLAY y PLAY FILE | Indicar explícitamente la reproducción de archivos para distinguir el nombre de archivo de una expresión musical. |
| R11 | FRE, rangos enteros y aritmética | Especificar cómo representar cantidades de bytes y direcciones superiores a 32767. |
| R12 | Instrucciones de BASIC y servicios de CMD-OS | Mantener las utilidades del intérprete fuera del lenguaje salvo que los programas necesiten acceso directo. |
