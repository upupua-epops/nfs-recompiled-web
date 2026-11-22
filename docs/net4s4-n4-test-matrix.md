# NET-4S4 — Matriz de pruebas y evidencias N=4

Los resultados de esta sección se releen de la evidencia anterior. En S4 se hicieron comprobaciones de PE, código, resultados e integridad de solo lectura. No se iniciaron runtimes nuevos, builds, navegadores ni servicios. Los resultados N=3 en Safari corresponden a los escenarios aceptados en NET-4S3.

## Cobertura existente

| Prueba | N=2 | N=3 | N=4 | N=8 | Qué ejecuta y qué falta |
|---|---|---|---|---|---|
| Transporte aislado NET-4A | Controles de relay2 | PASS transporte | No soportado por ese runner | No soportado | `run-net4a-transport.cjs` / `tests/net4a_transport.cpp`: modos de registro, dos enlaces, byte opaco, FIN/credit/reset/rejoin; no ejecuta EA. |
| Sesiones NET-4D1 | PASS componente | PASS componente | PASS componente | PASS componente | `run-net4d1-start.cjs`: Create/Join/Leave/Rejoin originales, coherencia de roster/opciones, preflight nativo de Start que **rechaza** antes de preparar el frontend Ready. En N4, tres enlaces simultáneos y cuatro establecimientos contando el rejoin. No recrea mundo ni menús de carrera. |
| Ready / Start1→1 D1B/D2B/D3 | PASS componente | PASS componente y Safari | PASS componente | PASS componente | Frontend/recursos legítimos, Ready de jugadores, dos CALL de Start y sus callbacks. D3 y S2C conservan ejecuciones de sesión/Ready con las dos vueltas diferenciadas. E10 valida además la cadena WebSocket Ready. |
| Loading D4B/D5B | PASS componente | PASS componente y juego Safari | PASS seis componentes | PASS componente | `source`, `redistribute`, `done`, `scene`, `config`, `input`. El conjunto histórico D5B ejecutó 72 casos, 6×4 tamaños×3 agendas, con 864 retornos y 690 ACK. En S2C, 24 casos de componentes con el core de la build, uno por tamaño y componente en orden CLIENT-first. |
| Runtime8, Continue9/1 | Safari previo, guardas | Safari en escenarios probados, guardas | Guardas N>2, sin ciclo en mundo | Guardas N>2, sin ciclo en mundo | NET-4E2A no alcanza legítimamente el cursor de Runtime8 con mundo. Los tests de predicado y la ruta Start1 no reproducen la pausa ni Continue1. |
| Restart10, HOST11 | Ruta base sin permiso HOST10 añadido, 13B HOST11 N2 | PASS componente; Safari en escenarios S3 | Falta componente N4 | Sin nuevos permisos | N fixture invoca barrera original con argumentos caller/acción declarados. Runner `run-net4e12n-loading.cjs` exige N=3 y ambos órdenes son HOST primero, con CLIENT en orden directo o inverso tras publicación. |
| Finish7 | PASS R/S2C, cobertura N2 previa | PASS componente y Safari S3 | Falta componente N4 | Sin nuevos permisos | R inicializa input5/6, llama a teardown completo `4c5560` y prueba request-first, CLIENT ya esperando y permutaciones. El wrapper actual acepta N2/3 y los controles old/H-only/C-only son escenarios causales, no éxitos de carrera. |
| HOST32 → Finish7 | PASS componente S2C y ruta previa | PASS componente y Safari S3 | Falta componente N4 | Sin nuevos permisos | S2C: `4c5720` original con acción declarada; preparación Win32 S2A, reset y luego `4c5560` invocado explícitamente por el harness. La transición de mundo intermedia no se ejecuta. |
| Finish7 → Summary33 | PASS componente S2C | PASS componente y Safari S3 | Falta componente N4 | Sin nuevos permisos | S2C ejecuta input5/6, Finish7, helper HOST `44e4c0` y fragmento CLIENT después del request33. No ejecuta el frontend completo Results→lobby ni ambos padres en una UI real. |
| Retirada desde mundo y continuación | Cobertura histórica parcial | Safari para la retirada probada y crédito E/G/L | `NOT_REPRODUCIBLE` completo | `NOT_REPRODUCIBLE` completo | Leave/Rejoin de D1 es de sesión. Pérdida de WebSocket de prueba solo acredita transporte. No sustituir una retirada nativa ni rellenar campos de gate/arena. |
| Acción5, resultados34/35 y nueva carrera tras menús | Cobertura incompleta | Acción5/34/35 sin captura causal. Nueva carrera tras Results probada en los escenarios S3 | `NOT_REPRODUCIBLE` completo | `NOT_REPRODUCIBLE` completo | Repeated Start en una sesión preparada demuestra otra época de readiness, sin salir del mundo ni recrear lobby. |

### Datos N=4 comprobados en los resultados conservados

Se leyeron los seis `N4-*/result.json` de `local/net4s2c-review-v1/`. Todos dan `pass:true`, tres enlaces completos y snapshots de las cuatro instancias. En `N4-source-client-first`, las identidades son locales 0,1,2,3, los slots activos `[0,1,2,3]` y el HOST tiene streams 65536, 65537 y 65538 hacia CLIENTS distintos. Cada CLIENT observa su propio stream4, ilustrando por qué un ID de stream solo es local. Ambos Start1 tienen publicación/consumo HOST `[1,1,1]` por separado. El diagnóstico acumulado de fase1 muestra `[2,2,2]`. Para cada ID siguiente los vectores `published[1:4]` y `consumed[1:4]` son `[1,1,1]`:

| Componente N4 | IDs acreditados por peer |
|---|---|
| `source` | 15, 16, 17, 18 |
| `redistribute` | 23, 24, 25, 26 |
| `done` | 31 |
| `scene` | 13 |
| `config` | 3, 4 |
| `input` | 5, 6 |

`network/results.json` de S2C registra exit0 para `baseline-n4-{A,B,C}` y `readiness-n4-{A,B,C}` en la matriz E10. Son seis controles con binarios históricos reconstruidos para Ready atómico. El hash y el perfil de cada binario importan. El core S2C está representado por los componentes del párrafo anterior. [Informe S2C](net4s2c-host33-host32-integration.md), [D5B](net4d5b-loading-vm-admission.md), [CLI E15](net4e15-headless-scenario-runner.md)

El relay de test que usan D1 y los descendientes de D5B conserva el transporte del relay normal y cambia capacidad/pool neutral en memoria. Ya pasa tráfico EA original a tres CLIENTS. `8004` ejecuta el perfil NET-4A limitado a 3. Ningún PASS headless acredita la conexión de un cuarto navegador a ese servicio.

## Matriz para el siguiente componente

| Prueba | N=2 | N=3 | N=4 | N=8 |
|---|---|---|---|---|
| Control de tamaño/caller por cada nueva alternativa | Cero nuevos permisos, callbacks/bytes del baseline | Igual que S3, incluida la prueba con un retiro aprobada donde exista | Solo la fila, rol y contexto auténticos pasan | Cero nuevos permisos; las políticas existentes aplicables siguen funcionando |
| A/B OFF/ON con todos activos | Delegación idéntica; HOST10 queda como control de su decisión existente, no se exige completar una ruta sin permiso | Comportamiento previo, ejecutado con los casos ya soportados | OFF reproduce el primer bloqueo, ON exige la resolución causal definida abajo | Repetir Ready/Loading soportados y negar scopes nuevos; el componente no tiene que completar una transición de menú previamente sin cobertura |
| Conexión y pertenencia | Sin cambios | Sin cambios | Tres peers m1, m2, m3 con casos positivos y negativos por índice; slot vacío, duplicado, fuera de rango, mapeo cambiado o peer renumerado prueban identidad | Sin nuevas alternativas, incluidos límites superiores de arenas y tablas existentes |
| Retiradas | Camino establecido de N2, sin importar crédito | Créditos E/G/L siguen limitados a un retiro como antes | Ningún crédito nuevo para gate2, gate1+status0, status0 sin gate, slot no mapeado, pérdida no procesada, uno o dos retirados | Ningún crédito N4 |
| Regresiones de integración | CPU/WASM/ABI, hilos/FIFO, gráficos, launcher y almacenamiento aislado | Igual, más los controles S2C y Ready/red | Igual, con tercera conexión, recursos y contabilidad por peer | Readiness/Loading y rechazo de los nuevos scopes; sin aceptación Safari |

### Positivos y negativos dirigidos

1. **Primera negativa causal.** Ejecutar la base S3 con cuatro instancias y el perfil de relay de test. Para cada operación identificar el primer CALL y su espera real. En H esperar `4a6ab0`, la petición/ACK original por stream y el receptor con espera de VM mientras la celda no se publica. Para Finish7 C-first comprobar `4a6b87`, request7 real en cola y ausencia de callback/reply en cada C bloqueado. No confundir un timeout del supervisor o un prerrequisito fallido con esta negativa. Confirmar que el componente no falsea la acción ni la salida mediante campos guest artificiales. La acción suministrada como argumento declarado del componente N/S2 tiene cobertura de componente.
2. **Tres ACK, por invocación.** Para N4 ON exigir una petición y una respuesta original por enlace, exactamente un callback relevante, una publicación `4a6c84` y un consumo real `4a6b60` por m1, m2 y m3, retomar los epílogos nativos y comprobar la continuación cuando el componente la incluya. `scopeExits` y exit0 sin estos testigos son insuficientes. Conservar framing y payload por stream en A/B, incluido padding observado. Si el padding nativo varía entre invocaciones independientes, comprobar su procedencia y que la capa no lo reescribe. No contar Tx y Rx dos veces. Timeout, cancel, inactive o skip no cuentan como consumo.
3. **Orden.** Cubrir los seis órdenes de respuesta de los CLIENTS, priorizando `1→2→3`, `3→2→1` y turnos con la máquina3 bloqueando al HOST en su última espera. En componentes request-first, variar cuándo entra el CLIENT al tramo permitido después de observar su callback auténtico. Medir el orden logrado de envío, publicación y consumo, ya que cambiar el orden de lanzamiento no lo garantiza. Cubrir un caso con ACK3 publicado antes que ACK1 y acreditar consumo `1,2,3` sin sustituir el peer. Para Finish7 cubrir H-first, C-first, entradas mezcladas y controles HOST-only/CLIENT-only. Solo introducir una cesión en el rol cuyo bloqueo se reproduzca. Acreditar el caso de petición/ACK ya satisfecho sin handoff innecesario.
4. **Invariantes.** Cambiar un predicado escalar por vez en tests de guardas para verificar caller, sitio, acción (incluida5), timeout, ID, PC y rol; provider, topology, session, cancel/terminate; mapa e identidad; punteros iguales para cada par 1/2, 1/3, 2/3, no alineados o no mapeados; estado/gates por índice y agregado del arena extra, ausente o ilegible; pending del peer equivocado; owner ajeno, metadata indisponible, profundidad 0/2 y `waiting=0`. Ejercitar controles vivos de CPU copiada, PC incorrecto, scope anidado, recursión y reentrada, como en S2C. Los escalares de prueba se entregan a funciones puras, sin crear estados EA en la VM.
5. **Recuperación y cambio de sesión.** Validar owner/tickets, retirada gráfica y CPU/frame conservados; relectura íntegra por poll cuando un callback original cambie una condición. Si no puede producirse un cruce de retirada/sesión auténtico en el harness, cubrir el rechazo escalar y dejar el camino completo para Safari. Conservar traza de errores, resultados con hashes y `NOT_REPRODUCIBLE` para el mundo en E15. Si reaparece un fallo Ready de bootstrap, reportarlo con pruebas de handler, apertura, callback y publicación antes de clasificar cualquier fallo de barrera.

## Desconexiones y validación manual futura

Las pruebas nativas de sesión dejan salir y volver a unir un CLIENT mientras los otros mantienen conexión. Para carrera hacen falta cuatro Safari, captura de HOST y cada CLIENT, mismo perfil aislado y máquina identificada por el mapa nativo. Separar sesiones para limitar efectos de arrastre:

| Caso | Testigos mínimos y punto de parada |
|---|---|
| Cuatro activos, inicio | Create/Join/Ready, ambos Start1, Loading con callsites/índices, fase de entrada real, countdown y conducción simultánea en los cuatro. Comprobar avance de mundo, inputs, reloj y presentación distintos de los ACK. |
| Pausa y Continue | HOST Esc y luego CLIENT Esc en otra vuelta. Una sola orden Continue, 8 y 9→reset→1 por peer, todos vuelven a conducir. Repetir el ciclo y observar espera post8 y posibles capturas P. |
| Restart | HOST acción2, ACK10 de m1/2/3, segunda ejecución de 5/6, vuelta al mundo. |
| Quit Race / Results | HOST acción3, ACK11 originales → Finish7 → Results, comprobar 34/35 únicamente si la rama corre, Summary33 donde proceda, roster y Ready coherentes para una segunda carrera. Registrar la semántica original de destino por rol. |
| Quit to Main | HOST acción4, ACK32 → retorno/reset → Finish7 si corresponde, cierre y nueva sesión con Create/Join/Ready normales. Comprobar que no subsisten streams/epochs anteriores. |
| Abandono desde conducción o pausa | Capturar distintos primeros retirados (m1, m2, m3) por fase. Registrar control tag8/14, `P[m]`, gate/status, `6fd514`, mapa, propietario VM y primer bloqueo posterior. Probar después pares ordenados de retiros en sesiones independientes: superviviente remoto en cada índice y ambos órdenes para cada par. Separar un FIN inesperado y salida de HOST. Estos son diagnósticos hasta demostrar el camino de cada célula. |
| Retirada durante Restart/Results/salida | Capturar antes, durante y después del CALL real, separar entrega de ACK de limpieza y cancelación. Mantener parada al primer fallo o estado no explicado y conservar los cuatro logs. |

La capa gráfica headless para el mundo sigue pendiente: la ruta entera tiene una espera de preparación de UI en `444be0` y, con esa parte disponible, llega al import `_THRASH_setstate@8` todavía sin implementación en el harness. El resultado apropiado de E15 para acciones en mundo es `NOT_REPRODUCIBLE`. Un probe WebGL2/RGBA comprueba contratos de renderizado del perfil, no la carrera ni el presupuesto de cuatro Safari. [Auditoría E14](net4e14-headless-multiplayer-feasibility-audit.md)
