# SIM-STUTTER-1 — Cadencia de Glide3 FullHD + IPX en Safari

## Carrera aportada

Las tres capturas corresponden a `nfs3-glide3-fullhd-ipx-drain-fast-cs-20261121T200648Z`. La identidad se cotejó con `local` en las barreras originales, la dirección IPX asignada y la entrada al mundo en `0x4c64cd` entre las 20:24:56.069 y las 20:24:56.074 UTC. Los tres usaron un backing de 1920×1080, con diferencias de presentación CSS. La finalización natural con tres coches arrestados procede de la observación del usuario. Los logs registran fase 7 a las 20:31:11.927–.940 UTC, con ACK7 de ambos peers consumidos en el HOST. La finalización natural quedó fuera de las carreras automatizadas. [Logs originales y métricas](../local/sim-stutter-1/original-metrics.txt)

| Archivo y VM | Dirección IPX | Tiempo válido real / EA (s) | Ticks de mundo / retornos de swap | Mayor intervalo válido entre muestras |
|---|---|---:|---:|---:|
| `-3.txt`, HOST 0 | `020000000133` | 367,759 / 367,141 | 23.497 / 19.923 | 101,10 ms |
| `-2.txt`, CLIENT 1 | `020000000132` | 367,734 / 367,172 | 23.499 / 20.640 | 146,42 ms |
| `.txt`, CLIENT 2 | `020000000130` | 367,690 / 367,172 | 23.499 / 20.648 | 166,38 ms |

El reloj nativo avanzó a 0,99832–0,99859× en el tramo válido acumulado. El contador de `0x7d3684` avanza a 64 Hz nativos y se observa una vez por actualización en `0x4c4a9c`; el agregado preexistente también introduce muestras de HUD y swap. Por ello el mayor intervalo entre muestras de los logs originales mide un hueco observado entre hooks, con una granularidad diferente de la nueva métrica tick a tick. No se registraron resync de entrada ni desajustes del hook de reloj. La deuda máxima de deadline fue 714/1.002/1.003 ms; los resets nativos fueron 0/3/3 respectivamente. La deuda es una diferencia puntual de contadores del scheduler y no equivale al retraso de un paquete o fotograma. [Observador del reloj](../experiments/modern-glide3/race_clock_observer.h) · [Scheduler](../experiments/modern-glide3/race_scheduler_audit.h)

En ventanas completas de una sola configuración activa, el HOST presentó 54,17/s (55 huecos >33 ms, uno >66 ms); los CLIENTS, 56,12/s (161/1 y 102/2 huecos respectivamente). Los máximos de `WorldUpdate` fueron 13,94/9,20/11,18 ms y los de `present` 17,12/3,16/3,22 ms. Son duraciones de pared del código ejecutado, que pueden incluir esperas. WebGL marca «presentado» tras el camino de publicación exitoso. Ni esta marca ni el callback de Safari acreditan la salida física del compositor. [Publicación WebGL](../experiments/modern-glide3/webgl_device.h)

Las ventanas de los mayores huecos se solapan entre 20:26:33.433 y 20:26:36.038 UTC. En la del HOST, el timer llegó hasta 40,46 ms tarde antes de entrar en VM, su entrada hasta 105,98 ms después del deadline y esperas/retenciones VM hasta 106,02/105,92 ms. El proxy legacy alcanzó 83,88 ms en esa ventana. Los máximos pueden ser de hilos distintos o de la misma espera vista en puntos distintos. No se pueden sumar ni ordenar causalmente por el momento de publicación. En las ventanas más lentas de los CLIENTS, `present` ocupó 1,32/1,26 ms como máximo. [Métricas originales por ventana](../local/sim-stutter-1/original-metrics.txt) · [Timer y medición VM/proxy](../src/lib/webperformance.cpp)

El HOST registró 23.110 inserciones y 23.109 extracciones en las ventanas IPX completas comparadas, con edad máxima de 70,90 ms en las extracciones observadas. Las ventanas de los CLIENTS dieron máximos de 142,16 y 77,34 ms. Ningún log indicó cola llena. Se conserva la mejora de INPUT-LAG-2 frente a los 0,82–1,64 s de cola: puede haber atrasos puntuales cuando cae la cadencia del mundo, sin la pendiente sostenida de acumulación anterior. Durante la agrupación de los grandes huecos no se registró una barrera de pausa o de finalización. Los logs registran 28 ACK originales de inicio y posteriormente dos ACK7 publicados y consumidos una vez por peer en HOST. [INPUT-LAG-2](input-lag-2-ipx-host-drain.md)

## Instrumentación y diseño de la comparación

- `stutterAudit=1` añade intervalos entre actualizaciones nativas, contados en el hook existente de `0x4c4a9c`, y entre los retornos exitosos de `grBufferSwap`. El observador reutiliza la marca monotónica del hook, conserva conteos y el máximo con su extremo temporal y publica dentro del snapshot ya existente. Reinicia los intervalos al cambiar de sesión, visibilidad o configuración, o salir de la fase activa.
- `[browser-cadence]` registra intervalos de `requestAnimationFrame`, visibilidad, foco y coste del recolector habitual. Es una medida de la cadencia de Safari en la página. Los contadores se publican una vez cada cinco segundos, con la misma escala monotónica anclada al origen de cada navegador.
- Se mantienen los histogramas de publicación WebGL, los perfiles de pared CPU/VM/timer, las ventanas IPX y los testigos de entrada. El selector `inputAudit` activa el diagnóstico detallado de entrada y de cola; se compara activado y apagado en N=3 sobre el mismo binario. Las muestras de entrada dirigidas se toman después de la ventana de cadencia.
- El cambio se limita a `game_preview.html` y `race_clock_observer.h`. Es diagnóstico, desactivado por defecto, sin lecturas guest adicionales, trazas por frame, readbacks, esperas ni bloqueos nuevos en la ruta de juego.

## Carreras controladas en Safari

Se lanzaron sesiones independientes de Safari 26.2 en el mismo Mac, con el mismo binario FullHD, configuración nativa de gráficos y relay IPX 8016. El HOST quedó enfocado durante la captura; los CLIENTS permanecieron visibles según Safari, con sus ventanas solapadas. Los snapshots de métricas se tomaron sin cambiar de ventana durante el tramo medido. La comparación separa el número de contextos activos, pero mantiene las diferencias nativas de carga entre modo individual y carrera IPX. Los intervalos de publicación de cada instancia tienen distinto origen, por lo que se seleccionaron ventanas completas dentro de cada tramo común de medición. [Control y capturas](../local/sim-stutter-1/safari.log)

| Sesión | VM | Tiempo válido | EA/real | Mayor hueco de mundo | Mayor hueco de swap | WebGL/s | Edad máx. IPX |
|---|---|---:|---:|---:|---:|---:|---:|
| Individual | Local | 25,03 s | 0,99939× | 24,80 ms | 25,04 ms | 63,95 | — |
| N=2 | HOST | 25,03 s | 0,97638× | 22,20 ms | 22,96 ms | 62,32 | 19,16 ms |
| N=2 | CLIENT | 25,02 s | 0,97370× | 31,90 ms | 31,38 ms | 62,60 | 12,18 ms |
| N=3, diagnóstico IPX activo | HOST | 30,02 s | 1,00088× | 32,00 ms | 35,66 ms | 63,68 | 21,70 ms |
| N=3, diagnóstico IPX activo | CLIENT 1 | 30,02 s | 1,00136× | 29,92 ms | 32,42 ms | 63,28 | 37,32 ms |
| N=3, diagnóstico IPX activo | CLIENT 2 | 25,03 s | 1,00454× | 34,92 ms | 34,54 ms | 64,10 | 15,72 ms |
| N=3, diagnóstico IPX inactivo | HOST | 30,03 s | 1,00056× | 30,58 ms | 25,38 ms | 63,96 | Sin muestreo |
| N=3, diagnóstico IPX inactivo | CLIENT 1 | 25,02 s | 1,00002× | 29,68 ms | 28,58 ms | 63,40 | Sin muestreo |
| N=3, diagnóstico IPX inactivo | CLIENT 2 | 25,01 s | 1,00075× | 31,18 ms | 39,24 ms | 54,90 | Sin muestreo |

### Qué se pudo separar

**Cadencia visual.** En CLIENT 2 del control N=3 con diagnóstico IPX inactivo hubo 1.602 actualizaciones y 1.358 swaps en las ventanas nativas comparadas. El histograma nativo registra 230 intervalos con dos actualizaciones, seis con tres y uno con cuatro. En la traducción, `0x4c4e98–0x4c4ebf` calcula el target nativo a partir de los tokens y el divisor del timer. El CALL de mundo `0x4c53e1 → 0x4c48d0` y el salto `0x4c5462 → 0x4c52c0` permiten varias vueltas antes del tramo de render `0x4c546e–0x4c5481`. Esta agrupación explica que esa instancia mantenga 1,00075× de simulación y publique alrededor de 55 imágenes/s. En la ventana de su hueco de swap de 39,24 ms, el máximo de `present` fue de 1,46 ms. Safari seguía llamando a `requestAnimationFrame` con máximos de 15–17 ms en el conjunto de las pruebas. El coste de un swap y el ritmo de refresco de la página no explican por sí solos los huecos entre imágenes nuevas. [Métricas de Safari](../local/sim-stutter-1/safari-metrics.txt)

**Simulación y esperas.** En ningún control se reprodujeron los huecos de 101–166 ms de la sesión original. En N=3 se observaron unos pocos huecos de mundo de hasta 34,92 ms y recuperación por el bucle normal. En el CLIENT del control de dos jugadores se contaron 1.601 semiseñales nativas del timer y 780 tokens aceptados, con 1.559 actualizaciones. En HOST avanzaron 1.564 semiseñales, con 1.564 actualizaciones. El tramo corto de N=2 quedó cerca de 0,975×, con el acumulado del HOST en 0,99081× durante 45,13 s y sin huecos de más de 33 ms entre ticks. Ninguna captura muestra resync o desajuste del hook. Para el pico original del HOST, sigue pendiente distinguir qué ocurrió primero entre la planificación tardía del temporizador, la espera de un proxy y la retención de VM. Los máximos agregados no contienen la secuencia de inicio/fin ni la identidad del hilo necesaria. [Métricas y trazas](../local/sim-stutter-1/safari-metrics.txt)

**Sincronización y coste diagnóstico.** Hubo 12 ACK originales de arranque publicados y consumidos en N=2 y 28 en cada sesión N=3. En los tramos controlados no se observaron pausas de barrera ni cola llena. Con `inputAudit=1`, el HOST extrajo 1.873 de 1.873 datagramas y su edad máxima fue 21,70 ms en las ventanas comparadas de N=3. El control con `inputAudit` inactivo mantuvo los huecos pequeños, con un máximo de swap más alto en un CLIENT y más bajo en HOST. Una sesión por condición no aísla un efecto causal del diagnóstico. El recolector del launcher consumió como máximo 1,02 ms por ciclo de cinco segundos. El contador de avisos Emscripten de `mprotect` rondó 2.560 por cinco segundos también en single-player. El coste de formatearlos en el worker y entregarlos al navegador queda fuera del tiempo de recolección y de los tiempos de append/DOM. Sigue abierta la contribución de los tres contextos simultáneos y de esa carga al pico original. [Comparación de cadencia](../local/sim-stutter-1/safari-metrics.txt) · [Ruta de avisos y temporizadores](modern-glide3-race-submission.md)

## Regresión de liberación de controles

Se cotejaron las pulsaciones de acelerador, freno y dirección con `keyup` de Safari, producción del comando nativo, datagrama identificado por emisor y frame, inserción/extracción de la cola y aplicación al slot de EA. En cada pulsación remota hubo comando activo previo, una sola transición posterior a neutro y el estado se mantuvo hasta el final de la muestra, al menos 2,15 s después de soltar. La tabla usa el primer neutro efectivamente aplicado en el mundo. [Pruebas de estabilidad por slot](../local/sim-stutter-1/release-check.txt)

| Sesión | Liberaciones | `keyup` → neutro en el mundo | Edad del datagrama neutro en la cola |
|---|---:|---:|---:|
| Individual | 3/3 | 10,94–28,98 ms | — |
| N=2 | 3/3 | 94,98–110,54 ms | 0,02–3,30 ms |
| N=3 | 6/6 | 67,08–100,60 ms | 0,18–11,62 ms |

El máximo N=3 de INPUT-LAG-2 era 109,16 ms en las pruebas comparables. N=2 dio 110,54 ms frente a 104,10 ms históricos, con la mayor parte de la latencia tras la extracción y con una única aplicación de neutro por pulsación. No se reprodujo la cola de segundos del problema anterior. [Datagramas N=2](../local/sim-stutter-1/control-n2-latencies.txt) · [Datagramas N=3](../local/sim-stutter-1/stutter-n3-on-latencies.txt)

## Pruebas, preview e integridad

- Compilación WASM FullHD y cinco componentes WASM correctos: configuración y ABI, IPX, VM/FIFO, entrada de pausa e hilos Glide3. Reloj/scheduler C++ correcto, perfil IPX 7/7, analizador de carrera 5/5 y relay 23/23. [Compilación](../local/sim-stutter-1/build.log) · [Componentes](../local/sim-stutter-1/regressions.txt) · [Analizador](../local/sim-stutter-1/race-log-final.log)
- Suite de launcher y captura 5/5 tras actualizar `tests/glide3_graphics_launcher.cjs` para cubrir opt-in y vaciado del nuevo agregado. La primera ejecución detectó que el fixture que extrae solo el recolector carecía de la nueva variable. Se conservó el fallo y se corrigió exclusivamente el fixture antes del segundo resultado. La comparación de imágenes se limita a comprobar backing FullHD y publicación en Safari. [Fallo inicial](../local/sim-stutter-1/launcher.log) · [Launcher final](../local/sim-stutter-1/launcher-final.log)
- Preview MEMFS aislada, roles automáticos y relay `ws://127.0.0.1:8016/netipx1/ipx2`. Se verificaron hashes HTTP del HTML, JS, WASM, símbolos, manifiesto y paquete con COOP/COEP. Los recursos completos y el manifiesto del driver coinciden con INPUT-LAG-2. La DLL `drivers/nglide/voodoo2a.dll` figura en el preloader y el juego arrancó con Glide3 FullHD en Safari. La nueva ruta ocupa 478 MiB según `du`. [Abrir preview diagnóstica](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-stutter-audit-20261121T203732Z/nfs3hp.html?stutterAudit=1&inputAudit=1) · [Verificación HTTP](../local/sim-stutter-1/http.txt)
- HEAD e índice se verificaron byte a byte respecto al inicio. Las tres builds conservadas, las previews de NET-INTEGRATION-1 e INPUT-LAG-2, los ocho archivos ajenos y los nueve artefactos aún presentes del inventario histórico conservan sus hashes. Las otras 105 rutas ya constaban eliminadas antes de SIM-STUTTER-1. Se reutilizó el directorio de compilación de diagnóstico y se añadió una única ruta servida. [Integridad](../local/sim-stutter-1/integrity-final.log)

## Resultado

Se demostró agrupación de varias actualizaciones por swap y cadencia visual reducida con el reloj a velocidad normal. La causa inicial de los tirones grandes sigue pendiente. El mayor hueco del HOST original coincide con una ventana de latencia VM/timer/proxy y los controles breves no reprodujeron su magnitud. Los cambios quedan limitados a instrumentación y a su fixture. Una nueva captura del tirón en la preview, con el momento aproximado y los tres logs, puede ubicar el primer hueco entre mundo, swap y navegador. Para atribuirlo a un propietario o etapa concreta harían falta los inicios y finales monotónicos de las esperas largas de timer/VM y proxy, con hilo y propietario en ese mismo intervalo.
