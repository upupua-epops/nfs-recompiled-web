# NET-IPX-5 — Validación Safari de IPX Client-Server N=4

**Resultado A.** Safari completó 12/12 pruebas N=4, tres por operación, y las cuatro regresiones de carrera en cada una de N=2 y N=3. El binario de NET-IPX-4 fue suficiente. Los ajustes de esta etapa se limitaron al controlador externo de Safari y a la revisión de las evidencias.

## Referencia y entorno

Las pruebas parten de `port-web` en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, con índice vacío y 1.727 rutas Git inventariadas por SHA-256. La referencia es NET-IPX-4, cuyo funcionamiento en N=2 y N=3 se documentó anteriormente. Se comprobó la preview MEMFS por HTTP. Su WASM tiene SHA-256 `c2badd748b7589205ac8ed439818eae83c82950d5f6f976f1b5573907efa9b2e`. Se contrastaron también los manifiestos y recursos de las tres builds protegidas. [NET-IPX-4](net-ipx4-safari-n3-scalability-validation.md)

Antes de entrar en partidas se abrieron cuatro contextos Safari, cada uno con su propio arranque WASM y un identificador de ventana distinto. Los cuatro recibieron del relay los nodos IPX `0200000000a5`, `0200000000a6`, `0200000000a7` y `0200000000a8` en `/netipx1/ipx2`. Las capturas son `preflight-n4-*`. El servidor HTTP preexistente escuchaba en `8001`, el relay efectivo IPX en `8016` y el WebDriver en `4445`. No se encontró un controlador de partida anterior activo en ese puerto. El otro WebDriver `4467` y el relay `8015` pertenecen a pruebas distintas y se dejaron en ejecución. Las cuatro asignaciones simultáneas verificaron que no quedaba otro endpoint ocupando capacidad en el relay utilizado.

Las evidencias están en `local/netipx5-safari-review-v1/`. En cada partida se guardan los identificadores de ventana y nodo, el orden solicitado de Join y Ready, los logs completos disponibles y las capturas de los menús originales. Los índices se leen de las trazas del programa original una vez establecida la partida.

## Primer recorrido N=4 y ajustes del controlador

Los primeros avisos del controlador ocurrieron en Network Connect IPX, antes de crear la partida. La primera captura muestra el menú cortado por el desplazamiento del documento. Las siguientes muestran el menú completo y el cursor recorriendo Back, Refresh y la lista sin elegir Create Game. Se centró el lienzo para la captura y se comprobó la ruta de teclas en cada pantalla. En el primer lobby completo, los tres CLIENTS ya figuraban en verde y el controlador no seleccionó Start Race desde la columna de opciones. Las capturas de `ipx5-start-down-*` muestran el desplazamiento por la interfaz hasta Back → Start Race. Se completó ese Start en las mismas ventanas con una orden de teclado. Las sesiones siguientes usan la ruta observada.

El piloto `ipx5-n4-continue-baseline-r1` usó los nodos IPX `0200000000ad` a `0200000000b0`. El verificador confirmó el índice nativo de cada máquina y la publicación y consumo por peer de los ACK de Loading, incluidas las fases 18 y 26. HOST y los tres CLIENTS pausaron mediante Esc. Una sola orden Continue retornó al mundo en los tres CLIENTS a las 15:39:22.756Z y en HOST a las .763Z. La secuencia 8 → 9 → 1 contiene tres ACK originales publicados y consumidos por fase. Se alternó el acelerador en las cuatro ventanas durante 67,140 s y se verificó progreso nativo en cada una.

Restart usó el mismo recorrido de Start Race, con los tres CLIENTS en Ready antes de confirmar. En `ipx5-n4-restart-r1`, HOST recibió los ACK10 de los tres remotos y retornó en `0x4c58d1` a las 15:46:14.750Z. Las cuatro máquinas completaron la reinicialización 5 → 6 hasta `0x4c64cd`. La conducción posterior duró 67,217 s. La nueva pausa y Continue completaron 8 → 9 → 1 y devolvieron al mundo a los cuatro.

En el primer Quit to Main Menu se completaron 32 → 7 y el menú multijugador. Después del Disconnect nativo, las capturas `ipx5-n4-main-r1-disconnect-observed-*` muestran Game Setup. El OCR se detuvo al exigir todos los nombres de esa pantalla. Se amplió el reconocimiento de Game Setup en el controlador y se ejecutó una partida nueva. En `ipx5-n4-main-rejoin-r1`, HOST creó otra partida desde Network (IPX) y los tres CLIENTS completaron otro Join por `0x49e9c2`. Cada nueva captura conservó su identificador de ventana original y un solo arranque WASM.

## Protocolo y escalabilidad

Se usó el adaptador IPX de NET-IPX-4. El contador `0x7a2276` y el índice local `0x7a2278` provienen de la sesión EA. En el poll HOST, `ESI` identifica al remoto que el ejecutable original está procesando. El adaptador consulta su conexión, gate, status y buzón. Las fases indexadas 15 y 23 usan el índice de origen validado por el callee. Las guardas siguen acotadas por el máximo general del juego y por los callsites auditados. La implementación del adaptador es la misma en todas las ejecuciones. [Adaptador IPX](../experiments/netipx1/guest.cpp)

El diagnóstico existente observa la publicación nativa en `0x4a6c8b` y el consumo en `0x4a6b60`. En ambos puntos, `EDX / 2` identifica al remoto por su posición en el buzón original. Se verifica una publicación seguida de un consumo por fase, emisor y operación, en el intervalo del CALL correspondiente. Para cada sesión se reconstruye el mapa ventana → nodo IPX → máquina EA antes de contabilizar. Los dos CALL de fase 1 de Start y el CALL de fase 1 de Continue se distinguen por sus intervalos nativos.

En `ipx5-n4-main-r2`, el callback de HOST publicó ACK32 de las máquinas `3, 1, 2` entre las 16:16:31.787Z y las .793Z. El bucle original los consumió una vez cada uno en orden `1, 2, 3` y retornó en `0x4c5911`. Después, Finish7 publicó y consumió otro ACK por cada remoto y retornó en `0x4c5573` a las 16:16:31.972Z. La máquina 1 correspondía a la ventana `client2` en esa sesión.

| Flujo | CALL y evidencia de término |
| --- | --- |
| Start y Loading | Dos barreras 1, fases indexadas 15–18 y 23–26 en N=4, y fases 31, 13, 3, 4, 5 y 6 hasta `0x4c64cd`. |
| Escape → Continue | Runtime8 en `0x4c56c7`, HOST9 en `0x4c588d`, fase 1 en `0x4c58af`/`0x4c5a0c`, retorno al mundo `0x4c4c37`. |
| Restart | HOST10 en `0x4c58cc`, reinicialización 5 y 6, retorno en `0x4c64cd` y una pausa y Continue posteriores. |
| Race Results → lobby | Acción 3, HOST11 en `0x4c594c` y Finish7 en `0x4c556e`. Pantalla Race Summary, More → Performance y Summary33 `0x44e4f4` → `0x44e4f9` al volver al lobby. |
| Quit to Main Menu → otra sesión | Acción 4, EarlyQuit32 en `0x4c590c` y Finish7 en `0x4c556e`. Se vuelve a Game Setup mediante Disconnect y se crea otra partida con Join original, sin recargar. |

## Resultados Safari N=4

Las 12 carreras comenzaron desde nuevas sesiones Create/Join. Todas completaron Ready, Start y Loading. Los tres órdenes efectivos se verificaron por los timestamps de las capturas de Join y Ready. `A`, `B` y `C` designan las ventanas `client`, `client2` y `client3` del controlador.

| Repetición | Join | Ready | Máquinas EA 1, 2 y 3 |
| --- | --- | --- | --- |
| 1 | A, B, C | C, B, A | A, B, C |
| 2 | B, C, A | A, C, B | B, C, A |
| 3 | C, A, B | B, A, C | C, A, B |

| Operación | Repetición 1 | Repetición 2 | Repetición 3 |
| --- | --- | --- | --- |
| Escape → Continue y conducción | PASS · 67,140 s | PASS · 66,907 s | PASS · 66,963 s |
| Restart → conducción → nuevo Escape/Continue | PASS · 67,217 s | PASS · 67,055 s | PASS · 67,031 s |
| Quit to Race Results → lobby, retorno Summary33 de HOST (UTC) | PASS · 15:52:04.590 | PASS · 16:13:43.449 | PASS · 16:30:17.620 |
| Quit to Main Menu → nueva partida, retorno Finish7 de HOST (UTC) | PASS · 15:59:54.940 | PASS · 16:16:31.972 | PASS · 16:33:06.096 |

Las duraciones son tiempo monotónico del controlador, con turnos de acelerador en los cuatro contextos. Se verificaron el avance del reloj nativo de carrera en cada ventana y las presentaciones tras Continue. Las 24 capturas de lobby, después de Race Results y después de la nueva sesión desde Main, muestran los cuatro nombres. Las tres nuevas partidas después de Main conservan las ventanas originales, con un segundo Join exitoso de cada CLIENT y un solo arranque WASM por ventana. [Verificación por partida y mapa de nodos](../local/netipx5-safari-review-v1/safari-n4-verification.txt) · [Comprobación visual](../local/netipx5-safari-review-v1/lobby-captures-verification.txt)

## Regresión Safari N=2 y N=3

| Operación | N=2 | N=3 |
| --- | --- | --- |
| Create/Join → Ready/Start → carrera | PASS en 4 sesiones | PASS en 4 sesiones |
| Escape → Continue y conducción | PASS · 66,108 s | PASS · 62,264 s |
| Restart → conducción → nuevo Escape/Continue | PASS · 66,098 s | PASS · 62,288 s |
| Quit to Race Results → lobby | PASS | PASS |
| Quit to Main Menu → nueva partida en las mismas ventanas | PASS | PASS |

En la última regresión N=3, tras Disconnect, el HOST ya había creado otra partida cuando el controlador se detuvo al navegar desde Game Setup en `client2`. La captura `ipx5-n3-main-r1-client2-disconnect.png` muestra el diálogo de modo de carrera de One Player aún abierto. Se cerró con Esc y los dos CLIENTS completaron el Join original en las mismas páginas. Se conservaron tanto las capturas del aviso como las de la entrada posterior y se verificaron dos retornos `0x49e9c2` con EAX 1 por CLIENT, antes y después de Finish7. [Trazas del controlador](../local/netipx5-safari-review-v1/controller.log)

El verificador final comprobó 20 carreras y cinco nuevas sesiones sin recargar. Resultaron 729 ACK originales publicados y consumidos una sola vez en N=4, 65 en N=2 y 146 en N=3, incluidos Start y Loading. El TSV registra ambas observaciones del mismo ACK con el segmento, la fase, la máquina EA y el nodo IPX. [Verificación completa](../local/netipx5-safari-review-v1/safari-final-verification.txt) · [Índice de ACK](../local/netipx5-safari-review-v1/ack-transitions.tsv)

## Pruebas automatizadas

| Prueba | Resultado sobre NET-IPX-4 |
| --- | --- |
| `tests/test_net_ipx2_profile.py` | 7/7. |
| `web_netipx1_guest_test`, `web_config_test`, `web_glide3_threads_test`, `web_vm_admission_test` | 4/4 ejecutados en Node/WASM. El primero incluye 60 casos de guardas para N=2, 3, 4 y 8. |
| `tests/netipx1_relay.cjs`, `tests/net4g6a_relay.cjs`, `tests/net1_relay.cjs` | 19/19 en loopback, incluido el caso IPX con cuatro endpoints. |
| `tests/test_net1_profile.py` | 13/14. Fallo preexistente `test_default_client_is_not_enabled`, que espera un `#endif` literal en un bloque que ya contiene `#elif`. |
| `tests/glide3_temporary_launcher.cjs` | Fallo preexistente al ejecutar la plantilla cruda con el marcador `@NFS_NETIPX1_SCRIPT@`. |

Se ejecutaron los componentes de `build/web-netipx4-iterative`. Su `nfs3hp.wasm` coincide por SHA-256 con la preview servida. Los dos fallos preexistentes se reprodujeron con código de partida y quedaron archivados con sus códigos de salida. El arranque real de la preview usa el HTML ya empaquetado. [Registro histórico de los fixtures](net-ipx3-safari-n2-race-transitions.md)

## Preview y reproducción

Se reutilizó la preview NET-IPX-4, `nfs3-net-ipx4-native-roster-20261121T115743Z`. El manifiesto configura almacenamiento `temporary-MEMFS-only`, con `storageRoot` nulo, y relay `ws://127.0.0.1:8016/netipx1/ipx2`. [Abrir la preview en Safari](http://127.0.0.1:8001/glide3-game-preview/nfs3-net-ipx4-native-roster-20261121T115743Z/nfs3hp.html)

Abrir la URL en cuatro ventanas Safari. En cada ventana, pulsar Start game y elegir Connect Players → Network (IPX). HOST selecciona Create Game en modalidad Client-Server. Los otros tres abren Games Available, eligen la partida, entran y marcan Ready. HOST inicia Start Race. Para probar otra operación desde una carrera nueva, repetir Create/Join. Tras Quit to Main Menu, confirmar Disconnect desde HOST y volver a Connect Players en las mismas ventanas para crear otra partida.

El relay de esta preview ofrece cuatro endpoints. Las guardas WASM también tienen cobertura de componentes con N=8. Las carreras reales con cinco a ocho jugadores y la finalización natural quedan pendientes.

## Integridad y espacio utilizado

El único archivo nuevo visible para Git es este informe. En `port-web`, HEAD sigue siendo `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. El índice está vacío y coinciden los hashes de las 1.727 rutas iniciales, incluidos los ocho archivos ajenos. Los cambios previos siguen en su estado inicial. [Comprobación de integridad](../local/netipx5-safari-review-v1/integrity-after.txt)

Glide2 Texture Clamp, Glide3 FullHD e IPX N=2 conservan sus manifiestos y recursos. Se compararon los cuerpos HTTP y las cabeceras de aislamiento de las tres versiones con el inicio de la tarea. Se verificaron los nueve archivos que siguen en el inventario histórico de protección tras BUILD-CLEANUP-4. Ese informe documenta los 105 archivos retirados en la limpieza anterior. La preview reutilizada conserva los hashes de HTML, JS, WASM y datos, incluye `drivers/nglide/voodoo2a.dll` y arrancó el juego original en Safari. [Integridad HTTP](../local/netipx5-safari-review-v1/protected-http-after.txt) · [Paquete IPX](../local/netipx5-safari-review-v1/reference-http-after.txt) · [BUILD-CLEANUP-4](build-cleanup-4-report.md)

Las evidencias nuevas ocupan **1.309.316 KiB (1,25 GiB)** en `local/netipx5-safari-review-v1/`, medidos con `du -sk`. La preview existente ocupa **489.356 KiB (0,47 GiB)**. Se cerraron las ventanas WebDriver del ensayo y terminó su `caffeinate` temporal. Los servicios usados por la preview permanecen disponibles.
