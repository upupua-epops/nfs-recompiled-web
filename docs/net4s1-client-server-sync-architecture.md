# NET-4S1 — Arquitectura de sincronización Client-Server

## Resultado y alcance

Auditoría documental del estado local de `port-web`, HEAD
`2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`, incluidos los cambios NET-4
pendientes. No se han ejecutado builds, harness, navegadores ni nuevas partidas.
Las evidencias HARNESS citadas son ejecuciones anteriores conservadas, no pruebas
nuevas de esta auditoría. Solo se crean los cuatro informes NET-4S1.

El inventario contrastado contiene **una rutina común de barrera, 26 callsites
directos en 12 funciones**, y otros mecanismos de sincronización que no pasan
por ella. Véase el [inventario completo](net4s1-native-barrier-inventory.md).
Los fallos actuales son dos carencias concretas de admisión HOST N=3:

* Summary33: respuestas originales de ambos CLIENTS entregadas al HOST; su
  receptor espera la VM retenida en `4a6ab0`. Finish7 ya terminó en los tres.
* EarlyQuit32: la misma dependencia HOST/receptor durante acción4. Los CLIENTS
  ya respondieron32 y esperan la petición7 que HOST todavía no puede emitir.
  Sus admisiones Finish7 **sí** se ejecutan; no es la anterior carencia bilateral7.

Esto no resuelve ni reinterpreta el fallo anterior al Runtime8 de E11/O, ni
acredita todas las transiciones N=3, N=4/8 o después de retiradas. La
[matriz](net4s1-sync-coverage-matrix.md) y el [plan](net4s1-sync-roadmap.md)
separan esas cuestiones.

## Fuentes y método

Se contrastaron fuentes actuales, scopes y overlays, informes NET-2/3/4,
NET-4E1–E12R existentes y [E14](net4e14-headless-multiplayer-feasibility-audit.md).
Las conclusiones históricas se interpretan en su fecha: «pendiente Safari» en R
no invalida la prueba nueva suministrada aquí, ni una aceptación de otra build
valida automáticamente R.

PE local: `local/resource-audit-egqtxajs/patch-files/nfs3.exe`, SHA-256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
Base traducida: `build/modern-glide3-game-generation-1080-v1/nfs3hp.*.cpp`.
Overlay observado: `build/net4e12r-finish-profile-v3/`; sus hooks en `.27.cpp`
llaman a `net4e12r::pendingAdmission` exclusivamente en los dos PCs pendientes.

Comprobaciones de solo lectura realizadas:

* Inventario en todos los `.cpp` de la base y búsqueda independiente de CALL
  `E8 rel32` al destino en las secciones ejecutables del PE: **26/26**, sin
  candidatos adicionales ni diferencias en sus cinco bytes.
* Comparación de **4.550 encodings en 46 funciones completas seleccionadas**
  de sesión, frontend, barrera, callbacks, entrada y transporte: cero diferencias.
* Revalidación de los **5.906 encodings** de los extractos nativos NET-2G y
  lectura directa de los 19 punteros de `55ecbc`: cero diferencias.
* Lectura íntegra y análisis estructurado de los seis logs dentro del ZIP,
  sin descomprimir sobre archivos existentes; SHA-256 conforme a su README.

No se prueba la inexistencia matemática de un destino calculado indirecto:
no hay puntero literal a `4a6a10` en las secciones del PE, pero ese dato no
excluye cualquier construcción dinámica. La exhaustividad afirmada corresponde
a las llamadas directas del ejecutable identificado, no a toda sincronización
posible de terceros, otros ejecutables o wrappers Windows.

## Capas e identidades

| Capa | Contrato real y anclas |
|---|---|
| Frontend original | Create `43f7e0 → 49e5f0`; Join `49e9d0/49ea70 → 49e800`; Start `461270/49abd0`; acciones en `44bac0 → 4c5720`. No es el relay quien decide la acción del juego. |
| EA | Sesión/máquinas, jugadores, opciones, barreras, entrada y resultados. Dispatcher `4a6440`, tabla `55ecbc`; función común `4a6a10`. |
| Proveedor TCP original | Worker `4f68c0`, framing/recv `4f6640`, send `4f7030`. Port nativo predeterminado9803. Prefijo de longitud de dos bytes big-endian. |
| Adaptador | `experiments/net1/guest.cpp`, `stream.h`, `role_selection.h`, `websocket_init.h`: Winsock, colas por socket, select/recv, crédito y control de registro. |
| Relay | `experiments/net1/relay.cjs`; perfil `experiments/net4a/relay.cjs` en8004, máximo3 endpoints. Encapsula bytes, conexiones, crédito, FIN/reset y roles; no interpreta fases EA ni simula el mundo. |
| VM | Una memoria/contexto por instancia. Ejecución guest serializada; receptores, timer, mundo y entrada compiten por la VM. FIFO ordena la admisión después de una liberación; no puede desalojar al propietario. |

No confundir los tres «Ready»: registro del transporte WebSocket, ready de
jugadores en el lobby EA y los dos rendezvous1 de Start. Tampoco confundir
opcode8 del envelope, tag8 de EA y barrera8 dentro de tag4.

`7a2276` es el número original de máquinas, `7a2278` el índice local y
`7a227a[8]` el mapa slot de jugador→máquina. HOST es0. `79f5f0` contiene
registros de jugadores distintos de los siete registros de conexión de108 bytes
en `7a22e8`. HOST usa `7a21f0[m]`; `4a6650` hace la búsqueda inversa para
publicar el ACK de la conexión que realmente respondió. CLIENT usa su registro
HOST en `7a22e8`, sin conexiones directas obligatorias entre CLIENTS.

Client-Server es DWORD `7a22e4=1`; Peer-to-Peer es0. El selector original
`43f320`, tabla `5556e0`, inicializa el Create TCP observado a1. El descriptor
de `49e5f0` anuncia8 máquinas en CS y2 en P2P. Eso no acredita ocho navegadores
ni ocho coches humanos en cualquier modo. Las pruebas N=2 actuales también
incluyen CS: dos jugadores no implican P2P. No se extrapolan los resultados
de CS a la modalidad P2P.

## Grafo original y dependencias

```mermaid
flowchart TD
  A[Create / Join y negociación EA] --> B[Lobby: sesión, jugadores, opciones, Ready]
  B --> C[Start: 1 y 1]
  C --> D[Car source: 15+i]
  D --> E[Redistribución: 23+i]
  E --> F[31; escena13; configuración3/4; entrada5/6]
  F --> G[Mundo e inputs originales]
  G --> H[Coordinación tag8 y cursor; Runtime8]
  H --> I[Pausa nativa]
  I --> J[Continue9; reset nativo; Continue1]
  J --> G
  I --> K[Restart10; reinicialización5/6]
  K --> G
  I --> L[Acción3: Results11]
  I --> M[Acción4: EarlyQuit32]
  G --> N[Finalización natural y salida del mundo]
  L --> N
  M --> N
  N --> O[Teardown Finish7 y limpieza de inputs]
  O -->|rama de resultados| P[Resultados; intercambio34/35 condicional]
  O -->|según acción y cancelación| R[Retorno frontend / cierre original]
  P -->|salida de resultados| Q[Summary33 HOST / respuesta CLIENT]
  Q --> B
```

Es un grafo de rutas, no una secuencia universal. Los guardas nativos de modo,
carga, cancelación y UI pueden omitir/redirigir nodos. Acción5/cancelación,
retirada y cierre tienen rutas laterales; no se insertan automáticamente en
la secuencia feliz. Acción4 puede salir hacia otro menú/cierre sin que Results
o33 sean obligatorios. Restart no es una nueva sesión ni repite necesariamente
el catálogo de coches. No se ha demostrado ejecución34/35 en estos logs.

Para cada llamada a `4a6a10(timeout,id)`, el subgrafo común es:

```text
HOST posee VM → send tag4(id) a peers originales elegibles
  → espera ACK[m]==id en 4a6ab0
CLIENT transporte recibe → receptor obtiene VM → 4a6440 → 4a6c40
  → publica request=id en 4a6cc7
CLIENT espera 4a6b87 → consume request → respuesta original 4a6c33 → retorna
HOST transporte recibe → receptor obtiene VM → 4a6c40/4a6650
  → publica ACK[m] en 4a6c84 → HOST consume en 4a6b60 → siguiente peer/retorno
```

El HOST envía a varios peers, pero espera sus celdas en orden nativo. Un ACK2
puede publicarse antes que ACK1; no debe consumirse como si perteneciese a1.
El CLIENT puede retornar y entrar en la barrera siguiente antes de que HOST
consuma su respuesta. No hay una confirmación adicional de consumo HOST al
CLIENT. Esa asimetría explica los PCs distintos sin exigir divergencia EA.

Pasar por `4a6c38` no es un Boolean de éxito: también existen salidas
por cancelación, inactividad, sesión ausente y deadline. CLIENT tiene además
epílogos excepcionales con RET en `4a6bd4` y `4a6bf6`. El plazo es
`clock79c1a4 + (timeout<<7)`; no se mide usando la hora de publicación del log.
`4e7630(0)` bombea callbacks programados, pero no libera la VM.

## VM, admisión y locks

La cadena experimental R delega en N → C/13B → E8 → E6 → E4 → E2B →
D5B → D4B → D3 → política estable NET-1, según los scopes activos.
Los observadores P/J no conceden permisos nuevos. Los scopes son C++ explícitos,
en torno al CALL original; la traducción reserva el slot de retorno x86 pero
no garantiza que contenga una dirección de retorno válida.

El contrato compartido exige app/CPU/FS/frame/hilo correctos, procedencia y
argumentos auditados, rol/PC, sesión/pertenencia, conexiones y orden válidos,
espera realmente pendiente, VM propia, profundidad1 y contendientes reales.
`guest.cpp:61–75` reutiliza `unlockContext/lockContext`; `winapp.cpp:361`
retira gráficos antes del unlock. `mutex.cpp` preserva recursividad/tickets FIFO.
Se comprueban CPU/frame al volver sin borrar una terminación legítima. Una
sesión o conjunto activo no se congela artificialmente a través del handoff.

No hace falta ceder cuando el mensaje ya está publicado: la instrucción nativa
consume/retorna. `waiting=0` debe seguir rechazándose. «pending» significa
mailbox distinto del identificador, **no** que un predicado pueda exigir que el
ACK ya esté publicado para permitir al receptor publicarlo.

Otro ciclo posible es distinto de las barreras:

```text
coordinador: input CS [7d36d8] → send → TCP CS [564480]
receptor:   TCP CS [564480] → callback input6 → input CS [7d36d8]
```

Los callsites `4c564a/4c566d/4c5679`, `4c624b/4c6267`, `4f6665` y `4f709a`
demuestran el orden estático opuesto. E11/O no capturaron el ciclo vivo; siguen
siendo **HIPÓTESIS**, no una causa resuelta por admisión. P añade propietarios y
etapas pasivos. En los dos fallos nuevos hay espera fresca de barrera y receptor
en readmisión VM; P muestra `csOutstanding=0`, releases observados completos
para los dos objetos vigilados. No aparece ese ciclo CS como primer bloqueo;
tampoco se declara inexistente todo lock no instrumentado.

## Retirada, desconexión y nueva sesión

Los bucles HOST excluyen un peer si `P[m]+36==0` o `gate[m]!=0`.
`49ecf0` marca gate2 y distribuye tag14; `49ec70 → 49ecb0` procesa limpieza y
marca gate1. El count original puede seguir siendo3: no es el recuento activo.
Un socket cerrado, un navegador en menú o status0 aislado no prueban limpieza.
La retirada nativa también puede originarse en pérdida inesperada; los campos
no prueban por sí solos intención humana.

Las alternativas actuales de Runtime8/HOST9/HOST1 solo compensan **una**
retirada N=3, con otro peer actual válido, gate0/status no0, dos punteros
distintos/mapeados y arenaLive1, retirado gate1/status0, sesión/pertenencia
estables y las guardas restantes. Son simétricas respecto al índice, pero la
prueba visual inversa y las retiradas sucesivas no se heredan por esa simetría.
Finish7 R y HOST10/11 N siguen exigiendo todos activos.

`4a65e0` ejecuta cierre nativo completo; `4a6390` reinicia sesión/count/gates.
El lobby puede reconstruir y renumerar conexiones al rejoin (`4a66c0`); una
retirada durante carrera no equivale a ese proceso. Si todos los remotos son
excluidos, la barrera no tiene ACK remoto que esperar, pero eso no demuestra
la UX final de una carrera que queda con un solo jugador. No se fuerza N=1.

## Límites de cobertura y decisión

El soporte práctico son varias islas de cobertura: sesiones/lobby, readiness,
componentes Loading, protocolo pareado, componentes HOST10/11 y Finish7 N3,
y carreras Safari concretas. No existe un harness que ejecute todo el grafo
desde entrada hasta mundo y todas sus salidas. E14/E15 documentan el bloqueo
de inicialización gráfica `_THRASH_setstate@8`, no una ausencia de ACK.

La prioridad es cerrar **HOST33 y HOST32 N=3 por separado**, con guardas y
pruebas comunes donde proceda, sin modificar Finish7 ni conceder admisión a
todas las barreras. Después se debe validar el ciclo completo de menús,
pertenencia y nueva sesión. No hay fundamento para ampliar a N=4/8, recortar
calidad, modificar relojes o cambiar EA para ocultar los huecos.
