# CMD-OS 1.7.0 · Manual del usuario

## Primer arranque

Usa una copia del disco de sistema. Guarda el original en un lugar seguro para poder hacer otra copia cuando la necesites.

![ver](manual-1.7.0/ver.png)

*VER muestra la versión del sistema y la memoria de video detectada.*

### 1   Commodore 128

Selecciona 80 columnas antes de arrancar. Conecta el monitor a la salida RGBI e inserta el disco del sistema en la unidad 8. Enciende la unidad y luego la computadora. Si aparece BASIC, escribe BOOT y pulsa Enter.

### 2   VICE

En Windows, ejecuta build.cmd en la carpeta del proyecto y elige uno de los tres lanzadores. Todos montan el disco del sistema en la unidad 8 y el de música en la 9.

- **run-vice.cmd** — Sistema sin expansión.

- **run-vice-reu.cmd** — Agrega una REU de 16 MiB.

- **run-vice-georam.cmd** — Agrega 4 MiB de GeoRAM.

> Cuando aparezca A:>, escribe VER y pulsa Enter. Comprueba que diga 1.7.0. Usa siempre BOOT, KERNEL, SHELL y NAVI de la misma versión.

## Tus primeros comandos

El indicador te dice dónde estás. En A:>, la letra A identifica la unidad activa. Escribe solo lo que va después del indicador. Pulsa Enter al final de cada línea.

### Lee el disco del sistema

```text
cls
dir /p
help
```

CLS limpia la pantalla. DIR muestra el contenido del disco. Con /P la lista se detiene para que puedas leer cada página. HELP abre cmd-os.hlp. Prueba HELP EDIT o HELP BASIC PRINT. F6 abre el índice, Tab selecciona un enlace y Enter lo abre. Izquierda vuelve atrás. Ctrl+F busca y Ctrl+G continúa. Pulsa HELP en EDIT, NAVI o COMPOSE y Esc para retomar el trabajo. En NAVI usa F4 para editar un archivo .hlp como texto SEQ.

### Teclas en la línea de comandos

- **F3** — Recupera el comando anterior. Puedes modificarlo antes de pulsar Enter.

- **HELP** — En un .bas, sitúa el cursor sobre PRINT y pulsa HELP para consultar la instrucción. Esc regresa al editor.

- **MEM** — Consulta el uso del banco 0. Pulsa Enter para ver el banco 1 o Esc para terminar.

- **STATUS** — Consulta el código de salida del último comando.

![mem](manual-1.7.0/mem.png)

*MEM   /   Banco 0*

El banco 0 mantiene disponibles el núcleo y el gestor activo. El banco 1 ejecuta tu aplicación. Las direcciones inicial y final delimitan cada zona. BSS contiene variables que comienzan en cero. La memoria libre de un banco no aumenta la capacidad del otro.

> En NAVI, EDIT o COMPOSE, F7 abre el menú. Muévete con las flechas y elige con Enter. Esc cierra el menú. Ctrl+W sale de la aplicación.

## Unidades y nombres de archivo

Una letra seguida de dos puntos identifica una unidad. Cada unidad recuerda su carpeta actual. Puedes consultar otra unidad sin salir de la primera.

- **A:   B:   C:   D:** — Dispositivos IEC 8, 9, 10 y 11, respectivamente.

- **M:** — Memoria expandida opcional. Tiene un único directorio.

### Prueba una línea a la vez

```text
dir .
dir b:.
dir b:*.mus /w
b:
dir /b
a:
```

El punto representa la carpeta actual. Los dos primeros comandos muestran carpetas sin cambiar de unidad. /W usa varias columnas y /B muestra solo los nombres.

### Cómo elegir el nombre

Usa hasta 16 caracteres PETSCII por nombre, incluida la extensión. Prefiere palabras en minúscula unidas con guiones. Encierra entre comillas dobles los nombres con espacios, guiones bajos o caracteres especiales. Deja la unidad fuera de las comillas.

```text
edit b:"my notes.txt"
dir b:part?.txt
```

El asterisco coincide con un grupo de caracteres. El signo de interrogación sustituye un carácter, por lo que part?.txt encuentra part1.txt y part2.txt.

> SEQ es un archivo secuencial, a menudo de texto. PRG identifica un archivo de programa. Su contenido determina qué sistema puede ejecutarlo.

## Carpetas e imágenes de disco

En un dispositivo con carpetas, como un SD2IEC, CD cambia la carpeta de trabajo. Una imagen es un archivo que la unidad puede abrir como disco.

### Recorre una ruta

Supongamos que B: contiene una carpeta music con una imagen demo.d64. Usa los nombres que aparezcan en tu directorio.

```text
cd /d b:/
dir
cd music
cd demo.d64
dir
cd ..
cd ..
```

El primer CD selecciona B: y su raíz. El primer CD .. sale de la imagen. El segundo vuelve a la raíz. En una línea vacía también puedes subir con la flecha izquierda.

- **CD B:music** — Cambia la carpeta en B: y conserva la unidad activa.

- **CD /D B:music** — Cambia la carpeta y selecciona B:.

- **B:/music/demo.mus** — Parte de la raíz. B:music/demo.mus parte de la carpeta actual de B:.

- **DOS B:** — Lee el estado de la unidad. DOS B: I envía el comando de inicialización al canal 15.

> Una ruta puede cambiar la carpeta actual de la unidad. Compruébalo con DIR B:. Las imágenes montadas y M: se manejan sin subcarpetas. Falta confirmar el comportamiento en equipos SD2IEC y Pi1541 reales.

## Copiar, renombrar y borrar

Practica con un disco de trabajo grabable en B:. Usa un archivo pequeño llamado notes.txt en A:. Si aún no lo tienes, sigue primero el ejercicio de EDIT.

### Haz una copia y compruébala

```text
copy a:notes.txt b:
dir b:notes.txt
ren b:notes.txt draft.txt
dir b:draft.txt
```

COPY conserva el original en A:. Si el destino ya existe, elige otro nombre. REN cambia el nombre en la misma unidad. Escribe el nombre nuevo después de un espacio.

### Borra solo la copia de práctica

```text
dir b:draft.txt
del b:draft.txt /p
```

La opción /P pide confirmación antes de borrar cada archivo. Lee la unidad y el nombre antes de responder. ERASE es otro nombre para DEL.

### Trabajo con grupos

```text
dir a:*.txt
copy a:*.txt b:
```

COPY admite archivos PRG, SEQ y USR. Verifica el espacio libre y utiliza DIR con el mismo patrón para saber qué nombres coinciden.

> No puedes deshacer un borrado. Abre la copia de respaldo en el otro disco antes de borrar cualquier original.

## Explorar con NAVI

Escribe NAVI y pulsa Enter. Usa el árbol de la izquierda para las carpetas y la lista de la derecha para los archivos. La fila resaltada indica el elemento actual.

NAVI reemplaza a SHELL en el banco 0. Ctrl+W recupera SHELL. Al terminar un programa, incluso si se reanudó desde otra sesión, vuelve al gestor activo. NAVI muestra una barra multicolor al cargar un CMDP. Al regresar relee el directorio, conserva el índice de selección y quita las marcas.

Si M: está montado y tiene espacio, DIR M: muestra shell.cch y navi.cch a medida que se guardan en caché. DEL permite borrarlos. La siguiente carga desde la unidad del sistema los regenera. Estos archivos aceleran el cambio de gestor. Discard aparece solo cuando hay sesiones guardadas.

Escribe en la lista para buscar por el inicio del nombre. Arriba y abajo recorren las coincidencias. DEL borra un carácter, Tab acepta, Enter abre y Esc restaura la selección. Ctrl+R actualiza el directorio.

Pulsa Ctrl+F o elige F7 → File → Filter. Usa `*` para cualquier cantidad de caracteres y ? para uno, como en `*.bas` o `???.cmd`. Las carpetas siguen visibles. Cambiar el filtro quita las marcas. Ctrl+A marca solo archivos visibles. Vacía el campo o escribe `*` o `*.*` para ver todos los archivos. Esc cancela.

![navi](manual-1.7.0/navi.png)

*F7 abre la barra de menús. File reúne las acciones sobre la selección.*

- **Tab / Right** — Cambia de panel o pasa a la lista de archivos.

- **Up / Down** — Avanza un elemento. Ctrl+U y Ctrl+D cambian de página.

- **Enter / Left** — Abre la selección o sube de nivel. La flecha izquierda también sale de una imagen.

- **F1 / F2** — Cambia de unidad o crea una carpeta si la unidad lo permite.

- **F3 / F4** — Visualiza un archivo SEQ o ábrelo en EDIT.

### Leer sin editar

Selecciona un archivo de texto y pulsa F3. Espacio o Enter avanza. Ctrl+U vuelve a la página anterior y Ctrl+D avanza. Esc cierra el visor.

> Usa Disk para las operaciones de disco y para salir, File para trabajar con archivos y Help para consultar información sobre NAVI.

NAVI muestra Parent dentro de una subcarpeta conocida y Leave image al entrar en una imagen con CD. New folder (F2) aparece cuando NAVI detecta que se admiten carpetas, incluso en una raíz vacía del explorador de SD2IEC o Pi1541. M:, las disqueteras convencionales y las emuladas por la Ultimate usan directorios planos.

### Cambio de imágenes en la 1541 Ultimate II+

Activa **Command Interface** en el cartucho. Conserva `1541u2.drv` en la raíz del sistema. Abre **NAVI → F7 → Disk → 1541U2+** para explorar el almacenamiento desde las 80 columnas. La opción aparece cuando NAVI detecta la firma UCI. Funciona sin REU ni GeoRAM.

1. Pulsa F1 para elegir una unidad emulada encendida. Comprueba la letra de CMD-OS y la dirección IEC. Una unidad vacía puede recibir una imagen. Una unidad apagada queda fuera de la lista.
2. Usa las flechas y Enter para abrir carpetas. Left sube un nivel. Escribe el inicio del nombre para buscar. DEL borra un carácter y Esc limpia la búsqueda.
3. Elige una imagen D64, D71, D81, G64 o G71 compatible con la unidad y el firmware. Pulsa Enter para montarla o F3 para expulsarla. Verifica el destino y pulsa Y para confirmar o N para cancelar.
4. Esc regresa a NAVI. Si cambias el disco del sistema, vuelve a montarlo antes de salir de NAVI o ejecutar un programa que lo necesite. El controlador sigue disponible mientras NAVI esté residente.

Prueba primero con B: si está disponible. Last mount indica los montajes realizados durante esta visita. El explorador admite hasta 512 entradas en un búfer de 26 000 bytes para nombres y atributos. Un aviso indica si la lista está incompleta. Si desaparece la unidad antes de confirmar, NAVI cancela la operación. Queda pendiente la prueba en el cartucho físico.

![Ultimate II+](manual-1.7.0/ultimate.png)

*VICE con respuestas UCI simuladas. B: es la unidad seleccionada.*

## NAVI en la práctica

Para copiar varios archivos, sitúa el cursor sobre el primero. Pulsa Espacio, pasa al siguiente y vuelve a pulsar Espacio. Revisa las marcas antes de elegir una acción.

- **Space** — Marca o desmarca el archivo actual.

- **Ctrl+A / Ctrl+L** — Marca los archivos visibles o quita todas las marcas.

- **F5** — Copia los archivos marcados. Elige el destino y luego comprueba su directorio.

- **F6** — Borra. Confirma con Y solo después de revisar la selección.

- **Ctrl+R** — Actualiza el directorio y quita las marcas.

### Copiar una carpeta completa

Selecciona una carpeta en el árbol y pulsa F5. Elige otra unidad IEC que admita carpetas. Usa un nombre de destino nuevo. No se combinan árboles existentes. Limita las rutas a 63 caracteres.

### ¿Qué ocurre al pulsar Enter?

- **Text / .bas** — EDIT abre el documento o el código fuente BASIC.

- **.mus** — PLAY inicia la reproducción.

- **CMDP / BASIC** — Inicia el comando o ejecuta el programa compilado con BASRUN.

- **Other PRG** — Elige CMDP, BASIC, C64 o C128 según el origen del programa.

> Guarda el trabajo antes de elegir C64 o C128. Ambas opciones salen de CMD-OS.

## Escribir y guardar en EDIT

Escribe EDIT y pulsa Enter. Escribe un mensaje corto. Pulsa F3, escribe notes.txt y pulsa Enter. Espera a que termine la grabación antes de retirar el disco.

### Vuelve a abrir tu nota

Pulsa Ctrl+W para regresar al intérprete. Escribe EDIT notes.txt para volver a abrirla. Comprueba el nombre en la barra de estado. F3 ahora propone ese nombre y esa unidad.

### Cuadros de apertura y guardado

- **F1** — Desde el editor, abre un archivo. Dentro del cuadro, recorre las unidades detectadas.

- **Tab** — Alterna entre el nombre y la lista. Enter con el nombre vacío también muestra la lista.

- **Enter** — Elige un archivo, entra en una carpeta marcada con / o monta una imagen marcada con @.

- **Left / F2** — Sube al nivel anterior o crea una carpeta en una unidad compatible.

- **Esc** — Cancela el cuadro y regresa al trabajo.

### Conservar dos versiones

Usa F7 y File > Save as para elegir otro nombre u otra unidad. File > New vacía el documento tras pedir confirmación. Guarda primero los cambios que quieras conservar.

> EDIT admite texto SEQ de hasta 27,5 KiB. Si omites la extensión, usa .txt. Incluye .bas para los programas BASIC.

## Buscar, reemplazar y deshacer

Prueba en un documento nuevo. Escribe rojo rojo. Ve al inicio con CLR/HOME. Pulsa Ctrl+R, busca rojo y escribe azul como reemplazo.

![edit](manual-1.5.0/edit.png)

*Search reúne los cuatro atajos de búsqueda y edición.*

- **Ctrl+F / Ctrl+R** — Busca texto o reemplaza una coincidencia. Un reemplazo vacío elimina lo encontrado.

- **Ctrl+G** — Repite la última búsqueda o sustitución desde el cursor.

- **Ctrl+Z** — Deshace la última edición. Pruébalo después del segundo reemplazo.

- **F2 / F4** — Ve al principio o al final del documento.

- **F6 / F8** — Ve al principio o al final de la línea.

- **Ctrl+U / Ctrl+D** — Sube o baja una página. Tab inserta cuatro espacios.

> Pulsa F5 y muévete para seleccionar texto. Ctrl+C copia, Ctrl+X corta y Ctrl+V pega. Esc quita la marca. El portapapeles admite 512 bytes de texto.

## Tu primer programa BASIC

Escribe EDIT count.bas. La extensión .bas habilita el menú Basic. Copia estas líneas sin omitir los signos de porcentaje.

```text
DIM I%
FOR I% = 1 TO 3
PRINT I%
NEXT I%
END
```

![basic](manual-1.5.0/basic.png)

*En EDIT, Basic aparece justo antes de Help al editar archivos .bas.*

- **Ctrl+B** — Compile guarda el código y llama a BASCOMP para crear count.prg. Verifica el nombre en la confirmación.

- **Ctrl+E** — Run guarda, compila y ejecuta el nuevo archivo con BASRUN. Verás 1, 2 y 3 en líneas separadas.

- **Esc** — Detiene la ejecución. Al terminar, Enter o Esc vuelve al editor.

> Un error de compilación conserva el PRG anterior. Cierra el aviso para ir a la línea con problemas. Al volver al código se reinician el deshacer, la búsqueda y la selección.

## Del código al programa

El archivo .bas contiene el texto que editas. El .prg guarda instrucciones llamadas p-code que ejecuta BASRUN. Conserva el código fuente para modificar o recompilar el programa.

### Compilar desde el intérprete

```text
bascomp count.bas
basrun count.prg
run count.prg
count
```

Las tres últimas líneas son formas alternativas de ejecutar el programa guardado. La forma corta funciona si no hay un count.bat o count.cmd con prioridad.

### Leer un programa BASIC

- **DIM** — Declara las variables antes de usarlas. Los números comienzan en cero y las cadenas vacías.

- **A   A!   I%   B&   T$** — A y A! son de coma flotante SINGLE. Los demás ejemplos son entero, byte y texto.

- **FOR / NEXT** — Repite un bloque con un contador. EXIT sale del ciclo más interno.

- **SLEEP** — Hace una pausa medida en segundos.

### Prueba los programas incluidos

Abre circuit.bas o sky-arc.bas en EDIT. Pulsa Ctrl+E. En Circuit usa W, A, S y D. En Sky Arc ajusta el lanzamiento con A/D y W/S y dispara con Espacio.

### Migrar BASIC 2.0 y 7.0

Ejecuta `BASIMP` para elegir un PRG tokenizado o escribe `BASIMP B:juego.prg`. Desde un archivo .bas en EDIT, abre F7 → Basic → Import BASIC. Enter identifica BASIC 2.0 en $0801 y BASIC 7.0 en $1C01. Pulsa 2 o 7 para elegir manualmente. F1 cambia la unidad de destino. Enter guarda una copia como juego-0.bas y la abre en EDIT. El importador conserva el PRG y busca un sufijo libre de 0 a 9. Esc cancela.

Revisa los avisos. Los datos binarios posteriores al programa no se importan. Las palabras reconocidas se conservan aunque el compilador todavía no las admita. Revisa los marcadores [token:n] y las llamadas a código máquina antes de ejecutar.

Los archivos .bas se editan directamente en EDIT. Al importar un PRG tokenizado, BASIMP distingue los formatos BASIC 2.0 y 7.0 y escribe `#dialect cbm` y `#target c128`. El destino predeterminado de cbm es C128 autónomo. Ctrl+B genera un PRG autónomo de 40 columnas. Ctrl+E compila y lo inicia desde IEC mediante RUN128, saliendo de CMD-OS. Para ejecutar el programa en BASRUN a 80 columnas, cambia la directiva a `#target cmdos` y adapta los accesos al hardware. El dialecto cmdos solo admite este último destino.

El máximo de p-code v2 es 19.712 bytes (19,25 KiB), incluido el encabezado. El código y los datos comparten 21,5 KiB en BASRUN y 22 KiB en C128 autónomo. Al máximo quedan respectivamente 2,25 y 2,75 KiB para datos. En BASRUN, las filas guardadas por DIRECTORY también consumen ese espacio. Si faltan datos disponibles, reduce las dimensiones de los arreglos o el tamaño del programa.

## Escuchar con PLAY

Con el disco de música en B:, consulta la lista y elige un título. Si hace falta, sustituye canon-in-d por un nombre de tu lista.

```text
dir b:*.mus /p
play b:canon-in-d mono
```

Pulsa Esc para detener la reproducción. Si tienes un segundo chip de sonido SID configurado en D420, prueba el mismo título con esa dirección.

```text
play b:canon-in-d d420
```

### Archivos que van juntos

- **.mus** — El tema principal de SIDPlayer contiene tres voces.

- **.str** — Un archivo asociado añade tres voces para el segundo SID. Usa el mismo nombre base y carpeta.

- **.wds** — Letra o subtítulos asociados. Conserva este archivo junto al tema.

### Durante la reproducción

- **1 - 6** — Silencia una voz por vez. Pulsa el mismo número para recuperarla.

- **F7** — Elige la salida del segundo SID. Usa la dirección de tu equipo o emulador.

- **Esc / STOP** — Finaliza la reproducción y vuelve al intérprete.

> Las barras de colores indican la actividad de las voces. Una dirección estéreo por sí sola no agrega las voces que faltan. Busca el .str asociado. PLAY admite hasta 30,75 KiB por tema.

## Crear música en COMPOSE

Escribe COMPOSE. Cada voz tiene su propia columna. El tiempo avanza hacia abajo. En un compás de 4/4 dividido en 16 filas, cuatro filas forman una negra.

![compose](manual-1.5.0/compose.png)

*Usa los números de fila para medir la distancia entre las notas.*

### Prueba una nota sostenida

Pulsa Z en la primera voz. Ve a la fila situada cuatro lugares debajo de la nota y pulsa Espacio. Deja vacías las celdas intermedias. Vuelve al inicio con F2 y escucha con F5. Esc detiene la reproducción.

- **Z S X D C V G B H N J M** — Introduce notas. Usa < y > para cambiar la octava.

- **Space / DEL** — Espacio corta el sonido. DEL vacía una celda y permite que siga la nota anterior.

- **Ctrl+I / Ctrl+K** — Inserta un espacio bajo el cursor o acorta un espacio de esta voz.

> Pulsa F3 y guarda el ejercicio con un nombre .mus nuevo. Usa F1 para abrir un tema guardado.

## Organizar y revisar un tema

Pulsa F7 y elige Song. Comienza con un solo SID. Agrega el segundo si quieres usar las voces 4 a 6.

### Elige primero la salida

- **SID output** — Elige None para tres voces. Para usar un .str asociado, selecciona la dirección correcta antes de abrir el tema.

- **Waveform** — Selecciona la forma de onda. Escucha las mismas notas para comparar el timbre.

- **Order** — Define la secuencia de reproducción de los patrones.

- **Subtitle** — Agrega texto para seguir la música. Conserva el archivo .wds junto al tema.

### Recorrer la grilla

- **F2 / F4** — Ve al principio o al final del tema.

- **F6 / F8** — Pasa a la primera o la última voz de la fila.

- **Ctrl+U / Ctrl+D** — Retrocede o avanza 16 filas.

- **+ / -** — Aumenta o reduce el tempo en pulsos por minuto.

- **F5   1 - 6** — Escucha y silencia voces para oír una parte aislada. Vuelve a pulsar los números para recuperarlas.

> Solo se editan 512 filas. Una importación más larga de SIDPlayer muestra el comienzo. Conserva el original y guarda las pruebas con otro nombre.

## Memoria expandida y M:

Con al menos 128 KiB de expansión, CMD-OS busca una REU o memoria compatible con GeoRAM, incluida NeoRAM Remix. Sin expansión puedes usar las aplicaciones y guardar en disco.

### Comprobar antes de formatear

```text
ver
dir m:
```

Si aparece un directorio, M: está lista. Si se detectó la expansión pero aún no se inicializó, usa el siguiente comando solo si la memoria no contiene nada que quieras conservar.

```text
format m:
```

El formateo borra el contenido. La opción /F permite volver a formatear un volumen existente. Nunca reformatees para recuperar un archivo perdido.

### Practicar con una copia temporal

```text
copy a:notes.txt m:
m:
dir
edit notes.txt
```

Después de editar, guarda y sal. Usa otro nombre al copiar el resultado al disco para conservar la versión inicial.

```text
copy m:notes.txt a:notes2.txt
dir a:notes2.txt
a:
```

> M: usa bloques de 512 bytes y carece de carpetas. Los archivos y las sesiones guardadas comparten el espacio. Al cortar la corriente puedes perder ambos.

## Suspender y retomar el trabajo

Una sesión guarda el estado de una aplicación en M:. Solo se ejecuta una aplicación a la vez. Mientras usas otro programa, el suspendido queda en pausa.

### Dejar una nota abierta

- **01** — Con M: lista, abre EDIT notes.txt. Guarda el documento en disco y espera a que termine la actividad de la unidad.

- **02** — Pulsa Ctrl+Y o Alt+Tab. Elige el gestor activo (Shell o NAVI) y espera a que se complete la barra de progreso.

- **03** — En el intérprete, prueba DIR. Abre otra vez el menú de sesiones. Busca la entrada que comienza con edit.

- **04** — Muévete con las flechas y pulsa Enter. Comprueba que vuelvan la nota y el cursor. Esc cancela el menú.

### Administrar las sesiones

Cada sesión guardada ocupa un archivo .swp. El nombre empieza por el del programa, por ejemplo compose0. Administra esos archivos desde el menú de sesiones.

Discard elimina una sesión tras pedir confirmación. Para conservar su contenido, recupérala primero y guarda el documento en un disco físico.

> Una sesión puede sobrevivir a un reinicio si se conserva la memoria expandida. Mantén siempre otra copia de los archivos importantes en disco.

## Comandos y programas clásicos

Escribe el nombre de un comando para iniciar un programa. CMD-OS busca primero en la carpeta actual y luego en la ubicación del sistema, normalmente A:/.

### Elegir un comando de forma explícita

```text
run navi
navi
```

Ambas líneas inician la misma aplicación. Sal con Ctrl+W antes de probar la otra forma. Un prefijo de unidad limita la búsqueda sin cambiar la unidad activa.

```text
a:edit b:notes.txt
```

- **.bat** — Archivo de comandos. Se busca primero cuando omites la extensión.

- **.cmd** — Aplicación CMDP. Se busca en segundo lugar.

- **.prg** — Los programas compilados de CMD-OS BASIC se reconocen por su cabecera y se pasan a BASRUN.

### Ejecutar un archivo nativo de Commodore

Si conoces la computadora para la que se escribió el programa original, usa el comando correspondiente con un archivo de un disco IEC. Estos nombres son ejemplos.

```text
run64 b:"my game.prg"
run128 b:demo.prg
```

> Ambos comandos salen de CMD-OS. Guarda primero. Para el modo C64 usa la salida de video de 40 columnas. Arranca otra vez desde el disco del sistema para volver a CMD-OS.

## Automatizar una tarea

Un archivo por lotes es un documento de texto SEQ con extensión .bat. Cada línea se ejecuta como un comando. Comienza con un ejemplo que solo muestre información.

### Crear un informe de disco

En el intérprete escribe EDIT report.bat. Introduce las líneas siguientes, guarda con F3 y sal con Ctrl+W.

```text
@rem CMD-OS
rem Disk report
echo Files
dir %1
pause
ver
```

### Ejecutarlo dos veces

```text
report a:.
report b:.
```

El primer argumento sustituye a %1. Las dos ejecuciones muestran directorios distintos con el mismo archivo. Al llegar a PAUSE, sigue la indicación en pantalla para continuar.

- **REM / ECHO** — Deja un comentario o muestra un mensaje.

- **IF / GOTO** — Evalúa una condición o salta a una etiqueta.

- **CALL / SHIFT** — Llama a otro archivo por lotes o avanza por los argumentos.

> Limita cada línea a 79 caracteres y el anidamiento a tres niveles.

En NAVI pulsa Enter sobre un SEQ .bat para ejecutarlo en SHELL. F3 lo muestra y F4 lo edita. Tras el último lote anidado, pulsa una tecla para volver a NAVI. Se admiten los comandos internos y cinco externos, VER, CHKDSK, PLAY, RUN64 y RUN128. SHELL avisa y continúa si encuentra NAVI o aplicaciones interactivas como EDIT, COMPOSE o programas BASIC. Una ejecución nativa exitosa abandona CMD-OS.

## Problemas y apagado

Comienza con la comprobación más sencilla. Anota el error exacto, la unidad activa y el último comando antes de cambiar nada.

### Si algo falla

- **01   Video** — ¿Pantalla vacía al arrancar? Revisa el modo de 80 columnas, la entrada RGBI y el disco de sistema en la unidad 8.

- **02   DIR** — ¿Falta un archivo? Revisa DIR B:. y la carpeta actual. Sal de la imagen con CD .. para buscar fuera de ella.

- **03   DOS** — Lee el estado con DOS B:. Comprueba el espacio libre, la protección contra escritura y el nombre de destino.

- **04   Basic** — ¿Falta el menú? Guarda el código con extensión .bas. Mantén EDIT, BASIMP, BASCOMP, BASRUN, bas128.lib en la raíz del sistema.

- **05   M:** — Si VER no detecta expansión, usa un disco. FORMAT no puede agregar hardware ausente.

### Reparar solo después del respaldo

CHKDSK B: verifica y repara el disco en B:. CHKDSK M: actúa en la memoria expandida. La reparación modifica el directorio y puede descartar archivos sin cerrar. Cierra las aplicaciones y copia primero los archivos legibles a otro disco.

> Antes de apagar, recupera las sesiones y guarda en disco. Sal de las aplicaciones con Ctrl+W. Escribe EXIT, revisa los avisos de sesiones y espera a que las unidades terminen antes de apagar.
