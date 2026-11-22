# SIM-STUTTER-3 — Trabajo durante retenciones de VM en FullHD + IPX

SIM-STUTTER-2 localizó un hueco de 38,94 ms en un HOST N=3. El siguiente `grBufferSwap` ocupó 0,34 ms y el timer `0x48ed30` esperó 19,60 ms ante el propietario `0x4f7fa0`. Esa captura muestra la espera y el propietario. Carece de tiempos de trabajo dentro de la retención. Se conservó como referencia de la misma ruta, sin cambiar el reloj ni forzar una reproducción de la carrera histórica. [Informe y cronología anterior](sim-stutter-2-frame-pacing.md)

## Medición

`vmOwnerAudit=1` añade testigos a la adquisición exterior y liberación final de `ExecutionContext` en las entradas observadas `0x4f7fa0`, `0x48ed30`, `0x4df730` y `0x4f5b10`. El tiempo se asigna al ámbito TLS más interno. Una cesión cierra la retención y las esperas fuera de VM quedan fuera del tiempo del propietario. Al readmitirse un hilo se comienza otra retención, conservando su ámbito lógico. Las adquisiciones recursivas conservan la profundidad original. Un muestreo incompleto no altera decisiones. [Adquisición/liberación](../src/lib/mutex.cpp) · [Observador](../src/lib/webperformance.cpp)

| Campo | Borde |
|---|---|
| `raceLoop` | Tiempo restante dentro del bucle original `0x4c4e40`. |
| `worldUpdate` | Cuerpo original `0x4c48d0`, con tick observado en `0x4c4a9c`. |
| `nativeScene` | Cuerpo original `0x41cdc0`, que prepara y emite la escena. Está separado del update y de los ámbitos hijos instrumentados. |
| `glideAcquire`, `glideRelease` | Adquisición y retirada efectivas de la lease Glide3, tras sus guardas originales. Incluye las operaciones del backend realizadas dentro de esos ámbitos. |
| `swap` | Entrada a `grBufferSwap` hasta retorno observado, con el coste de publicación diagnóstica separado cuando ocurre dentro de la llamada. |
| `ipxSend`, `ipxReceive` | Adaptador `sendto` y receptor original `0x4f5b10`. Las esperas cargadas a estos campos ocurrieron poseyendo la VM. |
| `diagnostics` | Emisión del snapshot de carrera y coste de serialización nativa dentro de ese ámbito. |
| `proxyMs` | Subconjunto de cada fila, medido en la espera síncrona legacy del SDK. No se suma al total y no equivale al tiempo GPU. |

Cada snapshot conserva hasta ocho de las retenciones de ≥10 ms más largas del principal y ocho de las demás entradas seleccionadas, más ocho adquisiciones largas del timer. Registra begin/end, hilo propietario, entrada, total exclusivo por ámbito, el mayor tramo contiguo de cada ámbito y su extremo. Tick y swap guardan sus stamps dentro de las muestras retenidas. Se contabilizan longitud y descartes sin esperar al colector. Los histogramas de SIM-STUTTER-2 siguen midiendo todo su conjunto original. Los testigos por rango no son un censo de retenciones y las métricas entre hilos no se suman. [Métricas y tags](../experiments/modern-glide3/race_clock_observer.h)

Los recorridos se hicieron en Safari con backing 1920×1080, la misma configuración de gráficos, flags `stutterAudit=1&inputAudit=1`, foco en HOST durante mediciones IPX y relay local 8016. El A/B de coste usa el mismo binario y las mismas tres ventanas de N=3, primero observador de propietario apagado y después encendido. Descarta la transición de foco y toma ventanas completas. El orden es consecutivo y la escena puede variar. Se comparan cadencia, colas y coste de recolector como indicadores, sin atribuir toda diferencia a la instrumentación.

## Primera captura y refinamiento

En la primera preview, las retenciones más largas del principal incluyeron la escena en los tres modos. En el CLIENT N=2, una retención de 22,14 ms incluyó 12,74 ms en `0x41cdc0`, 8,50 ms en el bucle restante y 0,32 ms en swap. `0x48ed30` aguardó 18,02 ms y obtuvo la VM 0,02 ms después de liberarla el principal. En N=3, CLIENT 2 volvió a mostrar esa secuencia. En su mayor hueco de 29,08 ms, una retención de 13,58 ms incluyó 8,24 ms de escena y el timer entró tras 13,22 ms de espera. En otra captura N=3, CLIENT 1 tuvo un hueco de 26,18 ms. Su timer esperó 23,62 ms y entró 0,04 ms después del release. La escena ocupó 6,70 ms de esa retención de 24,22 ms. Otros 16,44 ms quedaron fuera de los ámbitos precisos, con 6,34 ms de proxy legacy dentro de ese tramo. Eso justificó perfilar más callsites. [Primera cronología de propietarios](../local/sim-stutter-3/owner-metrics.txt)

El primer activado/desactivado inició N=3 con el observador apagado. Al encenderlo en carrera, el ámbito padre de `0x4c4e40` ya estaba construido y la primera implementación contabilizó su residual como `other`. Los tramos específicos de escena, mundo y proxy siguieron teniendo sus propias medidas. La preview de detalle mantiene la etiqueta TLS del bucle desde su entrada, incluida la configuración apagada, para que un cambio de diagnóstico a mitad de carrera no pierda esa procedencia.

El detalle añade nueve bordes con destino nativo conocido. Se contrastaron los nueve CALL rel32 directamente con el PE Modern de este paquete. Quitar únicamente los brackets diagnósticos recupera byte a byte la traducción IPX anterior. Cambiar los bytes del CALL de control se rechaza. [Bytes y destinos](../local/sim-stutter-3/native-calls.txt) · [Comprobación del overlay](../local/sim-stutter-3/overlay-check.txt)

| Callsite original | Destino instrumentado |
|---|---|
| `0x4c4e93` | `0x4e7630`, despacho de callbacks periódicos nativos |
| `0x4c50fd`, `0x4c5128` | `0x423b80` |
| `0x4c5227`, `0x4c522e` | `0x4215c0`, `0x485640`, trabajo antes del tramo de actualización/presentación |
| `0x4c52f1` | `0x4c67a0`, aplicación de entradas de red |
| `0x4c5392`, `0x4c5469` | `0x426680` |
| `0x4c5481` | `0x4c4480`, mantenimiento del bucle al final de iteración |

## Secuencia causal en la preview de detalle

En el HOST N=3, la mayor retención emparejada con un hueco de swap duró **21,90 ms**. El tick 6125 y su swap ya habían concluido cuando el principal siguió trabajando bajo la misma adquisición. Se comprobó identidad del hilo propietario, entrada guest e intersección temporal antes de emparejar la espera del timer. Las marcas siguientes se refieren al retorno de ese swap.

| Tiempo relativo | Testigo |
|---:|---|
| −1,52 ms | El hilo principal `0x4f7fa0` adquiere la VM. |
| −0,66 ms | Se observa el tick 6125. |
| 0,00 ms | Concluye el swap del tick 6125. El principal conserva la VM. |
| +1,48 ms | El timer `0x48ed30` intenta adquirir la VM y observa al mismo propietario. |
| +10,16 a +17,52 ms | Mayor tramo contiguo de `0x41cdc0`, **7,36 ms**. El timer sigue esperando. |
| +20,38 ms | Libera el principal, tras **10,98 ms de escena** y **9,24 ms de trabajo restante en `0x4c4e40`** durante toda la retención. |
| +20,60 ms | El timer entra, **19,12 ms** después de pedir la VM. |
| +24,44 a +24,92 ms | Se llama y retorna del siguiente swap, con un tick adicional. |

La escena nativa `sub_41cdc0` prepara y emite trabajo gráfico bajo el propietario del juego. Sus CALL incluyen la preparación de vista y listas, llamadas a `0x41b300` y recorridos de `0x41ca40`. El testigo demuestra que ejecutar la escena tras el swap anterior retuvo la VM durante una parte material de la espera. La llamada de swap anterior ocupó 0,54 ms dentro de la retención, el update 0,84 ms, y la entrada/retirada de Glide3 0,10/0,20 ms. Hubo 0,48 ms de proxy legacy en el residual de bucle, incluido dentro de sus 9,24 ms. La ruta IPX etiquetada no aparece en esa retención. No se identifica la ejecución física GPU ni se deduce que todos los tirones tengan la misma causa. [Testigos por hilo, tiempo y ámbito](../local/sim-stutter-3/detail/owner-metrics.txt)

La escena fue el mayor ámbito exclusivo en 37/37 retenciones retenidas en single-player, 44/51 en el CLIENT N=2, 45/51 en CLIENT 1 N=3, 48/49 en CLIENT 2 N=3 y 32/52 en HOST N=3. En las otras 20 del HOST dominó el residual del bucle. La comparación se limita a la selección de retenciones largas. Los nuevos CALL de detalle que aparecieron dentro de esas muestras aportaron hasta 0,02 ms por categoría. No reapareció delante de esos testigos la retención de CLIENT 1 de la primera captura con 6,34 ms proxy. Las variaciones de algunas centésimas en los bordes y en el resumen de proxy quedan a la resolución observada del reloj y de la publicación. Ninguna conclusión depende de ordenar esas marcas tan próximas.

El HOST registró en la condición de detalle 33 intervalos con dos o más ticks entre swaps y hasta tres ticks en un intervalo. Su pico de 22,44 ms con dos ticks es un caso distinto del anterior, que tuvo un tick. Esa distribución confirma el mecanismo de recuperación del scheduler observado en SIM-STUTTER-2. No se forzaron ticks ni presentaciones. [Cadencia por instancia](../local/sim-stutter-3/detail/safari-metrics.txt)

## Comparación de cadencia y coste

| Instancia | p99 swap SIM-STUTTER-2 | p99 swap SIM-STUTTER-3 detalle apagado | p99 swap con detalle | Máximo con detalle | Reloj EA/real con detalle |
|---|---|---|---|---:|---:|
| Individual | [17,18) ms | — | [17,18) ms | 18,44 ms | 1,00022× |
| N=2 HOST | [18,19) ms | — | [17,18) ms | 21,84 ms | 1,00231× |
| N=2 CLIENT | [21,22) ms | — | [22,23) ms | 29,84 ms | 1,00149× |
| N=3 HOST | [19,20) ms | [18,19) ms | [20,21) ms | 24,92 ms | 0,99910× |
| N=3 CLIENT 1 | [22,23) ms | [21,22) ms | [22,23) ms | 31,70 ms | 0,99890× |
| N=3 CLIENT 2 | [24,25) ms | [22,23) ms | [22,23) ms | 32,50 ms | 1,00003× |

La referencia SIM-STUTTER-2 usa la sesión con foco en HOST y las mismas opciones de gráficos. El A/B de coste SIM-STUTTER-3 usa tramos contiguos de la misma carrera. La mediana de recolección por ciclo de cinco segundos en HOST/CLIENT 1/CLIENT 2 fue 0,74/0,66/0,64 ms apagado y 1,11/1,07/0,87 ms encendido. El mayor coste por ciclo fue 1,22 ms. El p99 de rAF siguió en [15,16) ms en los tres. En el tramo apagado del CLIENT 2 hubo un hueco de 39,36 ms y por diseño ese intervalo carece de reparto por ámbito. Los aumentos de p99 de 0–2 ms al activar el observador incluyen variación de escena y planificación. El A/B mide la carga agregada observable y no aísla un coste exacto de los probes en el worker. [Datos del A/B](../local/sim-stutter-3/detail/safari-metrics.txt)

## Bloqueo de una corrección funcional

La operación identificada en el HOST es la preparación y emisión de escena de `0x41cdc0` bajo la misma adquisición que conservó el bucle tras el swap. Acortarla funcionalmente requiere identificar trabajo redundante o una frontera que permita separar la escena sin tocar la consistencia de sus lecturas guest, registros, orden de comandos ni lease de Glide3. La evidencia actual muestra trabajo legítimo y un residual importante de `0x4c4e40` en el mismo hold. El mayor hueco de SIM-STUTTER-2 no se repitió en HOST con detalle activo y sus datos históricos carecen de esos bordes. No hay base para liberar VM dentro de la escena ni para modificar temporizadores. El cambio entregado se limita a diagnóstico.

## Validación y entrega

- La preview de detalle arrancó y corrió en Safari individual, N=2 y N=3. El A/B N=3 completó ambos tramos y el HOST publicó y consumió 28 ACK originales. En N=2 fueron 12. Las carreras se cerraron en activo. En las ventanas de diagnóstico el máximo de edad de recepción medido en HOST fue 14,38 ms en N=2 y 28,24 ms en N=3. [Control y capturas](../local/sim-stutter-3/detail/safari.log)
- Validé una transición activa seguida de un único neutro y estabilidad posterior. Individual **3/3** en 4,40–23,86 ms. N=2 **3/3** en 25,76–45,80 ms y cola de los datagramas neutros de 0,02–4,00 ms. N=3 **6/6** en 67,26–112,92 ms y cola de 0,20–12,82 ms. Los neutros remotos siguieron estables por al menos 2,16 s tras soltar. [Aplicación por slot](../local/sim-stutter-3/detail/release-check.txt) · [N=2](../local/sim-stutter-3/detail/n2-latencies.txt) · [N=3](../local/sim-stutter-3/detail/n3-latencies.txt)
- Pasaron la compilación WASM y los cinco componentes de configuración/ABI, IPX, VM/FIFO, entrada y ciclo de hilo Glide3. Pasaron el reloj/scheduler C++, perfil IPX 7/7, analizador 5/5, relay 23/23 y launcher/captura 5/5. [Compilación final](../local/sim-stutter-3/build-detail.log) · [Regresiones](../local/sim-stutter-3/regressions.txt)
- La preview final usa MEMFS, roles originales y relay 8016. El paquete y manifiesto Glide3 coinciden con INPUT-LAG-2 y la DLL `drivers/nglide/voodoo2a.dll` figura en el preloader. Se verificaron hashes HTTP, COOP/COEP, arranque real y backing FullHD. Quedaron separadas la primera preview diagnóstica y la refinada, de 478 MiB cada una según `du`. [Preview final](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-vm-owner-detail-20261121T212953Z/nfs3hp.html?stutterAudit=1&inputAudit=1&vmOwnerAudit=1) · [Paquete HTTP](../local/sim-stutter-3/http.txt)
- Cambios en el observador `webperformance.h/.cpp` y sus bordes de mutex, en los ámbitos Glide3, en los bordes IPX y en el overlay de callsites. HEAD, índice, siete builds y previews previas, ocho archivos ajenos y los nueve artefactos presentes del inventario histórico conservan sus hashes. Las otras 105 rutas ya estaban ausentes al iniciar. [Integridad](../local/sim-stutter-3/integrity.txt)
