# Alcance de las decisiones de BASIC

Estas reglas se aplican al dialecto predeterminado de CMD-OS. En #dialect basic2 y #dialect basic7 se admiten declaraciones implícitas y STOP equivale a END. El destino de ejecución se elige por separado. Consulta [la guía de migración](basic-es.md).

dim as tipo no se implementará, se utilizarán los sufijos.
goto salta a una linea o a una etiqueta.
gosub tambien salta a la rutina en el numero de linea o una etiqueta
if..then linea o etiqueta se mantiene.
Usar EXIT para salir del ciclo más interno de FOR…NEXT, WHILE…WEND o DO…LOOP.
stop no se implementará, solo end
wait no se implementará en ninguna de sus formas
sleep si se implementará
begin..end puede comenzar en la siguiente línea. ej:
if x > 7 then
begin
  print x;
bend
run sin parámetros no tiene sentido porque es un comando interactivo, tampoco recibirá ni numeros de linea ni etiquetas, solo existirá run <nombre de archivo.prg> y el programa llamado siempre comenzará por el inicio.
se implementará run64 y run128 como ya está definido.
utilizar una variable que no se ha declarado produce un error de compilación.
utilizar una variable que se haya borrado con clear produce un error de ejecución.
declarado no es lo mismo que inicializado.
cmd no se implementará.
utilizar solo el comando directory, olvidar catalog, y agregar una sintaxis donde directory <array de string> te copia la salida de dir del shell a un array de strings, redimensionandolo a la cantidad de archivos encontrados.
bload y bsave no se implementaran todavía.
windows debe tener un paramero mas para indicar si hace la ventana con recuadro, si es así primero dibuja el recuadro en las posiciones solicitadas y luego define la ventana internamente dentro del recuadro dibujado.
tron y troff no se implementa.
bank, poke, sys, rreg no se implementa.
asi como hay reverse, tambien agregar para subrayar y parpadear.
las etiquetas deben estar solas en su propia línea para distinguir de separación de comandos por : (dos puntos).
A y A! representan a la misma variable, dado que las variables sin sufijo son single.
el maximo de dimensiones de un array es 255. un dim a la misma variable redimensiona la misma con perdida de datos.
es posible hacer chain con archivos abiertos, pero no run.

Aclaraciones aprobadas para el compilador
- DIM también declara escalares. Es obligatorio antes de asignar o leer.
- Al leer una variable declarada sin inicializar se obtiene cero o cadena vacía.
- SLEEP recibe segundos. Los bloques se cierran con BEND y WHILE con WEND.