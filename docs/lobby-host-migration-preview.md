# Migración del creador en el lobby dedicado IPX

Informe histórico de la preview aislada sobre `0db56e491f589c899d7d4052b64c9f6642cfe80e`, validada antes de su integración. Evidencia privada en `local/lobby-host-migration-20261129/` del checkout principal. Fecha local: 29 de noviembre de 2026; los logs usan UTC del día 30. La promoción posterior se documenta en [NET-HOST-MIGRATION](net-host-migration-release.md).

## Contrato

La autoridad humana del creador pasa al participante de la primera plaza al abandonar el lobby. El proceso HOST dedicado de EA continúa como máquina 0, sin coche propio. Se compactan las plazas de los supervivientes y las nuevas incorporaciones se añaden al final. Los registros físicos de conexión, sus callbacks, los nodos permanentes IPX y los números de secuencia conservan sus vidas originales.

Son tres identificadores distintos: el nodo IPX de seis bytes identifica la conexión; EA reconstruye los números de máquina según sus registros vivos; la plaza identifica al jugador/coche. Una reincorporación puede producir el mapa `[2,1]`, y la salida intermedia seguida de otra incorporación, `[1,3,4,2]`. Ninguno implica cambiar el nodo ni mover los registros de proveedor.

## Causa y corrección

`separateLobbySlots`, en el límite nativo `0x4a684a`, asignaba la plaza por índice físico del registro. Tras una salida quedaba un hueco aunque EA ya hubiera renumerado las máquinas. Además, `pollCreatorControl` conservaba el nodo del creador ausente, y el relay mantenía esa misma reserva de autoridad.

`LobbySlotOrder` conserva el orden por nodo, elimina ausentes y añade nuevos participantes. La publicación sigue pasando por el serializador tipo 1 original de EA. Se mantienen los punteros y las tablas indexadas por máquina. Las verificaciones de Ready y del roster consultan la correspondencia de plaza a máquina y admiten una biyección compacta, sin exigir que ambas sean el mismo índice.

Al cambiar el propietario de una fila se invalida su perfil cacheado. Cada cliente vuelve a publicar su propio perfil tipo 3 mediante `0x49a8e0`; el límite `0x49a589` detecta expresamente un cambio de su plaza local. El dispatch `0x4a645e` evita copiar o reenviar un perfil en vuelo cuya plaza anterior ya corresponde a otro peer. No se generan perfiles de otros participantes, ACK ni paquetes EA adicionales. Los puntos de instrumentación comprueban los bytes del PE soportado.

La autoridad se reasigna sólo después de que el roster nativo publicado demuestre la salida del creador previamente admitido. El nuevo propietario se toma del mapa de la plaza 0. El relay actualiza la reserva a partir de la respuesta de autoridad del HOST autenticado; un cierre de WebSocket o una respuesta de otro cliente no concede autoridad. Se preservan el objeto de reserva y su cierre asociado al proceso.

Un `LobbyMigrationScope` limita la compactación y el filtro nuevo a la vida de `runNativeLobbyPoll`. Se retira al pasar a Loading. El campo nativo `0x7a22dc` es una guarda de cancelación/cierre; no se utiliza como prueba de que no haya carrera. No se añade migración durante una carrera ni se modifica el transporte, VM/FIFO, créditos, temporizadores, física o IA.

## Pruebas

- `tests/lobby_slot_order.cpp`: orden estable, huecos, reutilización de registros, salidas sucesivas, identidad o máquina duplicada y capacidad inválida.
- `scripts/check-lobby-migration.py` con `tests/lobby_migration.cpp`: ejecuta las funciones de producción sobre un doble explícito de memoria, con cuatro y dieciséis filas. Verifica mapa compacto, permisos de Ready, invalidación, filtro de perfiles desfasados, biyección, guardas de VM/cierre y entrada/salida del scope. Es una prueba de componente; no acredita Safari N=16.
- Nueve tests Node de frames, salas y directorio: sólo el HOST ligado puede responder; migraciones sucesivas, tráfico conservado, controles y cierre, aislamiento de salas y ausencia de transferencia durante la carrera.
- Safari de referencia: tras salir Repro1, Repro2 conserva la plaza 1, la plaza 0 queda vacía y el panel deniega autoridad.
- Primera candidata Safari: dos transferencias reales Repro1→Repro2→Repro1; conservación del perfil completo y ajustes; edición de tráfico por cada nuevo creador; salida intermedia con dos Safari y dos bots; nuevas incorporaciones al final; mapa `[1,3,4,2]`; Ready/Start/GO, controles locales/remotos, keyup a neutral y salida nativa. Los dos bots recibieron la misma configuración, completaron las fases y cerraron en estado `finished`; el HOST salió con código 0.

La revisión posterior añadió el scope explícito. La candidata final recompila el HOST en una salida nueva; MAIN y CLIENT son los mismos binarios verificados de la primera. La comprobación Safari final se registra por separado y no se hereda de la primera candidata.

El arnés conserva los intentos fallidos: esperaba que quien había salido conservara su coche en una nueva entrada; intentó seleccionar un interceptor antes de recibir las opciones nativas Hot Pursuit; abrió One Player al navegar tras End y una sustitución de texto del arnés cambió por error la coordenada de Traffic. La continuación corrigió esa coordenada sin reiniciar el lobby. Se conservaron capturas y aserciones. Los supervivientes sí conservaron sus perfiles completos. Para quien vuelve a entrar se respeta la selección y elegibilidad de EA, esperando las opciones y seleccionando de nuevo por menú.

Los bots se reutilizan desde `tests/netipx8d_client.cjs`. Sólo se añade el opt-in de cambios de plaza en estado lobby; el comportamiento estricto por defecto sigue vigente. El adaptador local reutiliza los sufijos de vehículo nativos y el ajuste de recursos ya empleado en el A/B anterior. No se crea otro sistema de bots ni se utilizan sus relojes para medir rendimiento.

## Comandos de componente

Con `em++` y `node` del SDK documentado disponibles:

```sh
em++ -std=c++17 tests/lobby_slot_order.cpp -o local/lobby-slot-order.js
node local/lobby-slot-order.js
python3 -B scripts/check-lobby-migration.py --output local/lobby-migration-check
node --test tests/test_netipx17a_room_frames.cjs tests/test_netipx17d_named_rooms.cjs tests/test_netipx_room_directory.cjs
```

El directorio de salida del comprobador debe ser nuevo. La compilación completa utiliza `./build.sh --preview` con los originales, addons y SDK seleccionados de forma explícita. Los clientes IPX usan MEMFS temporal; no se montan guardados reales.

## Resultado final

La candidata final pasó Safari N=2 y N=4 (dos Safari y dos bots existentes), en Hometown / Hot Pursuit / Tráfico Original. Se comprobaron los dos sentidos de transferencia y tres migraciones sucesivas en la sala N=2, reincorporación con `[2,1]` y Start ejecutado por Repro2. N=2 cargó diez actores, ocho de tráfico. La sala final N=4 comprobó otra salida del creador, salida intermedia y nueva incorporación; ambos Safari y los bots recibieron el mapa `[2,3,4,1]`. Repro2 ejecutó Ready/Start, ambos Safari llegaron a GO y el mundo tuvo doce actores, ocho de tráfico.

Se verificaron controles locales y remotos, los coches asociados a sus filas correctas, neutral tras keyup y regreso de ambos Safari al menú. Los bots conservaron Ready durante la compactación, recibieron la misma configuración de carrera y cerraron en estado `finished`; sus procesos salieron con código 0 después del EOF de su controlador. Ambos procesos HOST terminaron por EA con código 0 y sin señal. El helper de cierre N=2 conserva una etiqueta N4 en stdout; el alcance N=2 se verifica por sus contadores nativos y capturas.

| Participante N=4 final | Nodo permanente IPX | Máquina EA al iniciar | Plaza EA | Coche | ID | Índice / posición catálogo |
| --- | --- | --- | --- | --- | --- | --- |
| Repro2, nuevo creador | `020000000005` | 2 | 0 | Pursuit VT GTS | `a047` | 63 / 64 |
| Bot3 | `020000000007` | 3 | 1 | Tombstone | `a028` | 53 / 54 |
| Bot4 | `020000000008` | 4 | 2 | Toyota Supra RZ | `a003` | 54 / 55 |
| Repro1, antiguo creador reincorporado | `020000000004` | 1 | 3 | Pursuit El Niño | `peln` | 62 / 63 |

El HOST dedicado conservó el nodo `020000000006` y la máquina 0. El campo `node` de `room-host-exit` conserva el propietario usado al arrancar el proceso; la autoridad posterior se acredita con `lobby-owner-migrated`, las respuestas de control autenticadas y el Start de Repro2.

La comparación de los 76 bytes de datos de coche de cada superviviente (incluidos selección y colores), Ready y los seis campos de configuración observados pasó antes/después de las salidas y reincorporaciones. El cotejo adicional del tipo 2 completo verifica sus cuarenta bytes en ambas salas: sólo varía el byte de tráfico editado deliberadamente. No aparecieron `headless-blocked`, aborts de roster/configuración, traps de memoria, índices fuera de rango ni `RuntimeError` en los dos HOST finales. Los avisos de `__syscall_mprotect` también están presentes en la referencia sin migración; no se alteró ese subsistema. Estos ensayos no acreditan una carrera Safari N=16, una campaña completa ni una nueva comparación de rendimiento.

Preview IPX: <http://127.0.0.1:8081/nfs3hp.html>. MAIN de preview: <http://127.0.0.1:8016/nfs3hp.html>; para probar MAIN se debe utilizar un `storageTestRoot` de prueba. Paquete final: `build/disc-20261130041558-3728/nfs3-macos-arm64/` dentro del worktree aislado.

- CLIENT: `nfs3-glide3-fullhd-ipx-17b-disc-20261130035510-97095-20261130T040040Z`; WASM `70c2d2c96708d18c16143c4e4142dc2f0b91dd3c7a0b4a074534d770c44ab87b`.
- HOST WASM: `a18bad42fe1d1cad2993949fb5aecd504f0b48be9f2cc2a5a0c389557e191d46`.
- Datos comunes: `4d64bad214ab74505ab130c1a5589d2088ddc755563361ea5cc12e056d01b161`, iguales a r9 operativa; 49 coches opcionales y 38 reemplazos HD conservados.
- `service verify`: 1.105 archivos correctos después de las dos carreras finales. MAIN y CLIENT mantienen los dieciséis hashes de la primera candidata; el HOST final se recompiló y empaquetó en otro destino.

Los informes locales `runtime-audit-final.json`, `full-lobby-options-audit.json`, `final-build-identity.json`, `preservation-after.json`, `originals-after.json`, `final-relay-tests.log` y `component-test-peer-canary.log` identifican las comprobaciones. `final-n2-browser/` y `final-n4-browser/` conservan los snapshots nativos, muestras de controles y capturas; `final-bot3.log` y `final-bot4.log` contienen los cambios de plaza y fases. `implementation.patch` permite revisar las rutas de fuente, tests y documentación; excluye el enlace local `inputs` y todos los artefactos.

Se cotejaron sin cambios los 1.916 archivos iniciales del checkout principal, su HEAD, estado, diff e índice. Operativo y rollback r9 conservan sus manifiestos y los 1.105 hashes de cada paquete. Se cotejaron los 639 archivos descargados y las huellas de la ISO y Modern Patch. MAIN 8001, IPX 8074 y LiveKit mantuvieron sus procesos 52005, 52007 y 52006. No se accedió a guardados reales mediante los clientes IPX temporales. Los cambios permanecen en el worktree aislado, sin staging, commits, push ni promoción.

## Desconexiones inesperadas: validación posterior

El 30 de noviembre se completó el ensayo sobre los mismos binarios finales,
sin modificar código ni recompilar. Cada caso utilizó tres Safari reales y dejó
dos supervivientes; Single Race, Hometown, Tráfico Original y Corvette original
(índice 5). No fueron necesarios bots.

| Salida del creador | Resultado | Tiempo observado hasta roster y autoridad coherentes |
| --- | --- | --- |
| Cierre real de la pestaña | PASS | 15,9 s |
| TCP RST de su WebSocket, con pestaña abierta | PASS | 15,6 s |
| Disconnect mediante menú nativo y confirmación | PASS | 3,5 s |

El RST se midió desde el corte efectivo de un túnel TCP local de prueba; no se
provocó con WebSocket.close ni con Disconnect. El tiempo del menú incluye su
interacción y confirmación. Se mantuvieron los plazos EA.

En los tres casos Drop2 recibió autoridad y plaza 0; Drop3, plaza 1. Se
conservaron los cuarenta bytes de opciones y los 76 bytes de datos de coche de
cada superviviente. El nuevo creador editó tráfico, restauró Original y ejecutó
Ready/Start. Ambos llegaron a GO con ocho vehículos de tráfico y regresaron
por End al menú. Los tres HOST salieron por EA con código 0, sin señal ni los
marcadores de aborto o trap auditados. No se acredita migración en carrera.

`local/lobby-disconnect-20261130/report.md` y `audit.json` conservan el detalle;
`tab/`, `websocket/` y `native/`, los snapshots y capturas, y `tcp-fault.log`, el
corte real. Esa fase tampoco realizó commits ni promoción.
