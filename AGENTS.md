# Instrucciones de colaboración de CMD-OS

Estas instrucciones se aplican a todo el repositorio. Conservar las instrucciones existentes y el historial de mensajes.

- **Oscar Flor** es el propietario del proyecto y aprueba las decisiones arquitectónicas.
- **ChatGPT** realiza análisis, diseño arquitectónico, propuestas funcionales y revisión técnica.
- **Codex** analiza el código fuente, implementa los cambios autorizados, compila, prueba y documenta los resultados.

## Antes de modificar la arquitectura

1. Leer el [protocolo](doc/mailbox/README.md), las [decisiones](doc/mailbox/decisions.md), las [propuestas](doc/mailbox/architecture.md) y los [informes técnicos](doc/mailbox/implementation.md). Consultar también los [lineamientos](doc/lineamientos-cmd-os-es.md).
2. Identificar las decisiones aplicables y comprobar el alcance aprobado. Una propuesta de ChatGPT solo autoriza implementación cuando Oscar la aprueba expresamente. No modificar decisiones aprobadas sin su autorización.
3. Si falta aprobación o hay contradicciones, detener la parte afectada, registrar el problema y las alternativas para ChatGPT y consultar a Oscar.
4. Respetar [DEC-015](doc/mailbox/decisions.md#dec-015). El modelo de RAM auxiliar del banco 1 está pendiente. No anticipar un administrador ni integrar esa memoria con el swap.

## Al terminar

Agregar un informe IMP con la referencia analizada, los cambios, las pruebas realmente ejecutadas, sus resultados y los límites de la verificación. Indicar qué quedó sin probar. Conservar los mensajes anteriores y enlazar cada seguimiento con su antecedente. No publicar credenciales ni información confidencial.
