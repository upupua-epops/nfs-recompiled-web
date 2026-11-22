# NET-4G6C — Experimento discriminante siguiente

Los dos bloqueos ya tienen un testigo suficiente de causa. La campaña siguiente sirve para delimitar **cuándo** aparece el ciclo y, si se autoriza un cambio separado, para comprobar que desaparece sin romper el recorrido original. Usar la preview G6B existente y sus diagnósticos E12P, en sesiones identificadas y con el relay experimental 8014. Esta auditoría termina con el plan.

## Matriz mínima

| Caso | Secuencia | Qué distingue | Orden |
|---|---|---|---|
| A | N=4, sesión nueva, primera carrera, HOST Esc después de conducir. | Si reaparece el mismo ciclo antes del primer cambio de mundo, la segunda carrera no es necesaria. Si la pausa completa, hacer un Continue para confirmar vuelta al mundo. | Primero. |
| B | N=4, primera carrera → HOST Quit Race → Race Results → lobby → Ready/Start → segunda carrera. Conducir sin pulsar Escape durante una ventana comparable a C y hasta dos muestras regulares posteriores. | Control de avance de mundo, presentación y consumo TCP sin la nueva difusión de pausa. Evitar comparar con una pantalla de carga o con la pausa de la primera carrera. | Segundo, sesión propia. Si pausa antes de Results se bloquea, ese ya es un resultado de A. |
| C | Misma secuencia que B, en una sesión nueva. Una pulsación HOST tras conducción. | Contrasta el disparador con B y repite la rama de II. El intento I queda como comparación adicional de Restart → segundo mundo. | Solo si se necesita confirmar el contraste de A/B, o para validar después un cambio. |
| D | Misma secuencia y duración que C, Esc **solo** desde un CLIENT. | Distingue la difusión directa HOST de la ruta de petición CLIENT y callback HOST `4c5b2e`. Registrar la máquina iniciadora. | Condicional a una pregunta de roles o a la aceptación futura. |
| E | N=3, misma secuencia que C, misma build y configuración compatible. | Control de cardinalidad con versión constante. El checkpoint S3 es el control histórico de producto y no reemplaza este control emparejado. | Condicional a una diferencia aparente entre N=3 y N=4. |
| F | N=4, volver a Main y crear otra sesión antes de la carrera que se compara. Igualar carrera/configuración y conducción. | Distingue segunda carrera de la misma sesión de una nueva sesión. | Solo si B/C sugieren dependencia de pertenencia o ciclo de vida. |

Anotar momento aproximado de GO y de la **única pulsación que dispara cada prueba**, participante, ruta previa y si llegó a mostrarse el menú. Si se bloquea, conservar tres muestras regulares E12P antes de descargar los cuatro logs sin recargar. Si un control progresa, guardar la misma evidencia de continuación. Los tiempos de observación manual no se añaden al juego ni se usan para sincronizar procesos. Un PASS en una ejecución aislada acota el caso, sin descartar una carrera intermitente.

## Testigo existente y extensión pasiva opcional

Exigir identidad por máquina nativa, `raceSession` y epoch NET-4D3 como campos independientes, timestamp monotónico y secuencia local. Para afirmar el ciclo, usar los IDs de hilo únicamente dentro de su propia instancia. Cruzar las celdas CS y VM de E12P mediante objeto/storage/generación, entrada/host thread, estado y profundidad de propietario, etapa de espera, adquisiciones/liberaciones y edad de muestra. Conservar `slotOverflow`, coherencia, secuencias y drops. Asociar las muestras de `nativeClock`, ticks, `pending/target/published`, productor/consumidor, `pause/inputDisabled` y tamaño de cola TCP. Medir ventanas de presentación en sus propios intervalos.

Los datos de G6B bastan para reconocer el ciclo y ya contienen los CALL, las celdas de bloqueo y los bytes agregados. Si en otra captura se pierde el Escape inicial, el orden de difusión o el primer retorno, añadir solo tras autorización:

- Retener por instancia el primer VK Escape down del segundo mundo, con secuencia en el ingreso Win32 y en la lectura nativa `4c4e1b/20`. Asociar EAX, rol y sitio. El `firstTrigger` actual puede pertenecer al primer mundo.
- Retener entrada/continuación `4c566d/4c5672` del envío coordinador, el testigo proveedor `4f70d6/4f70db` por destino y la recepción efectiva de objetivo en `4c5b6a/6f`. Los IDs de conexión, tag/subtipo, objetivo y bytes resultan suficientes. Para el callback que bloquea, conservar el enlace entre `4f6751`, `4a645e`, `4c61e0` y `4c624b`.
- Retener solo transiciones `4c56c7/4c56cc` (barrera), `4c4dbe` (pausa activada), `4c4c07` (menú) y `4c4c37` (mundo reanudado). Reusar contabilidad de ACK nativa por peer y operación, con sus salidas. Distinguir tag 8 del ID 8 de barrera.

Basta una celda de primera entrada y otra de último avance por sitio/hilo y una captura fija del primer par de propietarios/esperas de cada mundo. Usar solo lecturas en puntos con la propiedad exigida y los contadores del runtime existentes. No introducir locks, esperas, cambios de planificación, payloads, trazas por frame, permisos de cesión ni una vista de membresía distinta del estado original.

## Criterios de evaluación

- **Confirmación del incidente:** las dos esperas CS etapa 2 se sostienen sobre los mismos objetos y sus dueños recíprocos, el envío de coordinación correspondiente no retorna, y Runtime8 permanece sin nueva invocación. Comparar con al menos una ventana normal de actividad y documentar la edad de cada celda.
- **Control sin incidente:** avance repetido del mundo y de presentación, consumo TCP normal, salida de los wrappers originales y ningún ciclo persistente. Si hay pausa, una petición debe alcanzar la barrera original, consumir los ACK que correspondan, activar la pausa en todas las VM y permitir un Continue con reanudación sostenida. El reloj o la música solos no acreditan el criterio.
- **Cualquier cambio futuro:** auditar primero el alcance y vida de los buffers durante el callback, y el orden/depth de Input CS, TCP CS y readmisión VM. Una ampliación de política de barreras no aborda este interbloqueo. Validar por separado orden/bytes originales EA, FIFO, ausencia de duplicados, estabilidad del mundo, Races/Restart/Results/lobby y regresiones N=2/3. Los componentes headless siguen fuera de cobertura para la segunda carrera completa.
