# CMD-OS 1.0.0

[English README](README.md) · [Lineamientos de trabajo](doc/lineamientos-cmd-os-es.md)

[Manual ilustrado del usuario (PDF)](doc/CMD-OS_1.0.0_Manual_del_usuario.pdf) · [Fuente HTML](doc/CMD-OS_1.0.0_Manual_del_usuario.html) · [English manual (PDF)](doc/CMD-OS_1.0.0_User_Manual.pdf)

Esta es la versión de trabajo en español. Cuando se solicite actualizar este archivo, actualizar también `README.md` en inglés en el mismo cambio.

## 1. Resumen ejecutivo

Command-OS es un entorno de trabajo al estilo DOS para el Commodore 128 en modo nativo. Arranca desde una imagen D71 en la unidad 1571 del dispositivo 8, usa la pantalla VDC de 80 columnas y trabaja con la CPU a 2 MHz. Al iniciar, informa la memoria de video instalada y la expansión detectada, REU o compatible con GeoRAM.

El proyecto reúne un intérprete con archivos por lotes, un editor de texto SEQ, un editor y compilador de BASIC a p-code, el tracker SID COMPOSE y el reproductor PLAY. BASIC, BASRUN, COMPOSE y PLAY se ejecutan en el banco 1. `RUN128` y `RUN64` lanzan programas nativos fuera de CMD-OS. Con una REU o expansión compatible con GeoRAM de 128 KiB o más, `M:` ofrece almacenamiento en Expanded Memory y permite suspender y reanudar aplicaciones del banco 1.

La edición predeterminada está en inglés. Para usar la interfaz en español,
montá `build/cmd-os-es.d71` o iniciá VICE con `-Language es`.

## 2. Ayuda para el usuario final

En VICE, montá `build/cmd-os-es.d71` en la 1571 del dispositivo 8 y usá la pantalla de 80 columnas. El lanzador configura ambas. En el prompt, escribí `HELP` o pulsá **HELP**. La guía tiene siete páginas sobre la consola, archivos, programas y lotes, EDIT, BASIC y BASRUN, COMPOSE y PLAY, y Expanded Memory. Enter avanza y Esc vuelve al intérprete. Conservá la imagen en el dispositivo 8 para que el kernel pueda cargar el intérprete y los comandos del sistema.

| Comando | Uso |
| --- | --- |
| `A:`, `B:`, `C:`, `D:` | Seleccionan los dispositivos IEC 8, 9, 10 y 11. |
| `DIR [unidad:][patrón] [/B] [/W] [/P]` | Lista otra unidad sin cambiar la activa y admite filtros. `/B` muestra nombres, `/W` muestra columnas y `/P` pagina. |
| `RUN [unidad:]nombre [argumentos]` | Ejecuta un programa de la unidad indicada. Si omitís la extensión, busca `.bat`, luego `.cmd` y finalmente `.prg`. La misma búsqueda funciona al omitir `RUN`. |
| `COPY origen [destino]` | Copia PRG, SEQ o USR. Si omitís una unidad, usa la activa. Si el destino es solo una unidad, conserva el nombre. Ejemplo `COPY *.txt M:`. Rechaza destinos existentes. |
| `CHKDSK unidad:` | Revisa y repara un disco IEC o el volumen montado de Expanded Memory. Usá `CHKDSK B:`, `CHKDSK M:` o `CHKDSK .` para la unidad activa. |
| `REN origen destino` | Renombra dentro de la misma unidad. Ejemplo `REN M:*.txt *.bak`. |
| `DEL [unidad:]patrón [/P]` | Borra los archivos que coinciden y muestra el nombre y el resultado de cada uno. `ERASE` es un alias. `/P` confirma cada archivo y `DEL *` o `DEL *.*` pide confirmación general. |
| `FORMAT M: [/F]`, `M:` | Inicializan el disco de memoria expandida y seleccionan el volumen de Expanded Memory montado, respectivamente. `/F` permite reformatearlo. El formateo pide confirmación y borra archivos y sesiones suspendidas. |
| `STATUS`, `MEM`, `VER` | Muestran el último código de salida de un CMDP, el mapa de memoria y la versión del sistema, respectivamente. |
| `CLS` | Limpia la pantalla y vuelve al prompt. |
| **F3** | Recupera el último comando del intérprete para editarlo. |
| `EXIT` | Indica cuándo se puede apagar. Si hay sesiones suspendidas, las lista y pide confirmación. |

Los nombres de CMD-OS admiten hasta 16 caracteres PETSCII con letras, dígitos, guiones y guiones bajos, más un punto opcional para separar la extensión. Escribilos como aparecen en `DIR`. Al ejecutar un PRG se admiten ambas grafías PETSCII de las letras. Los comandos de archivo admiten patrones con `*` y `?`.

### Ejecutar lotes, BASIC y programas nativos

Guardá un lote como archivo SEQ con extensión `.bat` y ejecutalo por nombre o con `RUN tarea.bat argumento`. Admite comandos internos, CMDP y programas BASIC compilados por nombre, además de `ECHO`, `@`, `REM`, `GOTO`, `IF`, `CALL`, `SHIFT`, `PAUSE` y los argumentos `%0` a `%9`. Cada línea admite hasta 79 caracteres y puede haber hasta tres lotes activos.

- `RUN128 A:programa.prg` sale de CMD-OS y ejecuta un PRG nativo en modo C128 con BASIC 7.
- `RUN64 B:programa.prg` sale de CMD-OS, cambia a modo C64 y ejecuta el PRG con BASIC V2 disponible. Usá la salida de video de 40 columnas para ver ese modo.
- `COMPOSE [tema]` abre el tracker del banco 1 con una grilla de 512 filas. `PLAY [unidad:]tema[.mus] [sid]` reproduce archivos SIDPlayer históricos desde el banco 1 con subtítulos sincronizados y una barra por voz. El [manual de COMPOSE y PLAY](doc/compose-play-es.md) explica las teclas y la configuración del SID estéreo.
- `BASIC [fuente.bas]` abre el editor y compilador del banco 1. **Run → Compilar** (**Ctrl+B**) genera un `.prg` de p-code. **Run → Ejecutar** (**Ctrl+R**) lo genera y luego lo ejecuta. Desde el intérprete, usá `BASRUN programa.prg`, `RUN programa.prg` o solo el nombre. Consulta el [manual de BASIC y los juegos de ejemplo](doc/basic-es.md).
- `RUN` reconoce el p-code de CMD-OS BASIC y lo ejecuta con BASRUN sin salir de CMD-OS. Desde `B:`, `A:COMPOSE musica` carga COMPOSE desde `A:` y deja `B:` como unidad activa. Los prefijos también sirven con comandos explícitos como `RUN B:programa.prg`.
- En `RUN128` y `RUN64` podés agregar `BASIC` para forzar BASIC o una dirección decimal para indicar la entrada de código máquina. Escribí entre comillas los nombres nativos con espacios, como en `RUN64 B:"mi juego.prg"`. Si hay sesiones suspendidas, podés cancelar la salida con Esc.

### Editar documentos

`EDIT` abre un documento vacío. `EDIT notas` abre `notas.txt` en la unidad activa. El editor agrega `.txt` a los nombres sin extensión, y conserva las extensiones explícitas. Los documentos siguen siendo archivos SEQ. Si el archivo aún no existe, inicia un documento vacío y propone ese nombre al guardar. El editor admite documentos de hasta 31 KiB en IEC o en `M:`.

- **F1** abre el diálogo de archivo. Elegí una unidad con **F2** y abrí su lista de SEQ con **F1** o con Enter si el nombre está vacío. En el diálogo de guardado también podés cambiar la unidad con **F2**.
- **F3** guarda. **F7** abre los menús Archivo, Edición y Ayuda. **HELP** o **Ayuda → Ayuda** abre el recuadro amarillo. **Ayuda → Acerca de** muestra el nombre del programa y «Hecho por Crazy Retro Boy».
- **F2/F4** llevan al inicio y al fin del documento. **F6/F8** llevan al inicio y al fin de la fila. **Ctrl+U/Ctrl+D** retroceden o avanzan una página. Ambas opciones están en **F7 → Edición**. **Tab** inserta cuatro espacios.
- **F5** marca el inicio de la selección. Mové el cursor y usá **Ctrl+C**, **Ctrl+X** o **Ctrl+V** para copiar, cortar o pegar. El portapapeles admite 512 bytes. **Esc** cancela la selección.

### Usar M: y cambiar de sesión

`M:` asigna bloques de 512 bytes a los archivos y las sesiones. Una REU de 128 KiB ofrece 126,5 KiB útiles y una de 16 MiB ofrece 16.312 KiB útiles. Cada archivo admite hasta 65.535 bytes. `DIR` indica el tamaño de cada archivo y el espacio asignado y libre. Si el volumen todavía usa el formato anterior, inicializalo con `FORMAT M:`.

Si los últimos 16 KiB de `M:` montada están libres, CMD-OS los usa para guardar una copia del intérprete. Al regresar de un programa del banco 0, recarga el intérprete desde la memoria expandida. La caché reduce la capacidad que muestra `DIR` mientras está activa. Si la caché no está disponible, CMD-OS puede recargar desde A:.

Con `M:` montado, pulsá **Alt+Tab** desde EDIT, COMPOSE o la consola para abrir **Cambiar sesión en M:**. En VICE, usá **Ctrl+Y** si el sistema anfitrión captura el atajo. Desde cualquiera de las aplicaciones podés elegir el intérprete u otra sesión suspendida. Cada sesión lleva el nombre del ejecutable y un índice, como `compose0`. Desde la consola podés reanudar una sesión o elegir **Descartar** y confirmar su eliminación. Los cuadros de sesiones muestran las teclas disponibles en el pie. Al guardar o cargar una sesión aparece una barra multicolor de 46 caracteres con el porcentaje debajo. **Esc** vuelve a la pantalla activa. El cambio de sesión requiere que los canales de disco estén cerrados. Si la memoria expandida conserva su contenido al reiniciar, Command-OS anuncia las sesiones compatibles con el idioma y la compilación en uso.

## 3. Estructura interna para desarrolladores

El kernel comienza en `$1400` del **banco 0**. El intérprete es un binario separado, `shell`, que procesa la línea de comandos y pide servicios por la ABI 1. El kernel conserva la unidad activa y el último código de salida. `src/apps/` contiene el intérprete y las aplicaciones. `src/kernel/` contiene el despacho de servicios, la consola, los archivos y las sesiones.

- **Carga de aplicaciones.** Bank 0 presta 17 KiB en `$7400–$B7FF` a un CMDP o al intérprete. El kernel recarga el intérprete desde la unidad 8 después de un CMDP de Bank 0. Bank 1 presta 44 KiB en `$1000–$BFFF`. Cada CMDP reparte su ventana entre código, datos y pila y declara en su cabecera v1 la RAM que necesita y los bytes que se cargan desde el disco.
- **ABI 1.** Los CMDP invocan servicios mediante la puerta en `$0E00` y el buzón en `$0F70`, con un búfer de 128 bytes. El puente conserva el contexto de Bank 1, cambia el mapa de la MMU para atender el servicio y restaura el mapa de la aplicación. El contrato en C está en [`src/kernel/cmdosk-abi.h`](src/kernel/cmdosk-abi.h).
- **Menús.** EDIT muestra los atajos en español e inglés. Las aplicaciones pueden enviar definiciones de hasta 1024 bytes en fragmentos de hasta 128 bytes.
- **Disco.** El kernel ofrece dos canales simultáneos compartidos entre IEC y la memoria expandida. Cada apertura devuelve un identificador para leer, escribir y cerrar. `EDIT` usa esos servicios mediante el buzón y `COPY` usa las mismas rutinas dentro del kernel. `CHKDSK` se ejecuta en el banco 0 y escribe las reparaciones. En IEC, la validación DOS puede descartar archivos mal cerrados. En `M:`, una cadena dañada puede obligar a acortar el archivo a los bloques recuperables.
- **Sesiones.** El kernel guarda el rango declarado por el CMDP de Bank 1 y su contexto en un `.swp`. Verifica la integridad antes de restaurar y libera los bloques tras reanudar.

Durante el desarrollo se mantiene una sola ABI. Recompilá el kernel, el intérprete y los CMDP juntos al cambiar el contrato y actualizá las copias de aplicaciones que hayas guardado en `M:`. El [documento de lineamientos](doc/lineamientos-cmd-os-es.md) detalla el mapa, los campos del buzón y el formato CMDP. La carpeta [`examples/`](examples/) reúne proyectos y material de referencia en código fuente, programas, imágenes de disco y archivos comprimidos.

## 4. Herramientas, configuración y compilación

Los scripts del repositorio se ejecutan en PowerShell sobre Windows. También podés invocar directamente `build.cmd`, `run-vice.cmd` y `run-vice-es.cmd` desde PowerShell. Para compilar y probar se usan estas herramientas.

1. Descargá y extraé **cc65** con sus bibliotecas para Commodore 128. La carpeta `bin` debe contener `cl65.exe`, que coordina la compilación, el ensamblado y el enlace. [Proyecto cc65](https://cc65.github.io/)
2. Descargá y extraé **VICE para Windows**. Su carpeta `bin` debe contener `c1541.exe`, que empaqueta la imagen D71, y `x128.exe`, que emula el Commodore 128. Los ejemplos de ruta siguientes usan la instalación de VICE 3.9. [Descargas oficiales de VICE](https://vice-emu.sourceforge.io/#download)
3. Abrí PowerShell en la raíz del repositorio y ajustá las dos rutas a tu instalación. Los scripts reciben las carpetas `bin` y no requieren agregarlas a `PATH`.

```powershell
$cc65Bin = 'D:\Program Files (x86)\cc65\bin'
$viceBin = 'D:\Program Files (x86)\GTK3VICE-3.9-win64\bin'

.\build.ps1 -Cc65Bin $cc65Bin -ViceBin $viceBin
.\run-vice.ps1 -ViceBin $viceBin
```

`build` reconstruye las dos ediciones de CMD-OS y `build/music.d71`. Usá `-Language en` o `-Language es` para compilar una sola edición. Ambos lanzadores de VICE montan el disco musical en la unidad 9 y habilitan el segundo SID en `$D420`.

Los comandos anteriores usan la edición inglesa. Agregá `-Language es` a ambos
para compilar y ejecutar la edición española. Cada D71 contiene solo los textos
de su idioma.

| Expansión | Inglés | Español |
| --- | --- | --- |
| Ninguna | `run-vice` | `run-vice-es` |
| REU, 16 MiB por defecto | `run-vice-reu` | `run-vice-reu-es` |
| GeoRAM, 4 MiB por defecto | `run-vice-georam` | `run-vice-georam-es` |

Usá `-ReuSize` o `-GeoRamSize` para elegir la capacidad en KiB. El lanzador GeoRAM admite 512, 1024, 2048 y 4096 KiB. Elegí 512, 1024 o 2048 KiB para simular la capacidad de un NeoRAM Remix físico. Al arrancar, un detector temporal prueba primero el DMA de la REU y luego GeoRAM. Si ninguna expansión compatible responde, CMD-OS arranca sin cargar controladores de expansión.

En VICE se probaron los seis lanzadores. Con ambas expansiones se verificaron `FORMAT M:`, la copia de un archivo de ida y vuelta por `M:` y `CHKDSK M:`. Queda pendiente probar NeoRAM Remix en una C128 física.

El build genera `build/cmd-os.d71` y `build/cmd-os-es.d71` con el sector de arranque, `boot`, `kernel` y `shell`. Empaqueta EDIT, BASIC, BASRUN, COMPOSE y PLAY en el banco 1, y las utilidades del intérprete y los lanzadores nativos en el banco 0. Ambos discos incluyen `circuit.bas` y `sky-arc.bas` como archivos SEQ. Los ejemplos musicales van en `build/music.d71` para B:.

El build vuelve a crear las imágenes de destino. Conservá tus archivos de trabajo en otro disco o usá `-Language es -ImageName prueba.d71` para generar una imagen aparte. Los intermedios y mapas de enlace quedan en `build/`. Los lanzadores usan unidades 1571, 80 columnas y 16 KiB de memoria de video.

## 5. Filosofía de Command-OS

Command-OS parte de una idea sencilla. Queremos que el Commodore 128 sea cómodo de usar para trabajar con archivos, escribir texto y probar aplicaciones propias. La consola mantiene las tareas habituales cerca y el kernel resuelve una sola vez las operaciones que varias aplicaciones necesitan, como abrir un archivo o mostrar un menú.

La memoria disponible, las unidades IEC y el VDC forman parte del diseño cotidiano. Una expansión como la REU agrega posibilidades concretas, como retomar un documento sin guardar, y la consola sigue siendo utilizable en un C128 sin esa expansión. Si querés entender una rutina o probar otra forma de resolverla, podés empezar por los ejemplos y seguir el código hasta el servicio que usa.

Este proyecto se desarrolló con asistencia de Codex.
