# NET-4G6D5 — Criterios de decisión para NET-4G6E

La evidencia de los incidentes G6C demuestra el ciclo original en dos sesiones N=4. La validación técnica D5 prepara la captura de los casos pendientes en una sesión real. El diagnóstico Node/WASM D4 sigue limitado por el binding gráfico previo a la escena. [G6C](net4g6c-second-race-root-cause-analysis.md) · [G6D4](net4g6d4-net4g6e-readiness.md)

1. **NATIVE PAUSE WITNESSED** requiere Escape consumido por el guest, rama HOST y Runtime8 o una espera anterior localizada. **DEADLOCK REPRODUCED** requiere dos dueños y dos esperas cruzadas, estables y contemporáneas, sobre objetos originales, con generaciones comprobadas.
2. **PARTIAL SEND DURING PAUSE WITNESSED** requiere aceptación TCP corta nativa con pendiente comprobado a la entrada de la difusión o desde sus propios bytes. Si el baseline vacía ese mismo pendiente con otro hilo bajo S antes de reintentar Pause, la envolvente propuesta habría impedido ese vaciado. Ese caso justifica descartar la envolvente en la ruta local. La ausencia en una captura es insuficiente para descartar el riesgo.
3. **LOCAL/REMOTE ORDER WITNESSED** requiere dos órdenes genuinas, ramas y estados comprobados contra los intercalados que permite el PE. Dos difusiones pueden ocurrir con una decisión local tomada antes de la publicación remota. Dos mensajes aislados o dos marcas de tiempo de ventanas distintas no determinan el intercalado.
4. Aprobar un diseño necesitaría, además, conservar progreso, exclusión, recursión, vida de S/I, callbacks y resultados, incluyendo reentrada, cancelación, cierre, pintura, listas y readmisión. La evaluación de una variante aislada exige autorización y evidencia independiente de D5. Si faltan los operandos o la cobertura, el veredicto de esa captura es **INCONCLUSIVE**.

Se conserva sin resolver el efecto de la prioridad Win32 observado en D4. Los hallazgos actuales no justifican cambiar la planificación, la VM ni el protocolo.

[Envío parcial y testigo decisivo G6D4](net4g6d4-native-partial-send-witness.md) · [Grafo y límites del diseño](net4g6d2-expanded-lock-graph.md)
