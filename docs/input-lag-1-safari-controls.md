# INPUT-LAG-1 — Latencia y liberación de teclas en Safari

La latencia se reprodujo en clientes de IPX N=3. El teclado entregó `keyup` y el juego produjo el comando neutro antes de que el HOST almacenara la entrada remota. Las pruebas individuales FullHD y N=2 acotaron la latencia en esos dos recorridos. El informe conserva las mediciones por versión y la evidencia necesaria para acotar una corrección.

## Evidencia original

Las tres capturas pertenecen a una carrera IPX de tres máquinas en `nfs3-glide3-fullhd-ipx-20261121T182624Z`, con Safari 26.2, ventanas a DPR 2 y backing 1920×1080. Se identificaron por el índice EA y la dirección IPX. Llevan el mismo arranque de carrera cerca de las 18:50:36 UTC. El HOST publicó y consumió los 28 ACK originales de Start/Loading, con dos remotos por invocación. [Logs originales](../local/input-lag-1/)

| Archivo | Máquina y nodo | Simulación / real | Deuda máxima de deadline | Máximo de entradas pendientes | Reinicios nativos del deadline |
| --- | --- | ---: | ---: | ---: | ---: |
| `browser-log-3.txt` | HOST 0, `0200000000fe` | 0,99343× | 248 ms | 3 | 0 |
| `browser-log-2.txt` | CLIENT 1, `0200000000fc` | 0,99348× | 1.012 ms | 1 | 9 |
| `browser-log.txt` | CLIENT 2, `020000000100` | 0,99341× | 1.010 ms | 1 | 7 |

Las muestras de mundo avanzaron hasta la descarga, con cero desajustes entre el hook y el contador nativo, y sin resync del cursor local de entradas durante las ventanas activas. La deuda es `SDL_GetTicks() - [0x79c178]` cuando es positiva. El binario reinicia el deadline en `0x48ed8e…0x48eda2` si excede aproximadamente un segundo. La deuda y sus reinicios describen al temporizador. Los logs no identifican la pulsación física ni cuándo el comando del coche quedó neutro.

No hubo transición de fullscreen en las capturas. En CLIENT 2, 59 resúmenes de foco muestran `gameFocused=false` y `heldKeyCount=0`, frente a 13 con foco. El mapa de teclas del launcher es un recuento muestreado de teclas del navegador. Los diagnósticos anteriores de tecla detallan navegación durante pausa, y la carrera aportada contiene solo las transiciones de fase. Esto impide atribuir el síntoma original a una liberación perdida, a Windows/SDL, a la red o al temporizador a partir de esos tres archivos.

## Comparación con FullHD estable e IPX anterior

Los manifiestos de las tres builds coinciden para `src/lib/window.cpp`, `src/lib/winapi/user32.cpp`, `idirectinputdevice.cpp`, `web/fullscreen.js`, `race_clock_observer.h`, `race_scheduler_audit.h` y el driver Glide3. La preview IPX anterior y la unificada coinciden también en el adaptador IPX y `Mutex`. El `Mutex` de FullHD estable precede a `tryAdmissionSnapshot` y los hooks `nativewaitaudit`. El orden de tickets, el propietario y la exclusión de VM siguen la misma implementación FIFO en la diferencia revisada. La unificación cambió el menú de proveedor y el arranque del relay desde el launcher. [Manifiestos y mediciones anteriores](../local/input-lag-1/build-comparison.txt)

La aceptación histórica de FullHD estable registró 0,999982× durante 93,24 s válidos. NET-IPX-5 ya mostró deuda en carrera N=3 antes de la unificación, 855 ms en HOST y 1.007 ms en un CLIENT en la captura comparada. La prueba individual original de NET-INTEGRATION-1 registró 0,999864× y 15 ms de deuda. Son muestras de reloj obtenidas con cargas y ventanas diferentes. La ruta anterior carece de las marcas de liberación necesarias para calcular latencias por tecla comparables. [Aceptación FullHD](modern-glide3-1080.md) · [NET-IPX-5](net-ipx5-safari-n4-validation.md) · [NET-INTEGRATION-1](net-integration-1-fullhd-ipx.md)

## Ruta y observación

El teclado de carrera de este perfil sigue Safari → callback de SDL3/Emscripten → `SDL_WaitEvent` → `WM_KEYDOWN/WM_KEYUP` → `GetMessageA` → `DispatchMessageA` → WndProc original. El estado de los scancodes se lee en `0x431800`/`0x48f8db` desde `0x564818`. `GetDeviceState` en DirectInput atiende al gamepad y `GetDeviceData` al ratón en este port. La validación usa las flechas del teclado.

`0x41d801 → 0x48f550` produce el comando local en `0x79c338`. `0x48fa8f → 0x4c60c0` lo incorpora a la coordinación IPX original. En el mundo, `0x4c52f1 → 0x4c67a0` copia la entrada del slot a `0x7d36f0 + 4·slot` antes de avanzar el consumidor en `0x4c682d`. Se lee ese comando tras el avance de mundo `0x4c4a9c`, reutilizando la observación existente. El slot se toma de `0x6fd4f4` y se valida contra el recuento de jugadores. [Ruta original de producción y consumo](net4e2a-native-runtime8-bootstrap.md)

La opción `?inputAudit=1` activa el anillo acotado existente para las cuatro flechas. La captura usa marcas monotónicas locales en la misma instancia, con el origen que usa `emscripten_get_now` en esta build. Las etapas 11–15 mantienen el recorrido existente desde traducción SDL hasta retorno de WndProc. En 11 se registra de forma opcional la edad en la cola SDL. La etapa 21 añade llegada DOM, edad de evento, confianza, repetición, foco y fullscreen. La etapa 30 solo se registra al cambiar la máscara de teclado, el comando producido o el comando del mundo. Para las mediciones, la dirección ocupa el primer byte con signo, acelerador el segundo, y freno el tercero, verificados con pulsaciones separadas. El registro diferencia la liberación real de la liberación que el launcher ya emite al perder foco.

## Mediciones controladas

El controlador envió secuencias cortas, largas y alternadas mediante teclas de Safari WebDriver. Las duraciones de entrada y los intervalos se miden en el navegador y en el guest. La liberación se verifica cuando el comando que usa el mundo vuelve a neutro para esa acción. El muestreo posterior a la actualización tiene la resolución del paso de mundo, aproximadamente 15,625 ms. En individual se comprobó también fullscreen. En IPX N=2 se probó pérdida de foco hacia la barra y cambio entre ventanas mientras había una tecla pulsada.

| Recorrido | `keyup` completos medidos | DOM → traducción SDL, máx. | DOM → retorno WndProc, máx. | DOM → comando neutro en el mundo, mediana / máx. |
| --- | ---: | ---: | ---: | ---: |
| Individual FullHD | 21 | 1,28 ms | 11,06 ms | 13,00 / 30,94 ms |
| IPX N=2 HOST | 17 | 1,28 ms | 14,22 ms | 18,94 / 31,80 ms |
| IPX N=2 CLIENT | 17 | 1,24 ms | 16,70 ms | 75,00 / 100,04 ms |

El CLIENT N=2 produjo el comando neutro con mediana de 26,56 ms desde DOM, frente a 75,00 ms en el mundo. La parte adicional se observa con el comando local ya neutro y el mundo aún consumiendo un comando anterior. Esto localiza el retraso medido después de la entrega de teclado, en el tramo entre producción, coordinación IPX y consumo nativo. La instrumentación actual no mide cada datagrama de entradas ni atribuye un tiempo individual al relay.

La pérdida de foco dejó neutros los comandos mediante la liberación existente. Desde esa liberación de limpieza, se midieron 13,66 ms en individual, 29,66–31,46 ms en HOST N=2 y 66,52 ms en CLIENT N=2. Se comprobaron nuevas pulsaciones al recuperar foco. Una secuencia alternada HOST N=2 sobrescribió diez filas del anillo antes de la lectura. El retorno de dirección en ese intervalo queda indeterminado y se excluyó de las 17 liberaciones completas. [Mediciones por tramo](../local/input-lag-1/input-measurements.txt)

## Reproducción IPX N=3

Tres Safari entraron en carrera FullHD, con HOST máquina 0 y CLIENTS máquinas 1 y 2. El HOST publicó y consumió los 28 ACK originales de inicio y carga. Durante la prueba, el HOST siguió aplicando comandos con una latencia similar a N=2. En ambos CLIENTS la liberación llegó a WndProc y neutralizó la producción local mucho antes de neutralizarse el comando del mundo. Las latencias siguientes corresponden a transiciones completas identificadas en el anillo. Las secuencias alternadas que se solapan con una respuesta tardía requieren una correlación separada.

| Máquina | Liberaciones completas | DOM → WndProc, máx. | DOM → producción neutra, máx. | DOM → mundo neutro, mediana / máx. |
| --- | ---: | ---: | ---: | ---: |
| HOST 0 | 19 | 15,72 ms | 49,14 ms | 26,54 / 49,14 ms |
| CLIENT 1 | 13 | 12,40 ms | 51,82 ms | 608,64 / 1.877,68 ms |
| CLIENT 2 | 13 | 22,22 ms | 43,18 ms | 1.231,34 / 1.791,78 ms |

La máquina 2 ofrece además una secuencia corta verificable. En la muestra 449 suelta acelerar. El comando producido y el aplicado están neutros en la muestra 455. Tras otra pulsación y liberación, ambas de dirección derecha, el mundo aplica `0x0000ff00` en la muestra 501 con las cuatro teclas liberadas y el productor aún neutro. Vuelve a neutro en 502. La traza conserva todos los eventos de ese intervalo. La recuperación de un comando antiguo en el mundo queda demostrada. [Capturas y mediciones](../local/input-lag-1/)

### Seguimiento del comando original

El overlay IPX añade cuatro muestras optativas de cambios de comando. `0x4c61c6` observa en CLIENT el original ya copiado en el mensaje de tag 6 justo antes de `0x4c61ce`. `0x4c6790` en HOST observa el comando escrito para el remitente, antes de incrementar su cursor. `0x4c6945` observa el comando que se copia al agregado para el frame del HOST. `0x4c65ea` observa el comando que el CLIENT ha escrito en el anillo antes de incrementar el cursor. Se conservan el slot, el cursor observado y el cursor de consumo. En la primera etapa, el cursor es el de los agregados ya recibidos por el CLIENT. La petición CLIENT original lleva tag, un byte de lead y los cuatro bytes del comando, de modo que ese cursor local no identifica el mensaje en el cable. Las pulsaciones aisladas y las transiciones de palabra permiten cotejarlo con el comando en HOST.

En la segunda carrera N=3, máquina 2 pulsó freno brevemente. `keyup` ocurrió a `19:25:38.361Z`. A `38.372Z` el comando neutro ya estaba en el mensaje del CLIENT. El HOST almacenó el freno a `38.727Z` en el frame 1137 y el neutro a `38.857Z` en 1141. Ambos se incorporaron al agregado con esos mismos frames. El CLIENT que originó la pulsación aplicó el freno a `38.816Z`, 455 ms después de soltarlo, y el neutro a `38.935Z`, 574 ms después. El retraso mayor está antes del almacenamiento en HOST. Una pulsación derecha reprodujo la misma secuencia, con `keyup` a `19:25:44.586Z`, comando neutro preparado a `44.589Z`, almacenado en HOST a `45.271Z` y aplicado en CLIENT a `45.326Z`. [Trazas por slot y cursor](../local/input-lag-1/ipx-native-stages-n3.txt)

La siguiente carrera N=3 observó además los bordes WebSocket en los navegadores. La comparación del datagrama tiene en cuenta que el relay sustituye los primeros seis bytes de destino por el nodo remitente. Los puertos, framing original, identificador de cuatro bytes y comando coinciden en envío y recepción. El reloj de estas mediciones está normalizado al origen temporal del navegador. Los dos extremos se ejecutaron en la misma máquina. [Correlación por datagrama](../local/input-lag-1/ipx-wire-stages-n3.txt)

| Liberación del CLIENT | Identificador en el mensaje | Preparación EA → WebSocket CLIENT | WebSocket CLIENT → recepción JS HOST | Recepción JS HOST → escritura nativa HOST |
| --- | --- | ---: | ---: | ---: |
| Acelerar, máquina 1 | `376cde44` | 0,66 ms | 0,78 ms | 599,30 ms |
| Frenar, máquina 2 | `6e4b4128` | 0,90 ms | 0,46 ms | 1.758,38 ms |
| Girar a la derecha, máquina 2 | `241a26fb` | 0,78 ms | 0,56 ms | 1.476,62 ms |

La última columna coteja el cambio de comando observado en ambos extremos de una sola pulsación. El callback de juego no expone los cuatro bytes del identificador externo. La fase de red hasta el HOST JS sí se cotejó por identidad de datagrama. En los tres casos la entrada obsoleta ya había llegado a JS mientras el juego seguía procesando comandos anteriores.

### Causa localizada en la cola del HOST

La build `input-queue` observa dos bordes adicionales del mismo datagrama, con el nodo de origen, el identificador original y la profundidad de la cola. Etapa 35 es la inserción en `Socket::incoming` dentro de `deliver`, al entrar por `nfs_ipx_input`. Etapa 36 es la retirada de la cabeza en el `recvfrom` original, sin contar `MSG_PEEK`. El receptor binario llama a `recvfrom` desde `0x4f5b4c → 0x4f5950 → 0x4f597d`, y el despacho de juego acaba en `0x4c61e0 → 0x4c625b → 0x4c66a0`. Las muestras están acotadas a transiciones de los ejes de los datagramas CLIENT originales. El límite del socket, FIFO, notificación, payload y retornos conservan sus valores previos.

La primera ejecución de esta build se interrumpió al bloquearse la sesión de macOS durante Join. El siguiente intento detectó la sesión WebDriver huérfana. Se comprobó su URL y se cerraron solo las ventanas de la prueba interrumpida. Una nueva sesión, con orden CLIENT invertido, llegó a carrera en las tres instancias y volvió a publicar y consumir los 28 ACK originales de Start/Loading.

| Transición CLIENT | Datagrama | Pendientes al entrar, incluida la muestra | Tiempo de espera en `Socket::incoming` | Retirada → escritura EA |
| --- | --- | ---: | ---: | ---: |
| Acelerar, slot 2, pulsación | `314e9029` | 103 | 941,56 ms | 0,22 ms |
| Acelerar, slot 2, liberación | `355275fd` | 106 | 820,94 ms | 0,16 ms |
| Frenar, slot 1, pulsación | `15384d6b` | 89 | 1.431,82 ms | 0,38 ms |
| Frenar, slot 1, liberación | `183bb7af` | 90 | 1.360,82 ms | 0,26 ms |
| Derecha, slot 1, pulsación | `7c1f095f` | 83 | 1.636,76 ms | 0,28 ms |
| Derecha, slot 1, liberación | `7f23138a` | 85 | 1.537,58 ms | 0,08 ms |

La inserción ocurre dentro de 0,02 ms de la recepción JS en esas muestras. Los seis datagramas coinciden en los cuatro bordes observados, desde `WebSocket.send` hasta la retirada. En esta repetición ambos bordes de cada pulsación corta acabaron en el mismo frame del HOST, por lo que el agregado no llegó a aplicar el comando activo. Las carreras de diagnóstico anteriores sí lo aplicaron después de soltar la tecla. La misma espera puede manifestarse como acción tardía o como pulsación breve que se pierde en la aplicación del agregado. [Trazas de cola y datagramas](../local/input-lag-1/ipx-queue-stages-n3.txt)

En el control N=2 de la **misma build**, las seis transiciones de acelerar, frenar y girar a la derecha encontraron un solo datagrama pendiente, incluida la propia muestra. Las esperas fueron de 0,40 a 2,42 ms. Los tres comandos se aplicaron y, después de `keyup`, el CLIENT volvió a neutro en 113,34 ms (dirección), 114,08 ms (acelerador) y 124,94 ms (freno). El HOST publicó y consumió los 12 ACK originales del tramo de inicio. [Control N=2 con la misma traza](../local/input-lag-1/ipx-queue-stages-n2.txt)

Los relojes de las primeras carreras N=3 seguían entre 0,989× y 0,990×, con un máximo de una entrada pendiente en el cursor local del programador, sin resync ni desajustes de actualización. La retención medida pertenece a otra cola. Sigue pendiente explicar qué limita el servicio del receptor del HOST en esas ventanas. Los resúmenes de VM no identifican cuánto tiempo pasó ese hilo en cada espera. Para distinguir espera de readmisión, falta de un registro libre y tiempo de servicio del receptor, hacen falta intervalos por `FS` en `0x4f5b3b` y `0x4f5b91…0x4f5b94`, correlacionados con la profundidad del socket y la adquisición de contexto de su `recvfrom`. [Comparación de relojes y cursores](../local/input-lag-1/loading-and-scheduler.txt)

## Validaciones de compilación e integridad

| Comprobación | Resultado |
| --- | --- |
| Glide3 FullHD + IPX WASM, overlay anclado y paquete MEMFS | Compiló. Las primeras muestras usaron `input-audit`, y las siguientes `input-stages` e `input-queue`. |
| Componentes WASM | Pasaron `web_netipx1_guest_test`, `web_config_test`, `web_glide3_threads_test`, `web_vm_admission_test` y `web_pause_input_test`. La compilación de cola volvió a pasar el componente IPX, incluidos los tamaños y barreras que cubre su fixture. |
| Perfil IPX y relay | 7/7 y 19/19. |
| Launcher | 3/3 fixtures temporal, persistente y gráfico. El fixture persistente usa dobles. |
| HTTP y recursos | Hashes por HTTP, COOP/COEP, paquete IPX, DLL `drivers/nglide/voodoo2a.dll`, manifiesto del driver y MEMFS verificados. El paquete de datos coincide con el de NET-INTEGRATION-1. |
| Repositorio | HEAD `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, `port-web`, índice vacío y `git diff --check` limpio. Coinciden por hash las tres builds conservadas, sus manifiestos y los ocho archivos ajenos. Se verificaron las nueve rutas protegidas originales todavía presentes. Las otras 105 ya constaban eliminadas por BUILD-CLEANUP-4. |

Las siete rutas editadas son `include/lib/pauseaudit.h`, `src/lib/pauseaudit.cpp`, `src/lib/window.cpp`, `experiments/modern-glide3/game_preview.html`, `experiments/modern-glide3/race_clock_observer.h`, `scripts/prepare-net-ipx2-profile.py` y `experiments/netipx1/guest.cpp`. Todos los cambios son de diagnóstico. El único archivo nuevo fuera de los directorios de compilación y evidencia es este informe. [Resultados de integridad](../local/input-lag-1/integrity-after.txt) · [Verificación HTTP](../local/input-lag-1/preview-http-v3.txt) · [Resultados de pruebas](../local/input-lag-1/)

## Preview y estado

La preview diagnóstica usa Glide3 FullHD, MEMFS, roles automáticos del menú original y el relay local `ws://127.0.0.1:8016/netipx1/ipx2`. La opción `inputAudit=1` habilita la captura. [Abrir la preview diagnóstica](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-input-queue-20261121T193045Z/nfs3hp.html?inputAudit=1)

Para una captura manual, abrir tres instancias independientes, crear y unir la sesión IPX y entrar en carrera. Conducir y luego pulsar brevemente una flecha en un CLIENT, dejar un intervalo neutro y descargar los tres logs sin recargar. `[pause-admission]` conserva un anillo de 96 eventos. Las etapas 21 y 30 permiten comparar DOM y mundo. En HOST, las etapas 35 y 36 identifican el datagrama y el tamaño observado del socket. Conviene descargar inmediatamente después de la pulsación para conservar ambas transiciones.

**Resultado funcional pendiente.** Las mediciones reproducen el síntoma y demuestran su causa inmediata, la retención de datagramas válidos en el HOST. Aún falta identificar qué limita el drenaje para justificar un cambio funcional y repetir las mediciones después de aplicarlo. La captura de diagnóstico conserva los datos que permitirán evaluar una corrección sin descartar comandos, alterar el orden nativo ni variar los relojes.
