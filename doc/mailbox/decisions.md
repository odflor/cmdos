# Decisiones arquitectónicas de CMD-OS

Codex transcribió DEC-001 a DEC-015 por instrucción expresa de Oscar Flor del 2026-12-26 al establecer el [buzón](README.md). Son decisiones de diseño. Su registro no certifica que cada función esté implementada. El commit indicado identifica la base del repositorio al registrarlas.

## DEC-001

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Plataforma
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

CMD-OS funciona en Commodore 128 en modo nativo, con el procesador 8502 y la cadena de herramientas cc65.

## DEC-002

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: KERNAL original
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

Mantener disponible y utilizar permanentemente el KERNAL original de la Commodore 128 durante el funcionamiento normal.

## DEC-003

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Residencia del sistema
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

El kernel de CMD-OS y el SHELL permanecen residentes en el banco 0.

## DEC-004

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Ejecución de CMDP
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

Ejecutar las aplicaciones CMDP exclusivamente en el banco 1.

## DEC-005

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Enlace de la TUI
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

Enlazar estáticamente la TUI de alto nivel.

## DEC-006

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Aplicación activa y sesiones
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

Una sola aplicación se ejecuta a la vez. Para cambiar de aplicación se puede suspender la sesión activa y recuperar una sesión guardada.

## DEC-007

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Multitarea
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

No implementar multitarea. Una sesión suspendida no continúa ejecutándose.

## DEC-008

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Relocalización
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

No implementar relocalización de ejecutables.

## DEC-009

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Memoria convencional del banco 0
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

No prestar a las aplicaciones la memoria convencional libre del banco 0.

## DEC-010

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: RAM bajo las ROM
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: DEC-002

Aprovechar la memoria RAM oculta bajo las ROM respetando la disponibilidad del KERNAL original establecida en DEC-002.

## DEC-011

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Portapapeles
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

El portapapeles global admite exclusivamente texto.

## DEC-012

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Intercambio de datos no textuales
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

Usar archivos temporales en dispositivos IEC o en M: para intercambiar información no textual.

## DEC-013

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Música y temporizadores
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

La reproducción musical en segundo plano y los temporizadores quedan fuera del alcance de CMD-OS.

## DEC-014

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Compatibilidad entre versiones
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

No mantener capas de retrocompatibilidad entre versiones del sistema.

## DEC-015

- Fecha: 2026-12-26
- Remitente: Oscar Flor
- Destinatario: ChatGPT y Codex
- Asunto: Aplazamiento de la integración de RAM auxiliar con el swap
- Estado: APPROVED
- Commit analizado: `c7e4957bacd8fccdb7e4339509e1d962a44720c8`
- Referencias: Ninguna

El modelo de uso de la RAM auxiliar del banco 1 por aplicaciones CMDP y programas CMD-OS BASIC sigue sin definirse. Se aprueba únicamente el aplazamiento. Hasta que Oscar Flor apruebe el modelo, queda pospuesta la integración de esa memoria con el sistema de swap. No implementar anticipadamente un administrador de memoria auxiliar.
