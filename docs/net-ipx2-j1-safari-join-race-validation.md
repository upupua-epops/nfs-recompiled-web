# NET-IPX-2-J1 — Join y carrera N=2 en Safari

## Punto de partida y reproducción

Rama `port-web`, HEAD `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. La entrada conserva los cambios locales NET-IPX-2 con índice vacío. Se verificaron la vista `connect-tick`, su manifiesto MEMFS y las capturas anteriores. El servidor existente sirve `8001`, el relay IPX de la prueba escucha en `127.0.0.1:8016` y Safari WebDriver en `4445`. La asignación real de dos nodos y el descubrimiento nativo comprueban que el relay es compatible. Se usó `caffeinate -di` temporal durante las pruebas. [NET-IPX-2](net-ipx2-safari-n2-iterative-validation.md)

La sesión de control `connect-tick`, en `local/netipx2-j1-review-v1/baseline-*.json`, asignó nodo `020000000013` al HOST y `020000000014` al CLIENT. Create y búsqueda se hicieron mediante los menús originales en dos contextos WASM independientes. El primer Enter del CLIENT después de editar el nombre dejó activo el diálogo. El segundo confirmó la opción visible. El Join capturado comienza en `0x49e800` el 21 de noviembre a las `02:11:16.362Z`.

| Hora UTC de recepción del log | Frontera observada |
|---|---|
| `.362` | CLIENT, FS `0x101f000`, `0x514551 → 0x513190`. `ESP` de caller `0x111fc48`. |
| `.363` | `sendto` original CLIENT, puerto `0x4000 → 0x4000`, cuerpo de 140 bytes. El HOST lo encola (`queued=1`) y lo consume en FS `0x4155000`. |
| `.363` | CLIENT entra en `0x51328e`, `ESP=0x111fc28`, EAX `13`, dentro de `sub_4e7720`. |
| `.364` | El HOST envía la respuesta original de 36 bytes por `0x4000 → 0x4000`. El CLIENT la encola en su adaptador IPX (`queued=1`). |
| `.381` | En la iteración 1.048.576 de `0x4e772d`, el reloj original sigue en 9995 frente al límite 10008. El propietario sigue siendo `0x4f7fa0`, profundidad 1 y dos hilos en espera. |

Los tamaños, los dos nodos y los puertos permiten correlacionar este único intercambio entre ambas capturas. La captura base observa los dos extremos del relay. Conserva plazos monotónicos dentro de cada instancia. Los `recvfrom` de CLIENT posteriores a discovery no muestran consumo de los 36 bytes durante la espera. No aparecen `0x513293`, `0x514556` ni `0x49e876`, y el menú sigue en «Connecting…».

## Causa demostrada del primer bloqueo CLIENT

El PE original fija `0x514551 → 0x513190` con EAX `0x7a0390`, EBX `0xea616464` y argumento de longitud `0x88` en pila. El parámetro de envío da los 136 bytes más el encabezado original de cuatro bytes. `0x51328e` llama al mismo comparador de ticks nativo que el buscador, pero desde otra función y con el intervalo original `[0x566ddc]`. `0x4e772d` mantiene la VM mientras espera `[0x79c1a4]`. El temporizador necesita ejecutar el incremento nativo en `0x48ebd8`. El CLIENT conserva la VM después de la llegada a cola, por lo que ni el timer ni el receptor progresan. Esta evidencia ubica el primer bloqueo antes del retorno de la conexión IPX y de la fase posterior `0x49e929`.

La variante `j1-client-join` autentica exclusivamente el CALL `0x514551`. El poll valida el proveedor IPX, mismo App/CPU/FS, marco nativo (32 bytes del CALL y prólogo de `0x513190`, más 12 del CALL y de los registros salvados por `0x4e7720`), intervalo original actual, comparación pendiente, `EDX=0`, propietario `0x4f7fa0`, profundidad 1 y contendientes reales. Retira los gráficos mediante `unlockContext`, se readmite mediante el FIFO existente y retorna al comparador original. Los otros padres de `0x513190` siguen siendo diagnósticos. La respuesta conserva sus bytes y la lógica EA conserva la decisión de Join.

## Validación y segunda frontera

En `client-fix-*.json`, HOST y CLIENT usan respectivamente los nodos `020000000015` y `020000000016`. El 21 de noviembre a las `02:16:48.308Z` empieza la cesión observada en CLIENT. Tras el envío original de HOST, CLIENT consume 36 bytes en `recvfrom` en FS `0x4156000` a las `02:16:48.310Z`. El retorno `0x513293 → 0x514556 → 0x49e876` llega a las `02:16:48.409Z` con EAX 1 en `0x49e876`. La siguiente operación observada en CLIENT es `0x49e8d7 → 0x4f5850`, mientras la pantalla sigue mostrando «Connecting…». El resultado 1 acredita la conexión del proveedor IPX previa a la decisión de lobby.

La variante diagnóstica `j1-provider-setup` reprodujo ese avance con dos instancias nuevas. El callback del receptor CLIENT alcanza `0x4f5b69` después de consumir la respuesta. En HOST (`02:23:25.446Z`) y CLIENT (`02:23:25.540Z`) se observa el recorrido `0x4f586d → 0x514ec0 → 0x514f4d → 0x4f5130 → 0x4f51d7 → 0x51d270`. Los dos alcanzan el constructor en `0x51d434` y la creación de las entradas de cola en `0x51d4d7`. La selección real del descriptor llega a `0x51d270`.

## Correlación de datagramas originales

`join-trace-b-*.json` fija HOST `02000000001a` y CLIENT `02000000001b`, ambos con puerto nativo `4000`. Los números de socket son locales a cada VM. El identificador FNV-1a se calcula sobre el cuerpo que ya existe, sin imprimirlo ni cambiarlo. `ws-sent` registra el retorno de la llamada real a WebSocket y `ws-received` el evento real del otro extremo. La entrega del relay se demuestra por esas dos observaciones y las direcciones concordantes. El relay existente no publica una hora intermedia.

| Intercambio | Emisor Winsock | WebSocket emisor → receptor, ms locales respectivos | Receptor Winsock |
|---|---|---|---|
| CLIENT → HOST, 140 bytes, `4676e654` | socket `4001`, FS `101f000`, devuelve 140 | `20214.180 → 44602.980` | `queue=1`, socket `4002`, FS `4155000`, consume 140 |
| HOST → CLIENT, 36 bytes, `0ca9905e` | socket `4002`, FS `4155000`, devuelve 36 | `44603.780 → 20216.040` | `queue=1`, socket `4001`, FS `3654000`, consume 36 |

Ambas operaciones se completan sin error Winsock. La publicación desde el worker y la impresión después de `sendto` pueden observarse en orden distinto del envío por el hilo principal. Los relojes locales de ambas páginas no se restan entre sí. El registro de cola, recepción y callback nativo permite separar transporte y procesamiento EA.

En la misma sesión, HOST llega al CALL `0x51d63f` a las `02:28:54.367Z` y CLIENT a las `02:28:54.466Z`. Ambos pasan EAX 1 después de que `0x51d632` reciba EAX 1 del original `0x4df930`. El PE verificado confirma el CALL `e8dca0fcff → 0x4e7720` y el siguiente PC `0x51d644`, ausente en ambas capturas. En la primera observación del CALL ambos son propietarios de profundidad 1 y tienen cero contendientes. El presupuesto del observador de tick compartido con discovery se agotó antes de este tramo. La variante siguiente separa ese presupuesto para comprobar comparador, reloj y contendientes durante la espera.

`setup-tick-observed-*.json` confirma la segunda retención (HOST a las `02:35:48.440Z` y CLIENT a las `02:35:48.530Z`). HOST conserva tick 35243 frente a 35244, y CLIENT 32132 frente a 32133, hasta la iteración 1.048.576. Ambos tienen un contendiente real a partir de la muestra 65.536. Coinciden en ESI `0x7a22e8`, descriptor `[ESI+4]=0x56ac28`, callback `[ESI+0x18]=0x4f50b0` y EBP 0. El valor `[ESI+0x24]=0x3b9aca00` es el que el propio PE escribe en `0x51d609`. La inserción nativa `0x51d617 → 0x50de50` ya retornó de su sección crítica, con la liberación en `0x50de89`. La llamada de setup retiene la VM después de esa liberación y el mismo incremento de tick queda sin ejecución.

La variante `j1-peer-setup` aplica el handoff únicamente a ese CALL de un tick, en el primer registro IPX observado. Valida ese descriptor, callback e índice de configuración, y los vuelve a leer al evaluar el poll. Conserva las guardas comunes de App/CPU/FS, marco exacto, espera pendiente, proveedor IPX, propietario, profundidad 1 y contendientes reales. El loop original conserva su condición de retorno y sus callbacks. El estado `[ESI+0x24]` permanece bajo control del juego.

## Espera nativa del lobby

En `peer-setup-*.json`, HOST y CLIENT recuperan la VM y alcanzan `0x51d644` al avanzar sus ticks. CLIENT consume el primer datagrama posterior de 10 bytes a las `02:39:36.341Z`, finaliza la configuración y retorna 1 a `0x49e8dc` a las `02:39:36.348Z`. A continuación conserva la VM en el bucle `0x49e91f → 0x49e929 → 0x49e92e` con profundidad 1 y dos contendientes. El poll original devuelve 0, `0x49e93a` vuelve al inicio mientras cancelación y sesión recibida sigan en cero. El adaptador todavía recibe datagramas de 10 y 4 bytes. El contador de trazas Winsock del CLIENT estaba en 11 sobre un límite de 36 y no registra nuevas recepciones. En `peer-setup-late-host.json`, HOST finalmente retorna 0 de la configuración a las `02:39:41.091Z`, después de los envíos originales que CLIENT dejó en cola.

El original fija la fase 3 en `0x49e85f`, tras iniciar Join en `0x49e800`. `0x49e91f` espera el word `0x7a2296`. El receptor original procesa el registro de sesión en `0x4a68d0` y publica su resultado antes de `0x4a69be`. El mismo CALL de espera `0x49e929 → 0x4a65b0` ya tiene un handoff acotado para TCP. En `j1-lobby-join` la variante IPX valida el proveedor 1, fase 3, ambos words pendientes (`0x7a2296` y `0x7a22dc` a cero), ejecución vigente del dueño original, profundidad 1 y un contendiente real. Conserva intacta la llamada original y vuelve a evaluar el estado nativo en cada iteración.

## Fallo de ABI tras publicar la sesión

`lobby-join-b-*.json` registra cesión en `0x49e929` desde las `02:46:30.667Z`. A las `02:46:30.752Z`, CLIENT publica el siguiente datagrama original de 10 bytes y HOST lo consume. HOST retorna 1 de `0x4f5850` y ejecuta el publicador `0x4a66c0` a las `02:46:30.755Z`. Los 134 bytes del registro en el transporte y mensajes posteriores están en cola CLIENT. El receptor que leyó el datagrama previo de 51 bytes alcanza `0x4f6060` a las `02:46:30.756Z` y falla en WASM con `Out of bounds memory access`; no alcanza `0x4a68d0`. El error del worker y el stack de `__fwritex` se conservan como evidencia.

`0x4f6052–0x4f6060` prepara `(SOCKET, 0x4004667f, u_long*)` para FIONREAD, pero el PE codifica `e8ebdd0300 → 0x533e50 → inet_ntoa`. Ese import consume un argumento. La build `j1-fionread` redirige exclusivamente este CALL traducido a `0x533dfc → ioctlsocket`, que interpreta los tres argumentos existentes y devuelve 12 bytes de pila. Conserva FIONBIO, los demás callsites y la implementación existente de FIONREAD, que consulta el tamaño del datagrama de cabeza sin extraerlo. El test de ABI verifica un datagrama pendiente, la lectura sin consumo y el valor cero tras retirarlo.

## Comprobaciones automatizadas

| Orden o target | Resultado |
|---|---|
| `python3 -B tests/test_net_ipx2_profile.py` | 7/7. Thunks exactos y anclas negativas, scopes y llamadas originales. |
| `node --test tests/netipx1_relay.cjs tests/net4g6a_relay.cjs` | 18/18. Relay IPX, topología TCP y funcionamiento aislado. |
| `node --test tests/net1_relay.cjs` | PASS. Framing WebSocket y streams TCP originales de prueba. |
| Las tres suites de relay juntas en la candidata final | 19/19, IPX y TCP. |
| Compilación Emscripten `nfs3hp`, Glide3/MEMFS, perfil NET-IPX-2 | PASS para las variantes descritas, con el SDK y los recursos fijados. |
| `web_netipx1_guest_test` | PASS. stdcall, controles FIONREAD/FIONBIO, SAP, los tres handoffs acotados, orden FIFO, datagramas y cierre. |
| `web_config_test`, `web_glide3_threads_test`, `web_vm_admission_test` | 3/3 en Node/WASM. |
| `tests/test_net1_profile.py` | 13/14. Un literal del test requería que `#endif` siguiera inmediatamente a `net1::install`. El archivo de producción de entrada ya tenía `#elif defined(NFS_NETIPX1)` en el baseline J1. |
| `tests/glide3_temporary_launcher.cjs` | FAIL al evaluar la plantilla cruda. El fixture existente deja `@NFS_NETIPX1_SCRIPT@` sin sustituir. El HTML que sirve CMake sí contiene el script y se verificó en Safari y por HTTP. |

Se conservaron ambas salidas fallidas en `/tmp/nfs-netipx2-j1`. Las plantillas, los tests antiguos y sus fuentes inmediatas conservan sus hashes de entrada. Los tests de componentes ejercitan sus contratos de VM e imports con fixtures declarados. Las transiciones completas de NFS se verifican mediante el juego en Safari.

La primera ejecución del test de anclas tras ampliar de 4 a 32 la retención en cuatro puntos de publicación y consumo nativos falló por la expectativa anterior. `host-continue9-profile-before-fixture.log` conserva el fallo. La prueba comprueba ahora el límite por dirección y verifica que al retirar las observaciones se recupera el texto original. La candidata final pasa los siete casos y los cuatro targets Node/WASM indicados.

## Join y Ready en Safari

En `fionread-*-join.json`, HOST `020000000023` publica la sesión a las `02:50:41.522Z`. CLIENT `020000000024` pasa `0x4a68d0 → 0x4a69be` con 124 bytes del registro a las `02:50:41.524Z` y llega a `0x49e970` y al epílogo `0x49e9c2` con EAX 1. Las dos capturas de lobby muestran Player1 y Player2, sus coches seleccionados Chevrolet Corvette y el circuito Hometown en el menú original. La llamada FIONREAD posterior no reproduce la excepción del worker.

CLIENT activó «Ready to Race» con el teclado. La captura del CLIENT y la del HOST muestran el indicador verde de Player2. HOST seleccionó «Start Race» en el menú original. La captura tomada ocho segundos después todavía muestra el lobby y el otro extremo conserva el menú de Ready. Se preservó un par tardío. La candidata diagnóstica `j1-start-trace` añade puntos acotados de Start y de las barreras nativas, además de separar si un rechazo de espera de socket se debe a ownership, a falta de muestra o a profundidad. Conserva las decisiones de espera.

## Primeras barreras de Start

`start-witness-*-start.json` reproduce el bloqueo con dos máquinas nuevas, HOST `020000000027` y CLIENT `020000000028`. A las `03:07:48.373Z` HOST envía 14 bytes (identificador `0fdf15e8`) desde `0x49acb1(60,1)`. CLIENT lee los mismos bytes a las `03:07:48.374Z`. Tras procesarlos, su primer CALL consume la petición original y `0x4a6c33` publica la respuesta real de 14 bytes con identificador `20167743` a las `03:07:48.393Z`. HOST la encola en el socket `0x4002` y conserva la VM en `0x4a6ab0`, máquina local 0, peer 1, profundidad 1 y dos contendientes. En CLIENT, el CALL siguiente `0x49acc0(30,1)` espera en `0x4a6b87` con un contendiente. HOST no ha publicado todavía esa segunda petición. Ambas capturas son de N=2.

El PE original fija ambos CALL de Start y los mailboxes de petición `0x7a229c` y respuesta para máquina 1 `0x7a22bc`. La candidata `j1-start1` usa un scope distinto por CALL con esos argumentos y valida App/CPU/FS, marco, IPX, fase, N=2, rol e índice válidos, cancelación, registro de conexión vivo, gate HOST y mailbox pendiente. Solo cede a profundidad 1 con contendientes reales. Conserva la llamada y el bucle nativos. Los casos de otros callsites y fases siguen siendo exclusivamente observaciones.

`start1-*-start.json` confirma los dos ACK1 nativos consumidos por HOST en `0x4a6b60` a las `03:12:15.474Z` y `03:12:15.477Z`. Ambas máquinas llegan al retorno `0x49acc5` y entran en Loading por `0x49bab0`. Allí se reproduce otra retención. HOST envía 14 bytes de la petición 15 (`ef404626`) a las `03:12:15.695Z` y CLIENT los consume. CLIENT devuelve los 14 bytes originales (`c7bccaa8`) a las `03:12:15.705Z`. HOST los encola y conserva la VM en `0x4a6ab0` esperando 15. CLIENT espera la siguiente petición en `0x4a6b87`, fase 16.

`j1-loading-source` añade los dos CALL del bucle de propietarios de recursos auditado en NET-4D4A. El HOST usa `0x49bb07` y el CLIENT `0x49bb83`. En ambos se exige `EAX=60`, `ECX=i∈{0,1}`, `EDX=15+i` y el mismo índice salvado en `[EBP+12]`. Las guardas IPX, N=2, rol, sesión, conexión y VM son las de la fase anterior. El peer esperado del HOST sigue siendo ESI=1 y es independiente del índice de recurso. [Auditoría de los CALL de Loading](net4d4a-loading-barriers-audit.md)

## Recorrido de recursos

En `loading-source-*-start.json` HOST y CLIENT registran los dos retornos 15/16 entre las `03:17:22.012Z` y `03:17:22.017Z`. Ambos entran en la redistribución original y esperan fase 23. HOST envía la petición de 14 bytes `a36394e6` a las `03:17:22.017Z`. El WebSocket y la cola del CLIENT la reciben, pero su bucle de fase 23 conserva la VM en `0x4a6b87` con contendientes. No hay `recvfrom` del mismo identificador en esa captura. HOST espera en `0x4a6ab0` para el mismo peer.

`j1-loading-distribution` añade exclusivamente `0x49bc3b` HOST y `0x49bc5c` CLIENT, con `EAX=60`, `ECX=i∈{0,1}`, y `EDX=23+i`. Las instrucciones siguientes `0x49bc40` y `0x49bc61` incrementan el índice original. Se reutilizan las guardas de los CALL indexados. La política está expresada en una tabla cerrada de CALL verificados más sus argumentos y rol. Es la misma cesión FIFO local de IPX.

En `loading-distribution-*-start.json`, los dos retornos de 23/24 están visibles en los dos extremos a las `03:21:24.437–440Z`. El CALL común `0x49acea(30,31)` sigue directamente a la vuelta de ambos bucles y precede a la configuración del mundo. HOST envía la petición original `af0d7b84`, que CLIENT encola a las `03:21:24.441Z`. CLIENT permanece en `0x4a6b87` con un contendiente y no aparece el consumo de esa petición. HOST espera en `0x4a6ab0` para la misma fase y peer. La candidata `j1-loading31` añade solo este CALL sin índice y deja observaciones pasivas en las rutas siguientes.

`loading31-*-start.json` confirma salida de 31 por `0x49acef` a las `03:25:15.566–567Z`. El siguiente CALL de HOST es `0x474cae(60,13)`, durante la preparación de escena. La solicitud de 14 bytes `413f20a8` se procesa en CLIENT y los 14 bytes de respuesta `1dcd041c` llegan a HOST a las `03:25:17.041Z`, pero quedan en cola mientras HOST espera 13. CLIENT retorna por `0x474cb3` y avanza hasta `0x4c5f05(90,3)`, donde espera una petición que HOST todavía no ha emitido. `j1-scene13-config3` limita la nueva cesión a esos dos CALL de la secuencia observada. Mantiene las guardas IPX N=2 y el resto del flujo original. [Mapa nativo de inicio](net2g-synchronization-map.md)

`scene13-config3-*-start.json` registra salida de 13 y 3 en ambas máquinas. Las dos llegan a `0x4c5f9e(30,4)`, después del recorrido que envía la configuración original. HOST publica `7f634ce2` y CLIENT encola esos mismos 14 bytes a las `03:29:05.264Z`. La muestra posterior de CLIENT sigue en `0x4a6b87`, profundidad 1 y dos contendientes, sin consumo de ese mensaje. `j1-config4` añade solamente esa procedencia y ese tuple a la política existente.

Ambos retornan de 4 en `config4-*-start.json` a las `03:32:26.239–241Z`. El par tardío `config4-*-late.json` alcanza `0x4c6429(90,5)`, durante la preparación original de los anillos del mundo. CLIENT entra primero a las `03:32:31.212Z`. A las `03:32:31.224Z` encola la petición del HOST `b5608b2f`, pero sigue en `0x4a6b87`. La captura de HOST muestra espera 5 y dos contendientes. `j1-world5` aplica la misma cesión únicamente en dicho CALL. La fase 6 sigue instrumentada pasivamente.

`world5-*-late.json` confirma retorno de 5 en CLIENT a las `03:35:59.742Z` y en HOST a las `03:35:59.744Z`. La petición original 6 `9eb8fb62` sale de HOST y CLIENT la encola a las `03:35:59.745Z`. Ambos quedan en el CALL `0x4c64c8(60,6)` con profundidad 1. CLIENT conserva dos contendientes en `0x4a6b87` y no registra consumo de esos bytes. `j1-world6` incorpora solamente ese CALL adicional y deja puntos pasivos de pausa y Continue.

## Carrera y pausa

`world6-*-late.json` muestra los retornos de 6 en `0x4c64cd` a las `03:39:44.928–929Z`. Los dos Safari entraron al circuito Hometown, pasaron la cuenta atrás y mostraron el HUD. Se mantuvo el acelerador mediante el teclado de cada ventana y ambos coches se movieron. En `world6-*-driving.png` las dos velocidades superan 60 km/h. Antes de Esc, la telemetría registra actualizaciones nativas y presentaciones de carrera en ambos. El observador excluye intervalos de ventana oculta. La duración previa a Esc no cuenta para los 60 segundos exigidos tras Continue.

Al pulsar Esc una vez en HOST, `0x4c56c7(30,8)` envía `5cc4d09b` a las `03:40:49.126Z`. El CLIENT lo consume y envía `4584c9bd` a las `03:40:49.133Z`, retorna por `0x4c56cc` y muestra el menú nativo de pausa. HOST encola la respuesta y sigue en `0x4a6ab0` con dos contendientes, profundidad 1. `j1-host-pause8` añade exclusivamente HOST para ese CALL. Captura el objetivo de entrada ECX y valida el valor salvado en `[EBP+12]`, activación de coordinación `0x7d36c0`, objetivos actuales `0x7d36c8/cc`, flag `0x560108=1` y consumidor firmado `0x7d5714` que ha alcanzado el objetivo. La pertenencia y las guardas de VM son las de IPX N=2. Los CALL Continue permanecen en observación en esta candidata.

En `host-pause8-*-escape.json` HOST aplica la cesión y su receptor lee los 14 bytes originales `c8a4bc22` de CLIENT a las `03:45:09.240Z`. HOST retorna inmediatamente por `0x4c56cc`. CLIENT ya había retornado por el mismo sitio a las `03:45:09.239Z`. Ambas imágenes muestran «Single Race – Paused». Safari WebDriver expiró antes de accionar Continue en este par. Se conservó la evidencia y se abrió un par nuevo con la misma build para probar el siguiente tramo.

## Continue

El par nuevo `pause8-c` entra en carrera, recibe una sola pulsación Esc en HOST y muestra el menú de pausa en ambos extremos. Se selecciona «Continue» en HOST con el teclado del menú original. A las `04:02:00.795Z` HOST entra en `0x4c588d(20,9)` y emite `31daf99a`. CLIENT consume esa petición a las `.800Z`, responde `e660bee9` a las `.815Z` y retorna por `0x4c59f5`. HOST encola los mismos 14 bytes de la respuesta a las `.815Z`. A las `.819Z`, sigue en `0x4a6ab0`, fase 9, dueño `0x4f7fa0`, profundidad 1 y cuatro contendientes. En CLIENT sigue pendiente `0x4c5a0c(20,1)`, a la espera de una solicitud que HOST aún no ha emitido. Las dos capturas conservan el menú y no registran `0x4c5892` ni regreso al mundo.

El PE original sitúa `0x4c588d` en el brazo `0x4c5883` del selector de acción del HOST en `0x4c5720`. La candidata `j1-host-continue9` añade un scope solo para ese CALL con ESI 1 al entrar, EAX 20 y EDX 9. En el poll, ESI identifica al peer 1. Conserva el frame nativo, el mismo mailbox pendiente, la conexión activa y las guardas de IPX, sesión, VM y FIFO. Las otras fases de Continue permanecen en observación.

En `continue9-a` una llegada inversa volvió a bloquear la pausa. HOST envió `0ed5a858` a las `04:05:48.083Z` y el transporte de CLIENT lo encoló. CLIENT llegó más tarde a `0x4c56c7`, a las `.094Z`, y retuvo la VM en `0x4a6b87` con cuatro contendientes. El datagrama seguía en cola y CLIENT no registró `0x4c56cc`. HOST registró `0x4c56cc` a las `04:06:02.571Z` sin consumo del ACK8. Ese retorno por sí solo no prueba éxito de la barrera. El PE confirma que `0x4c5695 → 0x4c56c7` prepara el mismo objetivo de entradas, el flag y los argumentos en ambos roles. `j1-bilateral-pause8` aplica al CLIENT el mismo scope y las mismas comprobaciones del objetivo, usa la espera y el mailbox nativos del CLIENT y deja fuera las demás fases.

`bilateral8-a` muestra ambas pausas. Al elegir Continue en HOST, el CLIENT responde a fase 9 con `afa80946`. HOST lo lee, el callback publica ACK9 en `0x4a6c84` y el bucle lo consume en `0x4a6b60` a las `04:09:29.243Z`. HOST retorna por `0x4c5892` y emite la petición original de fase 1 `625cec69` desde `0x4c58af`. CLIENT ya había entrado en `0x4c5a0c(20,1)` a las `.242Z`. Encola la petición a las `.244Z` y retiene la VM en `0x4a6b87`, profundidad 1, con dos contendientes a las `.263Z`. HOST todavía no recibe respuesta de fase 1. `j1-client-continue1` añade exclusivamente el scope CLIENT de ese CALL, situado tras el retorno de 9 en `0x4c59f5` y el reset de `0x56010c` en `0x4c59fc`. Comprueba también que dicho campo siga a cero antes de cada cesión.

En `client1-a`, CLIENT lee `e6ba4aa9` a las `04:13:25.900Z`, ejecuta el callback original y envía `940ee116` a las `.901Z`. Alcanza `0x4c5a11`. HOST encola esos 14 bytes y queda en `0x4a6ab0`, fase 1, profundidad 1, con dos contendientes en la muestra de las `.919Z`. No aparecen consumo de ACK1 ni retorno `0x4c58b4`. CLIENT retransmite la misma respuesta cada 250 ms por la ruta nativa mientras espera progreso del HOST. Se conserva la distinción entre envíos, llegadas y consumos nativos. `j1-host-continue1` añade solo HOST en `0x4c58af(20,1)`, sucesor de HOST9, y comprueba los resets de `0x56010c` y `0x7d36c4` que efectúa el caller antes del CALL. El punto pasivo `0x4c4c37` registra la salida de pausa tras los resets originales de `0x560108` y `0x7d36a0`.

La candidata `j1-host-continue1` registra en `host1-a` publicación y consumo de ACK8, ACK9 y ACK1. Tras la única orden Continue, CLIENT retorna por `0x4c5a11` a las `04:17:35.671Z`. HOST consume el ACK1 en `0x4a6b60` y retorna por `0x4c58b4` a las `.672Z`. Ambos alcanzan `0x4c4c37` y vuelven al HUD de carrera.

## Repetición con la misma build

Las sesiones usan contextos MEMFS nuevos, con dos nodos IPX distintos asignados por el relay. Se utiliza el menú original para Create/Join, Ready/Start, una pulsación de Esc en HOST y una sola orden Continue. Se alterna el acelerador entre ventanas con entradas reales. El intervalo de conducción se mide en el controlador con reloj monotónico. El HUD, los ticks nativos, las actualizaciones del mundo y las presentaciones se comprueban en las capturas de ambos extremos. Se conservan los intervalos marcados por cambios de visibilidad de Safari y los fallos de las candidatas anteriores.

| Sesión | Conducción tras Continue | Ticks HOST al inicio y final del tramo de teclado | Ticks CLIENT al inicio y final | Resultado |
|---|---:|---:|---:|---|
| `host1-a` | 64,422 s | 4600 → 8378 | 4919 → 8378 | PASS. Los dos muestran el HUD y responden al acelerador. |
| `host1-b` | 64,419 s | 7889 → 11600 | 8162 → 11557 | PASS. Los dos muestran el HUD y responden al acelerador. |
| `host1-c` | 65,011 s | 1762 → 5540 | 2103 → 5561 | PASS. Los dos vuelven a conducir y siguen presentando al final de la captura. |
| `host1-d` | 63,752 s | 2095 → 5617 | 2095 → 5617 | PASS. Ambas VM siguen actualizando el tick nativo y presentando. |

En A, el OCR del controlador omitió texto del HUD. En B, Safari marcó inicialmente la ventana CLIENT como oculta y el contador de rendimiento excluyó sus muestras, aunque el tick nativo ya subía de 1221 a 6242 y se seguían registrando presentaciones. Se conservaron ambas observaciones y se completó la conducción en esos mismos contextos. Para las repeticiones restantes el controlador lee el tick nativo y la presentación posteriores a `0x4c4c37`. También se conserva la comprobación visual de los controles y no se cambia el runtime para medir el progreso.

Los cuatro pares usaron nodos IPX distintos y consecutivos, desde `020000000045` hasta `02000000004c`. En las cuatro trazas HOST se observó una publicación en `0x4a6c84` y un consumo en `0x4a6b60` para cada ACK de fases 8, 9 y 1. Los dos roles registraron el retorno de su último CALL de Continue y `0x4c4c37`. No hubo errores fatales WASM en las cuatro capturas finales. En D, la visibilidad de Safari excluyó las muestras de rendimiento del CLIENT, por lo que su contador agrupado de mundo se quedó constante. Los ticks crudos del bucle nativo, las capturas del HUD y las presentaciones de Glide3 sí avanzaron. El resultado usa esas mediciones directas.

## Preview comprobada

[Glide3 experimental NET-IPX-2-J1](http://127.0.0.1:8001/glide3-game-preview/nfs3-net-ipx2-j1-host-continue1-20261121T041441Z/nfs3hp.html). El manifiesto servido coincide con el de la build, declara MEMFS temporal y fija `ws://127.0.0.1:8016/netipx1/ipx2`. Se verificaron HTTP 200, longitud, COOP/COEP y SHA-256 sobre los cuerpos HTTP completos de HTML, JavaScript, WASM y datos. `drivers/nglide/voodoo2a.dll` figura en el paquete y la misma build abrió el menú y el circuito en Safari. SHA-256 del WASM `d92af5aaaf64b4b8061a99c8bda764b097e141dd083bd54b907214ee61ee88b3`.

## Archivos y ejecución local

- `CMakeLists.txt` incluye las unidades derivadas solo en NET-IPX-2.
- `scripts/prepare-net-ipx2-profile.py` verifica los encodings y aplica los scopes, puntos pasivos y dos destinos ABI sobre copias de la traducción.
- `experiments/netipx1/guest.cpp` y `guest.h` contienen las guardas IPX y las trazas acotadas. Las cesiones usan la retirada de gráficos y readmisión FIFO existentes.
- `experiments/netipx1/browser.js` registra identificadores en los logs de los extremos WebSocket del perfil IPX 2.
- `tests/netipx1_guest.cpp` y `tests/test_net_ipx2_profile.py` ejercitan ABI, anclas del generador y condiciones de admisión.
- Este informe reúne resultados y remite a las capturas locales `local/netipx2-j1-review-v1/`.

El relay compatible ya estaba activo en `127.0.0.1:8016`, ruta `/netipx1/ipx2`. Para arrancarlo desde la raíz del repositorio cuando ese puerto esté libre:

```sh
../emsdk/node/24.19.0_64bit/bin/node experiments/netipx1/relay.cjs ipx2 8016
```

Abrir la misma preview en dos ventanas, iniciar ambos juegos y seleccionar «Network (IPX)». HOST usa «Create Game». CLIENT selecciona «Player1» en la lista y usa «Join Game» y «Ready to Race». HOST elige «Start Race». Para la prueba de pausa, salir de la pantalla completa del navegador y dar foco al juego antes de pulsar Esc.

## Cierre y límites

**A — Estable para el escenario N=2 probado.** Cuatro ejecuciones en Safari local con Hometown y Chevrolet Corvette completaron Join, Ready/Start, carrera, Esc y una sola orden Continue, seguidos de al menos 60 segundos de conducción con entradas de ambos jugadores. Quedan fuera de esta validación el final de carrera, otras configuraciones, el uso entre máquinas físicas y N=4. Las nuevas admisiones exigen exactamente dos participantes. Los fallos de los dos fixtures preexistentes constan arriba.

Los hashes de los 114 artefactos protegidos, de los ocho archivos ajenos y de los 1713 archivos inventariados fuera del diff coinciden con la entrada. `port-web` sigue en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` con el índice vacío. Se cerraron las sesiones de Safari abiertas por la prueba y finalizaron las aserciones temporales de `caffeinate`. El servidor, el relay previos y los logs de todas las iteraciones permanecen disponibles.
