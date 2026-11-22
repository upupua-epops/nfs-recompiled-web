# NET-4G6A — Relay experimental Client-Server N=2…8

**PASS de transporte.** Verificados N=2…8, aislamiento entre instancias, rechazo del noveno endpoint y compatibilidad de los perfiles N=2/3.

La entrada experimental reutiliza el relay byte-only de NET-1 con una capacidad configurable de 2 a 8 endpoints por instancia. El límite corresponde a registros WebSocket. El juego determina la cardinalidad nativa efectiva. Base `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` con los cambios locales G2…G5C.

## Arquitectura e identidades

| Elemento | Contrato |
|---|---|
| Perfiles existentes | NET-1 conserva loopback8002 y capacidad2 por defecto. NET-4A conserva su entrada8004 y capacidad3. Los servicios y configuraciones de previews N=2/3, incluida la separación de 8003, se conservan. |
| Perfil experimental | `experiments/net4g6a/relay.cjs` selecciona el modo explícito del relay. Usa loopback y `/net1`, propone 8014 y exige puerto y capacidad en CLI. Rechaza 8001–8004. Un puerto ocupado falla con EADDRINUSE. Si se supera la capacidad, el upgrade recibe HTTP503 antes del registro. |
| Endpoint y rol | Cada WebSocket registra una identidad. Con capacidad8, las direcciones automáticas del pool son 10.0.0.3 a 10.0.0.10. Cada asignación dura hasta el cierre. Se conservan .1 para el HOST fijo y .2 para el primer CLIENT fijo, con fallback neutral para CLIENTS adicionales en multiendpoint. El alias 10.0.0.1 apunta al HOST actual. El orden de alta no selecciona roles ni determina slots. |
| Aislamiento de sesión | Una instancia/puerto delimita una sesión de transporte. Tiene sus propios registros, listeners, roles, IDs aceptados y flujos. Dos sesiones simultáneas usan dos puertos. El sobre existente carece de un campo de sesión. La sesión nativa pertenece al juego. |
| Flujo virtual | La búsqueda del listener usa dirección virtual y puerto. CONNECT enlaza dos IDs locales y conserva el puerto fuente. DATA se entrega al extremo asociado, en orden por flujo. Se conservan chunks de 16 KiB, ventana de 64 KiB, máximo de siete enlaces por endpoint, FIN, CREDIT y RESET de transporte. |
| Máquina y slot | Create/Join, accept y el publicador nativo `4a66c0` con siete registros remotos determinan pertenencia. El recuento `7a2276`, índice local `7a2278` y mapa de slots `7a227a` están en el guest. Sus índices no aparecen en la envoltura del relay. [NET-4B](net4b-three-player-lobby.md), [Arquitectura NET-4S1](net4s1-client-server-sync-architecture.md) |

El modo experimental rechaza HELLO repetido y evita colisiones entre IDs de listeners y streams del mismo endpoint. Una mitad que recibió CLOSE espera su cierre local. Si el otro extremo reutiliza el ID, la mitad antigua no envía CLOSE ni RESET al enlace nuevo. Al caer un WebSocket se liberan dirección, rol y listeners, y se resetean sólo las parejas aún vigentes. La reentrada recibe una pareja nueva. Una instancia se puede reutilizar tras cerrar la sesión anterior.

El relay valida la envoltura, roles de transporte, IDs, puertos y crédito. Sus READY y ROLE_READY son confirmaciones de transporte. Payloads de EA, decisiones de Ready, ACK y slots nativos permanecen opacos. Una desconexión WebSocket no acredita que EA haya procesado una retirada. [Diseño N=4](net4s4-n4-implementation-plan.md)

## Validación

| Comprobación | Resultado |
|---|---|
| Matriz WebSocket capacidad8 | **13/13 casos**. N=2 y dos órdenes en cada N=3…8, con HOST primero o último. Direcciones únicas, bytes bidireccionales exactos por stream, IDs locales superpuestos aislados, FIN con tráfico de vuelta, salida con bytes pendientes, RESET acotado y rejoin. |
| Negativos y ciclo de vida | **4/4 grupos**. Incluyen noveno endpoint, HOST/HELLO duplicados, origen/ruta incorrectos, rol inválido, puerto fuera de rango, octavo stream rechazado, destino sin listener, ID desconocido, sobre malformado, reutilización de ID tras cierre, dos sesiones y arranque/parada del CLI. |
| Perfiles históricos | **4/4 suites** NET-1, NET-3, NET-4A y overlay D1. NET-4A Node/WASM pasó sus tres variantes de rol con Winsock real. La CLI headless E15 de transporte N=3 pasó con las huellas activas. |
| Relay nuevo con binario E10/D3 | **4/4 componentes** N=2,3,4,8, todos con capacidad8. Create/Join y Start originales produjeron máquinas 0…N−1, slots coherentes, N−1 streams y dos barreras completadas por VM. En N=8 coexistieron siete streams HOST. |
| Red/Ready histórica | **33/33** con binarios y fixtures fijados y el relay histórico de pruebas. La campaña conservada G5C permanece en 33/33. Las campañas G4C/G5B conservan sus 32/33. |

Los negativos de slots se prueban en el ámbito del transporte mediante límites de puerto, ID y número de streams. Los índices de slot reales se comprueban en la prueba nativa. Las dos instancias de prueba compartieron direcciones virtuales, puerto virtual e IDs numéricos. El tráfico sólo alcanzó la pareja local de cada instancia. Después de cerrar una sesión y crear otra, la segunda continuó transfiriendo bytes.

Desde la raíz, con Node del SDK:

```sh
node --test tests/net4g6a_relay.cjs tests/net1_relay.cjs tests/net3_role_relay.cjs \
  tests/net4a_relay.cjs tests/net4d1_relay_profile.cjs

node -r ./tests/net4g6a_use_relay.cjs scripts/run-net4d3-race.cjs \
  build/net4e10-matrix-net4d3-harness-v1/net4d3_race.js build/net4d3-fixture-v1 \
  local/web-data-glide3-five-fog-v1 local/net4g6a-fresh-n8 8 C
```

El preload sustituye únicamente la fábrica del relay en esta ejecución explícita. Usa el WASM, fixture y runner nativos existentes. Evidencia en `local/net4g6a-review-v1/`. N=5…7 está probado al nivel de WebSocket. El componente nativo fijado selecciona N=2,3,4,8. La campaña no repite GPU ni recompila el juego. Runtime, VM, física y renderizador conservan sus fuentes.

## Arranque y parada para NET-4G6B

Comprobar los listeners existentes con `lsof -nP -iTCP:8001 -iTCP:8002 -iTCP:8003 -iTCP:8004 -iTCP:8014 -sTCP:LISTEN`. Si 8014 está ocupado, elegir otro puerto experimental libre. Desde una terminal independiente:

```sh
node experiments/net4g6a/relay.cjs --port 8014 --max-endpoints 8 \
  --origin http://127.0.0.1:8001
```

El banner publica `ws://127.0.0.1:8014/net1` y el límite de ocho. Detener con Ctrl+C en esa terminal. En segundo plano, guardar su PID con `relay_pid=$!` y detener esa instancia con `kill -TERM "$relay_pid"`. La prueba CLI comprobó el origen configurable, el rechazo de una colisión de puerto y la parada mediante SIGTERM. Para otra sesión simultánea, usar otro puerto libre, por ejemplo 8016.

En G6B, configurar únicamente el runtime de la nueva preview MEMFS para ese WebSocket y mantener roles automáticos. Si la preview se sirve desde otro origen, pasar ese origen exacto al relay. Los cuatro Safari deben ejecutarse en el host del relay loopback. Comparar los listeners antes y después y verificar la ruta principal y los perfiles legados con los controles anteriores. La URL del perfil anterior sigue apuntando a 8004.

## Archivos y cobertura pendiente

- `experiments/net1/relay.cjs` parametriza el relay compartido y acota la vida de los IDs en el modo experimental. `experiments/net4g6a/relay.cjs` proporciona la entrada independiente.
- `tests/net4g6a_relay.cjs` verifica el wire y el ciclo de vida. `tests/net4g6a_use_relay.cjs` conecta el componente nativo existente al relay nuevo.
- `tests/net_scenarios_profiles.json` actualiza sólo cuatro huellas del archivo compartido. Los fixtures, binarios históricos, argumentos y criterios se conservan.
- Este informe registra la configuración, resultados y alcance.

El cotejo de los 1.161 archivos preexistentes rastreados o no ignorados detectó sólo los dos cambios enumerados. Los 114 artefactos protegidos y los ocho archivos ajenos coincidieron con sus huellas. HEAD y la referencia local de `origin/port-web` siguen en el checkpoint. `git diff --check` pasó.

Quedan pendientes las partidas Safari y la continuidad del lobby y el mundo durante una retirada nativa. El servicio mantiene la separación por puerto y el ámbito loopback. El límite preexistente de backpressure puede cerrar un WebSocket que no drene salida. Las pruebas no estiman rendimiento de una carrera. Sin preview, Safari, staging, commit ni push.
