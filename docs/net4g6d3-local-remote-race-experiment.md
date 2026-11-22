# NET-4G6D3 — Coincidencia de Pause local y remoto

La ruta HOST conserva la decisión local tomada antes de Input-CS. El handler remoto sí vuelve a comprobar el objetivo bajo Input-CS. El modelo de ambos órdenes expone una agenda candidata con dos difusiones. Otra agenda del orden original también permite dos. Falta comparar con eventos y bytes nativos. [Orden original auditado](net4g6d2-local-remote-publication-order.md) · [Trazas del modelo](../experiments/net4g6d3/evidence/pause-order-model.json)

## Puntos de orden del PE

| Segmento | Secuencia comprobada |
|---|---|
| Orden local HOST | `4c55d7/55e5` leen objetivo T (`[7d36c8]`) y pendiente P (`[7d36c0]`). Con ambos cero y la guarda de cursor satisfecha, el HOST toma I en `4c564a`. `4c5650/565d` calculan y escriben el objetivo sin volver a validar T/P. `4c5667` escribe P antes de difundir en `4c566d`. Suelta I en `4c5679`. |
| Petición desde CLIENT | `4c5637` envía tag 8/subtipo 0 al HOST. Llegada TCP y dispatch son eventos distintos. El receptor HOST toma S en `4f6665`, hace peek y despacha en `4f6751`. |
| Orden remota en HOST | El callback de tag 8/subtipo 0 toma I en `4c5b2e` y relee T en `4c5b34`. Si es cero, almacena nuevo objetivo en `4c5b47/5b4e` y difunde en `4c5b53` bajo I y S. Si ya existe T, omite la difusión. Ambas ramas sueltan I en `4c5b5f` y escriben P en `4c5b6f`. |
| Consumo y barrera | El resultado del callback en `4f6756` decide el consumo del frame original en `4f6769`. `4f6695` suelta S. El poll `4c567f…4c56a2` aún exige P, objetivo y cursor que lo alcance. Solo después `4c56c7 → (30,8)` entra en Runtime8. El ACK8 pertenece a esa barrera (tag 4), una operación distinta. |

En los dos incidentes G6C se observó el callback **tag 6** esperando I en `4c624b`. Queda por capturar la coincidencia de dos órdenes Pause tag 8/subtipo 0. [Desensamblado directo](../experiments/net4g6d3/evidence/pe-focus.txt) · [Ciclos observados](net4g6c-second-race-root-cause-analysis.md)

## Intercalados controlados

El programa Python usa dos actores y propietarios/profundidades simbólicos. El campo `targetWriter` identifica qué actor escribiría T. No calcula el valor, no ejecuta un callback ni emite bytes. La columna de consumo expresa la rama de control representada, condicional a un dispatch aceptado. Se fija el orden local de los hitos, sin imponer orden global entre conexiones.

| Agenda | Orden actual en el modelo | Adquisición S→I en el modelo | Evidencia nativa |
|---|---|---|---|
| B1, local primero | Una difusión local y un consumo. Remoto lee T ya publicado. | Igual, con el send local bajo S recursiva. | NOT REPRODUCED |
| B2, remota primero | Una difusión remota y un consumo. La prelectura local encuentra estado ya publicado. | Igual. | NOT REPRODUCED |
| B3, remoto posee S tras prelectura local | Local toma I y espera S. El remoto espera I. Ninguna difusión ni consumo en esa agenda. | Local espera S fuera de I. El remoto escribe y difunde primero. Local escribe y difunde después conforme a su decisión anterior. Un consumo. | NOT REPRODUCED |
| B3, remoto completa entre prelectura y Enter local | Dos difusiones, remota y local, y un consumo. | Igual. | NOT REPRODUCED |
| B4, local ya adquirió S al llegar el receptor | Receptor espera S. Una difusión local y un consumo. | Igual. | NOT REPRODUCED |
| B5, reentrada genuina | El send síncrono bajo S puede ser recursivo en la ruta estática. No se ejecuta un callback opcional/filtro reentrante. | Falta medir entrada, profundidad, resultado y balance de releases. | NOT REPRODUCED |
| B6, cancelación o cierre genuinos | Fuera del modelo. | Fuera del modelo. | NOT REPRODUCED |

El modelo comprobó cinco agendas en cada variante. El resultado de B3 identifica una ventana expuesta a la prelectura antigua. B3 alternativa ilustra cómo el mismo resultado también aparece en el orden original. Quedan sin medir objetivos reales, bytes y ordinales por stream, resultado del dispatch, ACK, retornos y estado final de Pause. La traza simbólica se reprodujo byte a byte. [Fuente](../experiments/net4g6d3/pause_order_model.py) · [Trazas](../experiments/net4g6d3/evidence/pause-order-model.json)

## Intentos nativos Node/WASM

Se reutilizaron los harnesses E2A existentes con sus binarios y fixtures fijados. Los dos ensayos `worker` (N=2 y N=4) completaron Start y el componente original de barreras 5/6. Su entrada aislada a `4c55a0` con argumento de coordinación válido no procede de una pulsación. Todas las VM conservaron productor 4, consumidor 0, cursor publicado 32, objetivo 0 y pendiente 0. Sin slots de jugadores, ticks del mundo ni timer de entrada registrado, la condición de `4c5602` requería consumidor >64 y desvió al poll. Runtime8 registró cero llamadas, retornos, callbacks, solicitudes y respuestas. El runner retornó 2 con preparación completada y Runtime8 ausente.

La variante `loading` N=2 salió con 1 durante el Loading nativo `49acd0`. Tras las barreras iniciales intentó un CALL indirecto al destino 0. El bloqueo concuerda con `431a20 → [9ef96c]`, el binding `_THRASH_setstate@8` ausente ya aislado en E2A. Se conservó el primer intento, detenido por el requisito del runner de usar un directorio de salida bajo `local/`, y la ejecución corregida de esa ruta de salida. [E2A y cadena del driver](net4e2a-native-runtime8-bootstrap.md) · [Intento inicial](../experiments/net4g6d3/evidence/native-v1/results.json) · [Resultados nativos](../experiments/net4g6d3/evidence/native-v2/results.json) · [N=2](../experiments/net4g6d3/evidence/native-v2/worker-n2.zip) · [N=4](../experiments/net4g6d3/evidence/native-v2/worker-n4.zip) · [Loading](../experiments/net4g6d3/evidence/native-v2/loading-ui-n2.zip)

Cuando una sesión pueda producir entrada y avanzar el mundo original, la captura mínima para B3 debe incluir las dos prelecturas HOST y el peek remoto, dueño de S y de I en `4c564a/4c5b2e`, `4c5b34` y los stores T/P de cada ruta. El emisor, la conexión, el ordinal y el resultado de cada broadcast permiten correlacionar valor/bytes, callback, consumo y retorno, y después las operaciones de ACK8 por separado. B5 y B6 requieren además entrada y retorno del método instalado, vida de objetos y causas originales de cancelación/cierre. [Plan de testigos](net4g6d2-net4g6e-exact-plan.md)
