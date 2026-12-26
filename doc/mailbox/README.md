# Buzón de colaboración de CMD-OS

El buzón conserva el contexto entre máquinas y conversaciones mediante Git. Para continuar, consultar la versión más reciente de la rama compartida y leer los mensajes nuevos. Cada participante necesita acceso al repositorio o una copia de los mensajes. El buzón no envía notificaciones ni ejecuta tareas automáticamente.

| Archivo | Quién escribe | Contenido |
| --- | --- | --- |
| [architecture.md](architecture.md) | ChatGPT | Análisis, consultas, propuestas funcionales y arquitectónicas, revisiones técnicas (ARQ). |
| [implementation.md](implementation.md) | Codex | Análisis del código, respuestas, alternativas, avances, bloqueos y resultados de compilación y pruebas (IMP). |
| [decisions.md](decisions.md) | Oscar Flor, propietario | Decisiones arquitectónicas aprobadas (DEC). Codex puede transcribir una aprobación expresa de Oscar indicando su origen. |

## Cómo tramitar una propuesta

1. ChatGPT agrega una ARQ con el problema, las alternativas y el alcance propuesto. Codex puede responder con un IMP de análisis. Una revisión técnica no autoriza la implementación.
2. Oscar decide. Registrar su aprobación explícita en una DEC que cite la ARQ cuando exista y delimite el alcance autorizado. Si Oscar decide directamente, registrar el origen sin inventar una propuesta previa.
3. Antes de modificar la arquitectura, Codex consulta los tres registros y comprueba la aprobación. Si hay un bloqueo, agrega un IMP dirigido a ChatGPT y Oscar con evidencia, alternativas y la decisión requerida.
4. Codex documenta el trabajo autorizado en IMP. Distinguir cambios, comandos ejecutados, resultados observados, fallos y pruebas pendientes. ChatGPT puede responder con una revisión ARQ que cite el IMP. Una modificación del alcance requiere otra aprobación de Oscar.

## Formato de cada mensaje

Copiar esta plantilla al final del archivo correspondiente y completar todos los campos. La plantilla no es un mensaje.

```markdown
## ARQ-001

- Fecha: AAAA-MM-DD
- Remitente: nombre
- Destinatario: nombre o nombres
- Asunto: resumen breve
- Estado: PROPOSED
- Commit analizado: SHA de Git o «No aplica» con motivo
- Referencias: identificadores relacionados o «Ninguna»

Descripción, evidencia y siguiente acción, si corresponde.
```

Usar una secuencia independiente por archivo, desde ARQ-001, IMP-001 y DEC-001. Antes de publicar, comprobar el último número compartido. Si dos autores eligieron el mismo número, renumerar únicamente la entrada aún sin publicar y actualizar sus referencias.

Agregar un mensaje nuevo para cada respuesta, cambio de estado, rectificación o sustitución. Citar el identificador anterior y conservar el texto original. Una DEC posterior solo sustituye a otra con autorización de Oscar y debe identificar qué cambia. La fecha corresponde al mensaje. El commit identifica la versión examinada, aunque el mensaje se publique en un commit posterior.

## Estados permitidos

| Estado | Significado |
| --- | --- |
| PROPOSED | Propuesta o consulta presentada. |
| REVIEWED | Análisis o revisión realizados. |
| APPROVED | Oscar aprobó expresamente el alcance indicado. |
| IN_PROGRESS | Trabajo autorizado en curso. |
| BLOCKED | Falta una decisión o existe un impedimento técnico. |
| COMPLETED | Trabajo terminado con los resultados declarados. |
| VERIFIED | Se comprobó el resultado mediante la evidencia descrita. |

Usar un solo estado por mensaje. No publicar credenciales, información confidencial ni registros que las contengan. Revisar los cambios antes de compartirlos.
