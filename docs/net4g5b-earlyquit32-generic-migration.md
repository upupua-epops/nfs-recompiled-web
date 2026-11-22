# NET-4G5B — Migración de EarlyQuit32 N=3 al mecanismo genérico VM

**PASS para la migración.** Ambos órdenes de EarlyQuit32 N=3 completaron con equivalencia A/B. El fallo de la matriz histórica ocurrió en Start de un binario E10 anterior a la migración.

## Cambio

En [`experiments/net4s2/admission.h`](../experiments/net4s2/admission.h), EarlyQuit32 pasa a llamar a `barriers::vm::sample` y `barriers::vm::handoffPreservingFrame`, las mismas funciones que ya utilizaba Summary33. Se elimina la copia local de la muestra de metadata y de la preservación de CPU/frame. Las funciones G2 permanecen intactas. La muestra, el orden de evaluación, la retirada gráfica previa, la readmisión FIFO, las aserciones de recuperación y los puntos de contabilidad se conservan.

El scope sigue autenticando **caller `4c5720`, CALL `4c590c → (20,32)`, acción 4 capturada al entrar, HOST local0, N=3**. El poll `4a6ab0` comprueba frame y fase32, sesión3 TCP2 Client-Server1, modo/submodo de acción4 y cancelación cero. La identidad se contrasta con la procedencia escalar del scope. Los dos remotos deben tener slots únicos, punteros válidos y distintos dentro del arena, status activo, gates cero y un arena de dos registros vivos. El peer actual debe estar pendiente. Solo se cede con propietario y entrada válidos, profundidad1 y contendientes reales. Cada nuevo poll valida los datos nativos actuales. Se preservan el rechazo a scopes anidados o ajenos, reentrada y terminación, y la delegación N=2.

## Equivalencia A/B

La línea base G4C se ejecutó antes de editar. Se usó el fixture de cola original `build/net4s2-queue-fixture-v3` en ambos builds. SHA-256 del WASM de componente A: `913b35d6b8a58b098450bd44fc016540f89539241c64161aa967d841b5f1580a`. Candidata B: `26482e1486a679be1d313bb4006d1e2afbe5086fa3b95c342070613dfa30b67e`. El perfil separado B verificó los mismos hashes del C++ traducido que G4C.

| Orden real de respuesta | ACK32 por remoto A/B | ACK7 por remoto A/B | VM con retorno A/B | Cesiones HOST32 A/B |
|---|---|---|---:|---:|
| m1 → m2 | 1 publicación y 1 consumo | 1 publicación y 1 consumo | 3/3 | 19/22 |
| m2 → m1 | 1 publicación y 1 consumo | 1 publicación y 1 consumo | 3/3 | 24/24 |

Por enlace se correlacionaron accept, máquina y stream. Los cuatro frames de cada enlace coincidieron byte a byte y en orden: petición y respuesta32 `0004041e2000`, luego petición y respuesta7 `000404000700`. El padding corresponde al fixture usado. Cada ACK32 pasó por el callback original `4a6c40`, publicación observada en `4a6c8b` y consumo en `4a6b60→4a6b67`. En los dos órdenes el HOST consumió primero el ACK de m1. Los tres participantes devolvieron acción4 y el harness invocó después el teardown nativo Finish7. Los positivos completaron sin ramas de inactividad, cancelación ni timeout.

Coincidieron los resultados, la sesión, roster, configuración y contadores nativos finales. Cada VM regresó con ownership en su hilo de comando y profundidad1. Un conjunto de flags `dirty` difería entre A y B ya en Start y conservó su valor de entrada en cada ejecución. Las cesiones y los conteos de polls rechazados variaron con la contención. Las comprobaciones de guardas y la secuencia observable de admisión se conservaron, incluido el consumo nativo directo si el ACK ya estaba publicado.

Los dos OFF confirman el control causal: el HOST conserva la espera32 con dos respuestas originales en cola y sin publicación, consumo o retorno HOST32. Ambos CLIENTS retornan de32 y quedan a la espera de7. Los controles N=2 y Summary33 se compararon también con las trazas conservadas de G4C.

## Controles y regresiones

- **38/38 componentes** de la matriz S2C, incluidos EarlyQuit32 N=2/3, Summary33, sus controles OFF, 24 casos de Loading y HOST10/11/Finish7 N=3.
- **17/17 casos de Finish7** en la matriz N=2…8, incluidos los controles de cesión unilateral y la variante de orden invertido N=4.
- **26/26 casos de HOST10/11** en N=2…8. N=2 conserva la espera original de HOST10 y el retorno de HOST11. N=3…8 completó ambas operaciones en ambos órdenes.
- **20/20 suites CPU/WASM y auxiliares**, incluidos 15.612 controles S2, 34.898 comprobaciones heredadas, ABI de componente, FIFO, hilos, configuración, persistencia y launcher. El build WASM del juego y los componentes nuevos completaron.
- Los controles de componente ejercitan CPU ajena, PC incorrecto, scope anidado, profundidad recursiva y reentrada. Los controles escalares y la comparación del código cubren caller, acción, argumentos, rol, fase, proveedor, topología, modo, cancelación, roster, slots, punteros, status, gates, pending, owner/depth y contendientes. La comprobación de recuperación permite el flag de terminación legítimo y detecta un registro alterado. La prueba de compilación del selector actual para cada N de 2 a 8 confirmó que solo N=3 selecciona EarlyQuit32 S2.
- **7/7 probes GPU técnicos**. Comparación íntegra de 1.228.800 bytes RGBA, 640×480, con G4C. SHA-256 común `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`.
- **Red/Ready histórica G5B: 32/33.** La matriz original se detuvo al caso 10 tras 9 éxitos. Se ejecutaron una sola vez los 23 restantes, con sus mismos escenarios, aserciones y binarios, en otro directorio. El fallo conservado fue `baseline-n8-A`, E10 WASM `d1c93a5a36a0b03a4fda6af78f547d14a01f9bc565858c88091612313d0fc0db`. Mientras el HOST esperaba fase1, el runner exigió 104 bytes en la cola de un stream y observó 6. La captura registra el frame original de tag3 de 98 bytes y el reply6 en el wire, con 294 bytes ya consumidos por ese stream. Falta la correlación del consumo por frame para explicar la discrepancia exacta. Ese binario y escenario preceden a G5B y no ejecutan EarlyQuit32. NET-3A pasó en esta campaña completa. La campaña G4C queda en **32/33**, con su fallo NET-3A y PASS dirigido separado.

Resultados, trazas, identidades de binario, comandos, comparación e integridad en `local/net4g5b-review-v1/`. El intento inicial de baseline recibió `listen EPERM` del sandbox antes de entrar al harness. Se conserva ese log y se ejecutó la línea base con loopback autorizado antes de editar.

Para repetir una agenda del componente, escoger un directorio de salida nuevo:

```sh
../emsdk/node/24.19.0_64bit/bin/node scripts/run-net4s2-queue.cjs \
  build/net4g5b-components-v1/net4s2_loading.js \
  build/net4s2-queue-fixture-v3 local/web-data-glide3-five-fog-v1 \
  local/net4g5b-fresh-quit 3 C 1 earlyquit32 client-first
```

El binario A es `build/net4g4c-net4s2-components-v1/net4s2_loading.js`. `request-first` usa m1→m2 y `client-first` usa m2→m1. Ambas agendas esperan la petición original antes de ejecutar la respuesta de un CLIENT. `earlyquit32-old` selecciona el control OFF.

## Alcance

El componente ejecuta el coordinador original en su hilo bound de entrada `600000` y llama explícitamente a Finish7 después de comprobar el retorno acción4. El padre de salida del mundo, los destinos de UI, el cierre completo y la creación de otra sesión quedan fuera de esta prueba. Los probes GPU abrieron solo la página técnica, sin ejecutar el juego. El cambio de código se circunscribe a `experiments/net4s2/admission.h`. Este informe es el único otro archivo agregado al árbol de trabajo visible. Build y evidencia permanecen en directorios ignorados nuevos. Sin preview, staging, commit ni push.

La comparación de integridad comprobó los 1.159 archivos preexistentes rastreados o no ignorados y detectó solo el cambio de código indicado. Los 114 artefactos protegidos y los ocho archivos ajenos coincidieron con sus huellas. `git diff --check` pasó. HEAD y la referencia local `origin/port-web` permanecen en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`.
