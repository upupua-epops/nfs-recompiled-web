# INPUT-LAG-2 — Drenaje IPX del HOST

## Línea base

INPUT-LAG-1 reprodujo la entrada tardía en Safari con tres jugadores. El CLIENT había procesado la liberación y el datagrama neutro ya estaba en `Socket::incoming` del HOST. La espera de los datagramas correlacionados osciló entre 0,82–1,64 s. El control N=2 dejó las mismas seis transiciones en cola entre 0,40 y 2,42 ms. [INPUT-LAG-1](input-lag-1-safari-controls.md#causa-localizada-en-la-cola-del-host)

Dos carreras nuevas N=3, con distinto orden de Join y la misma build FullHD MEMFS, desglosaron esa espera. La captura acota por `FS` y ventanas de aproximadamente un segundo los contadores de entrada, extracción, `FIONREAD` y `select`, el tiempo en la condición de datos, la readmisión de VM, la espera por registros libres y el despacho nativo. Los bordes de cada comando se relacionan por nodo emisor, bytes del datagrama y cursor; el reloj de cada navegador conserva su marca monotónica. [Trazas de referencia](../local/input-lag-2/)

## Causa demostrada

En 28 ventanas de acumulación de la primera carrera, el HOST encoló 57–70 y extrajo 40–50 datagramas por ventana, con medianas de 63 y 45. El receptor pasó 802–936 ms por ventana esperando readmisión de VM dentro de la llamada `0x4f5b69 → 0x4f53f0`. Hubo ventanas posteriores de drenaje rápido, coherentes con el retraso variable. Una muestra de liberación de freno se mantuvo 1.407,18 ms en la cola e hizo neutro el comando del slot remoto en el mundo del HOST 1.467,92 ms después de `keyup`. [Cronología por datagrama](../local/input-lag-2/before-latencies.txt)

El binario y la captura separan las rutas:

| Tramo | Evidencia |
| --- | --- |
| WebSocket → cola IPX | La inserción y la notificación siguieron inmediatamente a la entrega JS. El contenido del mensaje coincide en cliente y HOST, con la sustitución esperada del nodo en el relay. |
| `FIONREAD`, `select` y `recvfrom` | En la ventana de `19:54:22.493Z`, `FIONREAD` dio disponible en 45 de 45 consultas del socket. `select` no intervino. Las 45 extracciones se hicieron en 0,28 ms de tiempo total en la etapa de `recvfrom`, con cero esperas de condición, cero rechazos de espera y cero tiempo de readmisión en el propio `recvfrom`. |
| Lista libre y lista de recepción | `0x4f5b3d → 0x50df60` retira un registro libre. `0x4f5b59 → 0x50ded0` pone el registro nativo en la lista de recepción. La rama `0x4f5b91 → 0x4dfb70` no se ejecutó en esas ventanas. |
| `0x4f5b69 → 0x4f53f0` | `0x4f5424` toma la sección señalada por `0x566dfc`, `0x4f544e` llama al receptor por enlace y `0x4f5457` libera la sección. Los helpers anidados adquieren y liberan las secciones originales de las listas y de recepción. La implementación Win32 anterior readmitía la VM tanto al adquirir como al terminar cada `LeaveCriticalSection`. La misma ventana consumió 934,08 ms esperando VM dentro del callback. |
| Aplicación en el HOST | `0x4c625b → 0x4c66a0` escribe el comando del remitente. `0x4c6805` lo copia del anillo a `0x7d36f0 + 4·slot`. La observación en `0x4c680e` confirma el valor copiado y el cursor. |

La instrumentación de locks confirmó decenas de adquisiciones y liberaciones sobre múltiples objetos en el callback. Por ejemplo, la sección de la lista de recepción tuvo 90 pares en el callback para 45 datagramas de la ventana citada. La latencia se acumula por muchas readmisiones FIFO pequeñas a lo largo del camino original. Los datos acotan el coste al receptor activo y diferencian el fenómeno de un hilo dormido sin señal o de una única retención de VM. Los totales de cada segmento se miden en el hilo, y los tiempos de cada sección están incluidos en los del segmento. [Capturas del desglose](../local/input-lag-2/)

## Corrección acotada

El overlay sustituye únicamente el despacho del CALL original `0x4f5b69` por un envoltorio que sigue invocando exactamente el mismo destino y con la misma pila. Para activar el alcance, el hilo debe ser la ejecución original de `0x4f5b10`, `recvfrom` tiene que haber retirado y copiado íntegro un datagrama unicast EA `tag 6` y su buffer debe corresponder al registro del callback. Se exige `0x4f53f0`, proveedor IPX, topología Client-Server, HOST local 0, partida activa, sin cancelación y VM propia. El rol procede del estado nativo y la cardinalidad queda regida por EA.

Dentro de ese alcance, el import `0x400a48` libera la misma sección crítica Win32, una vez y con el mismo `stdcall`. Si la sección pertenece al hilo y es distinta de la VM, tiene una ruta que conserva la VM al terminar `LeaveCriticalSection`. La condición de sesión se relee al evaluar cada liberación. Conservan sus cesiones originales la espera por el socket, la lista libre, la inserción de un nuevo registro listo y los demás llamadores del import. El despacho y la contabilidad de CPU son los del ejecutable.

La primera candidata aplicó únicamente el cambio de `LeaveCriticalSection`. Sostuvo N=3. En N=4 completó Inicio/Loading con los 48 ACK originales, pero varias transiciones volvieron a quedar retenidas y la cola alcanzó su límite histórico de 128. Entre las muestras completas observadas, una liberación llegó al mundo del HOST a los 1.247,62 ms. Esta candidata sirve para la comparación y queda descartada como preview final. [Evidencia de la primera candidata N=4](../local/input-lag-2/leave-only-n4-latencies.txt)

La candidata final usa el mismo alcance para el import `0x400a14`, `EnterCriticalSection`. Cuando la extracción original observa más de un datagrama en cola, el callback puede hacer hasta 16 adquisiciones rápidas de secciones Win32 normales. Cada una toma el mismo mutex con `SDL_TryLockMutex` y registra propietario y profundidad. El intento falla ante contención, recursión o un objeto con admisión VM. En esos casos se ejecuta el `EnterCriticalSection` original. La sección exterior señalada por `0x566dfc` conserva siempre la adquisición original con readmisión FIFO, al igual que la entrada al siguiente registro nativo. El presupuesto se reinicia en cada despacho de un datagrama original. Esta condición depende del trabajo pendiente real y cubre N=2, N=3 y N=4 con el mismo código.

La cola sigue insertando y retirando siempre en orden. El clasificador de `tag 6` habilita el alcance únicamente tras una retirada real y no modifica la decisión de entrega. Los demás tamaños, mensajes, sockets, roles, callbacks, clocks y barreras siguen por las rutas previas. El test de control fuera del alcance ejecuta el import original con una sección y un contendiente reales. Comprueba que se libera la sección, el contendiente recibe su turno, el hilo recupera la VM y `ESP`, `EAX` y `EDX` mantienen el contrato.

## Comparación en carrera

Las pulsaciones aisladas de acelerador, freno y dirección se repitieron en todos los CLIENTS. Se capturan los dos bordes, la producción de entrada, el par inserción/extracción del datagrama y la copia al slot del mundo en HOST. El rango de edad usa únicamente datagramas correlacionados completos. La latencia de liberación es de `keyup` a que EA copia a neutro en el slot remoto. Para una pulsación aislada cuyo frame original se desplazó en el anillo nativo, se cotejó el primer neutro del mismo slot después de que EA aplicara el comando activo.

| Prueba Safari | Datagramas correlacionados | Edad en cola observada, mediana / máx. | Liberaciones aplicadas en HOST | `keyup` → neutro aplicado, máximo |
| --- | ---: | ---: | ---: | ---: |
| N=3 antes, mismo orden de Join que la candidata | 12 | 961,20 / 1.468,16 ms | 4 de 6 en las trazas correlacionadas | 1.502,48 ms |
| N=3, solo ajuste de `Leave` | 12 | 11,58 / 29,58 ms | 6 de 6 | 137,90 ms |
| N=2, solo ajuste de `Leave` | 6 | 0,48 / 13,94 ms | 3 de 3 | 101,68 ms |
| N=3, candidata final | 12 | 10,52 / 15,32 ms | 6 de 6 | 109,16 ms |
| N=4, candidata final | 18 | 10,20 / 41,34 ms | 9 de 9 | 148,38 ms |
| N=2, candidata final | 6 | 1,00 / 11,12 ms | 3 de 3 | 104,10 ms |

En la comparación N=3, la mediana por ventana de entrada/extracción pasó de 64/46 a 63/63. La mediana de espera VM en el callback bajó de 862,38 a 394,13 ms por ventana. El receptor volvió a esperar datos cuando el socket quedaba vacío. El HOST publicó y consumió los 28 ACK originales de carga, y los tres mundos y la presentación WebGL avanzaron. El cociente de simulación/real del HOST fue 1,00023× en 32,70 s válidos. La prueba N=2 conservó los 12 ACK originales y mostró variación transitoria del timer ya observada en el diagnóstico anterior. Cerró con 0,99544× en HOST y 1,00301× en CLIENT. En estos recorridos se observaron cero resync y cero desajustes del hook de reloj. [Antes](../local/input-lag-2/before-locks-latencies.txt) · [N=3](../local/input-lag-2/candidate-n3-latencies.txt) · [N=2](../local/input-lag-2/candidate-n2-latencies.txt)

La candidata final registra además el máximo de edad de **todas** las extracciones del receptor principal en cada ventana completa, mediante una marca monotónica en la cola. En la carrera N=3 fueron 3.043 extracciones en 47 ventanas activas, con máximo de 37,84 ms y sin saturación registrada. Los 28 ACK originales de inicio volvieron a publicarse y consumirse. El HOST acumuló 33,98 s válidos a 1,00095×, con deuda máxima de 56 ms, cero resync y cero desajustes del hook. [Liberaciones finales N=3](../local/input-lag-2/fast-n3-latencies.txt)

En N=4 la variante final ejercitó las adquisiciones rápidas con una mediana de 805 por ventana. Los cuatro mundos avanzaron y presentaron a 1920×1080. El HOST publicó y consumió los 48 ACK originales de inicio. En 60 ventanas activas, el receptor extrajo 5.809 datagramas y la edad máxima fue 46,08 ms, sin saturación registrada. La simulación del HOST avanzó a 0,99295× durante 45,74 s válidos, con deuda máxima de 41 ms, cero resync y cero desajustes del hook. Se observaron los comandos activos y su liberación para los tres CLIENTS. [Liberaciones finales N=4](../local/input-lag-2/fast-n4-latencies.txt)

En N=2 la variante final extrajo 945 datagramas en 30 ventanas activas. Edad máxima 18,98 ms, 12 ACK originales publicados y consumidos y cero saturaciones. Los tres ejes se activaron y volvieron a neutro en HOST. La simulación del HOST registró 0,99561× en 15,46 s válidos. El máximo puntual de deuda fue 825 ms, dentro de las variaciones ya observadas en los controles N=2 anteriores. [Liberaciones finales N=2](../local/input-lag-2/fast-n2-latencies.txt) · [Agregados finales](../local/input-lag-2/final-summary.txt)

Las seis muestras N=3 del baseline generaron el comando neutro entre 6,96 y 16,86 ms después de `keyup`. Con la variante final, ese tramo fue 17,62–43,62 ms en N=2, 7,44–29,80 ms en N=3 y 4,38–35,68 ms en N=4. La mejora medida se concentra entre producción y aplicación. Las 18 muestras finales contienen un comando activo en HOST antes de `keyup`, una sola transición posterior a neutro y estabilidad durante el resto del intervalo observado. [Comprobación por slot](../local/input-lag-2/world-input-checks.txt)

## Regresiones y conservación

- El build WASM FullHD, los componentes IPX y el control de `LeaveCriticalSection` fuera del alcance pasaron. La nueva primitiva rechazó un mutex ocupado desde otro hilo, la adquisición recursiva y el mutex de VM. Pasaron además el componente de readmisión VM/FIFO y la integración de hilos Glide3.
- El fixture `web_pause_input_test` agotó una vez el plazo de su semáforo `queued` al lanzarse junto con el enlace y las carreras. Se conservaron la aserción y la salida inicial. El fixture no enlaza IPX y `Mutex::lock`/`unlock` conservan el código previo. Al ejecutar el fixture de forma aislada, la referencia guardada y el binario actual pasaron el mismo control. [Fallo conservado](../local/input-lag-2/web_pause_input_test-fast.log) · [Control actual](../local/input-lag-2/web-input-lag-1-v1-web_pause_input_test-control.log)
- Los tests IPX/TCP del relay terminaron 23/23 y el perfil IPX 7/7. Se verificaron contra el PE original los CALLs de sondeo, recepción, adquisición y consumo citados arriba. [Relay](../local/input-lag-2/relay-all.log) · [PE](../local/input-lag-2/pe-sites.txt)
- La candidata conserva el paquete de recursos de NET-INTEGRATION-1, la DLL `drivers/nglide/voodoo2a.dll`, FullHD y el manifiesto Glide3. Verifiqué por HTTP el HTML, JS, WASM, recursos, símbolos, COOP/COEP y el perfil MEMFS con relay local 8016. [Verificación HTTP](../local/input-lag-2/fast-http.txt)
- Las tres builds conservadas, los ocho archivos ajenos y los nueve artefactos del inventario que seguían presentes conservan su hash. Las otras 105 rutas ya constaban eliminadas antes de esta tarea. `port-web` conserva HEAD `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` e índice vacío. Se reutilizó el directorio de compilación de diagnóstico, con nuevas rutas aisladas para cada preview probada. [Integridad](../local/input-lag-2/integrity.txt)

Cambios en `experiments/netipx1/guest.cpp` y `.h` para el alcance, fallback y métricas. `scripts/prepare-net-ipx2-profile.py` autentica los anclajes de observación y el despacho. `include/lib/mutex.h` y `src/lib/mutex.cpp` aportan la adquisición no bloqueante de un recurso Win32. `src/lib/pauseaudit.cpp` añade la observación del consumo por slot del HOST. `tests/netipx1_guest.cpp` cubre el control de ABI, propiedad, contención y readmisión original.

## Preview y alcance probado

La preview Glide3 FullHD usa MEMFS y roles automáticos mediante Create/Join. El relay local es `ws://127.0.0.1:8016/netipx1/ipx2`. `inputAudit=1` habilita detalles adicionales por ventana y transiciones de entrada. [Abrir la preview](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-drain-fast-cs-20261121T200648Z/nfs3hp.html?inputAudit=1)

Las carreras utilizaron ventanas independientes de Safari en el mismo Mac con relay loopback. Los valores de latencia corresponden a esas condiciones y a los recorridos Create/Join, Ready/Start, Loading y conducción con pulsaciones y liberaciones repetidas. La latencia de presentación, el tráfico en WAN y la finalización natural de una carrera quedan fuera de estas mediciones. Para repetir la captura, pulsar y soltar brevemente acelerador, freno o dirección desde cada CLIENT, dejar un intervalo neutro y descargar los logs de todos los participantes antes de recargar. En el HOST, las etapas 35/36 prueban la cola y la 37 prueba el neutro aplicado por EA en el slot del remitente.
