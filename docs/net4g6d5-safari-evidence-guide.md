# NET-4G6D5 — Guía de evidencia Safari N=4

Identificar las cuatro máquinas mediante el rol, machine ID y roster nativos, conservando cada log completo. Alinear las carreras con el orden observado de Start, Restart o Results, Ready y el contador de preparación. Las épocas y sockets son locales. Al cruzar ventanas, usar dirección de la conexión, orden por stream, objetivo original y los testigos de mensajes EA y ACK ya existentes. Comparar el hash y total de bytes por dirección cuando representen la misma extensión del flujo. Los tiempos del navegador sirven dentro de su ventana.

| Pregunta | Prueba necesaria |
|---|---|
| ¿Llegó Escape al juego? | E12P `keys` para VK27 y el flanco positivo D5 en `4c4e20`, procedente de la llamada a `48f7b0`. La selección HOST debe constar por los puntos locales de objetivo y difusión. |
| ¿Dónde se detuvo Pause? | Ver si se alcanza `4c56c7`, el ACK tag 4/id8 original y `4c56cc`. Si el CALL carece de testigo, reconstruir la difusión y las esperas previas. Un snapshot cuyo ring perdió filas no basta para excluir un CALL. |
| ¿Hay ciclo? | Tomar al menos dos muestras separadas en la misma VM. I y S deben mantener dueños distintos y sus generaciones. Las adquisiciones cruzadas han de seguir en etapa 2 en `4f709a` y `4c624b`. Distinguir etapa 2 de etapa 4, que significa espera de readmisión tras adquirir la CS. |
| ¿Hubo parcial TCP? | Retorno de `send` positivo menor que lo solicitado, con store de pendiente y el mismo proveedor en la difusión. Comprobar en el worker el cursor y el siguiente pendiente o error. Una espera anterior a la llamada al socket y el fraccionamiento WS son fenómenos distintos. |
| ¿Coincidieron órdenes Pause? | Ordenar la prelectura local, la lectura remota bajo I, los valores a publicar, los broadcasts y el consumo. Emparejar el objetivo del frame saliente con el recibido y su conexión. Un tag 6 durante la pausa es entrada de carrera. Una respuesta de ACK8 tampoco equivale a una orden remota tag 8/0. |

La antigüedad de un evento es `sampleUs - atUs` en la misma instancia. Las muestras E12P incluyen su propio timestamp y edad, cobertura de VM y secuencias. El ticker nativo de 128 Hz puede seguir avanzando mientras se estancan el contador de mundo, recv consumidor y presentaciones. Comprobar las diferencias entre publicaciones sucesivas de `net2b-transition`, `net4e12p`, `race-clock` y los contadores Glide3. Leer `cachedForMs` en los resúmenes finales y conservar la diferencia entre los eventos reales y la fecha en que JS los volcó. Eventos sobrescritos, slots agotados e incoherencias dejan huecos de prueba.

[Campos y límites](net4g6d5-passive-witness-design.md) · [Secuencia manual](net4g6d5-preview-validation.md)
