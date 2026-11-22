# NET-4G6D3 — Envío parcial durante la difusión de Pause

El transporte virtual real aceptó **7 de 14 bytes** y devolvió crédito por un `recv` consumidor real. Con los locks del orden actual, el worker vació la cola entre las dos comprobaciones del emisor. Al adelantar S, el mismo worker solo pudo vaciarla después de salir de la región. El componente demuestra la dependencia de progreso bajo esa condición. La coincidencia con un envío de Pause del proveedor nativo queda **NOT REPRODUCED**. [Traza A/B](../experiments/net4g6d3/evidence/partial-transport.log)

## Ruta original

| Paso | Evidencia del PE y del port |
|---|---|
| Nuevo Pause local en HOST | `4c564a` adquiere I. `4c565d/5667` escriben objetivo y pendiente. `4c566d → 4a60e0` difunde tag 8/subtipo 0. Son 12 bytes de payload más dos de prefijo TCP por envío. `4c5679` libera I antes del poll de la barrera. |
| Envío por conexión | `4f704c/7053` devuelve cero si WORD `[proveedor+6]` ya es positiva. El camino que envía adquiere S en `4f709a`. Tras el `send` en `4f70d6/70db`, un resultado positivo corto deja longitud y cursor en `4f714e/7158`. `4f717f` libera S. |
| Reintento de la difusión | Si el envío devuelve cero, `4a629f → SleepEx` precede a `4a62af`. Otro hilo guest puede readquirir la VM durante la espera y el emisor mantiene I. Hay hasta nueve reintentos, con comprobaciones nativas de actividad y cancelación. La ruta puede llegar a `4a6320 → 49ecf0` o a `4a6327/33` si no recupera el progreso. |
| Vaciado del resto original | El conjunto de sockets escribibles incluye pendientes en `4f65e1`. El worker pasa por `4f69d8/69e5 → select → 4f6b2d` y necesita S en `4f67d3`. `4f67e9` usa el cursor original y `4f6836/683a` actualizan longitud y cursor antes de liberar S. |

La adquisición candidata precedería a la lectura del objeto I en `4c563e` y terminaría después de `4c5679`. En la base, el camino de pendiente permite que otro hilo tome S durante los reintentos. En la variante, el emisor mantiene S durante todos esos reintentos. El crédito del transporte habilita más bytes, pero aún hace falta el `send` del worker para vaciar el buffer del proveedor. [Desensamblado focalizado](../experiments/net4g6d3/evidence/pe-focus.txt) · [Transporte virtual](../experiments/net1/stream.h) · [Grafo previo](net4g6d2-expanded-lock-graph.md)

## Planificación y resultados

El componente C++ enlaza dos instancias de `net1::Transport` mediante un adaptador de fixture en proceso. Parte de dos streams enlazados en estado `Established`, el mismo fixture de `tests/net1_stream.cpp`. Los tramos Data y Credit los producen `send` y `recv` reales desde las colas iniciales vacías. El adaptador cambia el ID del sobre de transporte para encaminarlo y preserva el payload. Usa dos `std::recursive_mutex` propios y sincronización de test para fijar el orden de intentos. El contador pendiente del componente deriva de la longitud realmente aceptada. El componente carece de VM, proveedor EA y estado guest.

La ventana se llena con 65.529 bytes de carga opaca y el envío siguiente usa `6f70617175652d62756666657221` (14 bytes). El peek conserva la cabeza y el crédito. El consumo de los primeros 65.529 bytes devuelve crédito real. Los siete bytes de cola salen por un segundo `send`. La escritura que representa el trabajo posterior contiene `7365636f6e64` (6 bytes). Estos son buffers de prueba del transporte.

| Caso | Orden y primera divergencia | Resultado del componente |
|---|---|---|
| A1, parcial, actual | Emisor posee I:1. El worker toma S:1 y envía los 7 bytes entre las dos comprobaciones de pendiente. Después el emisor toma S:1. | Pendiente 0 en la segunda comprobación. La escritura posterior ocurre dentro de la región. Se verifican los 20 bytes finales, en orden y una vez. |
| A2, mismo parcial, candidato | Emisor posee S:1 e I:1. El worker anuncia su intento de adquirir S en secuencia 12. La segunda comprobación en 13 da 7. S se libera en 15 y el worker adquiere en 16. | La escritura posterior no sale en esa región. El worker envía los siete restantes al terminar la región de prueba. El receptor recibe exactamente los 14 bytes iniciales. |
| A3, sin parcial, dos órdenes | El primer envío acepta 14/14. La adquisición de S en el envío posterior es simple en la base y recursiva `1→2→1→0` en la candidata. | Ambas escrituras completan en ambos órdenes. |
| A4, vaciado primero, dos órdenes | El worker vacía el parcial antes de que entre el emisor en la región. El primer chequeo ya da cero. | Ambas escrituras completan en ambos órdenes. |

En las seis ejecuciones las colas y el crédito quedan reconciliados al final. A2 conserva el pendiente hasta que sale el emisor, aunque ya exista crédito. El test tiene dos puntos de comprobación del pendiente. No ejecuta el presupuesto de nueve reintentos, la retirada, un callback EA ni el retorno de Pause. La secuencia de la traza es local y el anuncio del intento precede a la llamada al mutex. El mismo orden de posesión impide la adquisición dentro de la región. La traza se reprodujo byte a byte al repetir el ejecutable. [Fuente](../experiments/net4g6d3/partial_transport.cpp) · [Traza completa](../experiments/net4g6d3/evidence/partial-transport.log)

## Alcance nativo y criterio pendiente

Los dos incidentes Safari prueban la inversión con un callback tag 6. Los streams observados acumularon hasta 32.483 y 30.105 bytes de TX, respectivamente, frente a una ventana de 65.536. Esas muestras no documentan un retorno corto de `send` ni pendiente del proveedor cuando se emite Pause. La ruta Node/WASM se detiene en el [límite de mundo](net4g6d3-local-remote-race-experiment.md). **A1–A4 nativos quedan NOT REPRODUCED**. Faltan frames EA, callbacks, publicaciones, consumos y retornos nativos de Pause para una comparación. [Correlación Safari](net4g6c-safari-n4-log-correlation.md)

El testigo mínimo es una emisión nativa anterior con `0 < retorno < longitud`, los stores `4f714e/7158`, el **mismo** proveedor/stream al entrar en `4c566d`, y un crédito exacto entre el primer intento y un reintento base. Correlacionar `4f67d3/67e9/6836`, dueño/hilo de S, y el siguiente `send` tag 8 por conexión. Si la base vacía bajo esa agenda, una envolvente que retenga la misma S impide ese vaciado en el intervalo. Ninguna alteración del juego es necesaria para comprobar primero ese antecedente en la base.
