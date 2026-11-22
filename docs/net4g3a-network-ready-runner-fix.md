# NET-4G3A — Lectura del transporte en la matriz histórica de red y Ready

## Causa y reproducción

El caso 12 de NET-4G3, `baseline-n8-C`, falló en el controlador Node después de Start. Las ocho VM devolvieron `result=1` y registraron dos llamadas y dos salidas de barrera cada una. El HOST contabilizó 14 consumos de ACK. La traza de cada CLIENT contiene dos peticiones y dos respuestas originales de seis bytes, `000404f90100`. En ese caso no se completó la comprobación del estado de los siete streams.

El controlador `scripts/run-net4d2b-race.cjs` pide snapshots por IPC. El hijo invoca `_nfs_net2b_transition_snapshot`, que incluye el resultado de `receiveSnapshot()` como `transition.transport`. En `experiments/net1/guest.cpp`, `receiveSnapshot()` intenta adquirir `transport.mutex` mediante `std::try_to_lock`. Si no lo adquiere, devuelve exactamente `{"busy":true}`. La misma función respalda la exportación `nfs_net1_receive_snapshot`. Las operaciones de sockets también usan ese mutex. El marcador solo describe la disponibilidad de esa lectura diagnóstica. No identifica al dueño ni acredita pérdida de tráfico.

El runner intentó ejecutar `s.transition.transport.streams.find(...)` sobre ese marcador en la máquina 6. Se reprodujo el `TypeError` en la expresión original, línea 216, mediante replay del valor conservado y sin editar el runner. Una ejecución aislada del caso original, con el mismo binario y fixture, pasó con un snapshot completo. La ejecución en vivo, por tanto, no volvió a producir la contención observada. El fallo original sigue en `local/net4g3-review-v1/network/` y el replay en `local/net4g3a-review-v1/original-replay.log`.

El WASM histórico tiene SHA-256 `d1c93a5a36a0b03a4fda6af78f547d14a01f9bc565858c88091612313d0fc0db` y precede a NET-4G3. En la captura fallida no hay evidencia de pérdida de frames, ACK o retornos de Start. Tampoco se ejecutó Finish7.

## Cambio

- `scripts/run-net4d2b-race.cjs` completa la observación de transporte solo para las VM consultadas por las aserciones existentes. Si la lectura está ocupada, pide otra muestra diagnóstica al mismo proceso, con 10 ms de separación en el controlador. Conserva los snapshots nativos, VM, barreras y Start originales. Si hubo relecturas, `transportSnapshotRetries` conserva el marcador inicial y las muestras obtenidas.
- `scripts/net4d2b-transport-snapshot.cjs` acepta exclusivamente el marcador de ocupación definido por la API para reintentar. El máximo es de cinco observaciones por VM, incluida la primera. Una ocupación persistente falla indicando el peer y el límite. Una respuesta malformada, el transporte terminado o un error de IPC fallan sin volver a pedir el snapshot.
- `tests/net4d2b_transport_snapshot.test.cjs` comprueba primera lectura, recuperación con uno o varios marcadores hasta el límite, ocupación persistente, respuestas malformadas y errores explícitos de transporte e IPC.

El bloque de aserciones del runner previo a asignar `pass=true` se comparó byte a byte con el original. Mantiene los controles de Start, callbacks, ACK, frames, tamaños, hashes y colas. Las relecturas no reenvían comandos nativos de Start ni tráfico EA.

## Validación

| Prueba | Resultado |
|---|---|
| `node --test tests/net4d2b_transport_snapshot.test.cjs` y sintaxis del runner | 5/5 pruebas y sintaxis correcta. La persistencia de `busy` falla al quinto intento. |
| `run-net4e10-matrix.py --target`, edición corregida | 1/1. Ocho retornos de Start, dos salidas por VM, 14 consumos de ACK en HOST y siete enlaces verificados. |
| Matriz histórica completa `run-net4e10-matrix.py` | **33/33**. Doce casos baseline D2B, doce de readiness D3 y nueve regresiones emparejadas. Los 33 casos conservan las huellas de JS, WASM y fixture de NET-4G3. |
| Componente Finish7 existente, orden HOST primero | 4/4 para N=2,3,4,8. Se reutilizó el WASM G3 sin recompilar y se verificó su SHA-256. |

La ejecución aislada corregida y las doce ejecuciones D2B de la matriz obtuvieron muestras completas al primer intento. El replay demuestra el defecto original y las pruebas unitarias ejercitan la relectura y el agotamiento del límite. La matriz verifica el comportamiento de los componentes existentes con los binarios históricos identificados. La intermitencia histórica de bootstrap Ready es una incidencia distinta.

### Repetición

```sh
export PATH="$PWD/../emsdk/node/24.19.0_64bit/bin:$PATH"
node --test tests/net4d2b_transport_snapshot.test.cjs
python3 -B scripts/run-net4e10-matrix.py local/net4g3a-fresh-target \
  local/net4e10-review-v1/matrix-builds/mapping.json --target
python3 -B scripts/run-net4e10-matrix.py local/net4g3a-fresh-matrix \
  local/net4e10-review-v1/matrix-builds/mapping.json
```

Usar directorios de salida nuevos en cada ejecución. Los resultados, trazas de Ready, logs por VM y códigos de salida están bajo `local/net4g3a-review-v1/`, incluidos `original-target/`, `fixed-target/`, `fixed-matrix/` y `finish7-n*/`.

## Integridad y alcance

**PASS.** Se verificaron por hash los 114 artefactos protegidos y los ocho archivos ajenos. La comparación con el árbol de trabajo inicial conserva las fuentes y pruebas preexistentes de G2/G3, `AGENTS.md`, las dos pruebas excluidas y los informes previos. El checkpoint local continúa en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`.

El diff contiene el runner, su helper, los tests del helper y este informe. Finish7, la política VM y el runtime permanecen intactos. Se reutilizaron los binarios existentes. Sin cambios en builds, guardados, previews o ruta principal. Sin GPU, Safari, staging, commit ni push.
