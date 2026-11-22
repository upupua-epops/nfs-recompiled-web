# NET-IPX-4 — Validación IPX Client-Server con tres Safari

**A — Validado.** La candidata final pasó 12 sesiones N=3, tres por operación, y cuatro sesiones de regresión N=2. La política de admisión usa los límites y los índices de EA.

## Punto de partida

Rama `port-web`, HEAD `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` e índice vacío. La referencia binaria es la preview NET-IPX-3 validada para N=2. Las capturas y los resultados de esta etapa están en `local/netipx4-safari-review-v1/`. Se verificaron por HTTP los manifiestos y recursos de las tres builds protegidas antes de empezar. [Validación NET-IPX-3](net-ipx3-safari-n2-race-transitions.md)

## Primer bloqueo del baseline N=3

El HOST y el primer CLIENT completaron Create y Join. Tres ventanas Safari inicializaron runtimes WASM independientes en MEMFS. Los nodos `020000000073`, `020000000074` y `020000000075` fueron asignados por el relay existente en `8016`, con puerto IPX de sesión `0x4000`.

El segundo CLIENT envió el Join original de 140 bytes `7c9224cc` a las 11:50:51.043Z. HOST lo consumió y envió la respuesta original de 36 bytes `619435be`. CLIENT la consumió a las 11:50:51.044Z. Su salida del Join por `0x49e9c2` quedó pendiente. En HOST, la llamada `0x514f4d → 0x4f5130 → 0x51d270` recibió `EAX=0x7a2354` y alcanzó `0x51d601`. El primer CLIENT conservó el lobby previo. Capturas `base-n3-*-join*` y `base-n3-join-late-*`.

`0x51d276` conserva el puntero de entrada en ESI. El gestor escoge un registro libre del arena nativo de siete registros de 108 bytes desde `0x7a22e8`. Tras registrar la conexión, el CALL `0x51d63f → 0x4e7720(1)` espera el siguiente tick original. La guarda IPX de NET-IPX-3 solo reconocía el registro situado en la base, de modo que el siguiente registro quedaba fuera de ese scope. Se valida ahora la dirección, alineación, mapping, descriptor original `+4=0x56ac28` y callback `+0x18=0x4f50b0` del registro que eligió EA. El scope conserva su dirección escalar y comprueba de nuevo el registro al evaluar el poll. También conserva EBP, EAX, FS, pila, tick, propietario de VM, profundidad y contendiente real. [Arena y mapa nativo](net4c-n-player-race-sync-audit.md)

En la candidata `peer-setup`, HOST cedió en el mismo CALL con ESI `0x7a2354`, tick 9128, deadline 9129 y un contendiente real a las 11:55:23.254Z. El segundo CLIENT retornó por `0x49e9c2` a las .609Z. El ensayo A/B confirma que ampliar la identificación del registro nativo permite completar el segundo Join. La prueba Node/WASM ejercitó los slots 0, 1, 2 y 6, validando guardas de callback, argumentos y sustitución de registro.

## Primer bloqueo de Start tras completar Join

A las 11:55:50.827Z, HOST ejecutó `0x49acb1(60,1)` con tres máquinas. Los CLIENTS de índices nativos 1 y 2 publicaron las peticiones y enviaron los ACK originales `1e157f87` y `20cdfb13`. Los dos datagramas de 14 bytes llegaron a HOST entre las .850Z y .856Z. HOST seguía en `0x4a6ab0`, peer 1, profundidad 1 y tres contendientes a las 11:55:51.864Z. Los CLIENTS avanzaron a `0x49acc0(30,1)` y esperaron la siguiente petición en `0x4a6b87`. Capturas `setup-n3-start-*` y `setup-n3-after-start-*`.

El adaptador exigía exactamente dos máquinas antes de muestrear la VM y consultaba el gate, mailbox y puntero fijos del único remoto. El PE usa ESI como cursor de 1 hasta `[0x7a2276]-1` en HOST, comprueba el status `+36` y gate, lee su mailbox, lo limpia en `0x4a6b60` y avanza en `0x4a6b74`. El callback resuelve el índice con `0x4a6650` antes de publicar en `0x4a6c84`. CLIENT espera en el mailbox original del HOST y su índice local procede de `0x7a2278`.

La candidata `native-roster` reutiliza las autorizaciones de CALL de NET-IPX-3. Valida el recuento nativo de 2 a 8 y el índice local, y usa el cursor real del poll HOST para leer el puntero `[0x7a21f0+4×peer]`, gate `[0x7a22ca+2×peer]` y ACK `[0x7a22ba+2×peer]`. Rechaza un registro inválido, inactivo, bloqueado por gate o compartido por dos slots elegibles. Un ACK ya publicado se deja al consumo nativo. En CLIENT se conserva el registro HOST del proveedor y el mailbox de petición existentes. La cardinalidad de las fases indexadas 15 y 23 la informa el bucle original y se verifica contra el ECX salvado por el callee. Las comprobaciones se hacen en cada poll mientras se posee la VM. La retirada gráfica y la readmisión FIFO siguen usando las llamadas existentes.

Las trazas separan publicación y consumo con el índice que el propio PE calcula en EDX. Su presupuesto admite las fases adicionales y las segundas carreras. La política no contiene una alternativa para N=3. La capacidad de ocho corresponde al arena de siete remotos de EA más el HOST. El relay experimental activo admite cuatro endpoints, suficiente para la cobertura de esta etapa.

El valor 3 de `0x7a22e0` identifica la fase nativa de sesión establecida y se conserva en todas las cardinalidades. El recuento procede de `0x7a2276`. En CLIENT, el registro HOST `0x7a22e8` está fijado por el propio callee. Es el destino que carga `0x4a6c2e` al responder. Cada CLIENT conserva su índice local distinto en `0x7a2278`.

En la primera prueba de `native-roster`, las tres máquinas completaron los dos CALL de fase 1, el Loading con fases hasta 17 y 25, y los CALL de entrada al mundo hasta `0x4c64cd` a las 12:00:20.747–752Z. HOST consumió los ACK originales una vez por peer y por invocación en la secuencia de arranque. En pausa y Continue registró consumos 8, 9 y 1 para los dos remotos. Ambas máquinas CLIENT llegaron a `0x4c4c37` a las 12:00:50.472Z y HOST lo hizo a las .474Z. El controlador alternó entradas de acelerador entre las tres ventanas durante 63,618 s. Después comprobó avance de los relojes nativos y presentaciones, con capturas `roster-n3-continue-1-resumed-*`.

En `roster-n3-main-2`, el controlador devolvió `RuntimeError Expected [('main menu', 'multiplayer', 'player1', 'player2')]` al reconocer el texto por OCR. Las tres capturas de esa misma ejecución, anteriores al aviso, muestran Main Menu · Multiplayer Single Race con Player1, Player2 y Player3. Los tres retornaron por `0x4c5573` y el HOST publicó y consumió exactamente un ACK32 y un ACK7 para cada CLIENT. Las capturas posteriores `roster-n3-main-2-late-*` quedaron archivadas. Se verificó la ejecución original con las imágenes y las trazas, sin sustituirla por otra.

## Resultados en Safari

Cada operación usó una partida nueva. Las ventanas ejecutaron instancias WASM propias y el relay les asignó nodos IPX distintos. Los 16 ensayos completaron Create/Join → Ready/Start → Loading → carrera en la candidata final.

| Operación | N=3 | Regresión N=2 | Evidencia nativa y visual |
| --- | --- | --- | --- |
| Escape/Continue | 3/3. 63,618, 63,674 y 63,682 s de conducción. | PASS. 67,098 s. | Una orden Continue. Fases 8 → 9 → 1, retorno al mundo y progreso del reloj y presentación en cada ventana. |
| Restart | 3/3. 63,612, 63,562 y 63,571 s de conducción. | PASS. 67,153 s. | Fases 10 → 5 → 6 y una nueva carrera en todos. La pausa y el Continue posteriores pasaron en cada ejecución. |
| Quit to Race Results | 3/3. | PASS. | Fases 11 → 7, Race Summary, More → Performance y Summary33 al volver al lobby. |
| Quit to Main Menu | 3/3. | PASS. | Fases 32 → 7 y menú multijugador con el roster completo. En la segunda repetición N=3 se contrastó el OCR con las capturas originales. |

Los segundos de conducción miden el intervalo monotónico en que se alternaron entradas reales en las ventanas. El verificador exige publicación y consumo del ACK original por peer dentro de cada transición y confirma la secuencia de Loading. Los tiempos de retornos se encuentran en `safari-final-verification.txt`. Los prefijos `roster-n3-*` y `roster-n2-*` identifican las capturas, las trazas de las ventanas y los resultados del controlador por cardinalidad. No se observaron traps en las transiciones analizadas.

## Pruebas automatizadas

La candidata compiló `nfs3hp` con el SDK Emscripten instalado y pasó los cuatro targets Node/WASM `web_netipx1_guest_test`, `web_config_test`, `web_glide3_threads_test` y `web_vm_admission_test`. El test IPX ejecutó 24 casos de barrera con N=2 y 12 por cardinalidad en N=3, 4 y 8. Entre los controles están el límite del índice nativo, gate y status del remoto real, duplicación de registros, mailbox satisfecho, argumentos y contexto originales. Se verifica también que un gate o ACK de un slot anterior no gobierna el poll de otro remoto. La suite del generador pasó 7/7 y las tres suites de relay pasaron 19/19 en loopback, incluida la entrega IPX entre cuatro endpoints. Las pruebas N=4 y N=8 del adaptador cubren guardas en un fixture WASM. La carrera real de esas cardinalidades queda fuera de la cobertura.

## Preview experimental y reproducción

Abrir la misma URL en tres ventanas Safari independientes. En el menú original, usar Connect Players → Network (IPX). Uno crea la partida con Client-Server y los otros dos se unen mediante Games Available. Ambos CLIENTS marcan Ready y HOST pulsa Start. Para cada operación se parte de un Create/Join nuevo. [Preview MEMFS NET-IPX-4](http://127.0.0.1:8001/glide3-game-preview/nfs3-net-ipx4-native-roster-20261121T115743Z/nfs3hp.html)

El relay existente escucha en `ws://127.0.0.1:8016/netipx1/ipx2`. Su comando desde la raíz es `node experiments/netipx1/relay.cjs ipx2 8016`. Se verificaron por HTTP los cuerpos completos del HTML, JS, WASM y paquete de datos, las cabeceras COOP/COEP, el manifiesto MEMFS y el listado que incluye `drivers/nglide/voodoo2a.dll`. El SHA-256 WASM es `c2badd748b7589205ac8ed439818eae83c82950d5f6f976f1b5573907efa9b2e`. La verificación está en `native-roster-http.log`.

El cambio funcional está en `experiments/netipx1/guest.cpp`. El generador `scripts/prepare-net-ipx2-profile.py` ajusta el presupuesto de diagnóstico. Las pruebas afectadas están en `tests/netipx1_guest.cpp` y `tests/test_net_ipx2_profile.py`. El perfil conserva los paquetes, callbacks, retornos y tiempos originales. La ejecución real de N=4, los abandonos en carrera y la finalización natural quedan pendientes.

## Conservación

Se conservaron los tres manifiestos y los catorce recursos HTTP protegidos de Glide2, Glide3 e IPX N=2. Los nueve elementos del inventario histórico aún presentes tras BUILD-CLEANUP-4 y los ocho archivos ajenos conservaron sus hashes. De 1.726 rutas Git inventariadas al inicio, 1.722 conservaron su hash y cuatro corresponden a los cambios declarados. Este informe es nuevo. HEAD e índice permanecen en el estado inicial y `git diff --check` está limpio.

Se reutilizó un solo directorio de compilación y se conservó la preview final. Se retiraron los seis ficheros de la preview intermedia creada en esta etapa, con su manifiesto, hashes y trazas archivados. El espacio contabilizado por `du -sk` para la compilación, la preview final y las evidencias fue aproximadamente 2,43 GiB. Se cerró la sesión Safari de pruebas y terminó la inhibición temporal de reposo. El servidor y el relay anteriores siguen disponibles.
