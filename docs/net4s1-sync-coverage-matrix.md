# NET-4S1 — Evidencia Safari y matriz de cobertura

## Clases de evidencia

* **BINARIO**: bytes/ruta original y contratos; no implica ejecución del caso.
* **HARNESS**: ejecución anterior identificada del componente concreto. No es
  una carrera completa ni validación de los menús que el componente omite.
* **SAFARI-log**: hechos técnicos observados en archivos identificados.
* **SAFARI-usuario**: observación visual/funcional comunicada, sin inventar
  timestamps, paquetes o número de repeticiones que no están en los archivos.
* **HIPÓTESIS / NP**: mecanismo por demostrar / caso no probado.

Esta tarea analiza datos y código; **no ejecuta nuevas pruebas de runtime**.
`scopeExits` no equivale a éxito, ACK publicado no equivale a consumido, y un
snapshot cacheado no es una nueva muestra. Las secuencias y relojes locales
no establecen un orden global submilisegundo entre tres procesos.

## Paquete recibido e identidades

ZIP `NET-4S1-Safari-N3-six-logs.zip`, leído directamente sin sobrescribir logs.
Prefijo común de los seis archivos:
`nfs3-net4e12r-finish7-preview-20261117T014712Z-`.
Los seis SHA-256 coinciden con `README-NET-4S1.txt`.

| Caso / archivo después del prefijo | Identidad nativa | Líneas | SHA-256 |
|---|---|---:|---|
|A / `browser-log-3.txt`|HOST, machine0|1063|`918fed76d5b316c66524dd04b1d36a533554228b630a999327c6b0a06e4bee28`|
|A / `browser-log-2.txt`|CLIENT, machine1|1034|`09953d19bc158bd5d0a1d4722c7594fe9e1c399afaed837257fb61fbfbc8c817`|
|A / `browser-log.txt`|CLIENT, machine2|1024|`7da0a9916c884d6a4c412344d394e70500989e97605401e8c4310cffea063d7f`|
|B / `browser-log-6.txt`|HOST, machine0|1001|`41ceee2ad00f3366e939877db3c709749d39ea51817a12c7c8c402c104ee3210`|
|B / `browser-log-5.txt`|CLIENT, machine1|994|`b7b6cd71eb3c9a7e3bc20c43ef0ff2f0bfe3abf4c11c702dcd971ef6fde663fd`|
|B / `browser-log-4.txt`|CLIENT, machine2|976|`49021474bbfb437c5fa635b44bb3a2676fb19555f35d779f19a6c5c730723bfc`|

Identidad corroborada por `net4d3.localMachine/hostRole`, muestras nativas
HOST/CLIENT, mapas0/1/2 y correlación bidireccional de streams. Los IDs de hilo
SDL no identifican máquinas entre procesos. Las sesiones A y B son distintas;
no se suman sus callbacks/ACK como si fuesen una sola carrera.

Referencias de líneas para JSON finales íntegros:

| Archivo abreviado | `net2a-lobby-final` | `net2b-transition-final` | `net2i-barriers-final` |
|---|---:|---:|---:|
|A H3|1059|1060|1061|
|A C1-2|1030|1031|1032|
|A C2-0|1020|1021|1022|
|B H6|997|998|999|
|B C1-5|990|991|992|
|B C2-4|972|973|974|

Los eventos internos tienen su propio `monotonicMs`/`ms`. `fresh=false` y la
edad del cache se respetan: por ejemplo, la descarga H3 a02:10:55.595 no
convierte el último sample de espera a02:10:52.13656 en una retención de28s.

## A — Results funciona; el HOST se detiene al regresar al lobby

Tiempos UTC de los eventos medidos, 2026-11-17; diferencias entre máquinas
solo orientan la correlación causal de mensajes, no miden latencia de red.

| Hito | HOST0 | CLIENT1 | CLIENT2 |
|---|---|---|---|
|Loading / mundo|Ready y componentes originales completan; mundo/entrada observados.|Igual.|Igual.|
|Runtime8|Entra02:09:56.15394 y completa.|Entra56.16998 y completa.|Entra56.17452 y completa.|
|HOST11 acción3|02:10:01.19694 CALL `4c594c`; callback peer2 en01.21070 y peer1 en01.21266; continuación `4c5951` en01.21378.|Request11, consumo/respuesta/retorno originales.|Misma ruta de11.|
|Finish7|CALL01.36878; consume ACK1/2, epílogo01.38442 y salida.|Request7 publicado01.37552, CALL01.38208, consumo01.38232, epílogo01.38278.|CALL01.35910 antes de request7; callback/publicación01.36966/.36982; consumo01.36996, epílogo01.37054.|
|Results visible|Los tres llegan a Results, **SAFARI-usuario**. El log acredita11/7 y limpieza de input; no fecha la primera pantalla ni acredita34/35.|Igual.|Igual.|
|Summary33|CALL `44e4f4(40,33)` en02:10:27.95038; broadcast `04002100` en27.95040.|Callback27.95166, publicación27.95172; consume27.95522, respuesta `04002100`27.95524, retorna27.95536.|Callback27.95232, publicación27.95238; consume27.96570, respuesta27.96572, retorna27.96584.|
|Último estado|PC `4a6ab0`, peer1, expected33; sin retorno33.|Retornó33; observación visual de lobby comunicada.|Retornó33; observación visual de lobby comunicada.|

En H3, `net4e12n.operations[phase11]` tiene una llamada/retorno/continuación,
callback/publicación/consumo **1 por peer1 y peer2**, 28 handoffs. No se suman
las repeticiones del mismo objeto en cada snapshot.

R/Finish7 también tiene una llamada/retorno por máquina. H: published/consumed
`[0,1,1]`, 28 handoffs; C1: consumed/responses slot1=1, cero handoffs; C2:
published/consumed/responses slot2=1, 52 handoffs. Callback R=0 en C1 **no es
pérdida**: se publicó antes de entrar a su scope; la traza común lo demuestra.
Los tres post-Finish muestran inputEnabled1→0 por instrucciones originales.

### Dependencia causal de33

H3 sample02:10:52.13656: main thread7912072, entrada `4f7fa0`, VM propia,
depth1, waiting3, hold24185.50ms; clock11572/deadline16692 inmóviles y ACKs/gates
a0. Receptor135962640, entrada `4df730`, stage3: wakes3239, readmissions3238.
No callback/publicación/consumo33 HOST aparece después de la petición; el
helper aún no ha retornado. `hostSummary33`=1/0/0, handoffs0.

| Enlace correlacionado | Antes de33 H RX/hash | Después H RX/hash | Consumido / pendiente |
|---|---|---|---|
|H65588 ↔ C1 socket4|2976 /2195957708|2982 /2306190893|2976 /6|
|H65589 ↔ C2 socket4|2558 /1140158282|2564 /1051676979|2558 /6|

El snapshot anterior H3 línea1009 precede a33 y tiene queued0. Añadir el frame
original del CLIENT **`00 04 04 00 21 00`** a cada FNV1a anterior reproduce
exactamente el hash final; los TX de C1/C2 y RX de H coinciden en bytes/hash.
Las respuestas están además observadas en `4a60e0`; no se identifican solo por
longitud. No existe un dump crudo de la cola sin consumir y FNV no es una prueba
criptográfica de unicidad, pero el conjunto de ruta nativa, frame, delta exacto,
identidad y hash demuestra la entrega de estas respuestas con alta fuerza causal.

S rechaza `machineCount!=2` antes de permitir handoff en este scope; las capas
N/R no tienen alternativa33. La dependencia es **main posee VM → espera ACK33
→ receptor necesita esa VM para callback/publicación → main no puede retornar**.
Los dos CLIENTS ya respondieron. No se demuestra pérdida TCP ni defecto FIFO.
P muestra los dos CS vigilados liberados y `csOutstanding=0`; no hay evidencia
de que una transición anterior11/7 siga pendiente.

## B — Restart previo completado; Quit to Main bloquea antes de Finish7 HOST

La sesión contiene **dos pausas y un Restart entre ellas**. No se debe llamar
Continue a ese Restart: los objetos Continue tienen calls0 y el HOST sí tiene
operación10 original. Esto amplía la evidencia técnica del control positivo
Restart, sin inventar otra sesión o una validación visual no suministrada.

| Hito | HOST0 | CLIENT1 | CLIENT2 |
|---|---|---|---|
|Primera pausa|Runtime8 CALL02:13:13.65356; retorna.|CALL13.66544; retorna.|CALL13.67174; retorna.|
|Restart|HOST10 CALL16.74318; ACK/callback peer1 en16.75760, peer2 en16.76294; continuación16.76378.|Retorna10, entra5 a16.77632, luego6.|Retorna10, entra5/6 por ruta original.|
|Reentrada|5 a16.77632,6 a16.78050, mundo observado después.|Mundo/input original observado.|Mundo/input original observado.|
|Segunda pausa|Runtime8 CALL28.63034, epílogo28.64984; pausa nativa28.65046.|CALL28.64256, pausa28.64576.|CALL28.64772, retorna/pausa.|
|Quit to Main|`4c590c(20,32)` con acción4 a36.58554; broadcast `04dc2000`36.58558.|Callback32 36.58940, publica36.58950; consume36.59502, respuesta `04002000`36.59504, epílogo36.59514.|Callback36.58964, publica36.58970; consume36.60192, respuesta36.60194, epílogo36.60214.|
|Teardown siguiente|No registra entrada ni petición7 después de32.|Finish7 `4c556e`36.72926; no retorna.|Finish7 `4c556e`36.73520; no retorna.|

HOST10 tiene una llamada/retorno/continuación, publicación/consumo1 por peer,
55 handoffs. Los tres completan dos Runtime8. D5B `completionSerial=14`
incluye las dos nuevas invocaciones5/6, frente a12 en A, además de los dos
Ready separados: no son16 barreras diferentes descubiertas por el contador.

H6 sample02:13:42.58862: PC `4a6ab0`, peer1, expected32; owner7912064/main
`4f7fa0`, depth1, waiting3, hold6001.48ms. Clock10567/deadline13127 inmóviles,
cancel0 y gates/ACKs0. Receptor135942208/`4df730`: stage3, wake3320 frente
a3319 readmissions. `hostEarlyQuit32`=1 llamada,0 retorno,0 handoffs.

| Enlace | Antes H RX/hash (H6 línea974) | Después H RX/hash | Consumido / pendiente |
|---|---|---|---|
|H65590 ↔ C1 socket4|5986 /628613951|5992 /4220346719|5986 /6|
|H65591 ↔ C2 socket4|4768 /1013017652|4774 /1026620076|4768 /6|

El append del frame original **`00 04 04 00 20 00`** reproduce ambos hashes
finales; cada TX CLIENT coincide con su RX HOST. Requests, replies y padding
están observados; no se sustituye `04dc2000` de HOST por `04002000` de CLIENT.
Todos los streams siguen Established, error0; transport.dead0.

C1/C2 tienen **2896/479 handoffs R**, request7=0, queued0, callbacks/publicaciones/
respuestas7=0 y relojes nativos que siguen avanzando. Son esperas de petición7
posteriores a un32 ya completado, no el bloqueo de publicación7 anterior a R.
HOST nunca llega a su CALL7: primero debe consumir ACK32, retornar acción4 y
salir por `4c4c9f → teardown`. Hay un bloqueo HOST/receptor32 y una dependencia
de los CLIENTS respecto al siguiente envío HOST, **no un ciclo de ACK32 contra
ACK7 entre máquinas**. Añadir permiso Finish7 otra vez no elimina el primer bloqueo.

## Los contadores no son un inventario de ejecución completo

A: H15/14 scopes; C14/14. B: los tres17/16. Esos totales pertenecen a la tabla
legacy S, que no incluye todos los26 sitios ni cuenta índices de recursos i≥2.
HOST10/11 N tienen contabilidad propia; CLIENT33 y algunos CALL compartidos
tampoco generan scopes legacy válidos. No se concluye que hubo solo12 llamadas
nativas de Loading N3: la secuencia con las ramas observadas tiene14 por VM.

Las historias son acotadas: common recent128/imprime primeros64, R recent96/
primeros48; otros observadores tienen límites propios. Un evento ausente o
`callback=0` fuera de su scope no prueba que no se ejecutó. Los resúmenes
deben cruzarse con callback/request/consume nativos, ordinal y transporte.

## Matriz de transición, rol y cardinalidad

En las columnas N, «H/C» incluye ambos extremos. HARNESS aquí designa evidencia
anterior; **no se reejecutó** para esta auditoría. Las referencias son a los
informes y a sus fixtures/resultados conservados, con el alcance que declaran.

| Transición / rol | N=2 | N=3 | N=4 | N=8 | Pendiente / aceptación |
|---|---|---|---|---|---|
|Create/Join/roles H/C|NET-1/3 HARNESS y SAFARI|NET-4B HARNESS; SAFARI por carrera y sesión identificadas|HARNESS de sesión|HARNESS de sesión|N4/8 usan relay overlay de test; no acceso navegador equivalente.|
|Lobby nombres/slots/opciones/Ready H/C|NET-2A/3, campos y UI seleccionados|NET-4B/C y frontend D1B; sesión coherente|HARNESS frontend/session|HARNESS frontend/session|No todos los bytes de opciones tienen semántica validada, ni todo flujo de menús.|
|Start1/1 H/C|NET-2H/I y Safari|D3 y Safari actual|D2B/D3 HARNESS|D2B/D3 HARNESS|Primer C y segundo C tienen precondiciones distintas; no fabricar Ready.|
|Loading15+i/23+i/31/13/3/4/5/6|HARNESS y Safari|D5B HARNESS; **SAFARI A/B** carrera|Seis componentes HARNESS|Seis componentes HARNESS|Contiguidad/mundo/carga de recursos completa N4/8 NP; custom cars NP.|
|Entrada y conducción sostenida H/C|NET-2Q SAFARI limitada|SAFARI-usuario y mundo/input en A/B|NP|NP|No prueba determinismo, todas las pistas/modos, pérdida o rendimiento8.|
|Esc/Runtime8 H/C|NET-2K/M SAFARI y paired component|E1→E2B; dos pausas B, una A|Guardas/delegación componentes|Guardas/delegación componentes|No harness N-VM con mundo/target que pruebe pausa N4/8.|
|Continue9/reset/1 H/C|NET-2M/N SAFARI y paired component|E3–E10; aceptación comunicada y ciclos E11|Guardas/fallback|Guardas/fallback|Estos seis logs no ejecutan Continue; freeze posterior E11 sigue abierto.|
|Restart10 H/C|Ruta binaria; componente N3 no acredita N2|N HARNESS; **B ACK10/5/6/mundo**, usuario confirma prueba|NP, HOST sin admisión|NP, HOST sin admisión|No todas las reinicializaciones, daños/opciones o repeticiones validadas.|
|Quit Results11 H/C|13B componentes; aceptación completa separada no inferida|N componentes; **A ACK11 y retorno**|NP|NP|Acción5/11 distinta y no cubierta por N.|
|Finish7 tras Results H/C|NET-2P/R HARNESS + Safari|R componente; **A tres retornos**, Results visible comunicado|NP, sin permiso nuevo|NP, sin permiso nuevo|Retiradas/errores de carga/otros padres no cubiertos por A.|
|Results34/35 H/C|BINARIO; no prueba específica nueva|BINARIO; sin ejecución identificada|BINARIO|BINARIO|No afirmar omitidas ni ejecutadas basándose en scope total o pantalla.|
|Summary33 H / C|NET-2S HARNESS; Safari Hot Pursuit con salida asimétrica comunicada|**A H bloqueado / C responden y vuelven al lobby**|NP|NP|Cerrar H N3; después demostrar roster común, UI, Ready y nueva carrera.|
|Quit Main32 H / C|NET-3A paired + Safari, salidas desde ambos roles|**B H bloqueado / C32 retorna**, C7 espera; R sí cede|NP|NP|No extrapolar HOST-exit a CLIENT-exit ni menu principal a lobby preservado.|
|CLIENT abandona en pausa, H+C continúan|Aceptación histórica acotada|E12D–L y aceptación comunicada, primera retirada máquina1|NP|NP|Primera retirada máquina2 por separado; no exigir dos órdenes Continue.|
|Segunda pausa después de retirada|Aceptación propia solo si misma ruta|K/L predicado; resultado positivo del escenario comunicado|NP|NP|Inverse/sucesivas/cancel aún NP; una retirada limpia es el único crédito.|
|CLIENT pierde conexión sin cleanup|Transporte/negativos; carrera completa NP|Transporte/negativos; carrera completa NP|HARNESS transporte test-only|HARNESS transporte test-only|Reset TCP no equivale a retirada EA consumida.|
|CLIENT sale conduciendo/durante Continue/transición|Rutas BINARIO, aceptación parcial según informe|No matriz completa Safari|NP|NP|Faltan muestras por rol, etapa y orden; no trasladar captura en pausa.|
|HOST abandona/cancela / cierre|NET-3A y sesión HARNESS, casos limitados|B detecta32; variantes de cierre no cubiertas|Sesión HARNESS|Sesión HARNESS|Host loss de relay no valida salida nativa de carrera.|
|Rejoin / nueva sesión|NET-3A Safari repetido acotado|Lobby HARNESS; ciclo completo tras A/B aún bloqueado|HARNESS sesión|HARNESS sesión|Identidad puede reutilizarse; no mantener permisos/testigos de sesión vieja.|
|Finalización natural / Hot Pursuit|NET-2Q/P/S y aceptación limitada|No nueva prueba final natural: A es acción3 temprana|NP|NP|Finish7 forzado por menú no valida llegada a meta ni todas las estadísticas.|
|Cinco Continue y bloqueo posterior|No regresión nueva demostrada|E11 Safari:27/27, luego mundo/TCP-consumer paran|NP|NP|Ciclo CS opuesto es hipótesis; P necesita captura fallida causal.|

## Harness y pruebas reutilizables: límites actuales

`tests/net_scenarios.py` selecciona runners existentes y valida evidencias
específicas, no solo exit0. Sus perfiles fijan hashes/binarios; sesiones y
Loading por defecto aún señalan binarios históricos pre-E10, mientras readiness
usa un rebuild E10. No se debe llamar a toda la CLI «baseline actual R».

| Runner/fuente | Ejecuta realmente | No demuestra |
|---|---|---|
|`run-net4a-transport.cjs`|Registro/roles/streams/credit/FIN/reset/rejoin de3 endpoints, payload opaco.|Callback EA, retirada voluntaria o carrera.|
|`run-net4d1-start.cjs` / `tests/net4d1_start.cpp`|Create/Join/Leave/Rejoin originales N2/3/4/8 y continuidad de sesión.|Salida nativa desde mundo o todos los menús.|
|D1B/D2B/D3 readiness|Catálogo/frontend real, Ready widget, `49abd0` completo, receptores y dos1.|Mundo; el nombre del ejecutable `race` no lo crea.|
|`run-net4d5b-loading.cjs` y descendientes|Seis componentes; D5B conserva72/72, configuración2192 bytes, ACK únicos.|Loading gráfico contiguo, conducción, pausa, entrada continua.|
|`run-net2h-paired.cjs`|Barrera/callback/TCP reales en dos VM, CPU/frame y llegada alterada.|Bootstrap completo: parte de estado de sesión y coordinación es fixture explícito.|
|N HOST10/11 y R Finish7 components|Llamadas/teardown originales con frontend y recursos input válidos, ACK/bytes por peer.|Menú Restart/Results completo ni carrera N3 headless.|
|Probes GPU históricos|Contratos, recursos y testigos RGBA comparables con su baseline.|Tres navegadores/race images o paridad Windows.|

`early_race_results`, `client_leaves_race`, `pause_continue`,
`post_continue_freeze` y `full_race` siguen **NOT_REPRODUCIBLE** en E15.
No se ejecutaron aquí para crear archivos de salida adicionales; se inspeccionó
el gate real y su cobertura conservada. Ese estado no se convierte en PASS.

## Evidencia que sigue faltando

1. Prueba componente N3 de Summary33/EarlyQuit32 con la futura política y sus
   guardas; nuevos logs Safari después de aplicarla, no antes.
2. Resultados34/35 y acción5 con contexto/guardas padre y mensajes identificados;
   no hay causa suficiente para corregirlos ahora.
3. Una captura del fallo E11/O con propietarios/etapas P actuales, si reaparece;
   los seis logs de S1 demuestran bloqueos de barrera distintos.
4. Ciclo completo y nueva sesión tras Results/Main N3, finalización natural,
   simetría/retiradas sucesivas y pérdida inesperada en cada etapa.
5. Validación Safari N4/8 y transporte live con esa capacidad. Las pruebas de
   componentes/guardas no la proporcionan ni autorizan ampliar el relay por sí solas.
