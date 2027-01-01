# CMD-OS 1.7.0

[README en inglés](README.md) · [Lineamientos en español](AGENTS-es.md)

**CMD-OS 1.7.0** · [Manual ilustrado en inglés (PDF)](doc/CMD-OS_1.7.0_User_Manual.pdf) · [Manual ilustrado del usuario (PDF)](doc/CMD-OS_1.7.0_Manual_del_usuario.pdf)

Markdown · [English](doc/CMD-OS_1.7.0_User_Manual.md) · [Español](doc/CMD-OS_1.7.0_Manual_del_usuario.md)

Versiones anteriores · [1.5.0 English](doc/CMD-OS_1.5.0_User_Manual.pdf) · [1.5.0 Español](doc/CMD-OS_1.5.0_Manual_del_usuario.pdf) · [Manual ilustrado 1.0.0 en inglés (PDF)](doc/CMD-OS_1.0.0_User_Manual.pdf) · [Fuente HTML](doc/CMD-OS_1.0.0_User_Manual.html)

**CMD-OS BASIC · p-code v2** · [Manual en inglés (PDF)](doc/basic.pdf) · [Manual en español (PDF)](doc/basic-es.pdf)

**COMPOSE + PLAY** · [Manual en inglés (PDF)](doc/compose-play.pdf) · [Manual en español (PDF)](doc/compose-play-es.pdf)

[Hoja de ruta en inglés](doc/basic-roadmap.md) · [Hoja de ruta de BASIC](doc/basic-roadmap-es.md)

## 1. Descripción general

CMD-OS convierte la Commodore 128 en un entorno de trabajo al estilo DOS. Funciona en modo nativo a 2 MHz y utiliza las 80 columnas del VDC. Arranca desde una imagen D71 en una 1571 conectada como dispositivo IEC 8. Al iniciar, informa de la memoria de video instalada y de la expansión REU o compatible con GeoRAM que haya detectado.

La versión 1.7.0 incorpora en NAVI un explorador opcional de imágenes para Ultimate II+. Usa **DOS** para comunicarte con la unidad por el canal 15, **CD** para cambiar de carpeta y **NAVI** para explorar archivos. COPY, DEL y REN residen en memoria. Instala BOOT, KERNEL, SHELL y NAVI de la misma imagen. Quedan pendientes las pruebas con SD2IEC y Pi1541 físicos.

El intérprete admite archivos por lotes. En el banco 1 se ejecutan EDIT, el editor para textos SEQ y fuentes BASIC, el compilador BASCOMP, el ejecutor de p-code BASRUN, el editor musical COMPOSE y el reproductor PLAY. RUN128 y RUN64 permiten ejecutar programas nativos fuera de CMD-OS. Con una REU o expansión compatible con GeoRAM de al menos 128 KiB, la unidad `M:` permite almacenar archivos y suspender y reanudar aplicaciones del banco 1. La interfaz y la ayuda están en inglés.

## 2. Guía de uso

En VICE, monta `build/cmd-os.d71` en la 1571 del dispositivo 8 y selecciona la pantalla de 80 columnas. El script de inicio configura ambas cosas. Mantén la imagen montada para que el kernel pueda cargar el intérprete y los comandos del sistema.

Escribe `HELP` o pulsa la tecla **HELP** de la C128. La ayuda abre `cmd-os.hlp`. Usa F6 para elegir una sección y Esc para volver.

| Comando | Función |
|---|---|
| `A:`, `B:`, `C:`, `D:` | Seleccionan los dispositivos IEC 8, 9, 10 y 11, respectivamente. |
| `DIR [unidad:][patrón] [/B] [/W] [/P]` | Lista archivos sin cambiar la unidad activa. Usa `/B` para ver solo nombres, `/W` para ver columnas y `/P` para pausar entre páginas. |
| `RUN [unidad:]nombre [argumentos]` | Ejecuta un programa. Sin extensión busca primero `.bat`, luego `.cmd` y por último `.prg`. También puedes omitir RUN. |
| `COPY origen [destino]` | Copia archivos PRG, SEQ o USR. Si omites la unidad, usa la activa. Si indicas solo la unidad de destino, conserva el nombre. Por ejemplo, `COPY *.txt M:`. Respeta los archivos existentes. |
| `CHKDSK unidad:` | Comprueba y repara un disco IEC o el volumen de memoria expandida montado. Prueba `CHKDSK B:`, `CHKDSK M:` o `CHKDSK .` para la unidad activa. |
| `REN origen destino` | Cambia nombres en la misma unidad, por ejemplo `REN M:*.txt *.bak`. |
| `DEL [unidad:]patrón [/P]` | Borra archivos y muestra el resultado de cada uno. ERASE es equivalente. `/P` pide confirmación por archivo. `DEL *` y `DEL *.*` piden confirmación antes del borrado conjunto. |
| `FORMAT M: [/F]`, `M:` | FORMAT inicializa la memoria expandida. `/F` permite reformatear un volumen montado. Tras confirmar se borran archivos y sesiones suspendidas. `M:` selecciona el volumen montado. |
| `CD [/D] [unidad:][ruta]` | Muestra o cambia la carpeta IEC actual. `/D` también cambia la unidad activa. |
| `DOS [unidad:] [comando]` | Consulta el estado de la unidad IEC o envía un comando DOS por el canal 15. |
| `STATUS`, `MEM`, `VER` | Muestran el último código de salida CMDP o estado DOS, el mapa de memoria y la versión del sistema, respectivamente. MEM empieza por el banco 0. Enter limpia la pantalla y muestra el banco 1. Esc vuelve al intérprete. |
| `CLS` | Limpia la pantalla. |
| **F3** | Recupera el último comando para editarlo. |
| `EXIT` | Indica cuándo puedes apagar la máquina. Si hay sesiones suspendidas, las enumera y pide confirmación. |

### Ayuda y visor SEQ

Prueba `HELP`, `HELP EDIT`, `HELP BASIC WINDOW` o `HELP B:"mi guia.hlp"`. HELP agrega .hlp cuando omites la extensión. Busca un nombre simple en la carpeta actual y luego en la raíz del sistema. La tecla HELP en NAVI, EDIT y COMPOSE abre su guía sin cerrar el trabajo. En NAVI, F3 permite leer un SEQ, Enter abre las guías .hlp y F4 permite editarlas.

Usa las flechas verticales para desplazarte, Ctrl+U/D para cambiar de página, F2/F4 para ir al inicio o al final y Ctrl+L para ir a una fila. Ctrl+F busca y Ctrl+G continúa. F7 abre el menú. En las guías, Tab selecciona enlaces, Enter los abre e Izquierda vuelve. Esc o Ctrl+W cierra el visor. Consulta `HELP VIEWER` para crear guías con EDIT.

Mantén `viewer.ovl`, `help.cmd` y los archivos `.hlp` en la raíz del sistema. El visor se carga temporalmente en el banco 0. Funciona sin expansión y puede guardar `viewer.cch` en M:.

### NAVI, el administrador de archivos

Escribe `navi` o `navi .` para abrir la carpeta actual, o `navi B:.` para abrir la de B:. Mantén NAVI y sus aplicaciones asociadas en la raíz del sistema. El panel izquierdo muestra la rama actual y sus subcarpetas. El derecho muestra los archivos y su tamaño en bloques de disco o en bytes en M:.

Tab o Derecha cambia de panel. Arriba y Abajo mueven la selección. Ctrl+U y Ctrl+D cambian de página. Enter abre e Izquierda sube un nivel. F7 abre los menús Disk, File y Help. Usa Izquierda y Derecha para cambiar de menú y Esc para cerrarlo. Disk → Exit cierra NAVI. Ctrl+W sale de NAVI, EDIT y COMPOSE.

NAVI ocupa el lugar de SHELL en el banco 0. Ctrl+W restaura SHELL. Al terminar un programa, incluso una sesión reanudada, vuelves al administrador activo. NAVI muestra una barra multicolor al cargar un CMDP. Al regresar, relee el directorio, conserva la posición y quita las marcas.

Si M: está montada y tiene espacio, `DIR M:` muestra `shell.cch` y `navi.cch` a medida que se guardan en caché para acelerar el cambio de administrador. Puedes borrarlos con DEL. Se regeneran en la siguiente carga desde la unidad del sistema. Discard aparece solo cuando hay sesiones guardadas.

Escribe el inicio de un nombre en la lista para buscarlo. Arriba y Abajo recorren las coincidencias. DEL borra un carácter, Tab acepta, Enter abre y Esc restaura la selección. Ctrl+R actualiza el directorio.

Pulsa Ctrl+F o elige F7 → File → Filter. Usa `*` para cualquier cantidad de caracteres y `?` para uno, como en `*.bas` o `???.cmd`. Las carpetas siguen visibles. Cambiar el filtro quita las marcas. Ctrl+A marca solo los archivos visibles. Vacía el campo o escribe `*` o `*.*` para mostrar todo. Esc cancela.

| Tecla | Acción |
|---|---|
| F1 | Recorre las unidades detectadas. Cada una conserva su carpeta actual. |
| F2 | Crea una carpeta si el dispositivo admite MD. |
| F3 | Visualiza un SEQ. Ctrl+U retrocede una página incluso al final. Ctrl+D, Espacio o Enter avanzan. Esc cierra el visor. |
| F4 | Abre el SEQ seleccionado en EDIT. File → Exit vuelve a NAVI. |
| Espacio | Marca o desmarca el archivo con un asterisco. La línea inferior muestra el total marcado. |
| Ctrl+A / Ctrl+L | Marca los archivos visibles o quita todas las marcas. |
| F5 | Copia los archivos marcados o el actual. En el panel de carpetas copia la carpeta y su contenido. F1 cambia la unidad de destino. |
| F6 | Borra los archivos marcados tras confirmar una vez con Y. Sin marcas borra el actual. Solo elimina carpetas vacías. |
| F7 | Abre Disk para unidades, carpetas y salida, File para archivos y navegación, o Help para atajos y About. |
| Ctrl+W | Sale de NAVI. |

NAVI muestra Parent en una subcarpeta conocida y Leave image en una imagen montada con CD. New folder (F2) aparece al detectar soporte de carpetas, incluso en la raíz vacía del explorador SD2IEC o Pi1541. M:, las disqueteras convencionales y las emuladas por Ultimate tienen un directorio plano.

**Copiar un grupo.** Marca los archivos con Espacio, pulsa F5, elige otra unidad con F1 y pulsa Enter. NAVI conserva los nombres y usa la carpeta actual del destino. Para copiar un archivo con otro nombre en la misma unidad, quita antes todas las marcas. Actualizar o recargar el directorio también las quita.

**Copiar una carpeta.** Pasa al panel de carpetas con Tab, selecciona una y pulsa F5. Elige otra unidad IEC que admita directorios. NAVI crea una carpeta del mismo nombre y copia los PRG, SEQ y USR, las subcarpetas y las carpetas vacías. M: y las imágenes montadas pueden recibir archivos individuales o grupos de archivos. El árbol debe respetar el límite de 63 caracteres por ruta en ambas unidades.

Esc cancela antes de confirmar o detiene el proceso entre elementos. Un conflicto o error interrumpe la operación. NAVI conserva los archivos existentes y evita fusionar carpetas. Las copias y los borrados ya realizados se mantienen. Consulta el resultado en la línea inferior.

Enter abre los `.mus` PRG o SEQ en PLAY y los fuentes `.bas` y textos SEQ en EDIT. BASRUN ejecuta los programas BASIC compilados. NAVI reconoce CMDP y CMD-OS BASIC por la cabecera incluso sin extensión. Para otros PRG, elige **CMDP**, **BASIC** (BASRUN), **C64** (RUN64) o **C128** (RUN128) con las flechas y Enter. Esc cancela. Elegir un formato deja intacto el archivo. Los programas CMD-OS vuelven a NAVI incluso sin expansión. Los nativos requieren una unidad IEC y salen de CMD-OS.

La navegación es común a todo CMD-OS. Pulsa **Izquierda** en una línea de comandos vacía o escribe `CD ..` para subir un nivel o salir de una imagen. En IEC, Enter sobre una entrada IMG de NAVI o una entrada `@` de Open o Save solicita el montaje mediante CD. Los filtros mantienen visibles las carpetas y las imágenes montables. Tras entrar en una imagen reconocida, como D64, D71 o D81, DIR, NAVI y los diálogos muestran un directorio plano. Izquierda solicita volver a la carpeta superior. `B:.` se refiere al disco montado mientras siga seleccionado. El sistema se guía por el último CD exitoso y desconoce los cambios externos.

NAVI admite hasta 1.024 entradas y muestra los últimos siete niveles visitados en la rama actual. Lee las carpetas a pedido. Al cambiar de unidad se borra el recorrido visible. El dispositivo debe admitir CD, MD y RD para gestionar directorios.

### Unidad del sistema y búsqueda de comandos

La raíz predeterminada es `A:/` (IEC 8). Arranca con el disco del sistema montado o su raíz seleccionada. Para compilar para otra unidad usa `build.cmd -SystemDrive B` con una letra de A a D. La C128 debe poder leer el sector de arranque. La unidad elegida suministra BOOT, el kernel, el intérprete y las utilidades.

Si omites la unidad y la ruta, SHELL busca el comando externo en la carpeta actual y luego en la raíz del sistema. En cada lugar prueba `.bat`, `.cmd` y `.prg` en ese orden. Una unidad o ruta explícita limita la búsqueda. Desde B:, `hello` permite buscar también en la raíz del sistema y `B:hello` exige la copia local. B: sigue activa. CALL busca el lote en la ubicación indicada o actual. Tras navegar en la unidad del sistema, la búsqueda en la raíz requiere soporte nativo para `0//:filename`.

### SD2IEC y Pi1541

Mantén la imagen del sistema en A: y usa B: (IEC 9) para estos ejemplos. En Pi1541, utiliza el modo explorador para navegar por carpetas. Dentro de una imagen montada, la unidad emulada determina los comandos disponibles.

```text
DOS B:
CD B:/music
DIR B:*.mus
CD B:/
PLAY B:/music/enola-gay.mus
PLAY B:"/music/my song.mus" D420
COPY B:docs/notes.txt M:
EDIT B:"/my docs/notes.txt"
```

`CD` muestra la ruta actual y `CD B:` la de B:. `CD B:"my docs"` cambia la carpeta de B: sin activar esa unidad. `CD /D B:/music` cambia ambas. Usa `CD ..` o `CD..` para subir, `CD /` para ir a la raíz y `CD disk.d64` para montar una imagen. Separa los componentes con / o PETSCII $5C. Encierra entre comillas dobles las rutas con espacios o guiones bajos. Si falla un paso, la unidad queda en la última carpeta que pudo abrir.

Al arrancar, CMD-OS supone que cada dispositivo está en la raíz. Registra los cambios que pasan por el kernel, incluidos NAVI y los diálogos de archivos. Los cambios hechos directamente en el dispositivo quedan fuera del registro. Un signo de interrogación indica una ruta abreviada al alcanzar los 63 caracteres.

`DOS` usa por defecto el dispositivo IEC activo. Muestra la respuesta y asigna el código numérico a `STATUS`. Para conservar espacios, encierra el comando completo entre comillas, como en `DOS B: "CD:my docs"`. La unidad interpreta el comando. Consulta los [comandos de SD2IEC](https://github.com/rkrajnc/sd2iec/blob/master/README) y los [comandos IEC de Pi1541](https://github.com/pi1541/Pi1541/blob/master/docs/IEC%20Commands.md).

Cada unidad IEC mantiene su carpeta actual. El punto representa esa carpeta en la unidad indicada o, por defecto, en la activa. `DIR B:.`, `COPY notes.txt B:.` y `NAVI B:.` conservan la unidad activa y la carpeta de B:. El prefijo `.:` selecciona la unidad activa.

Solo el prefijo de unidad lleva dos puntos. Separa carpetas y nombre con /. CMD-OS selecciona la carpeta mediante CD antes de acceder al archivo. La carpeta queda seleccionada al salir de la aplicación. Usa `docs/file` como ruta relativa, `/docs/file` desde la raíz y una barra final para listar una carpeta, como en `DIR B:docs/`. Los diálogos admiten 38 caracteres incluida la ruta y el intérprete 79 por línea. Los comodines se aplican al último componente. Al volver a un lote activo o documento suspendido, mantén seleccionada su carpeta.

`M:` tiene un directorio único para archivos y sesiones. Usa `M:archivo` o `DIR M:.`. M: carece de subcarpetas y montaje de imágenes. REN cambia el nombre dentro de la carpeta de origen. Con COPY solo puedes indicar otra carpeta de destino en un dispositivo distinto. Para copiar entre carpetas de la misma unidad, usa M: u otra unidad como paso intermedio.

Los nombres admiten hasta 16 caracteres PETSCII imprimibles, incluidos espacios, guiones bajos y caracteres gráficos extendidos. En la consola encierra los nombres especiales entre comillas dobles y deja la unidad fuera, por ejemplo `COPY B:"my_file.txt" M:"my file.txt"`. Las letras, dígitos, guiones medios, puntos y patrones con comodines pueden escribirse sin comillas. En los diálogos escribe el nombre literal que muestra DIR. Las comillas de la consola no se almacenan. Se excluyen los caracteres de control y los delimitadores DOS de IEC (comillas dobles, dos puntos, coma e igual). Se reservan `*` y `?` para búsquedas. Al ejecutar PRG también se reconocen las variantes PETSCII con y sin Shift.

### Cambio de imágenes en 1541 Ultimate II+

Activa **Command Interface** en el cartucho y conserva `1541u2.drv` en la raíz del sistema. Abre **NAVI → F7 → Disk → 1541U2+** para explorar el almacenamiento en 80 columnas. La opción aparece cuando NAVI detecta la firma UCI. Funciona sin REU ni GeoRAM.

1. Pulsa F1 para elegir una unidad emulada encendida. Comprueba la letra y la dirección IEC. Puedes montar una imagen en una unidad vacía que esté encendida.
2. Abre carpetas con las flechas y Enter. Izquierda sube un nivel. Escribe el inicio del nombre para buscar, DEL para acortar la búsqueda y Esc para borrarla.
3. Elige una imagen D64, D71, D81, G64 o G71 compatible con tu unidad y firmware. Enter monta y F3 expulsa. Verifica el destino y pulsa Y para confirmar o N para cancelar.
4. Esc vuelve a NAVI. Si cambiaste el disco del sistema, restáuralo antes de salir de NAVI o ejecutar un programa que lo necesite. El controlador permanece disponible mientras NAVI esté residente.

Prueba primero con B: si está disponible. Last mount muestra las operaciones de la visita actual. El explorador admite 512 entradas en un búfer de 26.000 bytes para nombres y atributos. Un aviso indica si la lista está incompleta. Si cambia la unidad antes de confirmar, NAVI cancela la operación. Quedan pendientes las pruebas con el cartucho físico.

### Ejecución de lotes, BASIC y programas nativos

CMD-OS BASIC admite variables con tipos, arreglos multidimensionales, etiquetas en líneas independientes y ciclos estructurados. Usa `EXIT` para salir del ciclo más interno. Consulta la referencia [en español](doc/basic-es.md) o [en inglés](doc/basic.md) para conocer el p-code v2 y la migración.

Guarda un lote como SEQ con extensión `.bat`. Ejecútalo por su nombre o con `RUN task.bat argument`. Admite comandos internos, `ECHO`, `@`, `REM`, `GOTO`, `IF`, `CALL`, `SHIFT`, `PAUSE` y argumentos de `%0` a `%9`. Cada línea admite 79 caracteres y puede haber hasta tres lotes activos.

En NAVI, Enter sobre un SEQ .bat lo ejecuta en SHELL. F3 permite verlo y F4 editarlo. Al terminar el último lote anidado pulsa una tecla para volver a NAVI. Los comandos externos admitidos en lotes son VER, CHKDSK, PLAY, RUN64 y RUN128. SHELL avisa y omite NAVI y las aplicaciones interactivas, incluidos EDIT, COMPOSE y los programas BASIC. Al iniciar un programa nativo se sale de CMD-OS.

- `RUN128 A:program.prg` sale de CMD-OS e inicia un PRG nativo en modo C128 con BASIC 7.
- `RUN64 B:program.prg` sale de CMD-OS, cambia al modo C64 e inicia el PRG con BASIC V2 disponible. Usa la salida de 40 columnas.
- `COMPOSE [tema]` abre el editor musical de 512 filas con tres voces iniciales. Para abrir un tema estéreo con F1, elige antes la dirección del segundo SID en **F7 → Song → SID output**. `PLAY [unidad:]tema[.mus] [sid]` reproduce archivos históricos SIDPlayer con subtítulos sincronizados y una barra por voz. Pulsa 1–6 para silenciar o reactivar voces y F7 para seleccionar el segundo SID durante la reproducción. Consulta el [manual de COMPOSE y PLAY](doc/compose-play-es.md).
- **Migración de Commodore BASIC.** Abre los .bas directamente en EDIT. Al importar un PRG tokenizado, BASIMP distingue los formatos BASIC 2.0 y 7.0 y escribe `#dialect cbm` y `#target c128`. El destino predeterminado de cbm es la C128 autónoma. Ctrl+B genera un PRG de 40 columnas. Ctrl+E compila y lo inicia desde IEC mediante RUN128, saliendo de CMD-OS. Para usar BASRUN en 80 columnas, cambia a `#target cmdos` y adapta el código que dependa del hardware. Este es el único destino del dialecto cmdos.
- El límite de p-code v2 es de 19.712 bytes (19,25 KiB), incluida la cabecera. Código y datos comparten 21,5 KiB en BASRUN y 22 KiB en C128 autónoma. Con un programa de tamaño máximo quedan 2,25 y 2,75 KiB para datos, respectivamente. En BASRUN las filas almacenadas por DIRECTORY también ocupan ese espacio. Si falta memoria, reduce las dimensiones de los arreglos o el tamaño del programa.
- Para el destino CMD-OS, `EDIT circuit.bas` habilita **Basic → Compile** (Ctrl+B) y **Basic → Run** (Ctrl+E). Ambas opciones guardan los cambios e invocan BASCOMP. Run inicia BASRUN solo si la compilación termina correctamente. Después EDIT reabre el fuente. Desde el intérprete usa `BASCOMP circuit.bas` y `BASRUN circuit.prg`. Recompila los PRG anteriores para p-code v2. En el dialecto cmdos declara variables con DIM y reemplaza WAIT por SLEEP en segundos. Consulta el [manual de BASIC](doc/basic-es.md).
- `RUN` reconoce el p-code de CMD-OS BASIC y lo ejecuta con BASRUN dentro del sistema. Desde `B:`, `A:COMPOSE song` inicia COMPOSE desde `A:` y mantiene `B:` activa. También puedes escribir `RUN B:program.prg`.
- `RUN128` y `RUN64` aceptan `BASIC` para forzar BASIC o una dirección decimal de entrada a código máquina. Usa comillas si el nombre contiene espacios, como en `RUN64 B:"my game.prg"`. Si hay sesiones suspendidas, Esc cancela la salida.

### Edición de documentos

`EDIT` abre un documento vacío. `EDIT notes` abre `notes.txt` en la unidad activa. EDIT agrega `.txt` cuando omites la extensión y conserva cualquier extensión explícita. Si el archivo no existe, abre un documento vacío y sugiere ese nombre al guardar. Admite documentos SEQ de hasta 27,5 KiB en IEC o `M:`.

- **F1** abre el diálogo de archivos. En Open y Save, **F1** cambia de unidad y **Tab** alterna entre nombre y lista. **F2** crea carpetas en unidades compatibles. Enter con el nombre vacío abre la lista. Selecciona una `/carpeta` y pulsa **Enter** para entrar. **Izquierda** sube un nivel o sale de la imagen. **Tab** permite escribir otro nombre en la carpeta seleccionada. **Esc** cancela.
- **F3** guarda y **F7** abre los menús. **HELP** o **Help → Help** abre edit.hlp o basic.hlp según el documento. En un .bas sitúa el cursor sobre una palabra como PRINT para consultar su referencia. **Help → About** muestra el nombre del programa y el crédito «Made by Crazy Retro Boy».
- **F2/F4** van al inicio o al final del documento. **F6/F8** hacen lo mismo en la línea de pantalla. **Ctrl+U/Ctrl+D** retroceden o avanzan una página y también están en **F7 → Edit**. **Tab** inserta cuatro espacios.
- **Ctrl+F** busca y selecciona la siguiente coincidencia exacta desde el cursor. **Ctrl+R** reemplaza una coincidencia. Cada campo admite 40 caracteres. Deja vacío el reemplazo para borrar la coincidencia. **Esc** cancela.
- **Ctrl+G** continúa la última búsqueda o sustitución desde el cursor, una coincidencia por vez. La búsqueda distingue mayúsculas y minúsculas y se detiene al final. Pulsa **F2** y luego **Ctrl+G** para volver a buscar desde el principio.
- **Ctrl+Z** deshace la última edición, incluida una sustitución, corte, pegado, borrado, tabulación o carácter escrito. Mover el cursor y copiar conservan la posibilidad de deshacer. New y Open la reinician. Los cuatro comandos están en **F7 → Search**.
- **F5** marca el inicio de la selección. Mueve el cursor y usa **Ctrl+C**, **Ctrl+X** o **Ctrl+V** para copiar, cortar o pegar. El portapapeles admite 512 bytes. **Esc** cancela la selección.

### Uso de M: y cambio de sesión

`M:` asigna bloques de 512 bytes a archivos y sesiones. Una REU de 128 KiB ofrece 126,5 KiB útiles y una de 16 MiB ofrece 16.312 KiB. Cada archivo admite hasta 65.535 bytes. DIR muestra los tamaños y el espacio asignado y libre. Para inicializar un volumen de formato anterior usa `FORMAT M:` después de respaldar los archivos.

El kernel y el administrador activo permanecen en el banco 0 mientras las aplicaciones se ejecutan en el banco 1. COPY, DEL y REN comparten una lista de hasta 255 nombres en la RAM bajo la ROM del KERNAL (`$E000–$F0EE`). MEM distingue esta área temporal del portapapeles y la RAM auxiliar sin usar. Volver al intérprete no requiere recargarlo desde el disco.

Con `M:` montada, pulsa **Alt+Tab** desde EDIT, COMPOSE o el intérprete para abrir **Switch session**. En VICE usa **Ctrl+Y** si el sistema anfitrión captura Alt+Tab. Desde la aplicación puedes volver al administrador activo (**Shell** o **NAVI**) o elegir otra sesión suspendida. Cada sesión lleva el nombre del ejecutable y un índice, como `compose0`. Desde el intérprete puedes reanudarla o elegir **Discard** y confirmar su eliminación.

El pie de los diálogos muestra las teclas disponibles. Al guardar o restaurar una sesión en REU o GeoRAM, una barra de 46 caracteres usa los colores del arranque. El porcentaje inferior indica las páginas transferidas y queda en blanco si se desconoce el total. **Esc** vuelve a la pantalla activa. Cierra los canales de disco antes de cambiar de sesión. Si la expansión conserva su contenido tras reiniciar, CMD-OS anuncia las sesiones compatibles con la compilación y el idioma actuales.

## 3. Arquitectura para desarrolladores

El kernel comienza en `$1400` del **banco 0**. El binario independiente `shell` comparte con él rutinas de cc65 sin estado. Instala siempre `boot`, `kernel`, `shell` y `navi` de la misma compilación. El arranque comprueba sus identificadores. SHELL interpreta comandos y solicita servicios mediante la ABI 1. El kernel conserva la unidad activa y el último código de salida. En `src/apps/` están el intérprete y las aplicaciones. En `src/kernel/` están el despachador de servicios, la consola, los servicios de archivos y el gestor de sesiones.

- **Carga de aplicaciones.** El banco 0 reserva al administrador activo 16,75 KiB después del BSS del kernel. El banco 1 ofrece 44 KiB en `$1000–$BFFF`. Cada CMDP distribuye su espacio entre código, datos y pila. Su cabecera v1 declara la RAM total necesaria y el tamaño del contenido en disco.
- **ABI 1.** Los CMDP solicitan servicios mediante una puerta de entrada en `$0E00` y un buzón en `$0F70` con un búfer de 128 bytes. La puerta guarda el contexto del banco 1, cambia el mapa de la MMU para atender la llamada y restaura el mapa de la aplicación. Consulta la [interfaz en C](src/kernel/cmdosk-abi.h).
- **Menús.** El menú Edit agrupa la navegación por línea y documento, el cambio de página, la selección y el portapapeles y el borrado. Las aplicaciones pueden enviar definiciones de hasta 1.024 bytes en fragmentos de hasta 128 bytes.
- **Entrada y salida.** El kernel ofrece dos canales simultáneos compartidos por IEC y memoria expandida. Al abrir se obtiene un identificador para leer, escribir y cerrar. EDIT usa el buzón y COPY usa los mismos servicios dentro del kernel. CHKDSK se ejecuta en el banco 1 y escribe las reparaciones. En IEC la validación DOS puede descartar archivos mal cerrados. En M: una cadena dañada puede obligar a reducir el archivo a los bloques recuperables.
- **Sesiones.** El kernel guarda el intervalo del banco 1 declarado por el CMDP y su contexto de ejecución en un archivo `.swp`. Verifica la copia antes de restaurarla y libera sus bloques al reanudar.

El proyecto mantiene una sola ABI. Cuando cambie el contrato, recompila juntos el kernel, SHELL y los CMDP y actualiza las copias de aplicaciones en M:. Los [lineamientos](AGENTS-es.md) describen el mapa de memoria, los campos del buzón y el formato CMDP. El [directorio de ejemplos](examples/) contiene fuentes, programas, imágenes de disco y archivos comprimidos.

## 4. Compilación y ejecución

Los scripts se ejecutan en PowerShell para Windows. También puedes invocar directamente `build.cmd` y `run-vice.cmd` desde PowerShell.

1. Instala [cc65](https://cc65.github.io/) con las bibliotecas para Commodore 128. Su directorio `bin` debe contener `cl65.exe`.
2. Instala [VICE para Windows](https://vice-emu.sourceforge.io/#download). Su directorio `bin` debe incluir `c1541.exe` para crear la D71 y `x128.exe` para emular la C128. El ejemplo usa VICE 3.9.
3. Abre PowerShell en la raíz del repositorio y ajusta las rutas a tu instalación. Los scripts aceptan directamente los directorios `bin`.

```powershell
$cc65Bin = 'D:\Program Files (x86)\cc65\bin'
$viceBin = 'D:\Program Files (x86)\GTK3VICE-3.9-win64\bin'

.\build.ps1 -Cc65Bin $cc65Bin -ViceBin $viceBin
.\run-vice.ps1 -ViceBin $viceBin
```

`build` genera el disco del sistema en inglés y el disco de música. Los tres scripts montan el disco de música en el dispositivo 9 y habilitan un segundo SID en `$D420`.

| Expansión | Script |
|---|---|
| Ninguna | `run-vice` |
| REU de 16 MiB | `run-vice-reu` |
| GeoRAM de 4 MiB | `run-vice-georam` |

Usa `-ReuSize` o `-GeoRamSize` para elegir la capacidad en KiB. GeoRAM admite 512, 1024, 2048 y 4096 KiB. Para simular una NeoRAM Remix física elige 512, 1024 o 2048 KiB. Al arrancar se prueba primero la transferencia DMA de la REU y luego GeoRAM. Si ningún cartucho compatible responde, el sistema omite ambos controladores.

Con ambas expansiones se verificaron `FORMAT M:`, la copia hacia y desde `M:` y `CHKDSK M:`. Sigue pendiente probar NeoRAM Remix en una C128 física.

La compilación crea `build/cmd-os.d71` con el sector de arranque, `boot`, `kernel`, `shell` y `navi`. Mantén `1541u2.drv`, `ver.cmd`, `mem.cmd` y `help.cmd` en la raíz del sistema. COPY, DEL, ERASE, REN y RENAME son residentes. Todos los CMDP se ejecutan en el banco 1, incluidas las utilidades del intérprete y los lanzadores nativos. El disco del sistema contiene `circuit.bas` y `sky-arc.bas` como SEQ. Los ejemplos musicales van en `build/music.d71` en B:.

**La compilación vuelve a crear las imágenes de destino.** Guarda tus archivos de trabajo en otro disco o usa `-ImageName test.d71` para generar una imagen del sistema separada. Los archivos intermedios y el mapa del enlazador quedan en `build/`. Los scripts configuran unidades 1571, 80 columnas y 16 KiB de RAM del VDC.

## 5. Filosofía del proyecto

Command-OS busca que trabajar con archivos, escribir y probar aplicaciones propias resulte cómodo en la Commodore 128. El intérprete pone a mano las tareas frecuentes y el kernel ofrece operaciones comunes como abrir un archivo o mostrar un menú.

La RAM disponible, las unidades IEC y el VDC orientan el diseño. Una REU permite retomar un documento sin guardar. El intérprete también funciona en una C128 sin expansión. Para entender una rutina o probar otra idea, empieza por los ejemplos y sigue las llamadas a los servicios que utilizan.

Este proyecto se desarrolló con la asistencia de Codex.
