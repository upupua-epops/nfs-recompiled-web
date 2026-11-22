# NET-4G4B — Migración de HOST10 y HOST11 al mecanismo de VM

**PASS para la migración N=3.** Se conserva el alcance existente de las dos admisiones.

## Cambio y predicados

La política NET-4E12N conserva dos scopes independientes. HOST10 es `4c5720 → 4c58cc(20,10)` con acción2 antes del CALL. HOST11 es `4c5720 → 4c594c(20,11)` con acción3 antes del CALL. Ambas conservan HOST local0, N exactamente3 y PC `4a6ab0`. En esa espera ESI identifica al peer actual. La acción5 `4c5991(20,11)` queda fuera de alcance. [Auditoría del PE](net4g4a-host10-host11-native-audit.md)

En `experiments/net4e12n/admission.h` se sustituyó el muestreo de owner/entrada/depth/contenders por `net1::barriers::vm::sample`. La preservación de CPU y siete DWORD del frame, el flag de reentrada y la cesión usan `vm::handoffPreservingFrame`. La API G2 conserva la excepción de terminación y llama a la misma primitiva que retira gráficos antes del unlock y readmite por FIFO. El control vuelve al poll nativo, con relectura completa de las guardas en cada oportunidad posterior.

Se conservaron el contexto app/CPU/FS/frame/hilo, el binding, la precedencia de rechazos y el fallback, TCP2/CS1/sesión3, modo/submodo, cancelación, identidad escalar de entrada, dos conexiones distintas válidas y vivas, gates cero, peer actual y mailbox pendiente. La pareja de tuplas, las guardas guest, los puntos de instrumentación y los observadores se mantienen. Fuera de alcance se delega a la cadena anterior, incluida la ruta N=2 de NET-4E13B.

## Equivalencia observada

Antes del cambio se ejecutaron ocho casos del componente original retenido de G3, cuatro positivos y cuatro bloqueos esperados. La candidata se compiló en directorios nuevos. Se usó la misma fixture `net4s2-queue-fixture-v3`, receptores, red, frames y preparación original de sesión. Las cuatro comparaciones positivas preservaron los bytes, hashes, padding y orden por stream. Cada operación tiene cuatro mensajes EA, observados ocho veces al contar emisor y receptor. En cada HOST se observa una publicación y un consumo por peer, y las tres VM retornan de la barrera.

| Fase | Orden real de respuestas | Cesiones A → B | Publicaciones y consumos HOST | Retornos A/B |
|---|---|---:|---|---|
| HOST10 | m1 → m2 | 17 → 19 | Una vez por m1 y m2 | 3/3 y 3/3 |
| HOST10 | m2 → m1 | 21 → 31 | Una vez por m1 y m2 | 3/3 y 3/3 |
| HOST11 | m1 → m2 | 18 → 17 | Una vez por m1 y m2 | 3/3 y 3/3 |
| HOST11 | m2 → m1 | 27 → 30 | Una vez por m1 y m2 | 3/3 y 3/3 |

Para HOST11 se verificaron las respuestas de seis bytes con tag4 en el wire, el callback original `4a6c40`, la publicación `4a6c84` observada en `4a6c8b` y el clear `4a6b60 → 4a6b67` por peer. Los valores de control tag8 no cuentan como ACK11. El componente N=3 ejecuta la barrera entera con argumentos declarados, por lo que la continuación del coordinador permanece en cero.

Con la política desactivada en las dos variantes, ambos CLIENTS retornan, quedan dos respuestas originales de seis bytes pendientes y el HOST conserva cero cesiones, publicaciones, consumos y retornos. Coinciden los estados finales de sesión, retorno, propietario y profundidad de VM de los comandos que retornan y los contadores nativos de cada operación. En el control HOST11 OFF inverso, un valor `dirty` de CLIENT difiere entre ejecuciones y ya era distinto en Start. Cada ejecución lo conserva hasta el final. Se guardaron ambos valores de entrada y salida en `comparison.json`.

Un componente N=2 aislado reutilizó la preparación original de cola Win32 de S2A y ejecutó `4c5720` con las acciones declaradas. Se probó con cores G3 y G4B y la misma fixture, recompilada con las fuentes actuales. HOST11 retorna en las dos VM y HOST consume el ACK11 original. En HOST10 el CLIENT retorna y HOST conserva la espera `4a6ab0` con la respuesta original en cola. Las dos variantes coinciden en bytes, contadores y retornos, con cero scopes y cesiones de NET-4E12N. El componente no ejecuta los padres del mundo.

## Regresiones y alcance de las pruebas

| Comprobación | Resultado |
|---|---|
| Guardas HOST10/11 N=3 | **PASS**, 8.422 aserciones de la candidata. Cubre tamaños 2…8, tuplas, ambos roles, acción5, conexión, estados de ACK y las 2.048 combinaciones lógicas de guardas. |
| NET-4E13B y guardas heredadas | **PASS**, 2.194 de HOST11 N=2, 15.612 de S2 y 34.898 heredadas. Las proyecciones escalares de modo, pertenencia, owner, profundidad, reentrada, cancelación y terminación ejercitan rechazos sin alterar el guest. |
| Componentes candidatos S2C/G3 | **38/38**. Summary33/EarlyQuit32 y sus controles, HOST10/11 y Finish7 N=3, y 24 Ready/Loading para N=2,3,4,8. Otros cuatro controles HOST10/11 OFF coinciden con la base. |
| Finish7 N=2…8 | **17/17** resultados esperados, con 15 recorridos que retornan y dos controles unilaterales N=4 que aíslan la dependencia por rol. |
| Red/Ready histórica NET-4G3A | **33/33**. Usa los binarios históricos fijados de E10. Fix del runner, 5/5 unitarias. |
| CPU/WASM y auxiliares | **17/17**, incluidos VM/FIFO, pausa, hilos, ABI guest, roles, lobby, configuración, almacenamiento de prueba, launcher, descarga y recursos. Compilación y enlace de `nfs3hp` y componentes en builds aislados. Los diez archivos traducidos del perfil final coinciden byte por byte con G3. |
| Probes técnicos GPU | **7/7** en SafariDriver con fixture HTTP local efímera. Igualdad de los 1.228.800 bytes RGBA de 640×480 frente a G3, SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. |
| Perfil NET-4E12N | **4/4** comprobaciones aplicables de procedencia, guardas, diagnóstico y opt-in. La comparación histórica del árbol NET-4E12N con su snapshot falla en el mismo hash de `docs/net4d5b-loading-vm-admission.md` antes y después del cambio. Se conservaron los dos fallos y su aserción original. El control de integridad de esta tarea usa su propio estado inicial. |
| Carrera, menús y mundo completos | **NOT_REPRODUCIBLE** en el harness. Requieren aceptación manual. Los ACK y el retorno del coordinador no acreditan reinicio del mundo ni Results → lobby. |

Se conservó un fallo de sintaxis de la primera versión del adaptador temporal N=2, previo al lanzamiento del juego. La corrección delimitó el bloque sustituido en el adaptador de pruebas. Los resultados en `N2-v2-*` son de las cuatro ejecuciones posteriores con el coordinador original.

## Archivos y evidencia

- `experiments/net4e12n/admission.h` migra el mecanismo de VM.
- `scripts/prepare-net4e12n-profile.py` incorpora la huella del helper a la verificación del perfil.
- `tests/net4e12n_guards.cpp` cubre además las cardinalidades 5, 6 y 7.
- `tests/test_net4e12n_profile.py` comprueba el mecanismo compartido y permite seleccionar el perfil regenerado.

Evidencia en `local/net4g4b-review-v1/`: componentes A/B, `comparison.json`, logs de build, resultados de red/Ready, CPU y GPU, y comprobación de integridad. Se verificaron 114 artefactos protegidos, ocho archivos ajenos y las huellas de los archivos de partida. Se preservaron `AGENTS.md`, las dos pruebas excluidas, G2/G3/G3A, los informes anteriores, el checkpoint local y los builds estables. Sin preview, pruebas multijugador Safari, staging, commit ni push.
