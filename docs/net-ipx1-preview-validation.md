# NET-IPX-1 — Prototipo IPX sobre WebSocket

## Alcance

El perfil experimental incluye el adaptador Winsock para activar el proveedor original de Network IPX. La entrega acredita el transporte con cuatro endpoints y las importaciones de IPX en un componente WASM. La aceptación de Create/Join, Ready/Start, Pause/Continue y conducción sostenida queda pendiente en Safari, por separado para dos y cuatro jugadores.

- Preview MEMFS. [Abrir NET-IPX-1](http://127.0.0.1:8001/glide3-game-preview/nfs3-net-ipx1-memfs-preview-20261120T034403Z/nfs3hp.html)
- Endpoint del relay. `ws://127.0.0.1:8015/netipx1/preview`
- Build local. `build/web-netipx1-v1`
- Paquete servido. `build/web-modern-texture-clamp/glide3-game-preview/nfs3-net-ipx1-memfs-preview-20261120T034403Z`
- Evidencia de pruebas. `local/netipx1-review-v1`

La base publicada es `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, con el estado local NET previo conservado. Se contrastó el diseño de datagramas contra `mrz944/nfs3-web` en `132ca4e001d48645af8c31be931287ae2b87368c`. La implementación es propia y usa las primitivas de este repositorio. El port externo aportó el modelo de LAN virtual y la frontera entre recepción y código guest. No se usaron sus estados auxiliares, pacer, transporte RTC ni código. [Auditoría NET-ARCH-1](net-arch1-web-multiplayer-comparative-review.md) · [Shim externo consultado](https://github.com/mrz944/nfs3-web/blob/132ca4e001d48645af8c31be931287ae2b87368c/runtime/net.c#L749-L903)

## Auditoría previa al código

| Contrato | Evidencia y alcance |
|---|---|
| Identidad PE y selección | Modern 1.6.1, SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`. `0x43f851…0x43f85b` establece IPX como proveedor 1 de Create. La alternativa siguiente establece 2 para TCP. El proveedor y la topología Client-Server son campos distintos. `SM_NETWORK` informa de la capacidad y se conserva la selección nativa del jugador. |
| Apertura original | La detección `0x4f63d0` usa `WSAStartup(0x101)` y `0x4f5c10`. `0x4f5cb2` invoca `socket(6,2,1000)`. El bloque ajusta `SO_BROADCAST`, `IPX_RECEIVE_BROADCAST`, tamaños de búfer y modo de espera. En `0x4f5da1/0x4f5dc4` hace bind y consulta su dirección. `0x4f5e01` arranca el hilo de juego IPX `0x4f5b10`. |
| Direcciones y longitud | `sockaddr_ipx` de 14 bytes. Familia LE de 2, red de 4, nodo de 6 y puerto BE de 2. El perfil representa una red virtual cero. El nodo FF:FF:FF:FF:FF:FF es broadcast. El puerto de descubrimiento es `0x452`. El proveedor de juego limita su payload nativo a `0x118` en `0x4f60cb` y usa 4 bytes de encabezado propios. El receiver acepta hasta `0x11c` en `0x4f596c`. El shim fija 1.466 bytes como límite experimental general de datagrama, mayor que ese frame y que el búfer de descubrimiento. El relay verifica longitud y conserva el payload EA. |
| Envío y callbacks | `0x4f610e → 0x4f612d → 0x4f6141` toma la sección `[0x564480]`, llama a `sendto` y libera. El hilo de juego IPX llama a `recvfrom` en `0x4f597d`, entrega a la cola original en `0x4f5b59` y puede notificar vía el puntero original en `0x4f5b69`. El envío y la recepción de juego IPX prescinden del dispatch bajo TCP-CS y del drenaje del sufijo que causaban el ciclo de D5. Eso no prueba ausencia de ciclos en otras rutas. SAP realiza su propio `select` y conserva su secuencia original de critical section alrededor de la lectura. |
| Runtime | El WSOCK base reconoce AF_IPX, pero deja las operaciones de datagrama sin implementar. NET-1 rechaza AF_IPX. Los tokens WSOCK usados por el perfil nuevo coinciden con el constructor del perfil Modern/Glide3 y conservan stdcall. Se mantienen los imports comunes del juego y se reemplazan solo las operaciones IPX requeridas, `SM_NETWORK` y un observador de entrada RX que llama a la función original. |

[Selección](../src/nfs3hp/disassembly/nfs3hp.10.cpp#L24515) · [Detección](../src/nfs3hp/disassembly/nfs3hp.39.cpp#L1361) · [Apertura](../src/nfs3hp/disassembly/nfs3hp.38.cpp#L11096) · [Envío](../src/nfs3hp/disassembly/nfs3hp.39.cpp#L516) · [Recepción](../src/nfs3hp/disassembly/nfs3hp.38.cpp#L10724) · [Opciones IPX de Winsock](https://learn.microsoft.com/en-us/windows/win32/winsock/nsproto-ipx-socket-options) · [Bloqueo TCP observado](net4g6d5-safari-n4-pause-forensics.md)

## Implementación y separación

- `experiments/netipx1/guest.cpp` implementa sockets virtuales y colas acotadas. `sendto` copia el datagrama entero y encola o devuelve un error. El envío WebSocket se solicita de forma asíncrona al hilo principal. `recvfrom` implanta truncado con `WSAEMSGSIZE`, peek, dirección de origen, modo no bloqueante y despertar por cierre. Los handles no se reasignan mientras vive la instancia. En espera bloqueante, se exige propiedad y profundidad 1, se suelta el lock de cola antes de retirar gráficos y ceder la VM por los hooks existentes y se recupera mediante el FIFO original. Después se revalidan handles y rangos guest. Las operaciones WS solo copian bytes a estructuras host y despiertan lectores.
- `experiments/netipx1/relay.cjs` aloja una LAN por proceso y admite hasta cuatro endpoints experimentales. La adaptación en `experiments/net1/relay.cjs` reutiliza únicamente la infraestructura WebSocket y selecciona el handler IPX mediante una opción explícita. Cada mensaje de datos tiene nodo de 6 bytes, dos puertos de 2 bytes, un byte de metadatos de broadcast y un datagrama EA intacto. Al reenviar, el relay identifica al remitente por el socket registrado. Unicast llega al nodo indicado y broadcast a los otros miembros. Crear la LAN web no crea ni asigna el HOST nativo. Separar por proceso y ruta permite usar otra LAN sin mezclar nodos ni datagramas.
- `experiments/netipx1/browser.js` instala listeners antes de consumir la asignación del nodo y el launcher deja Start disponible al completar esa asignación. A partir de ahí, el transporte del browser permanece fuera de EA. El perfil deja constancia de la ruta de sesión, nodo, aperturas IPX, entrada del receptor nativo y los primeros send/recv con puertos, longitud, broadcast y FS. Los logs son acotados y la observación original de gráficos, VM y reloj sigue disponible. No se mide latencia de entrada en este prototipo. La marca de entrada RX identifica el hilo y no acredita que todos los callbacks del juego hayan completado.
- `CMakeLists.txt`, `cmake/Web.cmake`, `experiments/modern-glide3/game_preview.cpp`, `experiments/modern-glide3/game_preview.html` y `scripts/stage-glide3-game-preview.py` conectan el perfil `NFS_NETIPX1`. Su configuración rechaza TCP NET-1 e IDBFS en el mismo perfil. Los dos tests añadidos están en `tests/netipx1_guest.cpp` y `tests/netipx1_relay.cjs`. Fuera del perfil, se conservan la selección de proveedor y las rutas de launcher y persistencia. NET-1 guest, diagnósticos D5, física, entrada y VM/FIFO conservan sus fuentes preexistentes.

Hay un límite de 16 sockets y 128 datagramas por cola. El relay limita la cola de cada navegador, mantiene orden por WebSocket y cierra la conexión si ese navegador no consume. La cola de recepción WASM al saturarse descarta datagramas y deja evidencia acotada. Quedan por medir presión de cola, pérdida de datagramas con destinatario ausente, control del jitter y consecuencias del cierre ante pausa o Start. El socket anuncia una red cero y el prototipo no implementa redes IPX arbitrarias, recuperación avanzada ni compatibilidad con clientes IPX físicos.

## Validación

| Prueba | Resultado y límite |
|---|---|
| Build release WASM y enlace de Glide3 | PASS. Configuración Modern con perfil verificado, y build de `nfs3hp` más cuatro componentes. El paquete data tiene SHA-256 `0214046c6cc3cdbd8bc87efcae7aa3d95e8ef1a7591aad6538aec61e2c9073bf`, idéntico al data NET-4G6B. DLL `drivers/nglide/voodoo2a.dll` presente con SHA-256 `f15f4f574ddd94b057c7b6e43c17c290d12baf9f362d34004c488487033c689b`. |
| Relay loopback Node | PASS 18/18. Un caso IPX de cuatro nodos, broadcast a tres, unicast ordenado, datagrama de tamaño máximo, dirección de origen, capacidad, otra sesión aislada y nueva identidad tras cierre. Los otros 17 son la matriz TCP NET-4G6A. El intento inicial en sandbox devolvió `listen EPERM`. La ejecución autorizada ocurrió sobre loopback. |
| Import ABI IPX, VM y gráficos | PASS en `web_netipx1_guest_test`, `web_vm_admission_test`, `web_glide3_threads_test` y `web_config_test`. La prueba IPX usa el stdcall real con datagramas de prueba, verifica preservación de registros, filtros, truncado, rechazo y readmisión FIFO tras lectura o pérdida del transporte. El componente de gráficos verifica ownership y retirada de contexto con hilos reales, sin renderizar una carrera. Los JS de test se arrancaron con el harness de Node que llama a main y se verificaron marcadores de finalización. |
| Publicación HTTP | PASS. Manifiesto MEMFS, cinco artefactos por hash, y COOP/COEP. El servidor `8001` ya existía. El relay nuevo está ligado solo a loopback `8015`. No se sustituyó el servidor principal. |
| Safari 26.2, arranque de una instancia | PASS técnico. Se observó asignación real de nodo, MEMFS, carga de DLL, retorno 1 de DllMain, entrada del juego en `0x4f7fa0`, contexto SDL/WebGL2 y presentaciones. El primer clic WebDriver dejó la página en Ready y se conserva en `safari-startup.json`. El arranque mediante Start DOM consta en `safari-startup-dom.json`. La captura no abre el menú de red y, por tanto, no observa la selección IPX de una partida. |
| Safari N=2 y N=4 | Pendientes. El transporte de cuatro nodos en Node no ejecuta la simulación original. Sin capturas de carrera tampoco hay veredicto sobre Pause/Continue, sincronía, ausencia de congelaciones ni regresiones single-player en carrera. |

Configuración usada desde la raíz. El directorio de build debe ser nuevo para repetir el empaquetado sin reemplazar el publicado.

```sh
. ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache" EM_PORTS="$PWD/local/emscripten-ports"
emcmake cmake -S . -B build/web-netipx1-v1 -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DNFS3_VARIANT=modern \
  -DNFS3_MODERN_DISASSEMBLY_DIR="$PWD/build/glide3-graphics-defaults-profile-v1" \
  -DNFS3_WEB_DATA_DIR="$PWD/local/web-data-glide3-five-fog-v1" \
  -DNFS_GLIDE3_GENERATED_DIR="$PWD/build/modern-glide3-driver-generation-1080-v1" \
  -DNFS_GLIDE3_GAME_PREVIEW=ON -DNFS_GLIDE3_PERSISTENT_STORAGE=OFF -DNFS_NETIPX1=ON \
  -DNFS_WEB_FLAVOR=net-ipx1-memfs-preview -DNFS_WEB_API_TESTS=ON -DNFS_WEB_PERFORMANCE=ON \
  -DWITH_PEDANTIC_FPU=OFF -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build/web-netipx1-v1 --target nfs3hp web_netipx1_guest_test \
  web_config_test web_glide3_threads_test web_vm_admission_test
node --test tests/netipx1_relay.cjs tests/net4g6a_relay.cjs
node local/netipx1-review-v1/run-wasm.cjs build/web-netipx1-v1/web_netipx1_guest_test.js
local/modern-tools-py313/bin/python -B scripts/stage-glide3-game-preview.py \
  --build build/web-netipx1-v1 --served-directory build/web-modern-texture-clamp
```

## Guía Safari

Desde terminal, iniciar el relay solo si el puerto está libre.

```sh
. ../emsdk/emsdk_env.sh
node experiments/netipx1/relay.cjs preview 8015
```

1. Abrir la misma preview en dos ventanas Safari del Mac que ejecuta el relay. Esperar Start y una línea `[netipx1] ready` con nodo distinto en cada ventana. Pulsar **Start game** y elegir **Connect Players → Network IPX** en el juego.
2. Un jugador usa **Create Game** y elige **Client-Server** si el menú ofrece la modalidad. El otro usa **Games Available → Join Game**. Comprobar participantes y Ready en los menús originales. Iniciar la carrera y conducir desde ambos lados.
3. Pulsar Esc una vez en HOST. Confirmar pausa en ambos y pulsar Continue una vez. Verificar movimiento sostenido y respuesta en ambas máquinas. Descargar ambos logs completos antes de recargar, incluso si hay bloqueo.
4. Repetir en una sesión nueva con HOST y tres CLIENTS. Usar Client-Server y conservar todos los logs. Comprobar que convergen los cuatro participantes. Si la prueba no llega a mundo o alguno queda en pausa, registrar el primer paso que dejó de avanzar.

**Siguiente decisión.** NET-IPX-2 puede profundizar en la primera divergencia de N=2 o N=4 con evidencia del proveedor, VM y callbacks. Si ambas aceptaciones pasan, probar Restart, Results, lobby, nueva carrera y caída temporal antes de plantear salas. Un éxito de conexión al relay o una intro visible no alcanza ese umbral.

Los manifiestos y hashes conservaron los 114 artefactos protegidos y los ocho archivos ajenos.
