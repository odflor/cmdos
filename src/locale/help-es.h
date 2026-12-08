#define HELP_COMMANDS \
    "Command-OS - CONSOLA Y UNIDADES\r\n" \
    "\r\n" \
    "A: a D: seleccionan IEC 8 a 11. M: selecciona Expanded Memory.\r\n" \
    "Antepon la unidad al comando externo, por ejemplo A:COMPOSE tema.\r\n" \
    "El prefijo indica donde cargar el ejecutable y conserva la unidad activa.\r\n" \
    "Usa . o .: para referirte a la unidad activa. Ejemplo: DIR .\r\n" \
    "F3 recupera el ultimo comando para editarlo.\r\n" \
    "\r\n" \
    "CLS limpia la pantalla. VER muestra la version.\r\n" \
    "MEM muestra el mapa de memoria. STATUS muestra el ultimo codigo de salida.\r\n" \
    "HELP o la tecla HELP abre esta guia.\r\n" \
    "EXIT verifica si hay sesiones suspendidas antes de salir.\r\n"

#define HELP_FILES \
    "Command-OS - ARCHIVOS\r\n" \
    "\r\n" \
    "DIR [unidad:][patron] [/B] [/W] [/P]\r\n" \
    "  /B nombres, /W columnas, /P pausa entre paginas.\r\n" \
    "COPY [unidad:]origen [[unidad:]destino]\r\n" \
    "  Copia PRG, SEQ y USR. Si el destino es una unidad, conserva el nombre.\r\n" \
    "  Ejemplo: COPY *.txt M: copia los archivos coincidentes a M:.\r\n" \
    "  Si ya existe el destino, conserva ese archivo.\r\n" \
    "REN [unidad:]origen destino renombra archivos en la misma unidad.\r\n" \
    "  Ejemplo: REN M:*.txt *.bak\r\n" \
    "DEL [unidad:]patron [/P] o ERASE [unidad:]patron [/P]\r\n" \
    "  Muestra cada nombre y su resultado. /P confirma cada archivo.\r\n" \
    "  DEL * y DEL *.* piden confirmacion antes de borrar las coincidencias.\r\n" \
    "CHKDSK unidad: revisa y repara discos IEC o M:. Usa . para la unidad activa.\r\n" \
    "  La validacion DOS puede descartar archivos que quedaron abiertos.\r\n" \
    "* coincide con varios caracteres. ? coincide con uno.\r\n"

#define HELP_PROGRAMS \
    "Command-OS - PROGRAMAS Y LOTES\r\n" \
    "\r\n" \
    "RUN [unidad:]nombre [args] o escribe solo el nombre.\r\n" \
    "Sin extension busca .bat, .cmd y .prg, en ese orden.\r\n" \
    "Si el PRG tiene cabecera CMD-OS BASIC, se ejecuta con BASRUN.\r\n" \
    "BASRUN [unidad:]nombre[.prg] ejecuta BASIC compilado. Esc lo detiene.\r\n" \
    "\r\n" \
    "Guarda los lotes como archivos SEQ con extension .bat.\r\n" \
    "Los lotes admiten ECHO, REM, PAUSE, GOTO, CALL, IF y SHIFT.\r\n" \
    "Usa %0 a %9 para argumentos y @ para ocultar una linea del eco.\r\n" \
    "Un lote puede ejecutar un PRG BASIC por nombre. Enter reanuda el lote.\r\n" \
    "\r\n" \
    "RUN128 y RUN64 salen de CMD-OS para ejecutar un PRG nativo.\r\n" \
    "RUN128 [unidad:]archivo [BASIC|direccion decimal] usa el modo C128.\r\n" \
    "RUN64  [unidad:]archivo [BASIC|direccion decimal] usa el modo C64.\r\n" \
    "Usa comillas para nombres nativos con espacios: RUN64 B:\"mi juego.prg\".\r\n"

#define HELP_EDIT \
    "Command-OS - EDIT Y DIALOGOS DE ARCHIVO\r\n" \
    "\r\n" \
    "EDIT [archivo] abre un SEQ. Extension por defecto: .txt. Limite: 31 KiB.\r\n" \
    "F7 abre los menus. Usa flechas, Enter para elegir y Esc para cerrar.\r\n" \
    "F1 Abrir y F3 Guardar. Archivo > Nuevo limpia el editor tras confirmar.\r\n" \
    "Archivo > Guardar como permite cambiar de nombre o unidad.\r\n" \
    "F2/F4: inicio y fin del documento. F6/F8: inicio y fin de la fila.\r\n" \
    "Ctrl+U/Ctrl+D: pagina anterior/siguiente. Tab inserta cuatro espacios.\r\n" \
    "CLR/HOME va al inicio en EDIT, BASIC y COMPOSE.\r\n" \
    "F5 marca el inicio de la seleccion. Esc cancela la marca.\r\n" \
    "Ctrl+C/Ctrl+X/Ctrl+V: copiar, cortar y pegar. Portapapeles: 512 bytes.\r\n" \
    "\r\n" \
    "En los dialogos, F2 cambia la unidad y F1 muestra sus archivos.\r\n" \
    "Enter con el nombre vacio tambien abre el selector. Esc cancela.\r\n" \
    "Guardar propone el nombre y la unidad actuales.\r\n" \
    "Abrir y Guardar muestran una barra de progreso multicolor.\r\n"

#define HELP_BASIC \
    "Command-OS - BASIC Y BASRUN\r\n" \
    "\r\n" \
    "BASIC [archivo.bas] edita fuentes SEQ. Extension por defecto: .bas.\r\n" \
    "Guarda con F3 para dar nombre a una fuente nueva antes de compilar.\r\n" \
    "Ctrl+U/Ctrl+D retroceden o avanzan una pagina en el editor.\r\n" \
    "F7 > Run > Compilar (Ctrl+B) genera un .prg de p-code.\r\n" \
    "F7 > Run > Ejecutar (Ctrl+R) compila, guarda el .prg y lo ejecuta.\r\n" \
    "El .prg existente se reemplaza cuando se guarda el nuevo.\r\n" \
    "Los errores tienen un dialogo. Al cerrarlo, el cursor va a la linea.\r\n" \
    "\r\n" \
    "BASRUN nombre.prg, RUN nombre.prg o solo nombre ejecutan el PRG.\r\n" \
    "En BASIC, Esc detiene el programa. Al terminar, Enter o Esc vuelve.\r\n" \
    "Fuente: 12 KiB y 256 lineas numeradas. P-code: 8 KiB.\r\n" \
    "Escribe una instruccion por linea, con numeros ascendentes.\r\n" \
    "El editor ejecuta hasta siete arreglos. BASRUN admite mas.\r\n" \
    "Ejemplos: BASIC circuit.bas y BASIC sky-arc.bas.\r\n"

#define HELP_MUSIC \
    "Command-OS - COMPOSE Y PLAY\r\n" \
    "\r\n" \
    "COMPOSE y PLAY usan el banco 1. PLAY carga hasta 33 KiB por tema.\r\n" \
    "COMPOSE [tema.mus] abre una cancion SIDPlayer de la unidad activa.\r\n" \
    "Tambien busca .str (estereo) y .wds (letra) con el mismo nombre.\r\n" \
    "512 filas editables. Si el tema es mas largo, se importa su comienzo.\r\n" \
    "F7 abre menus. F1 Abrir, F3 Guardar, F5 Escuchar. Esc detiene el audio.\r\n" \
    "F2/F4 van a los extremos del tema. F6/F8 van a la primera/ultima voz.\r\n" \
    "Ctrl+U/Ctrl+D retroceden o avanzan 16 filas entre patrones.\r\n" \
    "Z S X D C V G B H N J M introducen notas. < y > cambian de octava.\r\n" \
    "Espacio corta una nota. DEL borra la celda. +/- cambia los BPM.\r\n" \
    "Ctrl+I alarga una nota. Ctrl+K quita filas vacias debajo de la nota.\r\n" \
    "En Tema se ajustan el orden, subtitulo, onda y la direccion del 2o SID.\r\n" \
    "Mientras escuchas, 1-6 apaga o enciende cada voz.\r\n" \
    "\r\n" \
    "PLAY [unidad:]tema[.mus] [mono|direccion SID]\r\n" \
    "PLAY muestra 3 barras, o 6 con .str, y la letra de .wds.\r\n" \
    "Ejemplo: PLAY B:canon-in-d D420. Esc o STOP detiene el audio.\r\n"

#define HELP_MEMORY \
    "Command-OS - EXPANDED MEMORY Y SESIONES\r\n" \
    "\r\n" \
    "FORMAT M: inicializa REU o GeoRAM/NeoRAM. /F permite reformatear.\r\n" \
    "M: selecciona Expanded Memory. Guarda archivos y sesiones .swp.\r\n" \
    "Los archivos de M: se asignan en bloques de 512 bytes.\r\n" \
    "Alt+Tab o Ctrl+Y abre el menu de sesiones con M: montada.\r\n" \
    "Elige Interprete para suspender la aplicacion y volver al prompt.\r\n" \
    "Usa flechas y Enter para reanudar una sesion.\r\n" \
    "El nombre de la sesion empieza con el del ejecutable, como compose0.\r\n" \
    "Descartar elimina una sesion suspendida tras confirmar.\r\n" \
    "Esc vuelve a la pantalla anterior. Cierra los canales antes de cambiar.\r\n" \
    "Si la memoria expandida conserva los datos, puedes reanudar las sesiones.\r\n"

#define HELP_NEXT "\r\nEnter: siguiente    Esc: volver"
#define HELP_END "\r\nEnter o Esc: volver"
