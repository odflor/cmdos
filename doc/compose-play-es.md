# Manual de COMPOSE y PLAY

[English manual](compose-play.md)

COMPOSE es un tracker SID de banco 1 para la pantalla de 80 columnas del C128. PLAY también se ejecuta en el banco 1. Las ediciones española e inglesa comparten los mismos archivos.

## De la partitura a la grilla

En una partitura seguís la música de izquierda a derecha. En COMPOSE el tiempo baja por la pantalla. Cada columna es una voz, como una línea instrumental de la partitura. Dos notas en la misma fila y en columnas distintas empiezan juntas. Para un acorde de tres notas, usá tres columnas de la misma fila.

Cada fila equivale a una semicorchea. Para transcribir un compás de 4/4, contá 16 filas por compás.

| Figura | Filas |
|---|---:|
| Semicorchea | 1 |
| Corchea | 2 |
| Negra | 4 |
| Blanca | 8 |
| Redonda | 16 |

Escribí la nota en la primera fila de su duración. Las celdas `...` sostienen la nota anterior de esa voz. Otra nota la reemplaza y **Espacio** pone un corte (`===`). Para escribir un silencio después de una nota, poné el corte al comienzo del silencio. **DEL** borra el evento y deja la celda como `...`.

### Escribí y escuchá tu primer compás

1. Ejecutá `compose`. El cursor comienza en la fila `0001`, en la voz `SID1-1`, con octava 4.
2. Introducí cuatro negras, Do, Re, Mi y Fa, con las teclas de la tabla. Después de cada nota el cursor baja una fila. Pulsá **↓** tres veces para llegar al próximo comienzo.

   | Fila | Tecla | Resultado |
   |---|---|---|
   | 0001 | Z | Do 4 (`C-4`) |
   | 0005 | X | Re 4 (`D-4`) |
   | 0009 | C | Mi 4 (`E-4`) |
   | 0013 | V | Fa 4 (`F-4`) |
   | 0017 | Espacio | Corta el Fa al terminar el compás |

3. Pulsá **F5** o elegí **F7 → Tema → Escuchar**. Pulsá **Esc** para volver.
4. Guardá con **F3** y escribí `escala`. Desde CMD-OS, ejecutá `play escala` para escuchar el archivo guardado.

Un **patrón** contiene 32 filas, que equivalen a dos compases de 4/4. El **orden** indica qué patrón suena en cada posición de la canción. Si asignás el mismo patrón a dos posiciones, las dos comparten las notas y cualquier edición se escucha en ambas.

Para ajustar una duración, poné el cursor en la nota de la voz que querés editar. **Tema → Alargar** (**Ctrl+I**) inserta una fila vacía debajo y desplaza las notas y cortes siguientes de esa voz. **Tema → Acortar** (**Ctrl+K**) quita una fila vacía por pulsación. Cuando encuentra una nota o un corte en la fila de abajo, se detiene. Estos atajos pueden cruzar patrones y separan una posición de sus copias si el patrón está compartido. Las otras voces y los subtítulos conservan sus filas.

### Segundo SID

Para configurar la vista previa, abrí **F7 → Tema → Salida SID**. Elegí **Ninguno** o la dirección del segundo SID con las flechas y confirmá con **Enter**. **Esc** conserva la selección anterior.

Durante **Escuchar**, pulsá **1–6** para apagar o prender cada voz. **1–3** controlan el primer SID y **4–6** el segundo, si está habilitado. Para escuchar una voz sola, apagá las demás. Cada vista previa comienza con todas las voces habilitadas.

Las columnas `SID2-1`, `SID2-2` y `SID2-3` se guardan en el archivo `.str`. COMPOSE crea ese archivo al guardar, incluso si dejaste vacías esas columnas. PLAY muestra seis barras cuando encuentra el `.str`, y las del segundo SID se mueven cuando esas voces tienen notas. Para oírlas, indicá la dirección del segundo SID, por ejemplo `play escala d420`.

## Componer y editar

En **Abrir** y **Guardar**, la unidad aparece antes del nombre. Pulsá **F2** para elegirla antes de escribir. **F1** abre la lista de la unidad seleccionada. También podés abrirla con **Enter** si el nombre está vacío.

Desde la grilla, **Ctrl+Y** o **Alt+Tab** abre el menú de sesiones si la REU está montada como **M:**. Elegí **Intérprete** para suspender COMPOSE y volver a la consola, o elegí otra sesión para reanudarla.
El menú identifica cada sesión por el nombre del ejecutable y un número de ranura, por ejemplo `compose0` o `edit0`.

Las filas se numeran de forma continua en todo el tema. Al llegar a la última fila, pulsá **Abajo** para agregar un patrón vacío de 32 filas. Las flechas permiten cruzar de un patrón a otro.

Usá `compose enola-gay` o `compose enola-gay.mus` para abrir un tema de la unidad activa al arrancar. COMPOSE busca los archivos `.str` y `.wds` con el mismo nombre base en esa unidad.

Escribí `compose`. Con **F7** abrís los menús **Archivo**, **Tema** y **Ayuda**. Izquierda y derecha cambian de menú, arriba y abajo eligen la opción, Enter la ejecuta y Esc cancela. Los atajos aparecen en los menús. La barra de estado muestra el tema y los mensajes.

- **F1** abre, **F3** guarda, **F2/F4** van al inicio y al final del tema, y **F6/F8** van a la primera y última pista de la fila. **Ctrl+U** retrocede 16 filas y **Ctrl+D** avanza 16 filas, pasando de un patrón al siguiente según el orden del tema. Ambos atajos están en **F7 → Tema**.
- Las flechas mueven el cursor. `Z S X D C V G B H N J M` introduce las notas cromáticas de Do a Si. `<` y `>` cambian la octava. Espacio inserta un corte y DEL borra la celda. Una celda `...` deja continuar la nota anterior.
- `+` y `-` ajustan el tempo. En **Tema → Orden**, `0` a `7` asignan el patrón actual, `+` agrega una posición al final y `-` quita la última si está seleccionada. `[` y `]` recorren el orden.
- **Tema → Forma de onda** abre una lista de formas para la voz seleccionada. Elegí triangular, sierra, pulso o ruido con las flechas y confirmá con Enter. Esc conserva la forma anterior.
- **F5** y **Tema → Escuchar** reproducen desde el comienzo. El menú **Tema** también muestra los atajos de inicio y fin de fila (**F6/F8**) y de zona (**F2/F4**, los extremos del tema).

## Archivos SIDPlayer y karaoke

La grilla admite hasta 512 filas, repartidas en 16 posiciones de 32 filas, con hasta 16 patrones distintos y notas entre Do 0 y Si 7. En **Tema → Orden**, Izquierda y Derecha permiten elegir cualquiera de los patrones de la posición actual.

**Archivo → Guardar** escribe el conjunto histórico en archivos **PRG**. `.mus` guarda las voces 1 a 3, `.str` las voces 4 a 6 y `.wds` la letra, todos con el mismo nombre base. Conservá juntos los tres archivos. El tempo exportado se aproxima al jiffy de Sidplayer más cercano, con un mínimo de aproximadamente 56 BPM.

**Tema → Subtítulo** agrega hasta 40 caracteres PETSCII en la posición actual del orden y su fila. Enter confirma, F2 quita la señal y Esc cancela. Guardá una señal vacía para limpiar la línea durante la reproducción. Un tema puede contener 24 señales.

**F1** abre un `.mus` de SIDPlayer. Con el nombre vacío, Enter abre el selector de archivos `.mus` de tipo PRG. Un nombre sin extensión recibe `.mus`. Esc cancela el cuadro o el selector. Para guardar con otro nombre, elegí **Archivo → Guardar como**.

Al importar un tema histórico a la grilla, las notas se ajustan a semicorcheas y algunas interpretaciones, efectos y cambios de tempo pueden perderse. Si el tema excede las 512 filas, COMPOSE importa las primeras 512 y muestra un aviso. **Tema → Escuchar** reproduce el original completo mientras no hagas cambios en la grilla. COMPOSE pide confirmación antes de reemplazar el original importado con la versión de la grilla. Si hubo un error de recuperación durante el guardado, revisá los archivos `cmus-bak.*`. La operación necesita espacio para los tres temporales.

## PLAY y visualización

```text
play demo
play b:demo.mus d420
play m:demo.mus mono
```

PLAY reproduce archivos SIDPlayer históricos. Busca archivos `.str` y `.wds` con el mismo nombre base y muestra la letra de WDS simple al llegar a las señales de la música. El motor interpreta notas, pausas, ligaduras, tempo, envolvente, formas de onda, repeticiones y llamadas a frases, entre otros comandos. La compatibilidad de audio con Enhanced Sidplayer es parcial. Algunos comandos de modulación, duraciones y cuadros WDS gráficos quedan pendientes. La grilla conserva una forma de onda por voz y usa una envolvente fija en la vista previa. Guardá los originales aparte si querés conservar todos los cambios de instrumento.

`PLAY` muestra las barras y el subtítulo debajo del comando sin limpiar la consola. Un tema SIDPlayer con `.str` muestra seis barras y un tema con solo `.mus` muestra tres. Las barras estiman la actividad de cada voz y suben al comenzar una nota. **Esc** o **STOP** detiene el tema. El audio sale por el primer SID en `$D400` por defecto. Para habilitar el segundo, indicá su dirección con `d420`, `d440`, `d460`, `d480`, `d4a0`, `d4c0`, `d4e0` o `de00`.

Los lanzadores de VICE montan `music.d71` en la unidad 9 (**B:**) y habilitan el segundo SID en `$D420`. Probá `play b:canon-in-d d420` o `play b:when-a-man d420`. Los nombres en disco respetan el límite de 16 caracteres y mantienen juntos los archivos de cada tema.

PLAY admite hasta 33 KiB y COMPOSE hasta 16 KiB para la suma de los archivos `.mus`, `.str` y `.wds` de un tema. Los nombres siguen las reglas de CMD-OS y admiten 16 caracteres contando la extensión.

Referencia del formato: [Sidplayer Music File Contents, de Dick Thornton](https://svn.code.sf.net/p/vice-emu/code/testprogs/vsid/sidplayer/filestru2.txt).
