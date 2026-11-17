# NET-4S2C — Integración HOST33/HOST32 N=3

**Lista para Safari; no validada funcionalmente.** Se integran solo las dos
alternativas HOST N3, todos activos, aprobadas en NET-4S1 P1. No se modifica
su diseño ni se integra en el juego la preparación especial del harness.

## Preview

Build: `nfs3-net4s2c-host-menu-preview-20261117T124655Z`.

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4s2c-host-menu-preview-20261117T124655Z/nfs3hp.html>

Glide3 experimental, **MEMFS temporal**, sin montar IDBFS ni importar datos.
Roles automáticos mediante Create/Join, sin `netRole`; relay experimental
`ws://127.0.0.1:8004/net1`, perfil de tres endpoints. La ruta principal y las
previews anteriores no se sustituyen.

## Cambios respecto al estado inicial

| Archivo modificado | Cambio acotado |
|---|---|
| `CMakeLists.txt` | Opción `NFS_NET4S2_HOST_MENU`, OFF por defecto, dependiente de R; verifica el perfil S2 y define el feature. Rechaza perfil S2 con opción OFF y opción ON con perfil incorrecto. |
| `experiments/net1/guest.cpp` | Selecciona el header/snapshot S2 cuando la opción está activa; conserva la selección R y demás alternativas. No cambia transporte ni handoff. |
| `cmake/Web.cmake` | Aviso propio de esta preview y procedimiento A/B; no cambia almacenamiento ni lógica del launcher. |
| `scripts/stage-glide3-game-preview.py` | Verificación y procedencia del perfil/headers S2 en el manifiesto nuevo. |
| Este documento | Evidencias, alcance, URL y aceptación pendiente. |

Se reutilizan **sin cambios** `experiments/net4s2/admission.h`, `observe.h`,
el generador de perfil, guardas y componentes ya preparados. Perfil verificado:
`build/net4s2-host-menu-profile-v1`. Build de juego nuevo:
`build/web-net4s2c-v1`; componentes enlazados contra **su core actual**:
`build/net4s2c-components-v1`, con `build/net4s2-queue-fixture-v3`.

Las fuentes traducidas integradas capturan contexto en dos CALL exactos, sin
cambiar instrucciones nativas: `44e4f4` dentro de `44e4c0`, y `4c590c` dentro
de `4c5720`. No se releen direcciones de retorno x86 de la pila. La preparación
de la cola de S2A sigue siendo exclusiva del harness; el juego conserva su
inicialización original.

## Predicados y scopes

| Operación | Autenticación específica |
|---|---|
| Summary33 | Caller `44e4c0`, CALL `44e4f4`, EAX40/EDX33. Modo `6fd3b0>1`. Admite los padres legítimos `44e510` y `44e600`; no condiciona la autorización a una acción física de UI. |
| EarlyQuit32 | Caller `4c5720`, CALL `4c590c`, EAX20/EDX32. ESI/action4 capturado **antes** del callee; modo>1 y signed `6fd3a0<=1`. Acción3/5 no autoriza esta alternativa. |

En cada evaluación se exigen simultáneamente:

1. Scope único, app/CPU/FS/hilo bound y frame auténticos; ninguna reentrada,
   scope previo/ajeno ni terminación activa.
2. HOST/local0, N exactamente3, TCP2, sesión3, Client-Server1, cancelación0.
3. Identidad y slots originales0/1/2 únicos, comparados con la procedencia
   **escalar inmutable** de entrada. Se relee estado actual; no se restaura un
   roster anterior ni se retiene una referencia guest o permiso calculado.
4. Peer actual ESI1/2, gate local0; dos punteros distintos/alineados dentro de
   los siete registros108 de `7a22e8`, con mapping108 comprobado antes de+36.
   Ambos status no0/gate0 y exactamente dos registros vivos. Sin crédito de retirada.
5. HOST PC `4a6ab0`, frame/saved phase correspondiente, mailbox del peer
   distinto del ID esperado y gate0. No se exige que su respuesta ya esté recibida.
6. Metadata VM disponible, propietario actual y entrada bound, profundidad
   exactamente1 y al menos un contendiente real. Lo desconocido rechaza.

Cada cesión utiliza solo `barriers::detail::handoff`: retirada gráfica, unlock
y readmisión FIFO existentes, con comprobación de CPU/frame al recuperar.
El permiso no persiste: después de recuperar continúa la lógica nativa y
cualquier nueva evaluación/poll vuelve a validar el estado vivo. Un ACK ya
publicado sigue su consumo original, sin cesión innecesaria.

No se cambian R Finish7, HOST10/11, Runtime8, Continue9/1, CLIENT33/32,
acción5, resultados34/35, política genérica N2, N4/8, retiradas, TCP/relay,
callbacks, ACK, relojes, física, gráficos o semántica VM.

## Compilaciones y pruebas ejecutadas

Evidencia completa, con identidades de binario, comandos, salidas y códigos:
`local/net4s2c-review-v1/`. No se sustituyen resultados fallidos históricos.

| Grupo | Resultado y cobertura real |
|---|---|
| Juego/core CPU-WASM y API tests | Build completo209 pasos PASS; build final tras guardas de configuración PASS. |
| Perfil/opción negativos | PASS: OFF+perfil S2 y ON+perfil R son rechazados por el motivo esperado. No son regresiones. |
| Componentes actuales | **38/38 PASS**: cuatro S2 N3 positivos, dos controles de política anterior, dos S2 N2,24 Loading N2/3/4/8 y seis HOST10/11/Finish7 N3. |
| Guardas S2 |15610 comprobaciones PASS; procedencia, argumentos, acción, rol/N, sesión, slots, pointers/mapping, gates/status, pending y combinaciones owner/depth/contenders. Incluye rechazos de N4/8. |
| Guardas heredadas |34898 comprobaciones PASS, incluidos predicados de las políticas conservadas. |
| CPU, FIFO, pausa, hilos gráficos, configuración, Fog/video, launcher, persistencia y descarga |18 suites PASS sobre los ejecutables actuales o scripts pertinentes; más las dos suites de guardas anteriores:20/20. Persistencia solo con dobles/almacenamiento de prueba. |
| Matriz red/Ready |33/33 controles originales PASS con los11 binarios atómicos E10 identificados, mantenidos intactos; no se presentan como binarios S2. Se conservan trazas de instalación/recepción/publicación/observación de Ready. |
| Correlación Ready |PASS:102 procesos SDK,306 Ready reales e instalaciones completas;72 procesos/Ready pareados, contabilizados aparte. No explica por sí sola toda intermitencia histórica. |
| Loading contra R |24/24 comparaciones con el baseline R: resultados y contadores nativos de calls/exits/callbacks/ACK iguales; cero scopes/handoffs S2 en estas rutas. |
| TCP original |Frames33/32 idénticos entre política anterior, candidata y orden inverso; HOST10/11/Finish7 coinciden con R en padding, hash y orden por conexión. Cuatro observaciones de stream/ocho eventos Tx-Rx por operación33/32; no se cuentan como ocho ACK. |
| Runtime8/Continue |Guardas/componentes de barrera existentes y regresiones pareadas conservados; no se ejecuta el mundo o ciclo completo de pausa en Node. |
| GPU Safari técnico |7/7: contracts, driver, fixture, pattern, video-modes, serialized-state y draw-sampling-contract. Sin abrir juego ni carreras. |
| RGBA completo frente a R |640×480×4, **1228800 bytes idénticos** en el probe sintético. Captura de readPixels ya existentes, sin lecturas GL adicionales; tiempos de esa captura no válidos para rendimiento. |

SHA-256 RGBA compartido:
`84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`.
No representa una imagen de carrera ni paridad Windows.

### Operaciones nuevas, por invocación y peer

| Caso N3 | Calls / retorno / scope-exit HOST | Callback/publicación/consumo por peer1/2 | Handoffs | Drops S2 |
|---|---|---|---:|---:|
| Summary33, respuestas1→2 |1/1/1 |1/1/1 cada peer |17 |0 |
| Summary33, respuestas2→1 |1/1/1 |1/1/1 cada peer |21 |0 |
| EarlyQuit32, respuestas1→2 |1/1/1 |1/1/1 cada peer |21 |0 |
| EarlyQuit32, respuestas2→1 |1/1/1 |1/1/1 cada peer |24 |0 |

Los CLIENTS retornan por sus rutas originales. En32 se verifica además acción4,
reset nativo y Finish7 completo/ACK7 de los tres. Los controles anteriores
reproducen HOST retenido y respuestas originales pendientes; su PASS significa
**control causal del bloqueo**, no transición satisfactoria. N2 completa las
dos operaciones sin scopes/handoffs nuevos de S2. No se concede permiso N4/8.
No se usan cancelación, inactividad o deadline como sustitutos de ACK.

Las cantidades de handoffs no son un benchmark. Los observadores son acotados:
buffer96, primeros48 eventos impresos, contadores/drops; sin trazas por draw.

## Paquete, HTTP e integridad

Se verifican cinco artefactos de juego y manifiesto por HTTP200, tamaño y hash,
con COOP/COEP. El paquete incluye y conserva hashes de:

- `/game/drivers/nglide/glide3x.dll`;
- `/game/drivers/nglide/voodoo2a.dll`;
- `/game/drivers/nglide/thrash.ini`.

MEMFS, roles automáticos, relay8004 y headers/perfil S2 compilados verificados.
El relay existente responde a la comprobación HTTP de solo lectura; no se
registran endpoints ni se envían mensajes EA para esa comprobación. La consulta
opcional de su línea de proceso fue denegada por el SO; la configuración de
tres endpoints procede del source de relay conservado, no de un `ps` supuesto.

No aparecieron fallos de regresión en esta campaña. Se conservan los dos
rechazos de configuración esperados y todos los resultados previos de S2/S2A
y preparación de cola. Un error de sintaxis en una consulta local de resumen
se corrigió sin repetir pruebas ni modificar sus resultados.

Los114 artefactos protegidos, previews adicionales y ocho archivos ajenos se
comprueban por hash. Solo se permiten los cuatro archivos de integración
indicados respecto a la referencia inicial; no se altera ningún otro preexistente.
Sin staging, commit, push o limpieza; rama `port-web`, checkpoint conservado.

## Aceptación manual pendiente

Abrir la misma URL en tres Safari, sin parámetros de rol. HOST usa Create Game;
los dos CLIENTS Join Game, siguiendo el flujo TCP/IP original. No se ha
automatizado el arranque del juego actual ni su `bindLibraryPath`: los probes
técnicos y el paquete verificado no sustituyen esa ejecución real.

**Sesión A nueva:** carrera N3 → HOST Esc → Quit Race/Race Results → comprobar
Results funcional → regresar por la UI original. Verificar roster/opciones/
Ready coherentes y capacidad de una nueva carrera. No imponer un lobby común
si la ruta original lleva legítimamente a un CLIENT a otra pantalla.

**Sesión B nueva:** carrera N3 → HOST Quit to Main Menu → comprobar32 y posterior
Finish7 originales en los tres → pantallas esperadas y creación de nueva sesión.

Descargar **los tres logs completos de cada sesión antes de recargar**, tanto
si funciona como si se bloquea; conservar A/B separados e identificar máquinas
por campos nativos. Comprobar33/32 publicados/consumidos por peer y sus retornos,
no solo framebuffer vivo. Si aparece otra espera, registrar PC/caller/VM/
mailbox/transporte y detener ampliaciones. Acción5 y34/35 siguen fuera de alcance.

`NOT_REPRODUCIBLE` de los escenarios de mundo no es PASS. El harness no acredita
una carrera completa, salida UI, lobby común ni reincorporación tras esa carrera.
La aceptación funcional de A y B queda pendiente del usuario.
