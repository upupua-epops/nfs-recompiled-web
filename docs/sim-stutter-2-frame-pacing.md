# SIM-STUTTER-2 — Regularidad visual de Glide3 FullHD + IPX en Safari

## Línea de base

SIM-STUTTER-1 observó 1.602 ticks nativos y 1.358 swaps en un CLIENT N=3, con el reloj EA a 1,00075×. Su histograma de WebGL sitúa p95 y p99 en `(16,33]` ms en single-player, N=2 y N=3, incluida la captura de ese CLIENT. Ese histograma agrupa una banda demasiado ancha para distinguir 17 de 30 ms. Los máximos de 101–166 ms de la carrera aportada corresponden a intervalos entre distintos hooks nativos. Aquella captura no incluía bordes de espera ni muestras monotónicas por swap. [Informe anterior](sim-stutter-1-fullhd-ipx.md) · [Percentiles reconstruidos](../local/sim-stutter-2/baseline-percentiles.txt)

## Camino observado

1. El bucle original calcula su target en `0x4c4e98–0x4c4ebf`. El CALL de mundo en `0x4c53e1` y el salto de vuelta `0x4c5462` pueden ejecutar más de un tick antes del tramo de render `0x4c546e–0x4c5481`. `0x4c4a9c` es la frontera del incremento nativo, 64 ticks por segundo de simulación.
2. `grBufferSwap` verifica y presenta el backbuffer. En este perfil SDL 3.4.2 usa su backend Emscripten sin Asyncify, cuya implementación de `SDL_GL_SwapWindow` retorna éxito sin forzar un refresco. El commit explícito que sigue sí entra en el camino `OFFSCREEN_FRAMEBUFFER` del SDK, que copia el framebuffer proxy. El retorno exitoso indica que terminó la publicación desde la app. [Adaptador Glide](../experiments/modern-glide3/draw_api_impl.h) · [Publicación WebGL](../experiments/modern-glide3/webgl_device.h) · [Flags WASM](../cmake/Web.cmake)
3. Safari entrega callbacks `requestAnimationFrame` en el hilo de página. Se cuenta cuántos swaps exitosos nuevos observa cada callback frente al anterior. El callback y el commit son fronteras observables de publicación y planificación. No exponen la imagen elegida por el compositor, un timestamp de scanout ni el tiempo de ejecución GPU.

## Diagnóstico

La opción existente `stutterAudit=1` añade histogramas de 1 ms para ticks, retornos de swap, coste de la llamada a swap y rAF. Se mide cada intervalo con sus timestamps monotónicos, con un último bin abierto desde 64 ms. El histograma de WebGL conserva sus bins históricos y el runtime conserva los suyos de 2 ms. Los percentiles usan rango más cercano, calculado sobre todas las muestras de ventanas completas. La distribución de ticks entre swaps se conserva con una secuencia acotada de 64 intervalos y el mayor hueco de cada ventana con inicio y fin exactos. Se revalida fase, configuración y visibilidad. No se fuerza ninguna presentación.

El runtime añade un anillo de 32 intervalos completos de al menos 16 ms para adquisición/retención de VM, timer antes de entrar en VM y proxy legacy. Cada fila tiene timestamps, hilo, entrada guest y el dueño inicialmente observado en una adquisición cuando existe. `timerVmLate` incluye el tramo previo a la entrada y puede solaparse con `timerLate`, `vmWait` y `proxyWait`. El proxy es una espera CPU de interoperabilidad del SDK. Los contadores distinguen descarte por contención y sobreescritura. La captura no espera la VM ni introduce locks bloqueantes, sondeos guest, cambios de FIFO, cambios de reloj ni readbacks.

Se usó el mismo ejecutable 1920×1080, MEMFS, misma configuración de gráficos, roles nativos y relay local 8016. La comparación principal conserva `inputAudit=1` y el foco en HOST en single-player, N=2 y N=3. Se inició una segunda sesión N=3 con foco en CLIENT 2 y `inputAudit` desactivado para buscar recurrencia con otra carga de observación. Cambian ambos factores y esa sesión no constituye un A/B causal de foco. Las ventanas WebDriver comparten Mac y pantalla. Las pruebas se cierran mientras la carrera sigue activa y sin alcanzar finalización natural.

## Cadencia medida en Safari

| Sesión / instancia | Tramo EA/real | Ticks / swaps | Mundo p95 / p99 (ms) | Swap p95 / p99 (ms) | Mayor intervalo entre swaps | Publicaciones WebGL/s |
|---|---:|---:|---|---|---:|---:|
| Individual | 25,03 s / 0,99997× | 1.602 / 1.601 | [17,18) / [17,18) | [17,18) / [17,18) | 24,28 ms | 64,00 |
| N=2 HOST | 40,02 s / 1,00172× | 2.566 / 2.565 | [17,18) / [18,19) | [17,18) / [18,19) | 19,20 ms | 64,04 |
| N=2 CLIENT | 40,04 s / 1,00026× | 2.563 / 2.563 | [20,21) / [21,22) | [20,21) / [21,22) | 28,04 ms | 64,00 |
| N=3 HOST | 40,04 s / 1,00027× | 2.563 / 2.547 | [18,19) / [20,21) | [17,18) / [19,20) | 38,94 ms | 63,87 |
| N=3 CLIENT 1 | 40,03 s / 1,00054× | 2.563 / 2.511 | [20,21) / [23,24) | [19,20) / [22,23) | 32,46 ms | 62,73 |
| N=3 CLIENT 2 | 40,04 s / 0,99990× | 2.562 / 2.242 | [21,22) / [24,25) | [21,22) / [24,25) | 32,30 ms | 56,85 |
| N=3 foco en CLIENT 2, HOST | 40,02 s / 1,00019× | 2.562 / 2.469 | [19,20) / [23,24) | [19,20) / [21,22) | 30,84 ms | 61,87 |
| N=3 foco en CLIENT 2, CLIENT 1 | 40,02 s / 1,00096× | 2.564 / 2.477 | [20,21) / [28,29) | [20,21) / [27,28) | 37,48 ms | 61,76 |
| N=3 foco en CLIENT 2, CLIENT 2 | 40,03 s / 0,99922× | 2.560 / 2.327 | [20,21) / [23,24) | [20,21) / [22,23) | 30,24 ms | 58,75 |

La tabla filtra ventanas completas de cada fuente. El reloj y el contador de swaps nativos se publican desde el worker, y las tasas WebGL y rAF desde el colector de página. Sus bordes varían unos segundos. Los cuatro recorridos mantuvieron avance del mundo, sin desajustes del hook ni resync. Los p95/p99 de publicación WebGL permanecen en la misma banda amplia que SIM-STUTTER-1. La nueva medición de 1 ms distingue p99 de swap de 17–18 ms en single-player y hasta 27–28 ms en N=3. La comparación añade resolución diagnóstica, con la misma política de juego. [Resultado completo y secuencias de cada VM](../local/sim-stutter-2/safari-metrics.txt)

### Agrupación, sincronización y entrega al navegador

- **Agrupación nativa reproducida.** En la primera sesión N=3, el CLIENT 2 tuvo 1.936 intervalos de un tick, 295 de dos, 7 de tres y 4 de cuatro. En la segunda, con ese CLIENT enfocado y sin diagnóstico IPX, aún hubo 214 intervalos de dos ticks, 6 de tres y 3 de cuatro. En single-player y N=2, todos los intervalos válidos de esas ventanas tuvieron un tick por swap. La agrupación explica que CLIENT 2 vuelva a publicar una media de 56,85–58,75 imágenes/s conservando la velocidad de simulación. La fase de recuperación del bucle no genera imágenes intermedias.
- **La página sigue teniendo callbacks.** Safari entregó unos 75 rAF/s, con p99 entre 15 y 16 ms en todas las ventanas comparadas. En single-player, 328 de 2.248 callbacks observaron cero swaps nuevos, un 14,6 %, compatible con 75 callbacks/s y 64 swaps/s. En el CLIENT 2 de la primera sesión N=3 fueron 723 de 2.996, un 24,1 %, aun con un máximo rAF de 16 ms. La aplicación publica una imagen nueva con menor frecuencia en esa instancia y el hilo de página sigue recibiendo callbacks. Los mayores huecos de callback aislados llegaron a 35 ms en otros participantes. El observable público sigue siendo callback más serial de publicación, con la composición y el scanout fuera de medida.
- **Retención VM localizada.** En el HOST de la primera sesión N=3, fijando `t=0` al swap anterior, la VM estuvo retenida por la entrada principal `0x4f7fa0` desde `t=-0,88` hasta `t=19,56 ms`. El timer `0x48ed30` empezó a adquirirla en `t=0,20`, observó ese propietario y entró en `t=19,80`. El siguiente swap comenzó en `t=38,60` y terminó en `t=38,94 ms`. No hubo un proxy legacy de 16 ms o más registrado en esa ventana y esa captura HOST no perdió testigos. En la segunda sesión N=3, el mayor intervalo del HOST presentó otra espera del timer detrás de la misma entrada, con `18,12 ms` de adquisición y `0,32 ms` dentro de swap. Esto demuestra la espera de readmisión en una parte del hueco, y sitúa los dos picos antes de la publicación. La entrada principal abarca varios bloques y el testigo no identifica cuál prolongó la retención ni explica el resto del intervalo.
- **Costes y límites.** El p99 de `grBufferSwap` completo fue inferior a 2 ms en todas las instancias, con un máximo de 5,26 ms en la primera sesión N=3. En su CLIENT 2, `vmWait` tuvo p99 de [14,16) ms, `timerLate` de [0,2), `timerVmLate` de [18,20) y el proxy legacy de [0,2). `WorldUpdate` y el tramo de comandos gráficos `NativeBlockPipeline` llegaron respectivamente a 7,04 y 9,74 ms en ese CLIENT. Los costes de pared pueden solaparse con estados de espera. La toma agregada de página tardó como máximo 1,10 ms por ciclo de cinco segundos. El anillo de eventos del CLIENT 2 sobrescribió 1.941 registros en la primera sesión y 932 en la segunda, mientras que los histogramas siguieron contabilizando todas las muestras. Los picos de CLIENT sin testigo completo permanecen sin atribución.
- **Tráfico IPX.** El HOST extrajo 1.495 datagramas medidos en N=2, con edad máxima de 13,52 ms, y 2.876 en la primera sesión N=3, con máximo de 22,96 ms. Se cotejaron 12 ACK originales publicados/consumidos en N=2 y 28 en cada N=3. En los tramos de cadencia no apareció cola llena ni una pausa sostenida de sincronización. [Cadencia y cronología de esperas](../local/sim-stutter-2/safari-metrics.txt) · [Control de sesiones](../local/sim-stutter-2/safari.log)

## Controles y regresiones

| Recorrido | Liberaciones aplicadas | `keyup` → neutro en el mundo | Edad del datagrama neutro en cola HOST |
|---|---:|---:|---:|
| Individual | 3/3 | 6,78–27,02 ms | — |
| N=2 IPX | 3/3 | 56,56–68,62 ms | 1,76–3,68 ms |
| N=3 IPX | 6/6 | 44,50–107,12 ms | 1,98–13,68 ms |

Para los controles remotos se comprobó primero que el slot original estuvo activo y luego que EA hizo una sola transición posterior a neutro. El neutro se mantuvo en la muestra al menos 2,16 s después de soltar. Se cotejaron datagramas por emisor y frame cuando estaban presentes en el anillo. El máximo N=3 fue comparable a los 100,60 ms de SIM-STUTTER-1 y 109,16 ms de INPUT-LAG-2. Las carreras se cerraron en activo después de la captura y la verificación de entrada. [Comprobación por slot](../local/sim-stutter-2/release-check.txt) · [Datagramas N=2](../local/sim-stutter-2/n2-latencies.txt) · [Datagramas N=3](../local/sim-stutter-2/n3-latencies.txt)

- Compilación WASM FullHD y cinco componentes correctos: configuración/ABI, IPX, VM/FIFO, entrada/pausa y ciclo de hilos/ownership Glide3. Reloj/scheduler C++ correcto, perfil IPX 7/7, análisis de logs 5/5, relay 23/23 y launcher/captura 5/5. [Compilación](../local/sim-stutter-2/build.log) · [Regresiones](../local/sim-stutter-2/regressions.txt)
- Se sirvió una sola preview aislada MEMFS con roles nativos y relay local 8016. Los cinco artefactos y el manifiesto coinciden por hash y tamaño en HTTP con COOP/COEP. El paquete y el manifiesto del driver son idénticos a INPUT-LAG-2. La DLL `drivers/nglide/voodoo2a.dll` está en el preloader y se verificó el arranque del juego con Glide3 y backing 1920×1080 en Safari. [Preview diagnóstica](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-frame-pacing-20261121T205722Z/nfs3hp.html?stutterAudit=1&inputAudit=1) · [Verificación HTTP](../local/sim-stutter-2/http.txt)
- HEAD e índice se cotejaron con el inicio, junto con seis manifiestos de builds/previews, ocho archivos ajenos y nueve artefactos del inventario histórico aún presentes. Las otras 105 rutas ya estaban ausentes. Se reutilizó el directorio de compilación y la nueva ruta de 478 MiB se mantuvo aislada. [Integridad](../local/sim-stutter-2/integrity.txt)

## Resultado y alcance del cambio

Se reprodujo la entrega irregular de imágenes a velocidad EA normal y se localizó una espera real del timer por VM anterior al mayor hueco de swap del HOST. Los 101–166 ms originales no reaparecieron. La causa de la retención larga dentro de `0x4f7fa0` y la contribución del compositor a esos tirones siguen sin evidencia directa. La preview, por tanto, incorpora diagnóstico y conserva la política anterior. Para decidir una corrección hace falta enlazar el bloque activo del propietario durante la retención con el comienzo del hueco, y usar una captura de salida que permita atribuir un retraso específico al compositor si llega a quedar tras el commit.

Cambios en el observador de carrera y sus bordes de swap (`race_clock_observer.h`, `race_clock_bridge.h`, `draw_api_impl.h`), el muestreo de página (`game_preview.html`), los testigos de tiempos preexistentes (`webperformance.h/.cpp`, `mutex.cpp`, `timer.cpp`) y el fixture `glide3_graphics_launcher.cjs`. Física, reloj EA, IPX/ACK y la política VM/FIFO conservan su implementación.
