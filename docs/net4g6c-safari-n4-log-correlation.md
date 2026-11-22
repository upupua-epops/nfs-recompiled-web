# NET-4G6C — Correlación de los ocho logs Safari N=4

Los ocho archivos del ZIP `NET-4G6B-Safari-N4-8-logs-dos-intentos.zip` coinciden con el manifiesto SHA-256. Todos pertenecen a `nfs3-net4g6b-dynamic-relay-preview-20261119T233033Z`. Las identidades se obtienen de `net4e12p.machine/hostRole/machines` y se contrastan con `net2a-lobby.state.localMachine/host/machineCount`. `net3-role` solo confirma el rol de transporte.

Las horas son etiquetas locales de cada instancia, en la representación ISO UTC del log del 19 de noviembre de 2026. Las horas de los eventos nativos se recuperan de sus marcas monotónicas locales. Los números `L` remiten a líneas del archivo original, desde 1. Para ordenar eventos se usan secuencia local, callsite y fase. La coincidencia de horas entre procesos solo aproxima la correlación. Los resúmenes E12P tienen celdas coherentes individuales y las ventanas de presentación tienen sus propios límites. Un ring puede sobrescribir eventos antiguos incluso con `drops=0` (p. ej. HOST I, Runtime8, secuencia 296 y 192 eventos retenidos). `*-final` puede adjuntar caché y su hora indica la descarga.

## Identidades, Create/Join y entrada en carrera

`Inicio` es `page-build` y `Start página` es `preview-start`. El establecimiento de cuatro máquinas aparece en `49ab52` en HOST o `4a69be` tras la publicación de la plantilla en CLIENT. «Ready/Start» del juego se distingue del Ready de WebSocket. La transición de preparación se acredita con registros de lobby tag 3, estados del roster y los retornos de Loading. Los logs no contienen las horas físicas de todos los clics de Ready ni una marca de Start inequívoca por VM.

| Intento | Sufijo, máquina | Inicio / Start página | Rol Create o Join / primer roster N=4 | Fase 6 retorna en carrera 1 / carrera 2 |
|---|---|---|---|---|
| I | `-4`, 0 HOST | 23:43:12.504 / 23:43:49.697 | 23:44:03.491 L536 / 23:44:41.905 L764 | 23:44:55.372 / 23:45:31.245 |
| I | `-3`, 1 CLIENT | 23:43:15.624 / 23:43:52.096 | 23:44:15.858 L566 / 23:44:41.909 L788 | 23:44:55.369 / 23:45:31.241 |
| I | `-2`, 2 CLIENT | 23:43:17.818 / 23:43:53.259 | 23:44:28.810 L589 / 23:44:41.909 L767 | 23:44:55.370 / 23:45:31.242 |
| I | sin sufijo, 3 CLIENT | 23:43:19.612 / 23:43:54.177 | 23:44:41.893 L612 / 23:44:41.941 L681 | 23:44:55.369 / 23:45:31.242 |
| II | `-8`, 0 HOST | 23:46:04.191 / 23:47:00.353 | 23:47:15.726 L541 / 23:47:48.718 L768 | 23:47:59.727 / 23:48:47.380 |
| II | `-7`, 1 CLIENT | 23:46:00.315 / 23:47:02.042 | 23:47:25.384 L603 / 23:47:48.719 L815 | 23:47:59.722 / 23:48:47.377 |
| II | `-6`, 2 CLIENT | 23:46:01.296 / 23:47:03.309 | 23:47:35.980 L616 / 23:47:48.721 L803 | 23:47:59.723 / 23:48:47.377 |
| II | `-5`, 3 CLIENT | 23:46:02.479 / 23:47:04.545 | 23:47:48.706 L645 / 23:47:48.756 L714 | 23:47:59.723 / 23:48:47.378 |

Los timestamps de fase 6 proceden de eventos `net4d5b.events` (`native-return`, CALL `4c64c8`). Los retornos de fase 31 (`49acea`, recursos y preparación previa a la configuración de carrera) en orden de máquinas 0/1/2/3 son 23:44:48.743/.741/.742/.741 en I, y 23:47:53.056/.053/.053/.053 y 23:48:40.720/.718/.718/.718 en II. En I tras Restart se observan de nuevo 5/6, sin un segundo retorno de fase 31. Los tiempos de fase 31 son transiciones nativas verificadas, posteriores al inicio de cada carga de lobby. Las muestras del reloj de carrera confirman mundo 1 con ticks positivos y luego un reinicio de ticks y `raceSession=2` en las ocho VM. La primera muestra no es necesariamente el primer tick.

| Intento / máquina | Primera muestra positiva del mundo 1, hora de muestreo (ticks) | Primera muestra positiva del mundo 2, hora de muestreo (ticks) |
|---|---|---|
| I / 0 | 23:44:56.206 (62) | 23:45:31.245 (1) |
| I / 1 | 23:44:55.991 (48) | 23:45:36.025 (314) |
| I / 2 | 23:45:00.308 (322) | 23:45:35.357 (271) |
| I / 3 | 23:44:57.860 (167) | 23:45:32.894 (113) |
| II / 0 | 23:48:01.633 (131) | 23:48:52.241 (320) |
| II / 1 | 23:48:02.831 (207) | 23:48:48.956 (109) |
| II / 2 | 23:48:04.550 (317) | 23:48:49.610 (151) |
| II / 3 | 23:48:00.463 (56) | 23:48:50.550 (211) |

## Intento I — Pause/Continue, Restart y segundo mundo

El último tag 3 previo al primer mundo aparece entre 23:44:48.404 y 23:44:48.408 en las cuatro ventanas. Tras el primer Loading, los cuatro extremos completan cinco Runtime8 y cuatro Continue. El recorrido que lleva al segundo mundo es **Restart**, acreditado por `4c58cc(20,10)` del HOST a 23:45:31.199–31.222, con un callback original, una publicación y un consumo de ACK10 por cada peer 1/2/3 y 24 cesiones. HOST10 registra una llamada, una salida de scope y un retorno nativo. Los contadores HOST11, Finish7, Summary33 y EarlyQuit32 quedan en cero. El último Runtime8 anterior al Restart pertenece al mundo 1. No aparece un segundo ciclo de Ready/Start de lobby en este intento. `raceSession` cambia a 2 y NET-4D3 conserva epoch 1 con 2/2 scopes de preparación inicial. Son observaciones compatibles con reinicialización en carrera.

| Máquina | Retornos de Continue9→1 retenidos, todos en mundo 1 | Último Runtime8 en mundo 1, entrada→epílogo/salida | Runtime8 llamadas/salidas/epílogos; cesiones | Último retorno al flujo de mundo observado en Continue |
|---|---|---|---|---|
| 0 | 23:45:07.187→.201, 10.895→.909, 13.924→.934, 25.484→.494 | 23:45:27.537→.559 | 5/5/5; 424 | 23:45:25.494 `4c4c37` |
| 1 | 23:45:07.182→.194, 10.893→.903, 13.924→.930, 25.460→.489 | 23:45:27.537→.539 | 5/5/5; 72 | 23:45:25.489 `4c4c37` |
| 2 | 23:45:07.182→.193, 10.886→.902, 13.922→.931, 25.484→.489 | 23:45:27.551→.553 | 5/5/5; 4 | 23:45:25.490 `4c4c37` |
| 3 | 23:45:07.182→.194, 10.879→.902, 13.922→.930, 25.469→.489 | 23:45:27.556→.558 | 5/5/5; 3 | 23:45:25.490 `4c4c37` |

En HOST, Runtime8 publica y consume cinco ACK8 por peer, Continue9 publica y consume cuatro ACK9 por peer, y Continue1 cuatro ACK1 por peer. Las cesiones acumuladas del HOST para 9/1 son 315/106. CLIENT1 registra cuatro peticiones, consumos y respuestas nativas de fase 1 por VM y 89/77/125 cesiones para máquinas 1/2/3. Los tres clientes registran cinco peticiones Runtime8 consumidas y cinco llamadas de respuesta. No se suman estos contadores con los registros de callbacks del HOST, que observan los mismos intercambios.

En el mundo 2, el hilo `4f7fa0` del HOST entra en `4c55a0` con EAX=1 y llega a `4c566d` a **23:45:40.199**. La primera muestra que retiene el bloqueo es L1337. El último key-up anterior retenido en L1327 es de 23:45:27.537 (etapa Win32 15). L1337 ya muestra otro key-down de 23:45:42.650, posterior al bloqueo. El ramo nativo identifica al HOST como iniciador del envío de coordinación de esta pausa. La hora exacta de la pulsación física que activó ese ramo quedó sobrescrita. Los últimos Escape locales retenidos en los tres CLIENT son del mundo 1 (23:45:10.895, 14.028 y 25.588 en la etapa 15).

## Intento II — Quit Race → Results → lobby → nueva carrera

Con roster N=4, el último tag 3 antes del primer Loading a 23:47:52.718–.722 y las marcas siguientes del lobby preceden al primer mundo. HOST registra Escape desde navegador `23:48:11.034` y en etapa Win32 15 `23:48:11.047`. Runtime8 de ese mundo finaliza en los cuatro. No hay Continue9/1 del menú en este intento. Los callbacks fase 1 de `23:48:40.433–.477` aparecen en la preparación de la segunda carrera, sin CALL de Continue1 `4c58af/4c5a0c`.

| Máquina | Runtime8 entrada→salida; cesiones | Salida de mundo 1 | Retorno al lobby y preparación 2 |
|---|---|---|---|
| 0 | 23:48:11.159→.185; 92 | HOST11 `4c594c` 23:48:16.955→.981, Finish7 23:48:17.142→.148, Summary33 `44e4f4` 23:48:27.343→.363 | Roster N=4 23:48:28.910 L1113, registros de preparación 23:48:32.729–40.396, nuevo estado 23:48:41.001 L1231 |
| 1 | 23:48:11.164→.167; 0 | Finish7 23:48:17.125→.144 | Nuevos registros de lobby 23:48:32.727–40.405, estado 23:48:41.042 L1160 |
| 2 | 23:48:11.179→.183; 3 | Finish7 23:48:17.116→.144 | Nuevos registros de lobby 23:48:32.731–40.396, estado 23:48:41.016 L1149 |
| 3 | 23:48:11.180→.181; 0 | Finish7 23:48:17.140→.144 | Nuevos registros de lobby 23:48:32.730–40.399, estado 23:48:41.043 L1138 |

HOST Runtime8, HOST11, Finish7 y Summary33 registran cada uno 1 llamada/1 salida y su epílogo o retorno nativo. En cada operación HOST publica y consume un ACK por peer 1/2/3. Cesiones de HOST11/Finish7/Summary33 = 49/21/32. Finish7 retorna también en los tres CLIENT (cesiones 50/26/9), con publicación de petición, consumo y respuesta original a 23:48:17.143. Los scopes HOST no fechan el retorno al menú de cada cliente en el instante del ACK. La actividad posterior de lobby y la nueva ejecución de Loading demuestran la transición. El segundo Ready/Start lleva a epoch NET-4D3 2 y a `raceSession=2`, sin pérdida del roster de cuatro. El `race-clock` conserva ticks 661 del primer mundo durante el frontend. Sus muestras posteriores ya muestran ticks de la segunda carrera.

En mundo 2, HOST recibe nuevo key-down a **23:48:57.795** en navegador y **23:48:57.805** en etapa Win32 15 (L1295). `4c55a0` con EAX=1 y el envío de coordinación `4c566d` aparecen a **23:48:57.807**. No se registró Escape local en los CLIENT. El key-up de 23:49:01.252 es posterior al bloqueo. Las máquinas 1 y 2 registran después `pending=1,target=301`, con consumidor 299 y tick 598. El estado coincide con la coordinación difundida desde HOST. La máquina 3 queda en `pending=0,target=0`, consumidor 298 y tick 596. Las muestras concuerdan con que el HOST quedó en el proveedor al intentar enviar a máquina 3. No datan cada callback tag 8 de los CLIENT.

## Tramo final por máquina

La columna de red muestra `rx/consumidos/cola` en bytes al final de la última ventana regular. HOST tiene tres streams y cada CLIENT muestra su stream al HOST. La presentación es la **última ventana con valor positivo** y, si existe, la primera ventana completa con 0. `W` indica última celda de mundo/coordinación retenida en la muestra regular, etapa 1 entrada, 2 retorno. `T` es la última muestra del timer con `nativeClock/tick`.

| Intento / máquina | W y T | Presentaciones (hora de ventana y cantidad) | Última red regular; último snapshot E12P y descarga |
|---|---|---|---|
| I / 0 | W 23:45:40.199 `4c55a0`/1. T 23:45:52.715, 15599/534 | 23:45:42.719 (106) → 47.719 (0) | 23:45:52.720 L1354, streams 65536–38: 10166/6734/3432, 9428/6068/3360, 9706/6386/3320. Snapshot L1355 23:45:52.722; descarga L1360 23:45:54.168 |
| I / 1 | W 23:45:50.728 `4c55a0`/2. T 23:45:50.736, 14914/536 | 23:45:40.737 (210) → 45.737 (0) | 23:45:50.738 L1296, 32483/32483/0. Snapshot L1297 23:45:50.741; descarga L1303 23:45:52.550 |
| I / 2 | W 23:45:47.805 `4c55a0`/2. T 23:45:47.828, 14134/536 | 23:45:42.828 (99) → 47.828 (0) | 23:45:47.829 L1276, 31979/31979/0. Snapshot L1277 23:45:47.832; descarga L1283 23:45:51.095 |
| I / 3 | W 23:45:44.599 `4c55a0`/2. T 23:45:44.622, 13733/536 | 23:45:44.623 (30), sin ventana posterior | 23:45:44.624 L1267, 31377/31377/0. Snapshot L1268 23:45:44.627; descarga L1276 23:45:49.520 |
| II / 0 | W 23:48:57.807 `4c55a0`/1. T 23:49:07.803, 16038/596 | 23:48:57.808 (231) → 23:49:02.809 (0) | 23:49:07.811 L1312, streams 65539–41: 8432/5792/2640, 7910/5326/2584, 8348/5684/2664. Snapshot L1313 23:49:07.813; descarga L1318 23:49:11.530 |
| II / 1 | W 23:49:05.313 `4c55a0`/2. T 23:49:05.329, 15509/598 | 23:49:00.328 (116) → 05.328 (0) | 23:49:05.330 L1234, 30105/30105/0. Snapshot L1235 23:49:05.331; descarga L1242 23:49:09.479 |
| II / 2 | W 23:49:06.294 `4c55a0`/2. T 23:49:06.309, 15210/598 | 23:49:01.312 (72) → 06.312 (0) | 23:49:06.313 L1233, 29601/29601/0. Snapshot L1234 23:49:06.315; descarga L1240 23:49:08.005 |
| II / 3 | W 23:49:02.473 `4c55a0`/2. T 23:49:02.496, 14823/596 | 23:49:02.496 (15), sin ventana posterior | 23:49:02.498 L1212, 28950/28950/0. Snapshot L1213 23:49:02.499; descarga L1220 23:49:06.313 |

Los totales globales quedan en 27/27 en las cuatro VM del intento I y en 27/27 HOST, 26/26 CLIENT en el II. Runtime8 queda en 5/5/5 o 1/1/1 respectivamente, sin incremento en el mundo 2. Los testigos de Continue tampoco se incrementan. No queda un scope de barrera abierto. El último retorno `4a6a10` en HOST corresponde a la fase 6 de Loading a 23:45:31.245 o 23:48:47.380. Ninguna VM registra una pausa nativa activada en el mundo 2 (`pause=0,inputDisabled=0` en las muestras pertinentes). Runtime8 y Continue históricos no deben atribuirse al bloqueo.

En HOST, el TCP sigue abierto, sin error ni `dead` reportado. En el intento I entre L1336 y L1354 los tres `rxBytes` crecen +2560 por stream, con `consumed`, `recvCalls` y `txBytes` fijos. En el II, entre L1294 y L1312 crecen +2640/+2576/+2664, con los mismos contadores de consumo y envío congelados. El `txBytes` de los CLIENT aumenta mientras agotan lo que habían recibido del HOST y dejan de recibir nuevos datos. Los últimos `txBytes` HOST de cada stream coinciden con los últimos `rxBytes` del CLIENT correspondiente en tabla. No se ha clasificado la cola acumulada como ACK8 ni se ha deducido progreso nativo de la música.

En ambos HOST las tres celdas de espera CS conservan secuencia y timestamps durante las últimas tres muestras. Las celdas de VM registran owner=0/depth=0 en esos instantes, y las adquisiciones/liberaciones crecen 138758→145350 (I) y 148165→154972 (II). En CLIENT `csOutstanding=0` al final y se observan nuevos retornos de coordinación, adquisiciones VM, timers y salida TCP. Algunas celdas CLIENT carecen de muestra coherente de propietario en esa ventana. En I/2 y II/3 la ventana anterior sí captura `4f7fa0` con profundidad 1. Por ejemplo, II/3 L1202 todavía tiene ticks 580, VM mundial con profundidad 1 y dos contendientes, y L1213 tiene ticks 596, VM sin propietario en la muestra y un contendiente. Los contendientes de la VM son distintos de las tres esperas CS del HOST.

El último `race-clock-final` del HOST tiene una muestra antigua. En I la muestra es 23:45:36.252 con 327 ticks, aunque el timer E12P ya observa 534. En II se adjunta la muestra 23:48:57.247 con 571 ticks, frente a 596 observados después por E12P. Igual criterio para los CLIENT. La [auditoría PE](net4g6c-escape-pause-native-audit.md) y el [análisis causal](net4g6c-second-race-root-cause-analysis.md) reconstruyen las operaciones que produjeron esta divergencia.
