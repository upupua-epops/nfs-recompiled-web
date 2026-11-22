# NET-4G6D4 — Testigos nativos de Pause

**REACHABILITY BLOCKED.** La matriz de Node/WASM comprobó Start, el primer bloqueo de Loading íntegro y el avance del worker inicializado. No se obtuvo el testigo de Escape en el mundo, por lo que no se cumple **NATIVE PAUSE REACHED**.

## Matriz con el core G6B

| Caso | Start y preparación nativa | Último progreso | Resultado y salida del runner original |
|---|---|---|---|
| N=2, sin worker | Start completo. Input5/6 retornan. | `0x4c55a0 → 0x4c5602 → 0x4c567f` del comando aislado. Reloj vivo, productor 4, consumidor 0. | Límite del componente, 2 |
| N=2, con worker | Start completo. Ambas VM obtienen VM en `0x41d7e4` y crean el evento. Input5/6 retornan. | Comando aislado toma el mismo salto al poll. Sin registro del timer de input. | Límite del componente, 2 |
| N=4, con worker | Misma secuencia, máquina HOST 0 y CLIENTS 1–3 comprobados. | Las cuatro VM quedan con consumidor 0 y objetivo 0. | Límite del componente, 2 |
| N=2, Loading íntegro | Start completo. Se ejecuta el comienzo de `0x49acd0`. | Ambas VM registran `0x49acdb → 0x49bac9 → 0x431a20`, cuyo destino es 0. | Abort por llamada sin registrar, 1 |
| N=4, Loading íntegro | Start completo en las cuatro máquinas. | Los cuatro destinos de `0x431a20` son 0. | Abort por llamada sin registrar, 1 |

Los casos de 5/6 muestran en cada fase una publicación y un consumo por peer HOST, una respuesta original por CLIENT y retorno de todos. Runtime8 tiene cero llamadas, retornos, callbacks, solicitudes y respuestas en esas ejecuciones. Los controles de Loading salen antes de la preparación de input. Los indicadores de Start y 5/6 no se suman como evidencia de difusión de Pause.

[Matriz y muestras](../experiments/net4g6d4/evidence/native-v2/results.json) · [Logs worker N=4](../experiments/net4g6d4/evidence/native-v2/worker-n4.zip) · [Logs Loading N=4](../experiments/net4g6d4/evidence/native-v2/loading-n4.zip)

## Lectura de la traza

El observador registra la primera llegada de cada PC presente, con secuencia por VM, tiempo monotónico local, rol y máquina, FS, hilo host y muestra de propietario, entrada, profundidad y contendientes. Los campos `inputCS` y `tcpCS` son los valores de los dos slots del PE. Identifican storage guest, sin atribuir propiedad de CS a partir del puntero. El `videoTarget` se lee en el sitio THRASH. Los registros de E2A conservan contadores acumulados y snapshots sin usar la ausencia de un evento de otra VM como prueba.

En el HOST N=4 con worker, el hilo de comandos tiene entrada del harness `0x600000`. El worker entra por `0x4df730` y alcanza `0x41d7e4` bajo un hilo host diferente y VM de profundidad 1. Luego el hilo de comandos ve el evento de input no cero. El snapshot final conserva `timerRegistered=0`, `players=0`, `worldTicks=0` y `counts[0]=1` para la entrada al worker, con los seis contadores restantes a cero. Este recorrido permite distinguir la creación del productor y la falta del caller del consumidor. En Loading N=4, el HOST tenía un contendiente en la muestra del CALL THRASH e igualmente poseía VM a profundidad 1. El aborto ocurrió al ejecutar el CALL indirecto, antes de cualquier adquisición HOST Pause.

## Criterio para reabrir la prueba

La primera sesión válida debe correlacionar Start, Loading y escena originales con avance observado en `0x4c682d`. Después, entregar un Escape por la ruta de eventos normal y observar tanto el flanco de `0x4c4e1b` como la llegada desde `0x4c4e20` a `0x4c55a0`. Para la difusión HOST, observar Enter/Leave de Input-CS y S, envío y callback original por conexión, llegada del cursor al objetivo, `0x4c56c7(30,8)`, publicaciones/consumos de ACK8 por peer y retorno original o PC de espera. La activación nativa en `0x4c4dbe` cerraría la prueba de pausa visible, aparte del retorno de barrera. La cobertura de los eventos concurrentes locales y remotos se abre solo tras esa preparación.

[Diagnóstico de alcanzabilidad](net4g6d4-input-consumer-reachability.md) · [Observadores originales de E12P](net4e12p-pre-runtime8-passive-diagnostics.md) · [Casos de mundo observados en G6C](net4g6c-safari-n4-log-correlation.md)
