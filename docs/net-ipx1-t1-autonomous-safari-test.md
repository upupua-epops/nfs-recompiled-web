# NET-IPX-1-T1 — Prueba Safari de la apertura IPX original

## Resultado

**C — Se alcanzó la apertura nativa de IPX y se reprodujo el fallo antes del lobby.** Se controló Safari 26.2 con clics y teclas WebDriver sobre la interfaz visible de la preview. El error ocurrió al confirmar el nombre en **Connect Players**, durante la detección de proveedores. La pantalla de selección de IPX y Create/Join quedaron sin alcanzar. El HOST previsto nunca adquirió rol nativo. Por la puerta de esta prueba, no se abrió CLIENT ni se intentó Ready, Start, una carrera o Pause/Continue.

La preview HTTP en `127.0.0.1:8001` y el relay `ws://127.0.0.1:8015/netipx1/preview` respondieron. Safari verificó identidad y cargó el juego. Download estaba disponible y el log adjunto acredita su funcionamiento mediante la marca L509. La prueba autónoma guardó el log completo retenido y capturas mediante WebDriver. La lectura de los logs JS no llamó a código guest ni cambió estados de juego.

## Ejecución autónoma

| Hora EST | Evidencia observada |
|---|---|
| 07:31:06–07:31:25 | Primera ventana HOST prevista. Nodo `020000000005`. Start, DllMain y menú Game Setup. Al activar Connect Players se ve el diálogo nativo Player One con `Player1` y OK. [Captura del primer diálogo](/tmp/nfs-netipx1-t1/12-connect-enter.png) |
| Tras el primer diálogo | Antes de enviar OK, WebDriver devolvió HTTP 404 `invalid session id` para esa ventana. Se reabrió exclusivamente la instancia HOST experimental. No hubo una repetición del fallo de juego en ese intento porque no llegó a ejecutar OK. |
| 07:51:05.592–07:51:06.559 | La nueva instancia se anuncia con nodo `020000000006`, confirma el mismo endpoint y vuelve a entrar en `0x4f7fa0` con Glide3. [Asignación de nodo](/tmp/nfs-netipx1-t1/14-reopened.json) |
| 07:55:19.865 | Mediante navegación nativa se regresa a Game Setup y se confirma el nombre en el diálogo Player One. El log marca `player-name-ok` y escritor `0x472820` (registro 809 del JSON). [Captura antes de aceptar](/tmp/nfs-netipx1-t1/26-name-dialog.png) |
| 07:55:20.198–20.199 | Se abre `AF_IPX` con handle `0x4000` y aparece `RuntimeError: Out of bounds memory access`. El stack repite exactamente los marcos relevantes `9791, 7193, 6763, 4826, 4838` del log inicial (registros 810–815). Se detuvo la navegación. La foto conserva Game Setup como último contenido visible, sin Create/Join. [Pantalla al detenerse](/tmp/nfs-netipx1-t1/28-host-trap.png) · [Log completo retenido](/tmp/nfs-netipx1-t1/28-host-trap.json) |

El último muestreo de la VM muestra `ownerHost=7464360` y `ownerEntry=0x4f7fa0`. Es una muestra aproximada, y el worker del frontend figura en la excepción como `0x0071e5a8`. `race-clock` mantiene `session=0` y `ticks=0`, sin mundo de carrera activo. Las líneas `netipx1` muestran asignación de nodo y apertura del socket, sin `sendto`, `recvfrom` ni entrada del hilo RX. El aborto de proxy aparece en el log inicial. Los cuatro segundos de observación posterior del ensayo autónomo solo acreditan la repetición del trap primario.

## Evidencia inicial

Se examinó la preview `nfs3-net-ipx1-memfs-preview-20261120T034403Z` y su log Safari 26.2. El WASM servido tiene SHA-256 `9e1c129be6588cc8c409065146d7bbe73c99f5110da46732a17f8db841249684`. Su tabla de símbolos tiene SHA-256 `af7ff2c72aaff8a00d0e2b6f3fb9776091590a1d9b3bcb4b7e560d67f472dec2`. El log adjunto tiene SHA-256 `f38ddaf78ad5700d440d7ab8160768dc5497ada5100e3fa06bd5a3ddee8b66dd`. [Preview](http://127.0.0.1:8001/glide3-game-preview/nfs3-net-ipx1-memfs-preview-20261120T034403Z/nfs3hp.html) · Log inicial archivado `nfs3-net-ipx1-memfs-preview-20261120T034403Z-browser-log.txt`

Tiempos del 20 de noviembre de 2026 en Nueva York (EST). El archivo registra UTC.

| Evento | Evidencia |
|---|---|
| 07:26:50.646 | Relay asigna el nodo IPX `020000000003` en `/netipx1/preview` (L14). Es identidad de transporte de la instancia, distinta del rol o máquina nativa. |
| 07:27:23.114–23.177 | Start en MEMFS. Glide3 carga y DllMain devuelve 1 antes de la entrada original `0x4f7fa0` (L52, L68). Las muestras siguientes registran presentaciones del frontend. |
| 07:27:33.165 | El juego confirma el nombre mediante su escritor original en MEMFS (L462). |
| 07:27:33.505 | El adaptador abre `AF_IPX` con handle `0x4000` (L463). El worker atrapa un acceso fuera de rango ese mismo milisegundo (L464–494). |
| 07:27:36.356 | Primer aborto posterior por `emscripten_proxy_async failed` (L502–504), 2,851 s después. El SDK emite esa aserción en un intento fallido de encolar un callback al hilo destino. La traza acredita el orden de ambos errores y no identifica el evento HTML5 concreto del segundo. |
| 07:27:43.242 | Download conserva el último resumen coherente. Sus campos indican caché, sin lectura de VM al descargar (L508–509). El snapshot de VM posterior al trap es aproximado. No aporta contención de una barrera ni acredita progreso tras el trap. |

## Causa del primer fallo

El stack del WASM servido resuelve `4826` como `sub_4f5c10`, llamado por `4838 = sub_4f63d0`. Dentro de la apertura ejecuta `6763 = sub_533e50` y `7193 = Wrapper<wsock32::inet_ntoa>::stdcall`. La llamada termina en `vfiprintf → __vfprintf_internal → printf_core → pad → out → __fwritex` (L465–474). El frontend padre es `sub_44b230 → sub_44ab40 → sub_4405ba → sub_49e360 → sub_49f150` en orden de llamadas. `__fwritex` es donde el WASM detecta el acceso inválido.

Cotejo con Capstone y la tabla de imports del PE Modern 1.6.1, SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`:

| Paso | Bytes y significado |
|---|---|
| `0x4f5d57…0x4f5d68` | Prepara tres argumentos x86. Dirección del DWORD local, `FIONBIO = 0x8004667e`, socket de `[ESI+0x58]`. |
| `0x4f5d69` | `e8 e2 e0 03 00` llama a `0x533e50`. |
| `0x533e50` | `ff 25 cc 46 53 00` salta por IAT `0x5346cc`, cuyo import real es `inet_ntoa`. El token traducido `0x400a95` conserva esa API de **un** argumento. |
| `0x533dfc` | `ff 25 94 46 53 00` salta por IAT `0x534694`, cuyo import real es `ioctlsocket`. El token `0x400a87` ya está instalado en el adaptador IPX para **tres** argumentos y contempla `FIONBIO`. |

El fallo causal es el destino incompatible de la llamada. El wrapper de `inet_ntoa` interpreta el handle `0x4000` como dirección IPv4 y entra en `Socket::netToA`. Ese código escribe mediante `sprintf` al búfer obtenido de `s_netToABuffer`. El `WSAStartup` del perfil IPX inicializa su propia estructura y no ejecuta `Socket::init()`, única asignación de ese búfer en el runtime auditado. El formatter entra así con un destino derivado de un objeto nulo. El stack establece el lugar del trap y no registra la dirección lineal exacta de la escritura fallida. Aun si el formatter retornara, el wrapper quitaría 8 bytes contando el retorno, frente a los 16 requeridos por los tres argumentos, y dejaría ESP desplazado en 8 bytes. [CALL original](../src/nfs3hp/disassembly/nfs3hp.38.cpp#L11260) · [Adaptador IPX](../experiments/netipx1/guest.cpp#L116) · [Wrapper stdcall](../include/winapi/wrapper.h#L89) · [Inet_ntoa](../src/lib/winapi/wsock32.cpp#L170) · [Búfer base](../src/lib/socket.cpp#L27)

El fallo ocurre antes de `bind` en `0x4f5da1`, `getsockname` en `0x4f5dc4` y el arranque de `0x4f5b10` en `0x4f5e01`. El socket abierto acredita entrada a la detección original de IPX. La captura no acredita datagramas EA, selección IPX consumada, callbacks del receptor, asiento de HOST ni lobby. La aserción de proxy llega después del trap primario. [Apertura y bind](../src/nfs3hp/disassembly/nfs3hp.38.cpp#L11302) · [Arranque del hilo](../src/nfs3hp/disassembly/nfs3hp.38.cpp#L11386)

## Propuesta mínima para autorizar por separado

Adaptar únicamente el CALL `0x4f5d69` en una traducción derivada de la preview IPX. Conservar los tres argumentos y dirigir esa invocación al thunk existente `0x533dfc` de `ioctlsocket`. Verificar bytes, ambos slots IAT, ESP al regreso, retorno real, modo FIONBIO aplicado y llegada a `bind`, `getsockname` y al epílogo de detección. Añadir un control del camino sin adaptar y repetir después la etapa HOST real. Inicializar solo el búfer del formatter dejaría la llamada con el ABI equivocado.

NET-1 ya documentó la misma discordancia en su CALL TCP independiente `0x4f652b`. El PE local también tiene `0x4f6060 → 0x533e50` precedido de tres argumentos con `FIONREAD = 0x4004667f`. Ese es un candidato posterior confirmado por inspección estática, sin evidencia de ejecución en estas capturas. Si la ruta lo alcanza, verificar sus condiciones y retorno antes de ampliar el alcance. [Antecedente NET-1](net1-websocket-lobby.md#small-net-1-endpoint-and-abi-corrections) · [Sitio FIONREAD](../src/nfs3hp/disassembly/nfs3hp.39.cpp#L323)

## Integridad

El único añadido al árbol fue este informe. Las capturas y los logs nuevos quedaron fuera del repositorio en `/tmp/nfs-netipx1-t1`. Se verificaron los 114 artefactos protegidos y los ocho archivos ajenos. El diagnóstico no incluye parche ni una nueva build.
