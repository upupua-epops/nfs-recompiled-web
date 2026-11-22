# NET-IPX-2 — Validación iterativa IPX N=2 en Safari

## Base y primera corrección

La rama local `port-web` partió de `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, con trabajo pendiente de etapas anteriores y el índice vacío. El manifiesto de entrada abarcó 1.717 rutas versionadas o sin seguimiento, además de las huellas protegidas. No existía el informe T2 ni estaba aplicada su corrección en la fuente o la preview IPX-1. [NET-IPX-1-T1](net-ipx1-t1-autonomous-safari-test.md)

En Safari, el control IPX-1 reprodujo la trampa original a las `13:06:18.371Z` al confirmar el nombre. El socket AF_IPX `0x4000` ya existía. El stack termina en `__fwritex` por la ruta `sub_4f5c10 → sub_533e50 → inet_ntoa`. El PE Modern fijado (`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`) codifica en `0x4f5d69` el CALL `e8e2e00300`, con tres argumentos `SOCKET, FIONBIO, u_long*`. `0x533e50` salta vía `0x5346cc` a `inet_ntoa`, que recibe un argumento. El thunk `0x533dfc` salta vía `0x534694` a `ioctlsocket`, cuyo stdcall consume los tres argumentos. Cambiar solo el destino traducido corrige el import y el desfase de ocho bytes que habría quedado incluso si `inet_ntoa` hubiera retornado.

`NFS_NETIPX2`, desactivado por defecto, requiere `NFS_NETIPX1` y hereda su restricción de Glide3 MEMFS. CMake verifica la generación original y compila una copia derivada de la unidad que contiene `0x4f5d69`. El diff de v1 contiene una sola sustitución de destino, de `sub_533e50` a `sub_533dfc`, con los pushes y el import original conservados. La preview v1 tiene ID `nfs3-net-ipx2-fionbio-20261120T130323Z` y WASM `3c4143fcf108fcf14cc043618baa1ca223ea9a297930df48cfb6b5a241806ea7`.

## Evidencia Safari

| Captura | Instancia | Último progreso confirmado |
|---|---|---|
| `07-baseline-trap` | IPX-1, nodo `020000000007` en relay 8015 | Trampa reproducida tras el nombre. No arrancó el receptor `0x4f5b10`. |
| `11-candidate-ipx-menu`, `13-host-games-menu`, `24-host-stalled` | IPX-2 v1, futuro HOST, nodo `020000000001` | Receptor original `0x4f5b10`, elección Network IPX, segundo socket `0x4001` y «Games Available». La pantalla no avanzó al intentar Create. |
| `22-client-games`, `23-client-ipx-discovery` | IPX-2 v1, futuro CLIENT, nodo `020000000002` | Segundo socket `0x4001`, receptor original y «Games Available». Sin sesión descubierta ni Join confirmado. |
| `26-diagnostic-discovery`, `28-diagnostic2-discovery` | IPX-2 diagnóstico, nodos `020000000003` y `020000000004` | La segunda apertura termina. La traza llega a `0x4f5fb4 → sub_5127d0` con EAX `0x4001`, VM del hilo principal `0x4f7fa0`, profundidad 1 y cero contendientes en ese punto. |

Safari WebDriver proporcionó dos ventanas reales, cada una con su propio WASM, MEMFS y WebSocket. Las teclas y clics pasaron por el navegador. Los nodos prueban la separación del transporte. El rol nativo requiere confirmar Create o Join. Las muestras posteriores de v1 mantienen `ownerEntry=0x4f7fa0` y muestran ventanas de presentación con `presents=0`. No hubo envío de descubrimiento exitoso registrado. Las ventanas y los tiempos se correlacionaron dentro de cada instancia.

## Segundo bloqueo: descubrimiento

En `28-diagnostic2-discovery`, la inicialización retorna por `0x4f5e73` a las `13:17:27.291Z`. El receptor `0x4f5b10` de la segunda apertura entra con FS `0x4156000`, pasa por `0x4f5b4c` y la llamada de recepción aún está pendiente en la última traza disponible. El hilo principal, FS `0x101f000`, alcanza `0x4f5fb4` a las `13:17:27.292Z`. El contexto íntegro de esa muestra es `EAX=0x4001`, propietario `0x4f7fa0`, profundidad 1, contendientes 0. La muestra refleja la entrada al descubrimiento. Una espera en el receptor sin tráfico entrante es compatible con el funcionamiento previsto del socket bloqueante.

El PE muestra que `sub_5127d0` forma un sockaddr IPX con puerto `0x452`, red `ff ff ff ff` y nodo broadcast `ff ff ff ff ff ff`. Luego intenta adquirir `[0x564480]` en `0x51283d`, llama al `sendto` original de cuatro bytes en `0x512854` y libera en `0x512862`. El validador experimental de direcciones admite solo red cero. Por eso **esa dirección**, si llega al `sendto` sustituido, devuelve `WSAEFAULT` antes de publicar el datagrama. Falta la secuencia de la misma invocación `0x51283d → 0x512843 → 0x512854 → 0x512859 → 0x512868` para saber si se atasca antes de enviar, si retorna con error o si se detiene después. Un problema de dirección y un bloqueo de sección crítica tendrían evidencias y correcciones distintas. `0x4f6060` conserva el thunk original. Las capturas disponibles no llegan a ese CALL de `FIONREAD`.

La preview `discovery3` añade esos puntos y los límites de inicio y retorno del frontend. Cada PC registra como máximo cuatro muestras con tiempo monotónico, FS, EAX y metadata VM cuando está disponible mediante la consulta inmediata existente. La primera captura de esa build (`33-diagnostic3-active`) perdió acceso gráfico durante el bloqueo de pantalla del Mac. Tras reabrir Safari, `36-resumed-discovery` registra los cinco puntos a las `22:54:40.477Z` con el mismo FS `0x101f000`. La sección crítica se adquiere y libera. El `sendto` retorna `EAX=0xffffffff` en `0x512859`; la dirección original coincide con el caso que el validador de red cero rechaza. `37-resumed-advertisement-later` mantiene la pantalla y muestra `presents=0` después del envío fallido.

La iteración `sap-address` permite la combinación de red y nodo completamente `ff` en `sendto`, dentro de la sesión virtual ya asignada por el relay. `bind` conserva red cero y los envíos broadcast siguen sujetos a `SO_BROADCAST`. El test del stdcall verifica dos casos inválidos, el rechazo de `bind` y del envío sin permiso y los bytes exactos del datagrama aceptado. Este cambio elimina un error demostrado de descubrimiento. El retorno posterior del frontend y la formación del lobby se verifican por separado.

`39-sap-host-discovery` y `46-dispatch-discovery` muestran los cuatro bytes originales encolados, `EAX=4` y el retorno de `0x4f5fa0` por `0x4f5fbb`. `49-dispatch-client-provider` reproduce los mismos retornos desde el segundo nodo. El caller indirecto sigue dentro de `0x5143d0`, según el puntero de tabla original `[0x5689e8+0x10]` y su frame `0x88`. La búsqueda llama desde `0x51446f` a `sub_4e7720(1)` y conserva la VM al esperar `[0x79c1a4]`. En `51-tick-wait-discovery`, el contador permanece en 4294 frente a un límite de 4295 durante 1.048.576 iteraciones. En la última muestra hay un contendiente real, propietario `0x4f7fa0` y profundidad 1. El binario incrementa el contador en la ruta de timer `0x48ebd8`.

La iteración `sap-fifo` autoriza la cesión solo en la comparación original `0x4e772d`, desde `0x51446f` con argumento 1 y proveedor IPX, mismo App/CPU/FS/ESP, tick pendiente, `EDX=0`, VM propia en `0x4f7fa0`, profundidad 1 y contendientes. Conserva la retirada gráfica anterior a la cesión y la readmisión FIFO. El contador, los registros y el retorno los sigue decidiendo el código original. `53-fifo-discovery` muestra cesión con tick 3569, recuperación con tick 3570, paso por `0x514474` y retorno a `0x49e4a1` / `0x43f314` unos tres segundos después de comenzar la búsqueda. `61-fifo-create-dialog` confirma que la pantalla volvió a aceptar la selección Create Game. El componente WASM verifica el handoff real con un hilo encolado, sin escrituras del candidato en el tick, y rechaza un PC o frame incorrectos, resultado nativo ya disponible, deadline cumplido, proveedor distinto, ausencia de scope y profundidad recursiva.

## Safari: Create, descubrimiento y espera de Join

En `63-fifo-host-after-create`, Create Game abrió el lobby Multiplayer Single Race en Safari. El nodo `02000000000e` muestra su roster inicial y ejecuta `0x5129e0` / `0x512ad0`, con socket SAP en `0x452`. El segundo Safari, nodo `02000000000f`, muestra la partida `Player1` como disponible. Las capturas `66-fifo-client-sap` y `67-fifo-host-sap` correlacionan el broadcast original de 4 bytes, la respuesta SAP unicast de 66 bytes, la consulta de 47 bytes y la respuesta de 176 bytes. El CLIENT alcanza `0x43f314` y el menú original permite activar Join Game.

Al pulsar Join a las `23:17:16.100Z`, el CLIENT envía los 140 bytes originales. El receptor HOST los lee y encola su respuesta original de 36 bytes a las `23:17:16.102Z`. En `70-fifo-client-join-later`, el CLIENT permanece en «Connecting…» y el receptor no registra consumo de los 36 bytes. En `71-fifo-host-join-later`, el HOST conserva su roster anterior. Tras unos 30 segundos, ambas instancias registran propietario VM `0x4f7fa0` y ventanas con cero presentaciones.

La segunda sesión, `join-witness`, confirma la llegada a cola en `84-join-client-pending` / `85-join-host-pending`. A las `23:24:39.293Z`, el CLIENT entra en `0x49e800` y envía 140 bytes. A las `.295Z` el HOST recibe y consume la petición, a las `.299Z` emite la respuesta y a las `.300Z` el CLIENT la encola con `queued=1`. No se registran los puntos posteriores instrumentados, incluidos `0x49e89b`, `0x49e8b7` y `0x49e929`. El envío observado está en la conexión que despacha `0x4f4ed0`. Para ubicar la espera faltan todavía el retorno inmediato de esa llamada y la traza del método despachado. La evidencia actual no autoriza reutilizar la admisión TCP de `0x49e929`.

En el PE, el método `+0x14` de `[0x5689e8]` es `0x5144b0`. Su CALL `0x514551` entra en la conexión `0x513190`, que puede invocar la espera de ticks desde `0x51328e`. La preview `connect-tick` añade observación de esos límites y de los otros padres originales de `0x513190`. En `0x51328e`, el scope solo observa tick y VM. El único permiso de cesión concedido sigue correspondiendo a la búsqueda `0x51446f`. Falta capturar el primer punto alcanzado en los dos Safari y distinguir si la retención de cada extremo pertenece a esa misma espera. El Mac volvió a bloquear la sesión gráfica después de conservar la llegada de los 36 bytes.

## Pruebas y reproducibilidad

| Comprobación ejecutada | Resultado |
|---|---|
| Compilación Release WASM `nfs3hp` y cuatro targets de test | PASS en `connect-tick`. En la primera iteración `discovery` hubo un error de tipado de `MemoryAccessor`, corregido declarando explícitamente `const Mutex*`. |
| `python3 -B tests/test_net_ipx2_profile.py` | 4/4. Destino reversible de FIONBIO, rechazo de anclas ausentes/alteradas/duplicadas, límites de las observaciones y preservación literal de ambos CALL de espera. |
| `web_netipx1_guest_test` | PASS en WASM/Node. ABI, FIONBIO, broadcast SAP, espera VM, cierre, cesión FIFO en búsqueda y control negativo de Join en presencia de un contendiente real. |
| `web_config_test`, `web_vm_admission_test`, `web_glide3_threads_test` | 3/3. Configuración, propiedad, FIFO, hilos y retirada gráfica. |
| `node --test tests/netipx1_relay.cjs tests/net4g6a_relay.cjs` | 18/18. Entrega IPX, identidades, broadcast/unicast, aislamiento y regresiones TCP de relay. |
| Paquete `connect-tick` | Cinco hashes comprobados. `drivers/nglide/voodoo2a.dll` en el listado empaquetado. HTML/JS/WASM/data con HTTP 200, COOP/COEP y `build-info.json` servido idéntico al local. MEMFS. |
| Safari | Create validado. El segundo Safari descubrió la partida y Join llegó a la respuesta original encolada en el CLIENT. Join completo, roster común, Ready/Start, carrera, Escape/Continue y los 60 segundos posteriores quedan pendientes. Ejecuciones completas: **0**. |

Las capturas y logs se conservan en `local/netipx2-review-v1/`. La comparación de SHA-256 del árbol inicial preservó los 114 artefactos protegidos, los ocho archivos ajenos y 1.711 de las 1.717 rutas iniciales. Las otras seis corresponden al cambio acotado descrito abajo. La validación gráfica de esta entrega cubre el arranque real y el frontend de red hasta Join. La comparación RGBA durante la carrera queda pendiente junto con el mundo original.

## Archivos y preview diagnóstica

- `CMakeLists.txt`, `cmake/Web.cmake` y `scripts/stage-glide3-game-preview.py` activan y empaquetan el perfil aislado con relay 8016. La generación y el launcher previos conservan sus rutas.
- `scripts/prepare-net-ipx2-profile.py` deriva el CALL de FIONBIO, el scope exclusivo de búsqueda y las observaciones. `experiments/netipx1/guest.cpp` y `guest.h` implementan la validación de broadcast SAP, la cesión de búsqueda y el diagnóstico pasivo de Join.
- `tests/netipx1_guest.cpp` cubre el sockaddr, el stdcall y los controles de FIFO. `tests/test_net_ipx2_profile.py` verifica los anclajes y la derivación. Este informe conserva la evidencia de Safari y los límites de cobertura.

[Abrir preview diagnóstica NET-IPX-2](http://127.0.0.1:8001/glide3-game-preview/nfs3-net-ipx2-connect-tick-20261120T232552Z/nfs3hp.html). WASM SHA-256 `22bf78cb130ba2d46e363157b5e6981d8692b97e25458678c325c08e8cf6ff2f`. La sesión Safari que acreditó la llegada a cola usó `nfs3-net-ipx2-join-witness-20261120T231840Z`.

Comando del relay experimental desde la raíz, cuando el puerto esté libre:

```sh
../emsdk/node/24.19.0_64bit/bin/node experiments/netipx1/relay.cjs ipx2 8016
```

**Veredicto C — Parcial.** Create y descubrimiento funcionan en dos Safari. La sesión gráfica bloqueada interrumpió la captura de la espera de conexión antes de completar Join. N=4 queda pendiente de acreditar primero la carrera N=2 y su repetibilidad.
