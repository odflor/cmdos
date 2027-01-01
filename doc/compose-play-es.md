# Manual de usuario de COMPOSE y PLAY

COMPOSE es un editor musical de tipo tracker para las 80 columnas de la C128. Tanto COMPOSE como PLAY se ejecutan en el banco 1.

## De la partitura a la grilla

En una partitura lees de izquierda a derecha. En COMPOSE, el tiempo avanza de arriba abajo. Cada columna corresponde a una voz, como la parte de un instrumento en la partitura. Las notas de una misma fila empiezan juntas. Para escribir un acorde de tres notas, usa tres columnas en la misma fila.

Cada fila dura una semicorchea. En un compás de 4/4 hay 16 filas.

| Figura | Filas |
|---|---|
| Semicorchea | 1 |
| Corchea | 2 |
| Negra | 4 |
| Blanca | 8 |
| Redonda | 16 |

Escribe la nota en la primera fila de su duración. Las celdas `...` prolongan la nota anterior de esa voz. Otra nota la sustituye. **Espacio** inserta un corte (`===`). Para escribir un silencio, coloca el corte donde debe empezar el silencio. **DEL** borra el evento y deja la celda en `...`.

### Escribe y escucha tu primer compás

1. Ejecuta `compose`. El cursor aparece en la fila `0001`, voz `SID1-1`, con la octava 4 seleccionada.
2. Escribe cuatro negras, do, re, mi y fa. El cursor baja una fila al escribir cada nota. Pulsa **Abajo** tres veces más para llegar al inicio de la siguiente.

   | Fila | Tecla | Resultado |
   |---|---|---|
   | 0001 | Z | Do4 (`C-4`) |
   | 0005 | X | Re4 (`D-4`) |
   | 0009 | C | Mi4 (`E-4`) |
   | 0013 | V | Fa4 (`F-4`) |
   | 0017 | Espacio | Corta el fa al terminar el compás |

3. Pulsa **F5** o elige **F7 → Song → Preview**. Pulsa **Esc** para volver.
4. Guarda con **F3** y escribe `scale`. Sal con **Ctrl+W** y ejecuta `play scale` en CMD-OS.

Un **patrón** contiene 32 filas, equivalentes a dos compases de 4/4. La **secuencia** (Order) indica qué patrón suena en cada posición. Si asignas el mismo patrón a dos posiciones, los cambios que hagas en él se escucharán en ambas.

Para ajustar la duración, sitúate sobre la nota en la voz deseada. **Song → Extend** (**Ctrl+I**) inserta una fila vacía debajo y desplaza las notas y cortes posteriores de esa voz. **Song → Shorten** (**Ctrl+K**) quita una fila vacía por pulsación hasta encontrar una nota o un corte. Estas operaciones pueden cruzar el límite entre patrones y crear copias independientes de patrones compartidos. Las demás voces y la letra conservan sus filas.

### Segundo SID

Abre **F7 → Song → SID output**. Elige **None** o la dirección del segundo SID con las flechas y pulsa **Enter**. **Esc** conserva la selección anterior. Esta opción afecta a la edición, la escucha y la exportación.

Durante **Preview**, pulsa **1–6** para silenciar o reactivar cada voz. **1–3** controlan el primer SID y **4–6** el segundo cuando está habilitado. Para escuchar una voz por separado, silencia las demás. Cada escucha empieza con todas las voces activas.

Las columnas `SID2-1`, `SID2-2` y `SID2-3` se guardan en el archivo `.str`. Con **None**, la opción inicial, COMPOSE muestra y reproduce tres voces y guarda solo .mus y .wds. Si ya existe un .str, usa **Save as** con otro nombre. Al elegir una dirección vuelven a aparecer las notas ocultas que siguen en memoria y se habilitan seis voces. PLAY muestra seis barras si encuentra el .str. Las del segundo SID se mueven cuando hay notas en esas voces. Para oírlas, indica la dirección, por ejemplo `play scale d420`.

## Composición y edición

El menú **Song** agrupa **Page up** y **Page down**. Al final encontrarás **Extend** (Ctrl+I) y **Shorten** (Ctrl+K).

En **Open** y **Save**, la unidad aparece antes del nombre. **F1** cambia de unidad desde el nombre o la lista. **Tab** alterna entre ambos. **F2** crea una carpeta si la unidad lo permite. Pulsa **Enter** sobre `/carpeta` para entrar o sobre una entrada con `@` para montar una imagen. **Izquierda** sube un nivel o sale de la imagen. Usa **Tab** para escribir un nombre en esa carpeta. **Enter** con el nombre vacío abre la lista.

Pulsa **Ctrl+W** para salir de COMPOSE. Si la memoria expandida está montada como **M:**, **Ctrl+Y** o **Alt+Tab** abre el menú de sesiones desde la grilla. Elige **Shell** para suspender COMPOSE y volver al intérprete o selecciona otra sesión para reanudarla.
Cada sesión se identifica por el ejecutable y un número, por ejemplo `compose0` o `edit0`.

Las filas se numeran de forma continua. En la última fila, pulsa **Abajo** para añadir un patrón vacío de 32 filas. Las flechas permiten pasar de un patrón al siguiente.

Usa `compose enola-gay` o `compose enola-gay.mus` para abrir una canción de la unidad activa al iniciar. COMPOSE carga la letra asociada. Para importar las voces estéreo, selecciona la dirección del segundo SID antes de abrir con **F1**. Si abriste en mono, vuelve a abrir el tema para importar el .str.

Escribe `compose`. **F7** abre los menús **File**, **Song** y **Help**. Izquierda y Derecha cambian de menú, Arriba y Abajo seleccionan una opción, Enter la activa y Esc cancela. Los menús muestran los atajos. La barra de estado muestra el tema y los mensajes.

- **F1** abre y **F3** guarda. **F2/F4** van al inicio y al final del tema. **F6/F8** van a la primera y última voz de la fila. **Ctrl+U** retrocede 16 filas y **Ctrl+D** avanza 16, incluso entre patrones de la secuencia. Ambas opciones están en **F7 → Song**.
- Usa las flechas para moverte. `Z S X D C V G B H N J M` introducen las notas cromáticas de do a si. `<` y `>` cambian la octava. Espacio corta la nota, DEL borra la celda y `...` prolonga la nota anterior.
- `+` y `-` cambian el tempo. En **Song → Order**, las teclas `0` a `7` asignan patrones. `+` añade una posición y `-` elimina la última si está seleccionada. Usa `[` y `]` para recorrer la secuencia.
- **Song → Waveform** abre la lista de formas de onda de la voz seleccionada. Elige triangular, diente de sierra, pulso o ruido con las flechas y pulsa Enter. Esc conserva la forma anterior.
- **F5** y **Song → Preview** reproducen desde el inicio. **Song** también muestra los atajos de inicio y fin de fila (**F6/F8**) y de canción (**F2/F4**).

## Archivos SIDPlayer y karaoke

La grilla admite 512 filas en 16 posiciones de 32 filas, hasta 16 patrones distintos y notas de C0 a B7. En **Song → Order**, usa Izquierda y Derecha para elegir cualquier patrón en la posición actual.

**File → Save** guarda el conjunto histórico como archivos **PRG**. El archivo `.mus` contiene las voces 1–3, `.str` las voces 4–6 y `.wds` la letra. Conserva los archivos juntos con el mismo nombre base. La exportación redondea el tempo al intervalo de reloj (jiffy) más cercano de SIDPlayer, con un mínimo de unos 56 pulsos por minuto.

**Song → Subtitle** asocia hasta 40 caracteres PETSCII a la posición y fila actuales. Enter confirma, F2 elimina la marca y Esc cancela. Guarda una marca vacía para borrar la letra de la pantalla durante la reproducción. Cada tema admite 24 marcas.

**F1** abre un `.mus` de SIDPlayer. Con el nombre vacío, Enter muestra los archivos PRG con extensión `.mus`. Si omites la extensión, se añade `.mus`. Esc cancela el diálogo o la lista. Para cambiar el nombre, usa **File → Save as**.

Al importar, COMPOSE ajusta las notas a filas de semicorchea. Pueden perderse articulaciones, efectos y cambios de tempo. Si el tema supera las 512 filas, importa las primeras 512 y muestra un aviso. **Song → Preview** reproduce el original completo hasta que edites la grilla. COMPOSE pide confirmación antes de sustituir el original por la versión de la grilla. Se necesita espacio para tres archivos temporales. Si falla la recuperación automática, revisa los archivos `cmus-bak.*`.

## PLAY y el visualizador

```text
play demo
play b:demo.mus d420
play m:demo.mus mono
```

PLAY lee archivos históricos de SIDPlayer y busca los archivos `.str` y `.wds` con el mismo nombre base. Muestra la letra WDS en texto cuando la canción lo indica. Reproduce notas, silencios, ligaduras, tempo, envolventes, formas de onda, repeticiones y llamadas a frases, entre otras instrucciones. La compatibilidad con Enhanced Sidplayer es parcial. Quedan sin soporte algunas modulaciones, variantes de duración y pantallas gráficas WDS. La grilla conserva una forma de onda por voz y usa una envolvente fija en la escucha previa. Guarda los originales por separado para conservar todos los cambios de instrumento.

PLAY muestra las barras y la letra debajo del comando sin borrar la consola. Con un archivo `.str` asociado aparecen seis barras. Con solo `.mus` aparecen tres. Las barras estiman la actividad de cada voz y alcanzan su máximo al comenzar la nota. Pulsa **1–3** para silenciar una voz del primer SID o **4–6** para el segundo. Una **M** indica una voz silenciada. Pulsa el mismo número para reactivarla. Con un tema estéreo, pulsa **F7** para pausar, elige una dirección o **None** con las flechas y pulsa **Enter** para continuar. **Esc** en el menú conserva la salida anterior. Se mantienen las voces silenciadas. Pulsa **Esc** o **STOP** durante la reproducción para detenerla. La salida inicial es el primer SID en `$D400`. Para activar el segundo, indica su dirección como `d420`, `d440`, `d460`, `d480`, `d4a0`, `d4c0`, `d4e0` o `de00`.

Los scripts de VICE montan `music.d71` en el dispositivo 9 (**B:**) y activan el segundo SID en `$D420`. Prueba `play b:canon-in-d d420` o `play b:when-a-man d420`. Los nombres respetan el límite de 16 caracteres y los archivos asociados de cada canción se mantienen juntos.

PLAY admite hasta 30,75 KiB y COMPOSE hasta 12 KiB en total al sumar `.mus`, `.str` y `.wds`. Los nombres siguen las reglas de CMD-OS y admiten 16 caracteres, incluida la extensión.

Referencia del formato en inglés · [Sidplayer Music File Contents, de Dick Thornton](https://svn.code.sf.net/p/vice-emu/code/testprogs/vsid/sidplayer/filestru2.txt).
