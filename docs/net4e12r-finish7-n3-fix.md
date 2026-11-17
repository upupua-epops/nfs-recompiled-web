# NET-4E12R — Admisión bilateral Finish7 N=3

## Resultado y límite de aceptación

Implementada únicamente la alternativa experimental aprobada en
[NET-4E12Q](net4e12q-finish7-n3-native-audit.md):
`0x4c556e → sub_4a6a10(120,7)`, Client-Server N=3, HOST y CLIENTS válidos.
N=2 sigue delegando en la política anterior; N=4/8 no obtienen admisiones
Finish7 nuevas. No hay compensación por retiradas.

La reproducción controlada, las guardas, compilación y regresiones aplicables
pasan. **Race Results completo en Safari sigue pendiente.** No se automatizó
ninguna partida, carrera o menú. Safari se utilizó solo para probes técnicos GPU.

Preview final, almacenamiento MEMFS temporal, roles automáticos, relay8004:

<http://127.0.0.1:8001/glide3-game-preview/nfs3-net4e12r-finish7-preview-20261117T014712Z/nfs3hp.html>

No usar `netRole`. No monta IndexedDB ni accede a los guardados reales.
La DLL y sus recursos se verifican por bytes y manifiesto; no se ejecutó un
arranque del juego en Safari durante esta tarea. El enlace nativo en ejecución
se comprobará en la prueba manual, sin confundir empaquetado con ejecución.

## Diff funcional y correspondencia con Q

La política está en `experiments/net4e12r/admission.h` y se selecciona con
`NFS_NET4E12R_FINISH7`, OFF por defecto, dependiente del baseline P.

| Condición de Q | Implementación |
|---|---|
| Callsite/clase/argumentos exactos | `arguments()` línea6 y `Scope` línea28; Finish, `4c556e`, EAX120/EDX7, count3. El wrapper rodea el CALL traducido original; no consulta direcciones de retorno x86. |
| Contexto no anidado | Captura el scope heredado **antes** de construir el propio y exige que sea nulo; excluye scopes R anidados y scopes activos de las políticas anteriores, incluido HOST11. Misma app/CPU/FS/frame/hilo principal vinculado, sin reentrada/terminación. |
| Sesión y pertenencia | `guards()` líneas36–54: proveedor2, fase de sesión3, Client-Server1, cancel0; identidad al entrar y `net4d3::members(actual,inicial,rol)` en cada evaluación. No modifica slots ni participantes. |
| HOST | HOST/local0/PC`4a6ab0`; ESI1 o2. Dos punteros distintos dentro del arena original de siete registros de108 bytes, alineados/mapeados, status36 no0; exactamente dos registros vivos, gates0/1/2 cero. |
| CLIENT | CLIENT/local1 o2/PC`4a6b87`; estructura HOST `7a22e8` mapeada para108 bytes, hostLive`7a230c` no0 y pertenencia estable. No exige una conexión directa entre CLIENTS. |
| Orden y pendiente | Frame mapeado, `[EBP-4]==7`; HOST exige gate del peer0 y ACK del peer distinto7; CLIENT exige request`7a229c` distinto7. No exige recibir un ACK inexistente ni observar bytes TCP para ceder. |
| Propiedad/recursividad/contención | Metadata VM disponible, propietario = hilo actual y entrada principal vinculada; profundidad exactamente1 y waiting real mayor que0. |
| Cesión y recuperación | `pendingAdmission()` usa el mismo `net1::barriers::detail::handoff`: retirada gráfica, liberación y readmisión FIFO originales. Compara CPU arquitectónica y siete palabras del frame al volver, sin borrar una terminación legítima. |

No basta con cambiar un `count==2`. La política estable permanece intacta:
una invocación no seleccionada delega exactamente en la cadena N/P anterior.
Una invocación Finish7 N3 seleccionada pero inválida falla cerrada.
No se usa el ESI de entrada como acción3: no conserva ese significado en el
teardown. Tampoco se copian las condiciones de target/cursor de Runtime8 ni
la lógica de retirada de HOST9/HOST1.

No cambia ningún archivo de admisión/predicado anterior, el mecanismo de VM,
la retirada gráfica, FIFO, TCP, relay, callbacks, ACK, relojes, física o renderer.
La traducción nueva se revierte a P byte por byte quitando exclusivamente el
wrapper y los hooks R, verificado automáticamente.

## Diagnósticos

`experiments/net4e12r/observe.h` conserva los diagnósticos P y añade
`net2i-barriers.net4e12r`, schema1, con calls/scopeExits/nativeReturns/handoffs,
rechazos y callbacks/publicaciones/consumos por participante. En CLIENT los
campos published/consumed representan la **petición**; responses observa su
respuesta original. En HOST representan ACK por conexión nativa.

Los hooks observan callback`4a6c40`, publicación HOST`4a6c8b`, publicación
CLIENT`4a6ccd`, consumo HOST`4a6b60→4a6b67`, consumo CLIENT`4a6c12→4a6c19`,
respuesta`4a6c33` y epílogo`4a6c38`. Una salida de scope no se convierte en
éxito: también hay que examinar cancelación/timeout, ACK y continuación.

Se retienen como máximo96 eventos R, se imprimen los primeros48 y como máximo
dos parejas release/readmission por peer y llamada. Las decisiones repetidas
se resumen en contadores; no hay trazas por frame/draw. Publicación try-lock y
drops explícitos mediante la infraestructura observadora existente.

La observación por scope no inventa el pasado: si una petición CLIENT se
procesó antes de entrar en Finish7 (caso HOST primero), sus contadores R de
callback/publicación pueden ser0. Los testigos originales independientes y
los snapshots anteriores acreditan ese evento. Los handoffs R están en su
objeto propio; no se presentan como cesiones heredadas N=2.

## Reproducción nativa y comparación A/B

Se reutiliza el frontend original, Create/Join/Ready/Start, receptores y
transporte de los componentes existentes. Después se ejecutan las funciones
originales de inicialización de entrada5/6 para crear el recurso crítico que
el teardown elimina. Se ejecuta **todo `sub_4c5560`**, incluido el CALL real,
la limpieza con `sub_4eb360` y el epílogo.

No se ejecutan el mundo, los menús, la coordinación de acción3 ni toda la
cadena padre de limpieza. No se fabrica un estado de Race Results. Los
argumentos de entrada del componente y las órdenes del controlador son un
fixture explícito, no mensajes EA ni estados nativos inventados.

| Caso con tres VM | Resultado controlado |
|---|---|
| Política anterior, CLIENTS antes de HOST | Los dos reciben seis bytes de petición7, pero no ejecutan callback ni responden; HOST espera. Reproduce el bloqueo observado. |
| Solo HOST admitido | CLIENTS siguen sin procesar petición7; no se presenta como éxito. |
| Solo CLIENTS admitidos | Ambos generan su respuesta original y retornan; HOST tiene seis bytes por conexión sin consumir y queda esperando ACK7. Demuestra por separado el segundo tramo. |
| Ambos roles; CLIENT1 primero | Los tres retornan. Callback/request/respuesta una vez por CLIENT; callback/ACK publicado/consumido una vez por peer en HOST. |
| Ambos roles; CLIENT2 primero | Mismo resultado y misma secuencia de bytes por conexión. |
| Ambos roles; HOST primero | Callback CLIENT puede ejecutarse antes de la llamada; respuesta original y consumo HOST una vez por peer; retornan los tres. |

El argumento del runner `simultaneous` designa aquí el orden **CLIENT2 antes
que CLIENT1**, ambos antes de HOST; no acredita una simultaneidad exacta.
El orden de callbacks entre conexiones puede variar; el HOST itera sus peers
en el orden original. No se modifica la FIFO para imponer un orden global.

Los controles old/HOST-only/CLIENT-only se habilitan exclusivamente en código
`NFS_NET4E12R_HARNESS`, fuera de producción, sin escribir memoria guest. Los
procesos propios bloqueados se detienen después de conservar snapshots;
no se les atribuye un retorno nativo o una recuperación artificial.

La comparación A/B comprueba bytes, SHA256, padding original y orden **por
conexión**. La política antigua transmite las mismas peticiones originales.
Las respuestas observadas con CLIENT-only son idénticas a las de la política
bilateral; la antigua no las producía, por lo que no se afirma igualdad de un
flujo completo inexistente. Hay4 mensajes EA en el recorrido completo:
2 peticiones y2 respuestas, de6 bytes cada uno;8 observaciones wire contando
emisión y recepción. No confundir observaciones con mensajes duplicados.

Los hitos originales `post-finish7` muestran inputEnabled1 en`4c5573` y0 en
`4c559d`, después de la eliminación original. Se comprueban ESP/EBP/EDX al
retornar del caller y CPU/frame durante las cesiones. No se adelanta limpieza
ni se modifica el valor nativo de retorno para hacer pasar el componente.

## Validaciones y evidencias

Evidencia completa, incluidos fallos, en `local/net4e12r-review-v1/`.
Perfil final: `build/net4e12r-finish-profile-v3`.
Build: `build/web-net4e12r-v1`; componentes finales enlazados con su core.

| Comprobación | Cobertura y resultado |
|---|---|
| Compilación/enlace juego y componentes | PASS; avisos SDK pthread/memory-growth y paquete458MB conservados. |
| Guardas R |2665 comprobaciones positivas/negativas PASS: tuple/caller/N, roles/PC, punteros, mapas, unicidad, estado, gates, arena, peer actual, pending y conjunción de las11 guardas. |
| Controles reales dentro del componente | CPU distinta, PC de otro rol, scope inválido, recursión2 y reentrada rechazan sin handoff; VM permanece propia. Se compara CPU/frame tras handoffs reales. |
| Guardas heredadas enlazadas |34898 PASS, sin cambios en los predicados anteriores. |
| Fuentes/procedencia |5 tests PASS: reversibilidad nativa, política anterior intacta, scope exacto, opt-in/export y caller original verificado contra PE. |
| Finish7 N3 |6 resultados esperados:3 bloqueos controlados y3 recorridos bilaterales completos, sin timeout/inactividad/cancelación. |
| Finish7 N2 |2 recorridos originales PASS, ambos órdenes; R calls/handoffs0. No es una nueva aceptación visual Safari. |
| Componentes N2/3/4/8 |24/24 PASS: source/redistribute/done/scene/config/input. Contadores, ACK, resultados y enlaces coinciden con P; R calls/handoffs0. N4/8 no se presentan como Finish7 ejecutado/completado. |
| HOST11/HOST10 N3 |4/4 PASS; ambos órdenes de respuesta; bytes y orden por conexión iguales a P. Ninguna ampliación de esos predicados. |
| CPU/WASM y contratos adicionales |18 grupos PASS: VM/FIFO, pausa, hilos Glide3, guest/red, roles, lobby, configuración, almacenamiento, Fog, vídeo; fuentes/recursos/runner, Ready atómico, descarga y launchers temporal/persistente/defaults. |
| GPU técnica Safari |7 probes exit0: contracts/driver/fixture/pattern/video-modes/serialized-state/draw-sampling-contract. Los226 testigos RGBA emitidos por fixture/pattern coinciden exactamente con P. Cuatro comparaciones completas de1228800 bytes, full/sampled dentro del probe, son iguales. No son imágenes de carrera ni paridad Windows. |
| NET-4E15 |Transporte N3 PASS en su runner soportado. `early_race_results` y `client_leaves_race` siguen NOT_REPRODUCIBLE, exit3. |
| Paquete/HTTP/integridad |Cinco artefactos y manifiesto por hashes/HTTP200; tres recursos nativos, incluida `drivers/nglide/voodoo2a.dll`; identidad `modern_glide3_thrash.dll`, MEMFS, roles y relay8004 verificados. |

Las36 pruebas de componentes se describen por resultado esperado: un bloqueo
controlado es éxito de reproducción, **no** éxito de Race Results. El test de
conjunción cubre owner/depth/contenders/cancelación; los operandos de conexión
inválidos se prueban con datos de predicado, no corrompiendo una sesión EA real.
La cancelación conserva la semántica existente y el flag de terminación no se
restaura artificialmente. No se afirma haber ejecutado una carrera headless.

### Incidencias conservadas

- Una invocación de compilación olvidó seleccionar el cache local de SDL y
  falló al intentar acceder al cache externo del SDK. Se corrigió el entorno
  de compilación, sin cambiar juego ni criterios de pruebas.
- Dos aserciones del análisis auxiliar estaban mal planteadas: cuatro grupos
  wire endpoint/stream se habían contado como seis; y unos printf filtrados
  por el runner se buscaban en vez de consultar los hitos nativos retenidos.
  Se corrigió el análisis de los mismos resultados, sin repetir componentes
  para ocultar fallos.
- El primer recorrido GPU completó contracts/driver; una consulta HTTP
  WebDriver sobre Start del siguiente probe agotó45s **antes de pulsar Start**.
  Se conservó como INFRASTRUCTURE_ERROR, con su sesión y resultados. Un control
  fixture de P y los probes pendientes pasaron en sesiones técnicas separadas.
  La causa de ese timeout WebDriver no está demostrada ni se declara resuelta.
  El conjunto final utiliza sesiones independientes; no hubo aserción GPU
  fallida ni se cambió renderizado para obtener el resultado.
- La revisión final añadió una exclusión explícita del scope heredado anterior,
  además de los contextos específicos. Se recompiló el perfil final y se
  verificó el conjunto correspondiente. El empaquetado de desarrollo anterior
  se conserva; la URL entregada arriba corresponde solo a la versión final.

Las incidencias históricas Ready no se declaran resueltas. No se añadió ningún
retry, sleep, ACK, callback ni sincronización al juego o al transporte.
Los sondeos del controlador son observación de tests, no relojes de simulación.

## Archivos

Nuevos:

- `experiments/net4e12r/{admission.h,observe.h,CMakeLists.txt}`: política,
  observación acotada y componentes existentes.
- `scripts/prepare-net4e12r-profile.py`: wrapper exacto y perfil con hashes.
- `scripts/prepare-net4e12r-components.py`: caller nativo completo y comandos de
  prueba, sin sustitución del mundo ni de callbacks.
- `scripts/run-net4e12r-loading.cjs` y `scripts/net4e12r-finish-component.inc.cjs`:
  reutilizan el runner original y sus fixtures; controles de orden y por rol.
- `tests/net4e12r_{loading,guards,baseline_guards}.cpp`,
  `tests/test_net4e12r_profile.py`: guardas, compatibilidad y procedencia.
- Este informe.

Únicos archivos preexistentes editados:

- `CMakeLists.txt`: opción OFF, requisito P, verificación del perfil y define.
- `experiments/net1/guest.cpp`: selección del export diagnóstico combinado R.
- `cmake/Web.cmake`: instrucciones de la preview aislada.
- `scripts/stage-glide3-game-preview.py`: procedencia y hashes R en manifiesto.

Las fuentes de producción de las admisiones anteriores, VM/FIFO, CPU, gráficos,
renderers Glide2/3, física, temporización y persistencia quedan intactas.
Se conservan los114 artefactos protegidos, ocho archivos ajenos, todas las
previews previas y el resto de archivos preexistentes; verificación por hashes.
Sin staging Git, commit, push ni limpieza.

## Prueba manual pendiente

1. Abrir la URL final en tres Safari, sesión nueva; HOST Create Game y dos CLIENTS
   Join Game, sin parámetros de rol.
2. Entrar los tres en carrera. HOST pulsa Esc y selecciona Quit Race → Race Results.
3. Comprobar si aparece Race Results y responde en las tres instancias.
4. Descargar los **tres logs completos antes de recargar**, tanto si funciona
   como si se bloquea.

Se buscarán HOST11 retornado; petición7 a ambos CLIENTS; respuestas7 originales;
publicación/consumo ACK7 una vez por peer; retorno7 y continuación de cada
máquina. Si aparece una espera posterior, se documentará sin ampliar admisiones.
Superar Finish7 no valida automáticamente resultados34/35 ni Summary33.
