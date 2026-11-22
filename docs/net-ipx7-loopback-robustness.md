# NET-IPX-7 — Primer incremento de robustez IPX en loopback

**PASS de transporte y carga del launcher.** La campaña N=2 ejecutó casos independientes en una sola máquina. Las barreras EA, los créditos, el reloj del mundo y la continuidad tras una desconexión durante la carrera quedan pendientes de evidencia de carrera real. NET-IPX-6 queda aplazado.

## Build y alcance

La entrada principal del puerto 8001 sigue seleccionando `nfs3-glide3-fullhd-ipx-main-20261122T024250Z`. Para los probes se usó el artefacto MEMFS C `nfs3-glide3-fullhd-ipx-host-range-phase-20261122T011211Z`, con SHA-256 WASM `2123f7d93e412bbb27bf7b81a5273e7874c5c06c692373c6b11d4b626ac25b44`. El servidor experimental sirve HTML, JS, WASM, data y símbolos directamente de esa build tras verificar sus huellas. Ajusta solo la URL IPX y la capacidad del manifiesto HTTP en memoria. La configuración de juego sigue siendo FullHD + IPX con INPUT-LAG-2 y SIM-STUTTER-8 C. [Procedencia de C y la principal](sim-stutter-8-main-promotion.md) · [Manifiesto de la preview servida](../local/net-ipx7/served-manifest-final.json)

El laboratorio reutiliza `createRelay` para WebSocket y `createSession` para identidad, fanout y reescritura original de cabecera IPX. El wrapper se instala al construir esa instancia y restaura los exports inmediatamente. El HOST EA permanece en Safari. No se editaron el relay operativo, el juego ni las admisiones VM.

## Punto de inyección

La perturbación actúa **después del encaminamiento IPX y antes de entregar la salida al servidor WebSocket**, por copia destinada a un receptor. Se aplica al segundo nodo abierto hacia el primero. Para la prueba manual se abre primero el futuro HOST y se espera su Ready de launcher antes de abrir el CLIENT. La identidad IPX procede del relay original. EA conserva la asignación de roles. Los perfiles alcanzan cualquier datagrama IPX de esa dirección, tanto unicast como broadcast, incluidos los de descubrimiento y lobby. El sentido HOST→CLIENT, la asignación de nodo de seis bytes y las tramas de control WebSocket pasan por su ruta original.

El perfil por defecto es `control`. `fixed` añade 45 ms **unidireccionales**. En un intercambio ida/vuelta con una única copia afectada, la contribución configurada es 45 ms más la planificación efectiva, sin imponer 90 ms de RTT. `jitter` solicita 10–35 ms por datagrama, calculados como `10 + ((imul(ordinal, 2654435761) ^ 20261122) >>> 0) % 26`. El plazo efectivo se acota por el plazo del datagrama precedente para conservar FIFO. `loss` descarta cada 64.º datagrama, un 1,56 % en la muestra. El caso independiente `burst` descarta los ordinales 9, 10 y 11 de esa conexión. Las pruebas comprobaron contenido y orden de las entregas. El descarte es de datagramas virtuales IPX sobre WebSocket.

El relay experimental publica por nodo y enlace contadores acumulados de recepción, reenvío, pérdida configurada, retención actual y máxima, edad máxima y purga. La salida de un extremo cancela el temporizador de sus enlaces y elimina las colas. El contador de reenvío indica entrega al adaptador WebSocket del relay. El harness además verifica recepción en el WebSocket remoto. Los nodos originales nunca se reutilizan dentro de la misma instancia. Al cerrar ambos endpoints, la asignación de posiciones de la prueba se reinicia para la pareja siguiente. Un reemplazo individual conserva su nueva identidad y sirve como control de reapertura de transporte.

## Resultados ejecutados

Dos endpoints Node con WebSocket real y datos de fixture numerados, sin emular mensajes de EA. Cada perfil usó un relay efímero nuevo y 128 datagramas CLIENT→HOST, alternando unicast y broadcast, más un control inverso HOST→CLIENT que llegó en los cinco casos. Las edades se miden en la cola del relay con un reloj monotónico local. [Resultados completos](../local/net-ipx7/transport-final.log)

| Perfil independiente | Recibidos / entregados / descartados CLIENT→HOST | Pico / final en cola | Tiempo observado en la cola |
|---|---:|---:|---|
| Control | 128 / 128 / 0 | 0 / 0 | Paso directo |
| Retardo fijo | 128 / 128 / 0 | 128 / 0 | 45,96–46,41 ms |
| Jitter, semilla 20261122 | 128 / 128 / 0 | 128 / 0 | 21,13–36,67 ms con FIFO |
| Pérdida baja | 128 / 126 / 2 | 0 / 0 | Descartes 64 y 128 |
| Ráfaga | 128 / 125 / 3 | 0 / 0 | Descartes 9, 10 y 11 |

| Cierre independiente | Resultado observado |
|---|---|
| CLIENT abrupto | Se terminó solo el proceso hijo del fixture, sin cierre WebSocket iniciado por CLIENT. El relay retiró el nodo y su enlace. El envío posterior a su dirección quedó sin ruta. El HOST conservó su WebSocket, sin mensaje de retirada inventado. Un endpoint con dirección nueva pudo comunicarse con él. |
| HOST normal | El WebSocket de HOST cerró con código 1000. CLIENT quedó conectado y el envío a la dirección retirada quedó sin ruta. Se creó un endpoint nuevo y se verificó encaminamiento. |
| Relay detenido | El harness cerró el servidor y destruyó ambos sockets sin handshake WebSocket. Los dos extremos observaron código 1006. El inventario quedó con cero peers y enlaces. Un relay nuevo encaminó una pareja nueva. |
| Purga de cola | Control dirigido de limpieza. Se cerró el destino con un datagrama retenido y se registró una purga y cero pendientes. La dirección de reemplazo solo recibió su propio datagrama. |
| Pareja nueva en el mismo relay | Los nodos nuevos fueron únicos y el perfil fijo volvió a aplicar al primer datagrama del nuevo enlace, con ordinal 1. |

**11/11 pruebas de relay**, incluida la prueba existente de aislamiento y encaminamiento. El componente archivado `web_netipx1_guest_test` también pasó en Node. Verificó imports Winsock/IPX, FIFO de datagramas, peek, truncado, espera VM y comportamiento al cerrar el transporte local. Es un componente con fixtures, independiente de los casos de red anteriores. [Componente WASM y salida](../local/net-ipx7/guest-component-final.log) · [Hashes del componente](../local/net-ipx7/guest-fixture-sha256.txt)

Dos contextos Safari distintos llegaron a `Ready — temporary session` en MEMFS y recibieron nodos IPX distintos del relay aislado. Ambos siguieron en el launcher y se cerraron allí. Los contadores de datagramas de juego permanecieron en cero. [Probe de los dos launchers](../local/net-ipx7/launcher.json) · [Relay durante el probe](../local/net-ipx7/preview-launcher-check.log)

## Diagnóstico y cobertura pendiente

No hubo fallo reproducible en el harness. Hay una distinción relevante para la prueba real. Si un solo peer se retira, el superviviente conserva el WebSocket y el relay descarta por falta de ruta los datagramas a la dirección antigua. Ante la caída del relay se cierran ambos WebSockets y el bridge JS llama a `nfs_ipx_offline`, que marca offline, vacía la cola de salida y despierta esperas locales. Esto especifica el comportamiento de transporte. La detección por EA, el estado de las barreras y ACK, los tiempos exactos de crédito, el reloj y los controles remotos, y la posibilidad de crear o unirse a otra sesión EA corresponden a la prueba real. El harness prueba reapertura de transporte, con identidad nueva y sin replay. C carece de la sonda detallada de créditos de SIM-STUTTER-7. Sus trazas de scheduler y avance del mundo sirven para localizar una espera, pero no para asignar una latencia exacta a cada crédito.

Los resultados son de loopback con N=2. La espera configurada mientras haya cola es esperada en el inyector. Un pendiente que no baja, un cursor EA inmóvil tras drenar la cola o mundos que divergen son observaciones distintas. No se modificó producción ni se atribuyó a EA un bloqueo ni una capacidad de reconexión.

## Única prueba manual preparada

1. Abrir la [preview MEMFS con diagnóstico de entrada y cadencia](http://127.0.0.1:8027/nfs3hp.html?inputAudit=1&stutterAudit=1) en el futuro HOST. Esperar Ready del launcher. Abrir la misma URL en el CLIENT. El perfil activo es **45 ms CLIENT→HOST**, con FIFO y cero descartes configurados.
2. Crear y unir una partida N=2 por Network (IPX). Iniciar una carrera corta. En CLIENT pulsar y soltar el acelerador una vez y comprobar si HOST refleja el neutro. Si se detiene el progreso, conservar la pantalla y los logs en ese punto.
3. Descargar los logs completos de ambos con **Download log** antes de cerrar o recargar. Conservar también el log del relay, que registra tiempo local, identidades y colas. [Log del relay activo](../local/net-ipx7/preview.log)

Reproducción del harness y arranque de la preview desde la raíz, si se vuelve a usar cuando 8027 esté libre:

```sh
../emsdk/node/24.19.0_64bit/bin/node --test tests/netipx1_relay.cjs tests/netipx7_loopback.test.cjs
../emsdk/node/24.19.0_64bit/bin/node tests/netipx7_preview.cjs fixed
```

## Archivos e integridad

Se añadieron `tests/netipx7_loopback.cjs`, `tests/netipx7_loopback.test.cjs`, `tests/netipx7_preview.cjs` y este informe. El probe Safari y las evidencias viven en el directorio ignorado `local/net-ipx7`. Coinciden las huellas de los archivos preexistentes, la build principal, las builds protegidas, los datos originales, los ocho archivos ajenos y el índice. HEAD permanece en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. Los listeners de la principal y del relay operativo siguen con sus mismos PID. Los probes usaron MEMFS. [Integridad final](../local/net-ipx7/integrity-final.log) · [Listeners de loopback](../local/net-ipx7/listeners-final.txt)
