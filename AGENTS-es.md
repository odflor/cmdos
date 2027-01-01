# Lineamientos de CMD-OS 1.7.0

[README del proyecto](readme-es.md) · [English](AGENTS.md)

Estas instrucciones se aplican a todo el repositorio. Oscar Flor es el propietario del proyecto y aprueba las decisiones arquitectónicas.

- Consultar estos lineamientos antes de modificar la arquitectura. Si hay contradicciones, consultar a Oscar antes de cambiar una decisión vigente.
- Analizar el código y respetar el alcance solicitado. Conservar los cambios existentes ajenos a la tarea.
- Compilar y probar los cambios de código. Informar qué se modificó, qué pruebas se ejecutaron, sus resultados y qué quedó sin verificar.
- No publicar credenciales ni información confidencial.

Redactar primero los cambios en español en `AGENTS-es.md` y traducirlos al inglés en `AGENTS.md` en la misma revisión. Codex carga automáticamente la edición inglesa. Si hay diferencias, consultar el original español y corregir la traducción. Las decisiones vigentes tienen prioridad sobre los antecedentes históricos.

## Criterios arquitectónicos vigentes

- CMD-OS utiliza el 8502 de la Commodore 128 en modo nativo y se compila con cc65. Durante el funcionamiento normal se utiliza permanentemente el KERNAL original y se aprovecha la RAM bajo las ROM.
- El kernel y el gestor activo residen en el banco 0. Las aplicaciones CMDP se ejecutan exclusivamente en el banco 1 y enlazan estáticamente la TUI de alto nivel. No se relocalizan ejecutables ni se presta a las aplicaciones la memoria convencional libre del banco 0.
- Solo se ejecuta una aplicación a la vez. Las sesiones se suspenden y recuperan. Quedan fuera del alcance la multitarea, la reproducción musical en segundo plano y los temporizadores.
- El portapapeles global admite exclusivamente texto. Para otros datos se usan archivos temporales en IEC o M:.
- No se mantienen capas de retrocompatibilidad entre versiones del sistema.
- Queda pendiente definir el uso de RAM auxiliar del banco 1 por CMDP y CMD-OS BASIC. Hasta que Oscar Flor apruebe el modelo, no implementar un administrador de memoria auxiliar ni integrar esa memoria con el swap.

### Publicación en GitHub

Usar siempre Oscar Flor <oflor@yahoo.com> como autor y committer de los cambios de CMD-OS. El script subir-cambios establece ambas identidades al crear el commit en cualquier máquina.

## Idioma de CMD-OS

Desde la revisión 1.5.0, CMD-OS se distribuye exclusivamente en inglés. El sistema, las aplicaciones y HELP se mantienen en inglés. Mantener el README (README.md y readme-es.md), el manual de usuario y los lineamientos en inglés y español. Redactar primero los lineamientos en español.

- CC65 convierte a PETSCII los textos de `src/locale/en.h`. El build convierte `help/*.hlp` a SEQ PETSCII con CR.
- `build.ps1` genera `build/cmd-os.d71` y `build/music.d71`. Los lanzadores usan la misma imagen del sistema.
- Se conserva el identificador de idioma del intérprete y los CMDP. El cargador admite inglés y programas neutrales. Las sesiones requieren una compilación compatible.

## Versionado después de la salida a producción

Los componentes de CMD-OS se mantienen como un conjunto de la misma versión. CMD-OS no da soporte a la retrocompatibilidad entre versiones de sus componentes. La ABI, las cabeceras CMDP, los controladores y los formatos internos, incluidas las sesiones de swap, pueden cambiar sin incorporar adaptadores ni rutas de migración.

Para ejecutar, adaptar o consultar un componente de una versión anterior, usar el release correspondiente y su código fuente. [Releases de CMD-OS en GitHub](https://github.com/odflor/cmdos/releases)

CMD-OS 1.0.0 es la primera versión de producción. La versión **CMD-OS 1.5.0** corresponde a la primera publicación que modifique cualquiera de los siguientes componentes.

- El kernel de CMD-OS.
- La ABI entre el kernel y las aplicaciones.
- El formato del disco M:.
- Las cabeceras de los ejecutables CMDP.
- Las cabeceras de los programas compilados de CMD-OS BASIC.

Esta regla fija la versión de la próxima publicación que incluya uno de esos cambios. La numeración de la ABI y de los formatos sigue su propio contrato.

## Retomar el proyecto en otra máquina

Usar `AGENTS-es.md` como fuente de continuidad. Registrar en los lineamientos las decisiones, el estado comprobado y el siguiente paso.

Usar este documento versionado para trasladar el contexto entre máquinas. En la otra máquina, clonar el repositorio o actualizar la copia existente con `git pull --ff-only origin main` desde `main`. Abrir esa carpeta en Codex y empezar con este mensaje:

> Lee `AGENTS-es.md` y usa su historial como contexto. Revisa el estado del repositorio y retomemos CMD-OS desde allí.

La imagen D71 y los demás resultados compilados se regeneran con `build.ps1`, porque `build/` está excluido de Git. Con las rutas predeterminadas de la máquina actual se usa:

```powershell
.\build.ps1
.\run-vice.ps1
```

Adaptar las rutas a la instalación de cada equipo. Para comprobar la compilación, usar `DIR`, `HELP`, `MEM` y `EDIT circuit.bas`. Compilar el ejemplo, salir de EDIT y ejecutar `circuit` desde el prompt. Probar `PLAY B:canon-in-d D420` con el disco musical montado en B:. Escribir los nombres como figuran en el disco. La ejecución de PRG admite ambas grafías PETSCII de las letras.

## Plataforma, arranque y sesiones

### Validación en una C128 real

Se probó CMD-OS en una C128 real con una 1541 Ultimate II+ emulando una 1571. La prueba de la configuración 1571 se completó satisfactoriamente. Quedan ajustes de asignación de teclas a medida que se reproduzcan los problemas. Oscar Flor probó el intercambio de sesiones con REU en una C128 real y consideró razonable el tiempo de espera. La prueba con GeoRAM en hardware real sigue pendiente.

### Volumen privado M: y sesiones de Bank 1

El kernel abre un menú centrado con `Alt+Tab` desde el intérprete o desde
el bucle principal de teclado de `EDIT`. `Ctrl+Y` sirve como alternativa en
VICE. El menú ofrece las sesiones suspendidas y, desde `EDIT` o `COMPOSE`, la opción
**Interprete**. Esc vuelve al contexto activo. El intercambio comienza al
seleccionar un destino.

Al cancelar el menú de sesiones con Esc, el intérprete conserva el texto en edición y la posición del cursor. **Descartar** abre un selector con título propio y solicita confirmación antes de eliminar la sesión.

- `M:` es un volumen privado del kernel. La suspensión requiere memoria expandida compatible y un volumen montado. Si falta el volumen, el kernel muestra el motivo en un diálogo.
- El intercambio usa el controlador de la expansión detectada. El guardado y la carga de sesiones muestran un cuadro de estado con ambas expansiones. En REU y GeoRAM, usar la barra de 46 caracteres con la secuencia de colores de BOOT y el porcentaje de páginas transferidas debajo. Si se desconoce el total, dejar esa línea vacía. Los `.swp` usan la raíz del ejecutable y un índice, por ejemplo `compose0.swp`. Cada `.swp` ocupa bloques de 512 bytes que el gestor libera al reanudar. Si falla el guardado, se puede volver a la aplicación activa.
- El archivo guarda la longitud declarada por el CMDP, los bytes de Bank 1 desde `$1000` hasta cubrir esa longitud y el contexto de ejecución. El contexto incluye la página cero de CC65, la pila del procesador, el mapa MMU y la unidad de la aplicación. El gestor verifica el CRC antes de restaurar y `EDIT` repinta la pantalla completa al reanudar.
- El cargador cierra su canal antes de transferir el control al CMDP. El gestor bloquea el cambio de sesión si hay un archivo abierto en `M:` o un canal de disco IEC en la tabla de archivos lógicos del KERNAL.
- `EXIT` lista las sesiones suspendidas y pide confirmar el apagado. N y Esc vuelven al intérprete. En el menú de sesiones, **Descartar** permite elegir una sesión y liberar sus bloques después de confirmar.
- Si la memoria expandida conserva el volumen al reiniciar, el arranque anuncia las sesiones cuya cabecera coincide con la ABI, el tamaño de contexto, el idioma y el identificador de compilación. La reanudación comprueba además el CRC y el contexto antes de transferir el control. El swap ya se probó en hardware real. La recuperación de sesiones tras reiniciar se verificó satisfactoriamente en una C128 real con la persistencia de REU de la 1541 Ultimate II+. NeoRAM Remix usa el controlador GeoRAM.

## Plataforma y arranque del prototipo actual

- Desarrollar para Commodore 128 en modo nativo, con CC65 (`-t c128`), C para el intérprete y ca65 para el arranque de aplicaciones. La consola usa el VDC de 80 columnas y las rutinas de pantalla, teclado y disco de CC65/KERNAL.
- El artefacto principal es `build/cmd-os.d71` para la 1571 del dispositivo 8. `build.ps1` empaqueta `boot`, `kernel`, `shell`, `navi`, `ramprobe`, `reu.drv`, `geo.drv`, `hello.cmd`, `mem.cmd`, `ver.cmd`, `chkdsk.cmd`, `help.cmd`, `run128.cmd`, `run64.cmd`, `edit.cmd`, `bascomp.cmd`, `basrun.cmd`, `navi`, `compose.cmd` y `play.cmd` con `c1541`. `tools/make-boot-sector.ps1` instala y reserva la pista 1, sector 0. El sector carga `BOOT` mediante el KERNAL y salta a `$B380`. `BOOT` muestra en el VDC un logo cian centrado con caracteres PETSCII de medio bloque y una barra centrada de 46 caracteres en la línea 22, con ocho colores en tramos de tres caracteres, en orden blanco, gris claro, gris oscuro, azul claro, azul oscuro, rojo claro, rojo oscuro y amarillo. Carga `KERNEL` en `$1400`. El kernel invoca al cargador para leer el primer `SHELL` sin interrumpir la animación. El arranque prescinde de BASIC 7.0.
- La MMU deja visible la RAM en `$4000–$BFFF` y conserva el KERNAL, el editor de pantalla y la E/S. CMD-OS selecciona el VDC de 80 columnas, desactiva la salida de 40 columnas y activa el modo de 2 MHz.
- Los tres lanzadores usan dos unidades 1571 y el segundo SID en `$D420`. `run-vice` arranca sin expansión, `run-vice-reu` con REU de 16 MiB y `run-vice-georam` con GeoRAM de 4 MiB.

En Windows, los lanzadores `build.cmd`, `run-vice.cmd`, `bajar-cambios.cmd` y `subir-cambios.cmd` se pueden invocar desde PowerShell. Llaman al script correspondiente con `-NoProfile -ExecutionPolicy Bypass` para ese proceso.

## Consola y discos

| Entrada | Contrato actual |
| --- | --- |
| `A:`, `B:`, `C:`, `D:` | Seleccionan los dispositivos IEC 8, 9, 10 y 11. La consola inicia en `CMD-OS A:>`. |
| `DIR [unidad:][patrón] [/B] [/W] [/P]` | Lista otra unidad sin seleccionarla y admite filtros. `/B` muestra nombres, `/W` columnas y `/P` pagina. En el listado detallado, IEC y M: comparten columnas de bloques, KiB entre paréntesis y alineados a la derecha, tipo y nombre. IEC calcula 254 bytes útiles por bloque. M: muestra los bloques de 512 bytes asignados y el tamaño real en KiB. |
| `RUN nombre` o `nombre` | Busca un nombre sin extensión como `.bat`, luego `.cmd` y finalmente `.prg` en la unidad indicada. Un PRG con cabecera de CMD-OS BASIC se ejecuta mediante BASRUN. Los argumentos conservan sus caracteres originales. |
| `[unidad:]nombre[.cmd\|.prg]` | Los comandos internos tienen prioridad. El prefijo selecciona la unidad del ejecutable y conserva la unidad activa. |
| `HELP [archivo [tema]]` o tecla HELP | Ejecuta help.cmd desde la raíz del sistema. Sin argumentos abre cmd-os.hlp. |
| `CLS` | Limpia la pantalla y vuelve al prompt en la esquina superior izquierda. |
| F3 | Recupera la última línea enviada desde el intérprete para editarla antes de pulsar Enter. El historial se conserva al volver de una aplicación. |
| `VER` | Muestra la versión. |
| `EXIT` | Enumera las sesiones suspendidas y pide confirmación si las hay. Después indica que se puede apagar. |
| `M:` | Selecciona el volumen de memoria expandida montado. |
| `FORMAT M: [/F]` | Inicializa el volumen tras pedir confirmación. `/F` permite reformatear un volumen montado y borrar sus archivos y sesiones suspendidas. |
| `COPY origen [destino]` | Copia PRG, SEQ o USR usando la unidad activa cuando se omite. Si el destino solo indica unidad, conserva el nombre de origen. Mantiene los destinos existentes. |
| `CHKDSK unidad:` | Mantenimiento de disco desde el banco 1. Acepta `A:` a `D:`, `M:` montada y `.` o `.:` para la unidad activa. Devuelve error si la revisión queda incompleta o persisten errores de lectura. |
| `REN origen destino` | Renombra dentro de la misma unidad, con patrones como `REN M:*.txt *.bak`. |
| `DEL [unidad:]patrón [/P]` | Borra los archivos seleccionados. `ERASE` es un alias. `/P` pide confirmación individual. `*` y `*.*` piden confirmación general. |
| `CD [/D] [unidad:][ruta]` | Consulta o cambia la carpeta de una unidad IEC. /D también activa la unidad. |
| `DOS [unidad:] [orden]` | Envía la orden al canal 15 de IEC 8–11 y muestra la respuesta. Sin orden lee el estado. |
| `STATUS` | Muestra el último código de salida CMDP o el código devuelto por DOS. |

`.` representa la carpeta actual del dispositivo indicado. Sin prefijo se usa la unidad activa. Cada dispositivo IEC conserva su propia carpeta. Desde A:, `dir b:.` lista la carpeta actual de B:, `copy notas.txt b:.` copia allí con el mismo nombre y `navi b:.` abre esa carpeta. Estas referencias no envían CD, no regresan a la raíz ni cambian la unidad activa del intérprete. El prefijo `.:` sigue indicando la unidad activa. En M: la única carpeta es la raíz.

Los patrones de archivo admiten `*` y `?`. `COPY`, `REN` y `DEL` enumeran los nombres coincidentes y cierran el canal de directorio antes de operar sobre ellos. La comparación de comandos ignora diferencias entre las letras ASCII minúsculas y mayúsculas. Mantener el flujo de vuelta al prompt tras cada operación, incluidos los errores de disco o formato. Conservar el tratamiento PETSCII al imprimir nombres del disco y `\r\n` en las salidas de la consola.

### SD2IEC y Pi1541

Usar Pi1541 en modo explorador para navegar por carpetas. Dentro de una imagen manda el DOS emulado. La raíz del sistema y del arranque es A:/ por defecto. Se configura al compilar con `build.cmd -SystemDrive B` (A a D). Arrancar con la raíz seleccionada o la imagen del sistema montada. Buscar comandos externos sin ruta primero en la carpeta actual y después en la raíz del sistema, sin cambiar la unidad de trabajo. En cada ubicación probar .bat, .cmd y .prg. Respetar siempre la unidad o ruta explícita. CALL conserva su búsqueda local. Si se navega en la unidad del sistema, el dispositivo debe admitir aperturas absolutas con `0//:nombre`. `DOS B:` lee el estado, `DOS B: CD//` vuelve a la raíz y `DOS B: "CD:mis temas"` selecciona una carpeta. M: es un volumen de memoria expandida con un único directorio, como una imagen de disco Commodore de mayor capacidad. No admite subcarpetas ni montaje de imágenes. NAVI y los selectores de archivos omiten la navegación de carpetas en M:. Usar `M:nombre` y `M:.`.

En las rutas de CMD-OS los dos puntos solo delimitan la unidad. Separar carpetas y nombre de archivo con /, como en `PLAY B:/music/enola-gay.mus`. La sintaxis interna de IEC se reserva al kernel y a las órdenes directas de DOS. El kernel resuelve rutas mediante CD antes de acceder al nombre final. La unidad queda en esa carpeta, incluso si falla el acceso al archivo. Admitir rutas relativas como `B:docs/notas.txt`, absolutas como `B:/docs/notas.txt` y comillas después de la unidad como `B:"/mis temas/tema 1.mus"`. Para listar una carpeta usar `DIR B:docs/`. El límite de 16 caracteres PETSCII corresponde al nombre final. La línea admite 79 caracteres y los diálogos 38. Solo el componente final admite comodines. REN recibe un destino sin ruta. COPY acepta ruta de destino en otra unidad. Para cambiar de carpeta en la misma unidad se puede usar M: como intermediaria. Al reanudar una sesión o continuar un lote, conservar la carpeta que contiene sus archivos.

La ABI 1 agrega `KRNL_IEC_COMMAND` ($46) con dispositivo en device, orden y respuesta en data y código en result. `KRNL_PATH` ($4B) recibe unidad en y, indicadores en style y argumento en data. Devuelve result=1, unidad y nombre final al resolverlo. Recompilar el conjunto completo. En VICE con GeoRAM de 4 MiB se comprobó el estado de una 1571, la respuesta a I, el error 31 con CD y la consulta por STATUS. Con el dispositivo de carpetas de VICE se probó DIR con comodines y COPY desde una ruta con espacios. La copia coincidió por SHA-256. Queda pendiente la verificación física con SD2IEC, Pi1541 y NeoRAM Remix.

### DOS y CD

DOS sustituye a CMD como comando interno de acceso al canal 15. CD es un comando interno independiente. CD y CD B: muestran la ruta registrada. CD B:docs cambia la carpeta de B: sin activar esa unidad. CD /D B:/docs selecciona también B: tras completar la ruta. CD .. y CD.. suben al nivel anterior. CD / vuelve a la raíz. Se admite / o el carácter PETSCII $5C como separador. Encerrar entre comillas dobles rutas con espacios, guiones bajos o caracteres especiales. CD disco.d64 solicita el montaje y CD .. solicita salir.

El kernel reserva $BB32 a $BC31 para cuatro rutas IEC de 64 bytes. KRNL_CWD ($4E) devuelve la ruta relativa a la raíz. Al arrancar se presupone la raíz. Los cambios hechos fuera de CMD-OS no se detectan. El signo ? indica una ruta abreviada. Se recorren los componentes uno por uno y ante un error se conserva el último directorio alcanzado. La raíz se solicita con CD//. Si el dispositivo devuelve error 30, se sube por los niveles conocidos.

### Navegación global de carpetas e imágenes IEC

La navegación es común a todo CMD-OS. El kernel mantiene la ruta y el estado de montaje por unidad. DIR, NAVI y los selectores de Abrir y Guardar de EDIT y COMPOSE comparten el directorio. KRNL_DIR_NEXT conserva el tipo de archivo y devuelve en x el marcador de carpeta (/), imagen montable (@) o archivo (espacio). Los filtros de extensión solo afectan a los archivos. NAVI identifica las imágenes con IMG.

Enter solicita entrar en una carpeta o montar una imagen. Dentro de una imagen se presenta un directorio plano y se desactiva la creación de carpetas. CD .. y la flecha izquierda en una línea vacía del intérprete solicitan subir o salir de la imagen. La flecha izquierda tiene el mismo efecto en las listas y en NAVI. En otros contextos de edición conserva su función habitual. Solo se actualiza la ruta si la unidad acepta la orden. M: conserva un único directorio sin navegación ni montaje.

## Arquitectura de memoria y servicios del kernel

El **kernel de CMD-OS reside en Bank 0**. Carga el binario `shell` desde la unidad del sistema configurada al compilar (A: por defecto). El intérprete lee y presenta comandos mediante la ABI 1. Le entrega al kernel las solicitudes de ejecución y devuelve el control antes de que arranque un CMDP. La unidad activa y el último código de salida quedan en el kernel.

Cada CMDP se ejecuta en el banco 1. El intérprete se carga al arrancar y permanece en el banco 0. M: comparte su espacio entre archivos y sesiones.

La ABI sigue en versión 1. Recompilar juntos el kernel, el intérprete y los CMDP cuando cambie el contrato. Cada programa que usa TUI enlaza estáticamente los módulos que necesita de `src/lib/`. Su código y datos se cargan y se intercambian con el CMDP. Los menús leen directamente las definiciones en el banco 1. La biblioteca devuelve el índice elegido o cero al cancelar. Cada grupo debe caber en pantalla.

El kernel conserva las primitivas de consola y su propio selector de sesiones. Alt+Tab funciona desde el intérprete y desde los CMDP que usan el servicio de teclado, aunque carezcan de TUI.

### Política de residencia en el banco 0

El kernel y el intérprete deben permanecer residentes. Se puede reorganizar todo el banco 0, incluida la RAM bajo ROM, respetando la MMU, los vectores, la página cero, el área común, la E/S y las reservas activas. Priorizar las operaciones habituales y compartir rutinas. Separar como CMDP las utilidades cuando sea conveniente por su función, frecuencia o tamaño, por ejemplo VER, MEM y HELP.

COPY, DEL, ERASE, REN y RENAME son residentes. El intérprete guarda hasta 255 nombres de 17 bytes bajo la ROM del KERNAL mientras enumera el directorio. Cierra el canal antes de operar. El área es temporal y no debe conservar datos de aplicaciones entre ejecuciones. VER se carga desde ver.cmd y obtiene la VRAM mediante el campo count de KRNL_ARGS.

La compilación enlaza el intérprete con rutinas de cc65 sin estado del kernel a partir de kernel.lbl. El arranque compara el identificador de compilación del kernel y la cabecera de SHELL con BOOT. Distribuir estos archivos junto con NAVI de la misma compilación. La cabecera interna de SHELL lleva un byte de idioma y cuatro de identificación de compilación en orden little-endian. Las cabeceras CMDP y BASIC se conservan.

### Mapa efectivo y límites de Bank 0

BOOT ejecuta `ramprobe` en la dirección del intérprete. El detector comprueba REU y GeoRAM y restaura los bytes usados en la prueba. BOOT carga el controlador que corresponde en `$1300–$13FF`. MEM muestra los 256 bytes de esa reserva aun sin expansión. El intérprete ocupa después la zona del detector. GeoRAM transfiere por la ventana en `$DE00` con selectores en `$DFFE` y `$DFFF`.

| Rango | Uso |
| --- | --- |
| `$0002–$001B` | Página cero de cc65. |
| `$0400–$05F6` | Respaldo del área común en memoria del VIC-II. |
| `$1300–$13FF` | Ventana para el controlador opcional de M:. |
| Desde `$1400` hasta el fin de la BSS | Kernel residente. |
| $763C–$B93B | SHELL / NAVI (16.75 KiB, pila de 896 bytes en SHELL o 640 en NAVI) |
| $B93C–$B98B / $B98C–$B9FF | Historial / sin asignar |
| $BA00–$BB31 | Tres marcos de lotes |
| `$BB32–$BC31` | Rutas IEC. |
| `$BC32–$BC51` | RAM sin asignar. |
| `$BC52–$BFFF` | Pila de C del kernel. BOOT usa temporalmente parte de la zona y la pila crece desde $C000. SHELL puede reutilizar STARTUP y COLD de BOOT. Nunca debe alcanzar _boot_live. |
| `$C000–$C1FF` | Portapapeles bajo ROM. |
| `$C200–$CFFF` | Respaldo temporal del administrador. |
| `$D000–$DFFF` | Caché de 50 filas en RAM bajo E/S, visible solo con la MMU en RAM. |
| `$E000–$F0EE` | Comodines de SHELL o respaldo del administrador. |
| `$F0EF–$FEFF` | Respaldo temporal del administrador. |

La compilación lee las etiquetas del kernel para ubicar el detector y el intérprete y generar el mapa de MEM. Para cada CMDP, `__APP_STACK_TOP__` determina la reserva de RAM dentro de `$1000–$BFFF` del banco 1.

MEM limpia la pantalla y muestra el banco 0 con sus totales y la RAM de color. Esc vuelve al gestor activo. Enter limpia la pantalla y muestra el banco 1, la RAM común y la memoria expandida. El intérprete vuelve a mostrar el prompt debajo del segundo mapa.

### Visor compartido en el banco 0

KRNL_VIEW ($59) recibe en data un nombre terminado en cero y en y la unidad. Los modos de style son 0 para SEQ literal, 1 para HLP literal, 2 para la guía en la raíz del sistema 3 para los argumentos de HELP y 4 para una palabra de BASIC bajo el cursor. Cerrar los canales antes de llamar. La aplicación debe redibujar su pantalla al volver. Mantener About en el ejecutable.

El kernel intercambia las primeras 45 páginas de SHELL o NAVI con RAM bajo ROM, verifica viewer.ovl y restaura el administrador incluso si la carga falla. La caché opcional viewer.cch en M: sigue las reglas de SHELL. La RAM auxiliar del banco 0 es temporal. El banco 1 y el portapapeles se conservan. El visor no cambia de sesión. BOOT entrega al kernel los punteros de carga y estado antes de que SHELL reutilice el código de inicio. Comprobar los límites del visor y de BOOT en cada compilación.


### Estado confirmado de M: y memoria

El arranque informa la VRAM del VDC y la capacidad de la memoria expandida. `M:` usa el formato v3, con directorio, tabla de asignación y bloques encadenados de 512 bytes. Los archivos y las sesiones comparten la misma asignación. Un archivo puede tener hasta 65.535 bytes. `DIR` muestra los tamaños lógicos y los totales de espacio asignado y libre. Las REU de 128 KiB y 16 MiB tienen 126,5 KiB y 16.312 KiB útiles, respectivamente. El volumen anterior se inicializa con `FORMAT M:`.

### Cabecera CMDP v1

La cabecera ocupa 16 bytes, seguida por el ejecutable crudo sin dirección PRG ni stub BASIC. Los campos de dos bytes se guardan en orden little-endian.

Comparar la firma como bytes fijos. Los literales de caracteres de CC65 para C128 pueden tener valores PETSCII distintos de los bytes binarios de la cabecera. Mantener en minúsculas los nombres grabados en la imagen y conservar el nombre recibido por `RUN`.

| Offset hexadecimal | Campo | Comportamiento actual |
| --- | --- | --- |
| `00–03` | Firma | Bytes `43 4D 44 50` (`CMDP`). |
| `04` | Versión del formato | `01`. |
| `05` | Banco y consola | `02` para banco 1 y `06` para banco 1 conservando la salida de consola al volver. |
| `06–07` | Dirección de carga | `$1000` en el banco 1. |
| `08–09` | Desplazamiento de entrada | Relativo a la dirección de carga. El empaquetador escribe cero. El cargador exige que esté dentro del contenido. |
| `0A–0B` | Tamaño del ejecutable en disco | Cantidad de bytes que se leen y se copian a partir de la dirección de carga. |
| `0C` | Versión de API solicitada | El cargador exige `1` en ambos bancos. Recompilar los CMDP al cambiar la interfaz durante el desarrollo. |
| `0D–0E` | Reserva total en RAM | Bytes contiguos desde la dirección de carga, incluidos código, datos, BSS, pila y memoria de trabajo. Debe cubrir el ejecutable y caber en los 44 KiB del banco 1. |
| `0F` | Idioma del CMDP | `0` neutral, `1` inglés, `2` español. El cargador exige el idioma activo o neutral. |

La pila de C usa `$0400` bytes por defecto dentro de la ventana declarada. El swap copia y restaura el rango declarado de Bank 1. Los ejecutables con cabeceras anteriores se recompilan y las sesiones con el formato anterior de `.swp` quedan incompatibles.

### Bank 1 y la API TUI

| Rango | Uso |
| --- | --- |
| `$0000–$0FFF` | RAM común temporal durante carga y ejecución. El puente empieza en `$0E00` y el buzón en `$0F70`. CMD-OS conserva y restaura la zona de sprites que usa el puente. |
| `$1000–$BFFF` | Ventana de 44 KiB para el CMDP, incluida su pila y sus datos de trabajo. |

La ABI 1 usa un buzón común con un búfer de 128 bytes. El puente guarda la página cero de cc65, cambia al banco 0 y ejecuta el servicio en la pila de C del kernel con IRQ habilitadas. Al volver restaura el contexto y el mapa del CMDP. La ABI ofrece primitivas de consola, teclado, archivos, directorios, memoria expandida, argumentos y solicitudes del intérprete.

La paleta de `src/kernel/cmdosk-abi.h` usa texto cian sobre negro y amarillo para menús y cuadros de diálogo. F7 abre Archivo, Edición y Ayuda. HELP y **Help → Help** abren la guía SEQ mediante KRNL_VIEW. **Acerca de** debe mostrar siempre el nombre del programa y debajo «Hecho por Crazy Retro Boy».

`VER` muestra el logo del arranque junto a la versión, el equipo, CPU, VDC y VRAM, capacidad de M: y unidad activa. La paleta queda debajo de los datos y el intérprete recupera el cian al terminar. La versión y el logo se definen en `src/runtime/cmdos-branding.h`.

En todo menú, una raya horizontal unida a ambos bordes laterales debe separar la opción **Salir** de las demás opciones.

Los menús muestran sus opciones dentro de un marco amarillo. Los cuadros de diálogo tienen marco amarillo y título en video reverso a todo el ancho de la primera fila interior. Dejar al menos un espacio entre el texto del título y cada borde lateral. Cuando admiten teclas, las muestran en un pie en video normal con una fila en blanco encima. Los selectores **Cambiar sesión en M:** y **Descartar sesión de M:** dejan también una fila en blanco entre el título y la lista.

`EDIT` ofrece F1/F3 para abrir y guardar, F2/F4 para inicio y fin del documento, F6/F8 para inicio y fin de la fila y Ctrl+U/Ctrl+D para cambiar de página. Tab inserta cuatro espacios. F5 marca el inicio de la selección. El texto entre la marca y el cursor se muestra en video inverso y el resaltado se actualiza al mover el cursor. Esc cancela la selección. Ctrl+C, Ctrl+X y Ctrl+V usan un portapapeles de 512 bytes. El límite del documento es de 27,5 KiB. Los menús muestran los atajos de sus opciones. Copiar, Cortar y Pegar muestran `Ctrl+C`, `Ctrl+X` y `Ctrl+V` en inglés. Dos líneas PETSCII conectadas a ambos bordes delimitan esas opciones en el menú Edición. Guardar como se elige desde Archivo. En EDIT, el menú Search ofrece Ctrl+F para buscar, Ctrl+R para reemplazar, Ctrl+G para continuar y Ctrl+Z para deshacer la última edición. Se procesa una coincidencia exacta por vez desde el cursor.

### API de disco multicanal

Hay dos canales simultáneos compartidos entre IEC y `M:`. Cada canal conserva su unidad, modo y posición. `EDIT` usa el buzón de la ABI y `COPY` usa las mismas rutinas residentes para abrir el origen y el destino a la vez.

`CHKDSK` ejecuta el `VALIDATE` nativo en discos IEC para reconstruir el BAM y vuelve a reservar la pista 1, sector 0 si contiene un sector de arranque del C128. DOS puede descartar archivos que quedaron abiertos. Después lee los PRG, SEQ y USR con nombres válidos en CMD-OS y compara lo leído con la cantidad de bloques del directorio. Los demás archivos reciben la validación nativa de DOS.

En `M:` montada, `CHKDSK` revisa las entradas del directorio y las cadenas de la FAT. Corta ciclos y cadenas sobrantes, recupera bloques huérfanos y conserva la parte alcanzable de un archivo dañado. Si dos archivos comparten un bloque, lo conserva el primero según el orden del directorio. Los nombres inválidos o duplicados reciben un nombre libre `lost-N.chk`. El kernel descarta la posición de cadena y el puntero de asignación que tenía en caché. La reparación requiere que se pueda montar la cabecera del volumen.

| Operación | Campos de entrada | Resultado |
| --- | --- | --- |
| `KRNL_DISK_READ_OPEN`, `KRNL_DISK_WRITE_OPEN` | Unidad en `y` (0 para `M:`, 8 a 11 para IEC), tipo PRG, SEQ o USR en `style` y nombre terminado en NUL en `data`. | `x` contiene el identificador del canal, 1 o 2. Si falla, `x` vale 0 y `result` indica el error. |
| `KRNL_DISK_READ` | Identificador en `x` y cantidad solicitada en `count`, hasta 128 bytes. | Los bytes se devuelven en `data`. `result` indica cuántos se leyeron, 0 al terminar o `KRNL_DISK_ERROR` si falla. |
| `KRNL_DISK_WRITE` | Identificador en `x`, cantidad en `count` y bytes en `data`. | `result` vale 0 si se escribieron todos los bytes. |
| `KRNL_DISK_CLOSE` | Identificador en `x`. Usar `count = 0` para completar la escritura o un valor distinto de cero para abortarla. | Libera el canal. En `M:`, una escritura abortada queda sin publicar. En IEC, el cierre puede dejar un archivo parcial y el programa que abrió el destino se ocupa de limpiarlo. |

El gestor bloquea el intercambio de sesiones mientras haya un canal de la API abierto o un canal de disco IEC registrado por el KERNAL.

### Menús principales y navegación

En EDIT, COMPOSE y NAVI, F7 abre el menú principal, Esc lo cierra y Ctrl+W sale de la aplicación. Mantener Exit al final del primer menú, tras un separador (Disk en NAVI y File en los editores). Conservar las opciones de salida y las confirmaciones de cambios sin guardar. Help siempre es el último menú de la barra. En EDIT, Basic aparece justo antes de Help solo al editar archivos .bas. Los menús principales se despliegan sin título ni pie. Los diálogos y listas conservan sus propias indicaciones.

NAVI muestra 19 filas y la barra Disk, File, Help y F7 MENU. Disk reúne las acciones de unidad y directorio. File reúne las de archivo y navegación. Help incluye Help y About con el crédito común. La pantalla principal reserva el pie para el recuento o los mensajes. El movimiento dentro de una página reutiliza el directorio en memoria y vuelve a dibujar solo la selección anterior y la nueva.

EDIT resuelve el movimiento vertical desde la fila actual y desplaza la vista en bloques al cruzar el borde. Dentro de la pantalla, al mover el cursor sin selección, evitar el redibujado. Respetar los saltos reales y el ajuste visual a 80 columnas.

### Regla general de los diálogos de archivo

Los nombres de archivo distinguen mayúsculas de minúsculas. Por defecto, CMD-OS genera y propone nombres en minúsculas, con las palabras separadas por guiones medios (`-`), por ejemplo `mi-documento.txt`. Conserva la escritura literal de los nombres indicados por el usuario o leídos del disco. Los nombres admiten hasta 16 caracteres PETSCII imprimibles, incluidos espacios, guiones bajos y caracteres gráficos extendidos. En la línea de comandos y los archivos BAT, los nombres con espacios, guiones bajos u otros caracteres especiales requieren comillas dobles. La unidad queda fuera de las comillas, por ejemplo `COPY B:"mi_archivo.txt" M:"mi archivo.txt"`. Las letras, dígitos, guiones, puntos y patrones con comodines pueden escribirse sin comillas. Los diálogos reciben el nombre literal mostrado en el directorio. Las comillas son parte de la sintaxis y no se guardan. Se excluyen los delimitadores de IEC DOS (comillas dobles, dos puntos, coma, igual) y caracteres de control; * y ? se reservan para patrones. El cargador agrega `.cmd` en minúsculas cuando corresponde. La búsqueda de extensiones usa el último punto. VICE verificó una copia de `"test name.cmd"` a `B:"target_file.cmd"` y la igualdad de los archivos por SHA-256.

Hasta nuevo aviso, en todo CMD-OS, Enter con el nombre vacío abre el selector de la unidad activa, filtrado al tipo que corresponda a la operación. Las flechas arriba y abajo recorren la lista y Enter elige el archivo. Esc cancela desde el campo de nombre, el selector o un diálogo de confirmación. Un nombre ya escrito o sugerido se acepta con Enter. El editor utiliza el selector de la biblioteca TUI con el filtro SEQ. Al elegir un archivo distinto del actual como destino de guardado, el editor pide confirmar su reemplazo.

El editor lee archivos SEQ de la unidad elegida, acepta finales CR, LF o CRLF y guarda en PETSCII con final CR. El límite de 27,5 KiB se aplica después de normalizar los saltos de línea. El diálogo de guardado propone el nombre y la unidad del documento. En EDIT y COMPOSE, F1 recorre las unidades disponibles desde el campo de nombre y la lista mediante KRNL_NEXT_DRIVE ($4C). Tab alterna entre ambos. F2 crea una carpeta desde ambos lugares, igual que en NAVI. No se ofrece en M: ni dentro de una imagen montada por CD. Esc cancela sin perder el nombre propuesto. El diálogo de subtítulos de COMPOSE conserva F2 para quitar el texto. Las carpetas aparecen con / y se muestran aun con filtros de archivo. Enter entra en la carpeta, la flecha izquierda sube al directorio padre en IEC y Esc cancela. F2 permite escribir un nombre nuevo en la carpeta seleccionada. Enter con el nombre vacío también abre la lista. Los diálogos de apertura y guardado usan la barra multicolor compartida. Al recibir un nombre por parámetro o en los diálogos de apertura y guardado, `EDIT` agrega `.txt` si el nombre carece de extensión. El nombre completo debe caber en 16 caracteres. Las extensiones explícitas y los nombres elegidos en el selector se conservan. Para reemplazarlo, el editor escribe y cierra `cmdos-edit.tmp`, conserva el original como `cmdos-edit.bak` durante el cambio de nombre y limpia el respaldo después de confirmar la operación. La unidad debe tener espacio para el temporal. El editor redibuja solo los caracteres que cambiaron y, en las ediciones que conservan el ajuste de línea, evita recorrer todo el documento visible.

## Aplicaciones externas

### Filosofía de uso de la memoria

`src/cmdos.c` conserva el estado del intérprete, incluida la unidad activa, mientras `RUN` presta a una aplicación una zona temporal de RAM. El cargador lee primero la cabecera, comprueba los requisitos y copia el ejecutable directamente a su dirección de enlace. Cierra los canales antes de llamar a la entrada del programa. La ejecución es síncrona para el kernel, que vuelve a invocar el intérprete cuando la aplicación retorna. Cada binario se enlaza para su ubicación y el formato actual carece de un mecanismo de reubicación. La bandera declara compatibilidad y no modifica las direcciones del binario.

### Música SID y karaoke

`COMPOSE` se ejecuta en el banco 1 y `PLAY` también se ejecuta en el banco 1. Ambos enlazan el mismo motor y usan la ABI del kernel para pantalla, teclado y archivos. `KRNL_KEY_POLL` lee una tecla sin bloquear durante la reproducción. El motor usa el raster del VIC para temporizar las filas y ajusta el cálculo al reloj PAL o NTSC. Mono usa `$D400`. La reproducción estéreo requiere elegir la dirección del segundo SID y asigna tres pistas a cada chip.

COMPOSE inicia con SID output en None. Solo se muestran, editan y reproducen las tres voces del primer SID. En este modo se omite la importación de .str y se guardan .mus y .wds. Si ya existe un .str, usar Save as con otro nombre. Elegir una dirección antes de abrir el tema habilita la importación, edición y exportación de las seis voces. Al volver a None, las notas del segundo SID quedan ocultas en memoria. COMPOSE escribe PRG en el formato histórico. `.mus` y `.str` guardan tres voces cada uno, con dirección de carga, longitudes de voz y comandos SIDPlayer. `.wds` guarda texto PETSCII sincronizado con los comandos de letra del `.mus`. El importador histórico adapta la música a la grilla del tracker. COMPOSE dispone de 512 filas y un búfer de 12 KiB para los tres archivos. Si el tema excede la grilla, importa las primeras 512 filas y reproduce el original con F5 hasta que se edite. PLAY admite hasta 30,75 KiB. El decodificador implementa parte de los comandos históricos y el importador de grilla simplifica el timbre. Quedan pendientes la equivalencia de audio con Enhanced Sidplayer y el WDS gráfico.

F7 abre los menús de COMPOSE. Song termina con Extend y Shorten, separados de Page up y Page down por una línea. Se mantienen los atajos análogos de EDIT y se reservan los mensajes y el nombre para la barra de estado. PLAY muestra barras de actividad con un color distinto por voz y una línea de karaoke. PLAY aloja su código, estado de reproducción y búfer de música en la ventana CMDP del banco 1. La cabecera CMDP activa el bit `$04` para que el kernel conserve la salida de la consola al volver. Ver el [manual de COMPOSE y PLAY](doc/compose-play.md).

En VICE se comprobaron la importación a la grilla, la escritura del conjunto `.mus`/`.str`/`.wds`, la reproducción de la exportación, y las barras y la letra al reproducir con dos SID.

### Decisiones aprobadas de BASIC

Estas reglas rigen el dialecto predeterminado de CMD-OS BASIC. Solo el dialecto cbm puede generar un PRG autónomo para C128. Con `#dialect cbm` se admiten declaraciones implícitas y `STOP` equivale a `END`.

- **Variables.** Declarar escalares y arreglos con `DIM` antes de leerlos o asignarlos. El tipo se indica por sufijo. Se descarta `DIM … AS tipo`. `A` y `A!` son la misma variable SINGLE. La declaración no exige asignar un valor inicial. Hasta la primera asignación se lee cero o cadena vacía. Usar una variable sin declarar es un error de compilación. Tras borrarla con `CLEAR`, usarla antes de otro `DIM` es un error de ejecución.
- **Arreglos.** Admitir hasta 255 dimensiones. Repetir `DIM` sobre el mismo arreglo lo redimensiona y descarta sus datos.
- **Saltos y bloques.** `GOTO`, `GOSUB` e `IF … THEN` usan únicamente etiquetas como destinos de salto en el dialecto cmdos, también cuando se omite la directiva. Rechazar las líneas numeradas. En cbm rechazar las etiquetas y exigir un número de línea como destino de salto, incluso con #target cmdos. Numerar todas las líneas de programa en orden estrictamente creciente, incluidos comentarios y bloques. Solo las directivas y las líneas en blanco quedan sin numerar. Al migrar al dialecto cmdos, revisar los saltos y sustituir los números por etiquetas descriptivas. Cada etiqueta ocupa una línea propia para distinguirla del separador de instrucciones `:`. Tras `IF … THEN`, el bloque puede comenzar con `BEGIN` en la línea siguiente y se cierra con `BEND`. `EXIT` sale del ciclo más interno entre `FOR … NEXT`, `WHILE … WEND` y `DO … LOOP`.
- **Pausa y fin.** `SLEEP` recibe segundos. Terminar con `END`. Se descartan `STOP` y todas las formas de `WAIT` en el dialecto predeterminado.
- **Ejecución desde BASIC.** `RUN` exige un archivo `.prg` y lo inicia desde el principio con datos nuevos. No admite ejecución sin argumentos, números de línea ni etiquetas como destino. Mantener `RUN64` y `RUN128` como comandos independientes del intérprete, fuera del lenguaje BASIC. Cuando se implemente el manejo de archivos abiertos, `CHAIN` podrá conservarlos y `RUN` no. Tanto `CHAIN` como el manejo de archivos abiertos siguen pendientes.
- **Disco.** Usar `DIRECTORY` para listar y `DIRECTORY D$()` para redimensionar el arreglo de cadenas declarado y guardar una fila por entrada del directorio. Se descartan `CATALOG` y `CMD`. Se posponen `BLOAD` y `BSAVE`.
- **Pantalla.** El sexto parámetro de `WINDOW` controla el marco. Si está activo, dibujar primero el marco en las coordenadas solicitadas y delimitar después la escritura en su interior. Mantener `REVERSE`, `UNDERLINE` y `BLINK`.
- **Depuración y hardware.** Se descartan `TRON`, `TROFF`, `BANK`, `POKE`, `SYS` y `RREG` para la ejecución normal en CMD-OS. La compatibilidad de `POKE` en el destino autónomo C128 se mantiene por separado.

### Compilador y ejecutor de BASIC

Un prefijo como `A:` en `A:COMPOSE musica` selecciona la unidad del ejecutable y conserva la unidad activa para sus argumentos. `RUN` reconoce la cabecera completa de p-code y delega la ejecución a `BASRUN` del disco del sistema. En `RUN nombre` la extensión `.cmd` tiene prioridad y `.prg` sirve como alternativa.

EDIT es el único editor. Con un archivo SEQ .bas habilita el menú Basic. Ctrl+B guarda los cambios y encadena BASCOMP. BASCOMP lee por bloques hasta 27,5 KiB normalizados. Recompilar los PRG anteriores. Sin directiva de dialecto, DIM obligatorio para escalares y arreglos. Sin sufijo equivale a ! (SINGLE). DIM inicializa en cero o cadena vacía. CLEAR invalida hasta otro DIM. Las etiquetas van solas. EXIT sale del ciclo más interno. Probar con tools/test-basic.c en sim65. Consultar las decisiones aprobadas de BASIC en esta guía y el manual doc/basic-es.md.

Ejecuta `BASIMP` para elegir un PRG tokenizado o escribe `BASIMP B:juego.prg`. Desde un archivo .bas en EDIT, abre F7 → Basic → Import BASIC. Enter identifica BASIC 2.0 en $0801 y BASIC 7.0 en $1C01. Pulsa 2 o 7 para elegir manualmente. F1 cambia la unidad de destino. Enter guarda una copia como juego-0.bas y la abre en EDIT. El importador conserva el PRG y busca un sufijo libre de 0 a 9. Esc cancela.

Revisa los avisos. Los datos binarios posteriores al programa no se importan. Las palabras reconocidas se conservan aunque el compilador todavía no las admita. Revisa los marcadores [token:n] y las llamadas a código máquina antes de ejecutar.

Los archivos .bas se editan directamente en EDIT. Al importar un PRG tokenizado, BASIMP distingue los formatos BASIC 2.0 y 7.0 y escribe `#dialect cbm` y `#target c128`. El destino predeterminado de cbm es C128 autónomo. Ctrl+B genera un PRG autónomo de 40 columnas. Ctrl+E compila y lo inicia desde IEC mediante RUN128, saliendo de CMD-OS. Para ejecutar el programa en BASRUN a 80 columnas, cambia la directiva a `#target cmdos` y adapta los accesos al hardware. El dialecto cmdos solo admite este último destino.

El máximo de p-code v2 es 19.712 bytes (19,25 KiB), incluido el encabezado. El código y los datos comparten 21,5 KiB en BASRUN y 22 KiB en C128 autónomo. Al máximo quedan respectivamente 2,25 y 2,75 KiB para datos. En BASRUN, las filas guardadas por DIRECTORY también consumen ese espacio. Si faltan datos disponibles, reduce las dimensiones de los arreglos o el tamaño del programa.

Mantener basimp.cmd, bascomp.cmd, basrun.cmd, bas128.lib junto con EDIT y los dos lanzadores nativos en la raíz del sistema. BASCOMP valida tamaño y suma de la biblioteca. Regenerar todo con build.cmd. La vía rápida de basic-fast.s usa la pila de expresiones vacía para bucles FOR de sumas y restas enteras exactas. Al perder precisión, reanudar en la operación pendiente. Probar tools/test-basic.c, tools/test-basic-import.c y tools/test-basic-fast.c en sim65. VICE ejecutó 19.712 bytes en ambos destinos C128. Los microbenchmarks de 1.000 vueltas midieron entre 9,2× y 13,5× frente al BASIC de ROM. La meta de 2–3× para programas completos sigue pendiente.

BASIC, 31 de diciembre de 2026. LEN y ASC leen bytes PETSCII. CHR$ representa un byte mediante referencias $5000–$50FF, separadas del p-code y de DIRECTORY. Mantener sincronizados los desplazamientos de basic-fast.s y basic_scratch.fast. Los metadatos del FOR rápido solo ocupan la pila de expresiones mientras está vacía. Las tres pruebas sim65 pasaron, incluidos los 256 valores PETSCII. VICE confirmó las tres funciones con BASRUN. Los PRG de prueba construidos con el mismo p-code y bas128.lib dieron los mismos resultados en x128 (VIC-II). Antes de ampliar las funciones de cadenas, BASRUN terminó en $BFF4, con 12 bytes de margen.

LEFT$, RIGHT$, MID$, STR$ y VAL funcionan en ambos destinos C128. Los resultados de varios bytes usan bloques reutilizables desde el comienzo de los datos ($9000 y superiores son referencias internas, no direcciones físicas). La pila y las variables conservan las referencias vivas. CLEAR ALL reinicia esa zona. No se usa RAM auxiliar. build.ps1 ejecuta tools/basic-outline.ps1 para compartir secuencias repetidas de cc65. Con esta compilación BASRUN termina en $BCE3, con 797 bytes libres antes de $C000. Se mantienen los límites de código y datos. Ejecutar tools/test-basic.ps1 desde PowerShell con cc65, cl65 y sim65 en PATH. La prueba de migración compila BASIC 2.0 y 7.0 para ambos destinos. VICE x128 mostró 128 al ejecutar el ejemplo importado desde $0801 con BASRUN y como PRG autónomo. En VICE se comparó el mismo p-code en BASRUN y en PRG de prueba con bas128.lib, incluyendo 200 asignaciones de STR$. BASCOMP usa una sola clase de destino por dialecto y conserva los 16 bits del número de línea. El compilador para los dos destinos de C128 deja 1.287 bytes de margen. Ejecutar tools/test-basic.ps1 -Benchmark para repetir los ensayos de sim65 de la hoja de ruta. Falta comparar programas completos con el BASIC de ROM.

[Hoja de ruta de BASIC](doc/basic-roadmap-es.md). Optimizar el motor y mantener benchmarks reproducibles. Completar BASIC 2.0, migrar programas reales, ampliar BASIC 7.0 y mejorar EDIT. Evaluar compilación por bloques, RAM bajo ROM y ambos bancos nativos antes de ofrecer overlays con estado compartido. El modelo de memoria auxiliar sigue pendiente de aprobación.

Los tres CMDP se ejecutan por separado en el banco 1. El kernel conserva el gestor activo. EDIT vuelve a abrir el fuente y restaura el cursor o lo lleva al error. No requiere expansión. El historial de deshacer se reinicia. Conservar circuit.bas y sky-arc.bas. Ver [manual](doc/basic-es.md).

### Lotes y ejecución nativa

El intérprete ejecuta archivos SEQ con extensión `.bat`. Admite `ECHO`, `@`, `REM`, `GOTO`, `IF [NOT]` con `ERRORLEVEL`, `EXIST` o comparación de texto, `CALL`, `SHIFT`, `PAUSE` y `%0` a `%9`. El kernel conserva los estados del lote mientras el intérprete cede el control. Cada línea admite 79 caracteres y la profundidad máxima es de tres lotes activos. El canal se cierra antes de ejecutar cada comando. En VICE se verificó un lote que alterna CMDP de ambos bancos, comprueba sus códigos de salida y vuelve de un `CALL`, en inglés y español. `FOR`, las tuberías y la redirección quedan por implementar.

`RUN128` y `RUN64` validan el PRG en una unidad IEC A: a D: y pasan por la comprobación de sesiones de `EXIT`. `RUN128` restaura el entorno nativo con BASIC 7 y 1 MHz. `RUN64` usa el cambio de modo del KERNAL, inicializa el entorno C64 y continúa en BASIC V2 o entrega el control al programa en código máquina. Ambos aceptan `BASIC` o una dirección decimal opcional. Por defecto, las cabeceras `$1C01` y `$0801` se tratan como BASIC en sus modos respectivos. En VICE se verificaron BASIC, código máquina en IEC 9 y la cancelación con una sesión suspendida para ambos comandos. En una C128 real, el usuario confirmó que `RUN64` funciona para el uso previsto. La prueba de `RUN128` en hardware real sigue pendiente.

Todos los comandos siguen las reglas comunes de nombres anteriores. `RUN128` y `RUN64` siguen ejecutando PRG nativos en unidades IEC y rechazan un dólar inicial porque solicita el directorio. Queda por verificar de extremo a extremo el arranque de PRG nativos con nombres entre comillas.

Elegir el intérprete desde un archivo de configuración queda como ampliación.

`src/apps/hello.c` valida el flujo mínimo. Muestra texto con `cputs`, obtiene los argumentos con `KRNL_ARGS`, espera una tecla con `KRNL_KEY_READ` y sale de `main`. La salida de `HELLO` permanece visible al volver al prompt.

El runtime del intérprete (`src/runtime/cmdos-app-crt0.s`) selecciona el mapa CC65 de Bank 0, guarda la página cero usada por CC65 e inicializa la BSS y su propia pila de C antes de llamar a `main`. Al salir, restaura esa porción de página cero (incluido el puntero a la pila de C del kernel), el puntero de la pila del procesador, `INIT_STATUS` y el mapa MMU. Escribe el valor de salida en `STATUS` y vuelve con `RTS`. El kernel conserva el resultado y el intérprete lo muestra con `STATUS`. Es un contrato de ejecución cooperativa de código nativo. La página cero se reutiliza por turnos, la pila de C de la aplicación tiene su propio espacio y la pila del procesador conserva la cadena de llamadas.

### NAVI y retorno desde un programa

- Mantener navi, edit.cmd, basimp.cmd, bascomp.cmd, basrun.cmd, play.cmd, run64.cmd y run128.cmd en la raíz configurada del sistema. La navegación parte de la unidad activa. F1 cambia de unidad, F2 crea carpeta, F3 visualiza SEQ, F4 abre EDIT, F5 copia, F6 elimina con confirmación y F7 abre el menú. Esc cancela. El árbol muestra los últimos siete niveles recorridos y las carpetas hijas. Se leen hasta 1024 entradas por directorio.
NAVI reemplaza a SHELL en el banco 0. Ctrl+W recupera SHELL. Al terminar un programa, incluso si se reanudó desde otra sesión, vuelve al gestor activo. NAVI muestra una barra multicolor al cargar un CMDP. Al regresar relee el directorio, conserva el índice de selección y quita las marcas.

Si M: está montado y tiene espacio, DIR M: muestra shell.cch y navi.cch a medida que se guardan en caché. DEL permite borrarlos. La siguiente carga desde la unidad del sistema los regenera. Estos archivos aceleran el cambio de gestor. Discard aparece solo cuando hay sesiones guardadas.

Escribe en la lista para buscar por el inicio del nombre. Arriba y abajo recorren las coincidencias. DEL borra un carácter, Tab acepta, Enter abre y Esc restaura la selección. Ctrl+R actualiza el directorio.

Pulsa Ctrl+F o elige F7 → File → Filter. Usa `*` para cualquier cantidad de caracteres y ? para uno, como en `*.bas` o `???.cmd`. Las carpetas siguen visibles. Cambiar el filtro quita las marcas. Ctrl+A marca solo archivos visibles. Vacía el campo o escribe `*` o `*.*` para ver todos los archivos. Esc cancela.

En NAVI pulsa Enter sobre un SEQ .bat para ejecutarlo en SHELL. F3 lo muestra y F4 lo edita. Tras el último lote anidado, pulsa una tecla para volver a NAVI. Se admiten los comandos internos y cinco externos, VER, CHKDSK, PLAY, RUN64 y RUN128. SHELL avisa y continúa si encuentra NAVI o aplicaciones interactivas como EDIT, COMPOSE o programas BASIC. Una ejecución nativa exitosa abandona CMD-OS.

Comprobar el byte 5 del CMDP incluso tras renombrarlo. $02 selecciona banco 1, $08 habilita lotes y $10 pausa la salida en NAVI independientemente de $04. Usar KRNL_BATCH_PUSH para BAT, KRNL_RUN_EXACT para nombres literales y KRNL_CHAIN para EDIT → BASCOMP → BASRUN → EDIT. KRNL_ARGS.style distinto de cero indica NAVI.

Enlazar ambos gestores con kernel.lbl. Recompilar BOOT, KERNEL, SHELL, NAVI y CMDP juntos. Validar tamaño y suma de control de CCH ($81). Ante fallos cargar desde la unidad del sistema. Proteger los demás tipos de archivo.

Reservar $05F7–$0713 para intercambio, $0714–$0793 para estado de NAVI y $0794–$07F4 para parámetros. NAVI usa $1000–$63FF del banco 1 para 1024 × 21 bytes solo mientras no corre un CMDP. El visor usa las zonas temporales del banco 0 descritas en el mapa.

Alinear NAME/CMD-OS F7 Menu a la derecha con un espacio final. Usar BASIC para .bas en EDIT. Filter y New folder usan la unidad actual sin selector. Redibujar solo celdas o filas modificadas dentro de una página.

Ejecutar pruebas automáticas de VICE solo en escritorio aislado con `powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools/test-vice.ps1 -Monitor build/test.mon`. Proporcionar un script de monitor que termine con quit. Reservar los lanzadores visibles para solicitudes explícitas.

- KRNL_PATH indica en x si el nombre estaba entre comillas. EDIT abre esos nombres literalmente aunque no tengan extensión. El visor SEQ lee por bloques y evita interpretar códigos de control como órdenes de pantalla.
- Tras un CD exitoso a una imagen D64, D71, D81, D80, D82, G64, G71 o NIB, NAVI presenta un directorio plano, sin árbol ni creación de carpetas. Enter sobre IMG solicita el montaje. Izquierda solicita salir de la imagen. Mientras esté montada en B:, b:. representa el disco de la imagen. KRNL_CD_SUFFIX ($4D) devuelve el sufijo de la ruta actual por unidad IEC. Los cambios externos al sistema no se detectan.

### Ejecución de PRG en NAVI

Enter identifica CMDP y p-code de CMD-OS BASIC por cabecera, independientemente de la extensión. Solo para archivos de tipo PRG sin cabecera reconocida se ofrece Run as con CMDP, BASIC (BASRUN), C64 (RUN64) y C128 (RUN128). Esc cancela. Se conserva el nombre exacto y la unidad. Los lanzadores nativos requieren IEC y salen de CMD-OS. Las carpetas, imágenes y archivos SEQ conservan su comportamiento.

NAVI da prioridad a .mus (PRG o SEQ) y abre PLAY. Enter abre fuentes .bas de tipo SEQ en EDIT, p-code en BASRUN y los demás SEQ en EDIT. Enter sobre .hlp abre la ayuda. F3 abre el visor SEQ. Ctrl+U vuelve a la página anterior incluso desde el final. Ctrl+D, Espacio o Enter avanzan y Esc cierra. El visor guarda 50 filas y relee el archivo para volver más atrás. PLAY comparte la lista de salida SID con COMPOSE. F7 pausa para elegir la dirección o None. Esc cancela la selección. Las teclas 1 a 6 alternan las voces y la marca M indica silencio. El menú y el estado del segundo SID ocupan 2 KiB antes reservados para archivos.

### Marcas y operaciones de NAVI

En Files, Espacio alterna la marca, Ctrl+A marca toda la lista cargada y Ctrl+L la limpia. Las marcas se asocian a índices del directorio actual y se descartan al releerlo. F5 copia los archivos marcados a la carpeta actual de otra unidad. F6 solicita una confirmación para todo el grupo. Sin marcas se conserva la operación individual.

En Folders, F5 copia la carpeta seleccionada, incluso vacía, y su árbol a otra unidad IEC con directorios. No se combinan carpetas existentes ni se sobrescriben archivos. Se admiten PRG, SEQ y USR. M: y las imágenes montadas solo admiten archivos. F6 solo elimina carpetas vacías.

El recorrido reutiliza la lista en bloques de 32 entradas por nivel y cierra el directorio antes de cada copia. Respeta los 63 caracteres de ruta de cada unidad. Al terminar, cancelar o fallar, intenta restaurar ambos directorios. Esc detiene el proceso entre elementos y se conservan las operaciones ya realizadas.

Pruebas locales del 26 de diciembre de 2026. En VICE se copiaron dos PRG marcados entre imágenes D71 temporales, se compararon con los originales y se borraron con una sola confirmación. En sim65 se probó el recorrido con servicios de disco simulados, incluyendo carpetas vacías, más de 32 entradas, conflictos, fallo de copia, cancelación y destinos planos. Falta validar el recorrido en SD2IEC y Pi1541 reales.

## Material de referencia del repositorio

- `examples/` contiene demostraciones independientes en C y sus `.prg` de VDC. `lorem128` y `vdc_real_40_columns` ensayan 40 columnas con el VDC. `spotlight128` desplaza una vista de 40 columnas. `vdc_blink`, `vdc_blink2` y `vdc_random_art` trabajan con atributos y VRAM. `mandala128` genera patrones de texto. Los `.bat` disponibles compilan ejemplos individuales.
- [`examples/example.c`](examples/example.c) es una demostración en C de la consola VDC de 80 columnas. Se puede compilar por separado con `cl65 -t c128 -O -o example-vdc.prg examples/example.c`.
- `examples/` conserva material de referencia en programas `.prg`, imágenes de disco y archivos comprimidos. El historial antiguo menciona `examples/KeystoneKapers.prg`, ausente del árbol actual.
- `examples/crazy-lander/`, `examples/lander-c128/` y `examples/quad/` se compilan por separado. `examples/common/` contiene rutinas de texto VDC para los ejemplos. El build de CMD-OS toma sus fuentes de `src/`.
- `examples/c128 bootsect.7z` contiene `bootsect.128`, de 256 bytes. El proceso de compilación genera su propio sector.
- `LICENSE` contiene la licencia MIT del repositorio. `.gitignore` excluye `build/` y los `.o`. Los scripts de Git trabajan sobre `main`. `bajar-cambios.ps1` usa `pull --rebase`; `subir-cambios.ps1` agrega todo el árbol antes de crear un commit y hacer push.

## Estado de integración del 30 de diciembre de 2026

- La versión de trabajo es 1.7.0. La ABI sigue en 1. Se amplió la cabecera interna de SHELL. Se conservan las cabeceras CMDP y BASIC y el formato de M:.
- La implementación residente de COPY, DEL, ERASE, REN y RENAME está en `src/apps/dos-files.h`. Los antiguos fuentes independientes `copy.c` y `fileops.c` se conservan fuera de la compilación. VER, MEM y HELP se cargan como CMDP.
- En VICE se verificaron DOS, CD, el directorio por unidad, NAVI, el retorno desde EDIT y HELLO, la creación de carpetas desde los editores, los comodines y el rechazo de un SHELL incompatible. La simulación de montaje usó una carpeta con extensión D64.
- Pendientes en equipos reales: probar montaje y salida de imágenes con SD2IEC y Pi1541, sesiones con NeoRAM Remix y ejecución con RUN128. Las sesiones con REU y el funcionamiento de RUN64 ya fueron confirmados por el usuario.

## NAVI en 1.7.0

Mantener el soporte de Ultimate dentro de NAVI. Leer $DF1D sin escribir. Cargar 1541u2.drv solo al elegir la opción. Generarlo como SEQ con relleno y comprobar tamaño y suma de control. Conservar el original bajo ROM del banco 1 en $E000–$F77F (47 × 128 bytes en esta compilación). Ejecutar una copia en $1000 y reconstruir el directorio al regresar. Reservar la caché mientras NAVI esté residente. Evitar toda dependencia de M: para esta operación.

Usar UCI Control $29 con direcciones efectivas. Excluir direcciones duplicadas, dispositivos que no sean disqueteras y unidades apagadas. Volver a consultar antes de DOS $23/$24 y enviar siempre un ID explícito de 8 a 11. Mantener los nombres UCI en ASCII y convertir solo para mostrarlos. En VICE se simularon paquetes de directorio, selección, montaje, expulsión y desaparición de una unidad. Probar en el cartucho real a 2 MHz, incluida la recuperación de A: sin memoria expandida.

Para las carpetas IEC usar la cabecera del explorador Pi1541 o la respuesta de partición nativa G-P de SD2IEC tras cerrar el directorio. Una disquetera emulada por Ultimate no implica acceso a las carpetas del cartucho por IEC.

## Orden de evolución propuesto

1. Corregir las asignaciones de teclas que presenten problemas en la C128 real.
2. Evaluar qué otras funciones podrían enlazarse como bibliotecas de CMDP.
3. Probar los lotes con más aplicaciones de banco 1 antes de optimizarlos.
4. Probar el intercambio de sesiones con GeoRAM en una C128 real y evaluar el tiempo de espera.
5. Verificar la detección de NeoRAM Remix y el funcionamiento de M: en una C128 física. En VICE se probaron los dos idiomas sin expansión, con GeoRAM de 512 KiB y 2 MiB, y con REU de 128 KiB y 16 MiB.
6. Probar RUN128 en una C128 real y verificar RUN128 y RUN64 con nombres entre comillas que contengan espacios y otros caracteres admitidos.
7. Comparar los eventos y escrituras al SID de PLAY con un reproductor histórico. Usar los ejemplos para detectar diferencias de ritmo y timbre. Conservar el original durante la vista previa y documentar la simplificación de la exportación desde la grilla.

## Antecedentes históricos

Las cifras, los mapas de memoria, los idiomas y las pruebas siguientes corresponden a las etapas indicadas. Para desarrollar, usar los contratos vigentes descritos arriba.

### Historial de trabajo

1. Los commits `3c6e15a` y `aa08ad1` establecieron el arranque desde D64, la consola VDC de 80 columnas y la ejecución de aplicaciones externas CMDP. `92c5b9b` consolidó los fuentes del repositorio.
2. Se confirmó la arquitectura del proyecto. El kernel y el intérprete quedan residentes en Bank 0. Las aplicaciones pequeñas usan una reserva temporal en Bank 0 y las grandes usarán Bank 1. Ambos bancos deben poder llamar a la misma API del kernel. `RUN` ejecuta una aplicación por vez y retoma el intérprete al terminar.
3. Se detectó un solapamiento entre la ventana CMDP inicial y la pila de C del intérprete. Al probar `mem.cmd` en VICE también se encontró que la primera reserva de pila de la aplicación quedaba bajo ROM con el mapa activo de CC65. El mapa actual coloca las dos pilas en RAM visible, en reservas distintas.
4. Se incorporó `mem.cmd`, generado a partir del mapa de enlace de `boot.prg`. Muestra los rangos inclusivos, el tamaño en KiB de cada segmento, el total asignado y la RAM libre sin asignar dentro del mapa de CMD-OS.
5. Se corrigió la cabecera de `DIR` para mostrar el nombre, el ID y el tipo DOS. En VICE se verificó `"cmd-os" co 2a`, junto con el listado de archivos.
6. Se amplió el área CMDP a 24 KiB (`$5000–$AFFF`). Se recompilaron `hello.cmd` y `mem.cmd` para la nueva dirección. La pila CMDP quedó en `$B000–$B7FF` y la del intérprete en `$B800–$BFFF`. En VICE ambas aplicaciones se ejecutaron y volvieron al prompt. El último listado revisado mostró 36,44 KiB asignados y 4,70 KiB libres para ampliar CMD-OS (`$3D32–$4FFF`). Estas cifras se recalculan en cada compilación.
7. Se añadió `edit.cmd` como primer programa de Bank 1, junto con el puente MMU y los servicios TUI residentes. En VICE se abrió un SEQ de 33.792 bytes, se añadió un carácter al final y se verificaron los 33.793 bytes de la copia guardada. Al salir, el intérprete retomó el control y `dir` mostró ambos archivos.
8. Se adoptó el color de texto del arranque de BASIC 7.0 en el VDC, se agregaron bordes simples y menús desplegables, y se movió el nombre del documento a la barra de estado. El guardado propone el nombre actual y usa un temporal y un respaldo al reemplazar un archivo. Se redujo el redibujado al editar.
9. Se amplió el área de edición a las 80 columnas del VDC y a 21 filas visibles, desde la primera fila debajo del menú. Las líneas largas se ajustan visualmente a la siguiente fila sin agregar un salto al archivo.
10. F7 abre el menú. **Archivo → Nuevo** vuelve a un documento en blanco y sin nombre. **Archivo → Salir** vuelve al intérprete. Ambas opciones piden confirmación si hay cambios sin guardar.
11. El intérprete conserva `RUN` y permite iniciar un CMDP escribiendo solo su nombre, con o sin `.cmd`. Los comandos internos tienen prioridad.
12. Se incorporó un selector de archivos reutilizable en el kernel. El editor lista los SEQ de la unidad activa cuando se presiona Enter con el nombre vacío. Se adoptó esta regla para los futuros diálogos de archivo de CMD-OS y se actualizó el resumen ejecutivo del README.

13. Se verificaron en VICE el autoboot D71 con una 1571, el prompt en VDC a 2 MHz, la carga de HELLO, MEM y EDIT y el aviso de apagado de EXIT. MEM informa ambos bancos con los dos totales en una fila por banco. DIR muestra los KiB por archivo y los totales utilizado y libre. El intérprete omite los avisos de ejecución y finalización al lanzar un CMDP.

14. Se separó el intérprete por ABI 1, se unificaron las ventanas CMDP y se agregó la reserva de RAM declarada a la cabecera v1. El swap guarda ese rango y se probó en VICE con texto sin guardar.
15. `M:` pasó a bloques de 512 bytes. En una REU de 128 KiB se probaron diez archivos y una sesión suspendida. También se verificó la capacidad útil de 16 MiB y la recuperación de bloques con `DEL`.
16. Se incorporaron patrones y opciones a `COPY`, `REN`, `DEL` y `DIR`. Se verificaron en VICE los atajos de edición y navegación, el portapapeles, los cuadros de Ayuda y Acerca de, y las tres pantallas de `HELP`.

17. Se incorporaron las ediciones inglesa y española. En VICE se verificaron el arranque, el formateo de M:, HELP y la ayuda de EDIT en ambas. También se verificaron el rechazo de un CMDP del otro idioma y la reanudación de EDIT en la edición inglesa.

18. Se amplió la ventana de Bank 1 a 44 KiB y la de Bank 0 a 17,25 KiB, con inicio alineado a página en `$7300`. Se recompilaron ambas ediciones. En VICE se abrió y reanudó un documento de 31 KiB, se comprobó el nuevo mapa de Bank 0 en `MEM` y se verificó el video inverso de la selección de `EDIT`.

19. Se separaron `BOOT`, `KERNEL` y `SHELL`. En VICE se comprobó el logo, el avance de la barra hasta cargar el intérprete y el sondeo de IEC 8–11. El arranque muestra la VRAM de 16 o 64 KB y la REU en KB por debajo de 1 MB o en MB a partir de 1 MB. También se verificó la alineación de `DIR` en IEC y M:.

### Estado de la publicación del 7 de diciembre de 2026

- BASIC y BASRUN se ejecutan en el banco 1. BASIC comparte el editor de código de EDIT y guarda p-code versionado en PRG. En el menú **Run**, Compilar y Ejecutar usan el mismo flujo de guardado. BASIC reemplaza un PRG existente después de escribir el nuevo y, al cerrar un aviso de compilación, lleva el cursor a la línea con error. Los discos del sistema incluyen los ejemplos originales `circuit.bas` y `sky-arc.bas`.
- El intérprete busca los nombres sin extensión como `.bat`, `.cmd` y `.prg`. Un prefijo como `A:COMPOSE` conserva la unidad activa y los PRG de BASIC se ejecutan mediante BASRUN. RUN128 y RUN64 siguen lanzando programas nativos. DEL muestra cada nombre coincidente y su resultado. La etiqueta de M: es **Expanded Memory**.
- HELP tiene siete páginas temáticas en ambos idiomas. PLAY pasó al banco 1 con un búfer de 33 KiB y conserva la salida al volver. Se verificaron en VICE las barras mono y estéreo, la compilación y ejecución de BASIC, la continuación de lotes, los prefijos de unidad, el borrado con comodines y la navegación de HELP.
- Queda pendiente probar RUN128 en una C128 real, verificar de extremo a extremo los nombres nativos entre comillas, comparar la temporización y modulación del SID con reproductores históricos y definir el préstamo de recursos entre bancos.

### CMD-OS 1.0.0 y pendientes

- La versión 1.0.0 incluye CHKDSK para IEC y M:, los controladores opcionales de REU y GeoRAM y los seis lanzadores de VICE. Ambas ediciones arrancan sin cargar controladores de expansión cuando no responde hardware compatible.
- En VICE se verificaron el controlador elegido por cada lanzador, el formato de M:, la copia de ida y vuelta de un archivo comprobada por hash y CHKDSK en ambas expansiones emuladas. Sigue pendiente la prueba física con NeoRAM Remix.
- Los lanzadores GeoRAM usan 4 MiB por defecto y los de REU usan 16 MiB. Ambos montan el disco musical en B: y habilitan el segundo SID en `$D420`.
- VICE verificó F7 y la recuperación de un documento sin guardar mediante Alt+Tab con la TUI enlazada estáticamente.
- CLR/HOME salta al inicio en EDIT y COMPOSE. Ctrl+U y Ctrl+D aparecen en ambos menús. COMPOSE permite saltar de página entre patrones. EDIT usa el mismo menú Edit para texto y fuentes BASIC. Una línea separa la navegación por documento de Page up y Page down. En EDIT y BASIC, Marcar F5 encabeza el grupo de Copiar, Cortar y Pegar.
- En BASIC, Ctrl+E compila, guarda y ejecuta inmediatamente si se generó el PRG. Ctrl+B conserva el aviso de éxito. `PRINT` vuelve a la columna 0 al cambiar de fila. Un punto y coma al final conserva la posición para la próxima impresión.
- El [manual ilustrado de la versión 1.0.0](doc/CMD-OS_1.0.0_User_Manual.pdf) se conserva en inglés como referencia histórica.
