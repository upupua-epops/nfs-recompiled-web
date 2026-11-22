# NET-4G3 — Política dinámica de Finish7

**PASS para Finish7 y las regresiones de la candidata.** Base publicada `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, con NET-4G2 local. Finish7 usa un único predicado de admisión para Client-Server con más de dos máquinas y dentro de la capacidad nativa de ocho. N=2 sigue por NET-1. La evidencia de esta entrega cubre el componente nativo de teardown. La matriz histórica de red conserva un fallo de observación independiente. La carrera completa y la aceptación de navegador están pendientes. [Mecanismo NET-4G2](net4g2-generic-vm-mechanism.md), [Auditoría NET-4S4](net4s4-n4-native-sync-audit.md)

## Bloqueo reproducido antes del cambio

El binario G2 conservado ejecutó cuatro VMs, Create/Join, las dos barreras de Start y el setup original de input5/6. El fixture llamó a `4c5560`, que llegó a `4c556e → 4a6a10(120,7)`. En las cuatro instancias, la identidad reportó slots `[0,1,2,3,-1,-1,-1,-1]`. Los snapshots pendientes mostraron gates y mailboxes ACK a cero, VM propia a profundidad 1 y dos contendientes en las esperas observadas. La entrada `0x600000` identifica el hilo del harness. No es la entrada de juego `0x4f7fa0`.

| Orden baseline N4 | HOST | CLIENTS |
|---|---|---|
| HOST primero, con callback CLIENT observado antes del teardown | PC `4a6ab0`, tres streams con seis bytes de reply original pendientes. Ningún callback, publicación, consumo ni retorno HOST de Finish7. | Los tres publicaron la petición recibida, enviaron sus respuestas y retornaron. |
| CLIENTS primero | PC `4a6ab0`, sin replies en cola. | Los tres quedaron en `4a6b87`, seis bytes de petición original pendientes en cada VM, sin callback ni reply. |

El selector R de G2 excluía N4. Ni la VM del HOST ni las de CLIENT que esperaban podían dejar progresar sus receptores en el orden correspondiente. Las dos capturas se conservaron como controles de retención. No se contó un timeout del supervisor como éxito.

## Política y límites

* **Scope.** Caller traducido `4c5560`, CALL `4c556e`, EAX120/EDX7 y fase salvada 7. Se autentican CPU, FS, hilo, frame, scope no anidado, binding y ausencia de cancelación o terminación. Los roles tienen sus PCs originales. Se exigen provider TCP2, estado de sesión 3 y topología Client-Server 1. La procedencia escalar del scope se coteja con el count, local, slots e identidad leídos de nuevo en cada poll. Un cambio de identidad no redirige el scope a otra política.
* **HOST.** Local 0 y `ESI` como índice actual. Se comprueba el gate local, la correspondencia de remotos del mapa nativo `7a21f0[m]` con registros distintos, alineados, dentro del arena y mapeados antes de leer `status36`, y el gate y status de cada conexión. El recorrido de los siete registros comprueba que no haya conexiones vivas ajenas al mapa. Una retirada sin completar, un gate no cero, un registro muerto o un miembro retirado quedan fuera de este permiso. El mailbox solo debe estar pendiente para el peer actual, `ACK[ESI]!=7`.
* **CLIENT.** Local remoto válido y PC `4a6b87`. El registro HOST `7a22e8` debe estar mapeado y vivo, y la petición propia en `7a229c` debe seguir pendiente. Para la extensión, todos los gates observables de la sesión deben estar a cero. El único caso de compatibilidad es la guarda CLIENT N3 heredada de R, que no comprobaba esos gates. CLIENT no intenta certificar conexiones directas a los demás CLIENTS.
* **VM.** Se reutilizan `vm::sample` y `vm::handoffPreservingFrame` de G2. Requieren propietario del hilo con la entrada esperada, profundidad 1 y contendientes reales. El hook gráfico y FIFO originales se encargan de la liberación y readmisión. Se preservan CPU y frame. La siguiente evaluación vuelve a leer el guest. Ningún puntero o permiso calculado se conserva como referencia mutable entre cesiones.

La comprobación del arena certifica la correspondencia entre los remotos activos del mapa y las conexiones vivas que puede recorrer el broadcast. No decide el número de ACK necesario para retornar. El código original sigue ejecutando el envío, la publicación tag4, el consumo, el salto por inactividad y cancelación, y el retorno. El predicado fijo de conexiones que reutiliza S2 queda intacto para HOST33/HOST32. Tampoco cambian HOST10/11 ni los demás callsites.

## Resultados del componente

| Tamaño | Resultado |
|---:|---|
| 2 | HOST primero y CLIENT primero. Un ACK en HOST, retornos de ambas VMs y cero scopes nuevos. |
| 3 | Ambos órdenes. Dos ACK en HOST y tres retornos. |
| 4 | HOST primero con replies 1→2→3 y 3→2→1, más CLIENTS primero. Tres ACK en HOST y cuatro retornos en cada caso. |
| 5 | Ambos órdenes, cuatro ACK y cinco retornos. |
| 6 | Ambos órdenes, cinco ACK y seis retornos. |
| 7 | Ambos órdenes, seis ACK y siete retornos. |
| 8 | Ambos órdenes, siete ACK y ocho retornos. |

Los 15 positivos verificaron una publicación y un consumo originales por peer, el retorno nativo de cada VM y la continuación original de `4c5560`. El fixture comprueba pila/registros al salir y que el campo de input termina a cero. En N4, el orden de consumo fue siempre 1→2→3, también cuando se enviaron primero los replies de los últimos peers. En el orden HOST primero, los frames Finish7 por conexión coincidieron byte a byte con los del control N4 bloqueado.

Los dos controles unilaterales N4 se ejecutaron aparte. Con solo CLIENT, los tres CLIENTS ceden y retornan, mientras HOST queda esperando con tres replies en cola. Con solo HOST, el HOST cede y los CLIENTS siguen retenidos con sus peticiones. Ambos controles pasan por reproducir la dependencia del rol desactivado. La cantidad de cesiones depende de los tickets y del orden de la ejecución.

La comparación N2/N3 con el binario G2 cubrió ambos órdenes. Coincidieron los bytes por stream, los ACK y retornos, el roster, el estado de sesión y la propiedad y profundidad de VM de los comandos al salir. La primera comparación estricta detectó un `dirty` distinto en un CLIENT N2. La traza de Start ya contenía ese valor en cada ejecución y Finish7 lo conservó. El comparador final registra y verifica esa procedencia, sin borrar el dato. Los conteos y el orden de eventos por conexiones distintas no se interpretan como un orden TCP global.

## Regresiones y límites

| Grupo | Resultado y alcance |
|---|---|
| CPU/WASM | **PASS**. Build experimental aislado y componentes con el core candidato. Los diez archivos de traducción del perfil coinciden byte a byte con G2. |
| Finish7 | **PASS**. Dos controles basales N4, cuatro casos A de N2/N3 y 17 casos candidatos, incluidos dos unilaterales y 15 positivos. |
| NET-4G2/NET-4S2C | **PASS**, 38/38 componentes. Incluye Ready/Loading N2/3/4/8, Summary33/EarlyQuit32, HOST10/11 y Finish7. Las 24 comparaciones de Loading conservaron sus contadores nativos y cero scopes/cesiones S2 en esas rutas. |
| Guardas | **PASS**. 10.595 comprobaciones Finish7, incluido A/B del predicado HOST N3, caller/rol/argumentos, punteros duplicados o inválidos, estado y gates, arena y contador fuera de rango. Se conservan los controles vivos de CPU, PC, scope anidado, recursión y reentrada. |
| Suites auxiliares | **PASS**, 20/20. VM/FIFO, pausa, hilos Glide3, ABI guest, roles, lobby, almacenamiento de prueba, launcher, recursos y guardas S2 y heredadas. Continue adicional: 430 guardas HOST9, 527 CLIENT1 y 435 HOST1. |
| GPU | **PASS**, siete probes técnicos Safari en fixture HTTP local efímero. Los 1.228.800 bytes RGBA de 640×480 coincidieron con S2C (`84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`). |
| Red/Ready, control histórico | **32/33**. Fallo de observación en `baseline-n8-C`. Las ocho VM retornaron de Start con dos CALL y dos salidas cada una. El snapshot de transporte de m6 devolvió `{busy:true}` y `run-net4d2b-race.cjs:216` intentó usar `streams.find`. Los SHA de JS, WASM y fixture coinciden con el control anterior de S2C. Ese ejecutable E10 no contiene G3 ni ejecuta Finish7. El primer fallo queda en `network/first-failure.json`. Los 21 casos que quedaban pasaron en `network-remaining/`, sin repetir ni sustituir el fallo. |
| Mundo y menús en N4–8 | **NOT_REPRODUCIBLE** con el harness. No acredita Pause/Continue en conducción, Results tras carrera, abandono o reincorporación, ni transporte de cuatro o más navegadores. El relay de capacidad ampliada usado aquí es el componente local de test existente. |

## Archivos y conservación

`experiments/net4e12r/{admission,observe}.h` contienen la política y los testigos por peer. `scripts/prepare-net4e12r-profile.py` registra la huella del mecanismo G2. `scripts/run-net4e12r-loading.cjs` y `scripts/net4e12r-finish-component.inc.cjs` adaptan solo el componente Finish7, incluidos los órdenes y los controles unilaterales. `tests/net4e12r_guards.cpp` y `tests/test_net4e12r_profile.py` comprueban guardas y perfil.

Evidencia en `local/net4g3-review-v1/`: `A4-*`, `legacy/`, `dynamic/`, `candidate/`, `comparison.json`, `binaries.json`, logs de builds y probes, e `integrity.json`. La auditoría verifica 114 artefactos protegidos y que los únicos cambios sobre el estado G2 son los siete archivos indicados y este informe. Incluye por hash los ocho archivos ajenos, `AGENTS.md`, las dos pruebas excluidas y los informes NET-4S4/NET-4G1/NET-4G2. Sin preview de juego, staging, commit ni push. La demostración termina en Finish7.

Para repetir N4 con el binario candidato y una salida local nueva:

```sh
../emsdk/node/24.19.0_64bit/bin/node scripts/run-net4s2-queue.cjs \
  build/net4g3-components-v1/net4s2_loading.js build/net4s2-queue-fixture-v3 \
  local/web-data-glide3-five-fog-v1 local/net4g3-n4-fresh 4 C 1 finish7 request-first
```

`NET4G3_REVERSE_REPLIES=1` cambia el orden de entrada de los CLIENTS después de sus callbacks originales en `request-first`. Los demás controles usan `client-first` o los escenarios `finish7-old`, `finish7-host-only` y `finish7-client-only` con los órdenes correspondientes. La comparación valida el orden efectivamente observado en los frames.
