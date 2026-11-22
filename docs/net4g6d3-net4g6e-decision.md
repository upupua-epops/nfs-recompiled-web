# NET-4G6D3 — Decisión para NET-4G6E

**INCONCLUSIVE.** Mantener la adquisición anticipada en investigación y dejar NET-4G6E sin autorización técnica. El transporte produjo el parcial real y el worker perdió acceso a S durante la región modelada. Hace falta enlazar esos hechos con el mismo proveedor durante una orden nativa de Pause. El cruce de órdenes también queda sin ejecución de mundo. [Envío parcial](net4g6d3-partial-send-experiment.md) · [Coincidencia de órdenes](net4g6d3-local-remote-race-experiment.md) · [Grafo](net4g6d3-lock-safety-assessment.md)

## Evidencia que decide el diseño

1. Obtener primero una sesión con mundo y entrada originales. El bootstrap worker conserva productor 4 y consumidor 0. El bootstrap del frontend completo se detiene en el binding THRASH `[9ef96c]`. La capacidad mínima es cargar el driver por su ruta original, inicializar jugadores y timer, y observar el consumidor por encima del límite del PE mediante entradas genuinas. Una captura de juego autorizada por separado puede aportar la misma evidencia.
2. En la base, fijar una agenda de transporte que retenga y después entregue **crédito ya producido** por un consumo original. Correlacionar `send` corto, pendiente/cursor y provider/stream/generación de S. Observar su coincidencia con `4c566d`, el vaciado por otro hilo en `4f67d3/67e9/6836`, y el nuevo envío por conexión antes de que termine el presupuesto nativo. Este antecedente demostraría que adquirir S antes de I impediría un progreso que la base permite. Si se intenta excluir el caso por invariante, la invariante debe abarcar cada conexión elegible y las rutas tras Restart y Results.
3. Si la candidata sigue siendo viable, capturar órdenes locales y remotas originales bajo las agendas B1–B6. Comparar objetivo y pendiente con su procedencia, ordinal y bytes por conexión, dispatch, consumo y retorno al mundo. Correlacionar ACK8 por invocación y peer. Completar la cobertura de filtros, lista, pintura, cancelación, cierre y readmisión bajo S antes de tocar producción.

Si se demuestra la dependencia de vaciado en la base, descartar la envolvente S→I y conservar los intervalos originales mientras se estudia otro diseño. Queda por examinar si una divergencia concreta del port en reentrada, selección del receptor o vida de los objetos ofrece un punto de intervención. El PE ya tiene la inversión observada y los datos actuales no acreditan tal divergencia. También se puede estudiar la ubicación de una preparación de I separada del broadcast, pero mover ese broadcast o su decisión exigiría demostrar que preserva orden, exclusión y publicaciones originales antes de proponerla como cambio.

## Regresiones ejecutadas

| Suite | Resultado |
|---|---|
| Componente local A | **6/6**, dos órdenes, parcial/completo y vaciado anticipado. La traza se repitió byte a byte. |
| Modelo B | **10/10** agendas simbólicas con las aserciones previstas. B5/B6 quedan fuera. |
| Bootstrap de mundo original, Node/WASM | **NOT REPRODUCED** N=2/N=4. Dos salidas 2 por Runtime8 ausente y una 1 por binding del driver. Se conserva también la primera ejecución con la salida del runner mal situada, anterior al guest. |
| CPU/WASM | **12/12** con ejecutables existentes de G6B/G5C. Incluye admisión VM/FIFO, input Pause, hilos Glide3, guest, roles, lobby, configuración, almacenamiento, fog, vídeo y dos controles de guardas. |
| Transporte G6A e históricos | **21/21** en loopback autorizado. En el intento anterior, conservado, el sandbox denegó `listen` con EPERM en 20 casos y pasó 1 de 21. El segundo intento cambió el permiso de loopback al runner. |
| Componentes G6B | **48/48** con los binarios existentes. Son 38 casos históricos N=2/3/4/8 y 10 más de N=4/8. Se exigió el resultado específico del componente. Los controles OFF esperaban denegación. |
| Cardinalidades intermedias | **15/15** con los componentes dinámicos HOST10/11, Finish7, Summary33 y EarlyQuit32 en N=5, 6 y 7. Cada caso acredita su fragmento nativo. |

[CPU](../experiments/net4g6d3/evidence/cpu-v1/results.json) · [Transporte, EPERM](../experiments/net4g6d3/evidence/transport-v1/results.json) · [Transporte, loopback](../experiments/net4g6d3/evidence/transport-v2/results.json) · [Componentes G6B](../experiments/net4g6d3/evidence/components-v1/results.json) · [N=5/6/7](../experiments/net4g6d3/evidence/middle-v1/results.json)

La matriz histórica completa de Ready, las reconstrucciones del juego y los probes GPU quedan fuera de esta campaña aislada. Las rutas de carrera permanecen **NOT REPRODUCIBLE** en el runner headless. Las mediciones de componentes no acreditan pausas reales ni una variante nativa.

## Reproducción y archivos

Desde la raíz, con las fixtures locales existentes y un directorio nuevo para cada salida. Las suites de red requieren loopback. El runner conserva comandos, binarios por SHA-256, códigos de salida, stdout y ZIP de las trazas nativas. La suite `native` devuelve código no cero ante los límites indicados.

```sh
case_dir="$(mktemp -d)"
c++ -std=c++17 -O2 -pthread experiments/net4g6d3/partial_transport.cpp -o "$case_dir/partial-transport"
"$case_dir/partial-transport"
python3 -B experiments/net4g6d3/pause_order_model.py
for suite in native cpu transport components middle; do
  python3 -B experiments/net4g6d3/run_existing.py "$suite" "$case_dir/$suite"
done
```

Se añadieron tres fuentes de prueba y el directorio de evidencias bajo `experiments/net4g6d3/`, además de los cuatro informes NET-4G6D3. Ninguna fuente de producción o fixture preexistente forma parte del cambio. El cotejo de hashes confirmó 1.178 archivos preexistentes rastreados o no ignorados, incluidos `AGENTS.md` y las dos pruebas de auditoría excluidas, además de los 114 artefactos protegidos y los ocho archivos ajenos. Se verificaron los ocho logs con su manifiesto y con las copias de G6C, los cinco artefactos de la preview G6B, y la presencia de los 52 directorios de previews anteriores. HEAD y la referencia local `origin/port-web` siguen en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. `git diff --check` y `git diff --cached --check` pasaron. No se generó ninguna preview. [Evidencia de artefactos](../experiments/net4g6d3/evidence/preserved-artifacts.txt)
