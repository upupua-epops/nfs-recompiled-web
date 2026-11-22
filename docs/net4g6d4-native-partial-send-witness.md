# NET-4G6D4 — Envío parcial durante Pause nativo

**NOT REPRODUCED.** Se detuvo la prueba de mundo antes de la condición de entrada a fase D. No hay difusión Pause nativa ni llamada a Runtime8 en las VM del harness. Los casos D1–D5 quedan sin ejecutar, incluida la comparación de la nueva región de locks. [Testigo de alcance](net4g6d4-native-pause-witness.md)

Como regresión se ejecutó sin cambios el componente de transporte G6D3. Su traza volvió a coincidir byte a byte, incluidos el retorno corto 7/14, el crédito emitido por consumo real y el envío posterior de los siete bytes restantes. La entrada opaca de ese componente no es un frame EA. El resultado valida el mecanismo de presión del transporte de prueba. Falta correlacionarlo con el proveedor y el frame originales de una pausa. [Regresión de transporte aislado](../experiments/net4g6d4/evidence/g6d3-transport.log) · [Límites de G6D3](net4g6d3-partial-send-experiment.md)

## Testigo que permitiría ejecutar D1–D5

1. **D1.** Con el juego preparado, capturar por conexión el frame original de Pause desde `0x4c566d`. Conservar longitud solicitada y resultado de `send` en `0x4f70d6/0x4f70db`, dueño de S y avance nativo hasta cierre del recorrido. Obtener este control sin alterar crédito ni datos.
2. **D2.** Retener y entregar crédito que provenga de lecturas consumidoras originales desde un controlador de prueba. Conservar conexión, provider, generación de S, retorno positivo inferior a la longitud y stores `0x4f714e/0x4f7158`. Si el parcial comienza antes de Pause, demostrar que el **mismo** provider llega con pendiente a `0x4f704c/0x4f7053` durante la difusión. Un fragmento WebSocket o bytes encolados en JS no acreditan ese antecedente.
3. **D3.** Identificar el worker que toma S en `0x4f67d3`, usa el cursor original en `0x4f67e9` y actualiza el pendiente en `0x4f6836/0x4f683a`. Correlacionar crédito, vaciado y próximo reintento `0x4a62af`. Retener bytes y resultado por conexión, callback, consumo y retornos del camino original.
4. **D4.** Con el consumidor activo, correlacionar en una misma VM la posesión de I por el emisor, S por el receptor y ambos intentos en `0x4f709a / 0x4c624b`. La referencia de G6C corresponde a recepción tag 6, no a una segunda orden de Pause. Guardar estadios de cesión/readmisión VM y generaciones de ambas CS.
5. **D5.** Repetir el intercalado alcanzado bajo el baseline con los mismos datos iniciales y orden de entrega por conexión, conservando los resultados divergentes. Fase E exige primero los testigos de C y D. La equivalencia local/remota requiere sus propios callbacks tag 8/subtipo 0, consumo y estado resultante.

[Grafo e identidades](net4g6d4-input-consumer-reachability.md) · [Condiciones de reintento y locks](net4g6d2-expanded-lock-graph.md) · [Cronología del incidente Safari](net4g6c-second-race-root-cause-analysis.md)
