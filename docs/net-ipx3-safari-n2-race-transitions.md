# NET-IPX-3 — Transiciones de carrera IPX N=2 en Safari

**A — Validado.** Nueve sesiones Safari independientes con la candidata final. Restart, Quit to Race Results y Quit to Main Menu completaron tres sesiones cada uno. Escape → Continue funcionó en el control J1 y después de los tres Restart. Se recreó una partida IPX desde las mismas páginas tras una de las salidas al menú.

## Punto de partida y control

Rama `port-web`, HEAD `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, índice vacío y ocho archivos ajenos verificados por SHA-256. Tras BUILD-CLEANUP-4 se comprobaron por HTTP los tres manifiestos y los 14 artefactos seleccionados. Las pruebas parten de `nfs3-net-ipx2-j1-host-continue1-20261121T041441Z`. El mismo servidor escucha en `8001` y el relay IPX en `127.0.0.1:8016`, ruta `/netipx1/ipx2`. [Estado tras la limpieza](build-cleanup-4-report.md) · [Control previo](net-ipx2-j1-safari-join-race-validation.md)

El control `control-j1` usó dos contextos independientes Safari/WASM en MEMFS y seleccionó Network (IPX), Client-Server, en la interfaz original. HOST máquina 0 y CLIENT máquina 1 compartieron el relay, con nodos IPX `02000000004d` y `02000000004e`. Ambos completaron Create/Join, Ready/Start y entraron en carrera. Escape en HOST mostró la pausa en ambos. Una sola orden Continue devolvió a ambos al mundo por `0x4c4c37` a las `05:19:47.698–699Z`. Se comprobó avance de ticks nativos y presentaciones en los dos tras el retorno de fase 1. Las capturas de esta tarea están en `local/netipx3-safari-review-v1/`.

## Restart

En la sesión nueva `baseline-restart`, HOST seleccionó Restart con el control original y confirmó «Restart Race? → Yes». El PE sitúa la acción 2 en el brazo `0x4c58c2` de `0x4c5720`, que llama `0x4c58cc → sub_4a6a10(20,10)` y prosigue por `0x4c58d1`. El CLIENT salta a ese brazo al observar la petición 10 ya publicada.

HOST `02000000004f` envió el datagrama `9ee7110d` de 14 bytes a las `05:22:23.738Z`. CLIENT `020000000050` lo encoló a las `.739Z`, lo leyó en `recvfrom` a las `.741Z` y publicó la petición nativa en `0x4a6ccd` a las `.760Z`. Su respuesta original `6bdea462` se envió a las `.760Z` y llegó a la cola de HOST a las `.761Z`. HOST seguía en `0x4a6ab0`, fase 10, peer 1, dueño `0x4f7fa0`, profundidad 1 y dos contendientes en la muestra de las `.763Z`. No hay consumo de esa respuesta antes de la captura tardía. CLIENT había avanzado a `0x4c6429(90,5)`, primera barrera de reinicialización de inputs, y esperaba la solicitud del HOST.

La candidata `restart10` añade la cesión existente exclusivamente al scope `0x4c58cc(20,10)`, HOST IPX N=2, con la acción 2 capturada desde ESI en el caller. Conserva los chequeos de sesión, conexión, mailbox, CPU/FS/frame, propietario, profundidad 1 y contendientes reales. Reutiliza retirada gráfica y FIFO. Se añadieron puntos pasivos de entrada y continuación para 10, 11, 32 y 7. [Auditoría nativa de las rutas de menú](net4e12m-host-menu-transitions-audit.md)

En `candidate1-restart`, la petición original `c1a14363` llegó y se leyó una vez en CLIENT. El ACK `f3b1a86b` se encoló a las `05:36:11.754Z`, se leyó en HOST a las `.755Z` y el callback publicó la fase 10 en `0x4a6c8b`. Los dos retornaron a `0x4c58d1` y completaron otra vez las fases 5 y 6. Los ACK de esa reinicialización fueron `f9187482` y `a13a2eb3`, respectivamente. Las dos máquinas registraron una nueva sesión de carrera, relojes que volvieron a arrancar, cambios de velocidad y actividad del mundo tras más de 60 segundos de entrada mediante teclado. Una segunda pausa y una sola orden Continue devolvieron a ambos a `0x4c4c37` a las `05:39:08.843Z`. Las capturas `candidate1-restart-restarted-*` y `candidate1-restart-second-*` conservan las observaciones de ambos.

En la candidata final, `final-restart-1` retornó 10 en ambos extremos a las `05:59:03.181–182Z` y las fases 5/6 completaron a las `.203–205Z`. El controlador alternó entradas reales de acelerador durante 67,009 segundos, con ocho turnos por participante. Ambos mantuvieron progreso nativo y presentaciones. La segunda pausa y una sola orden Continue también devolvieron al mundo a los dos.

## Quit to Main Menu

`baseline-main` abrió el selector original «Quit to:», eligió Main Menu y confirmó Yes en «Quit Race?». HOST envió `d49db063` a las `05:27:19.705Z`. CLIENT lo encoló a las `.706Z`, lo consumió a las `.712Z`, publicó la petición 32 en `0x4a6ccd` y respondió `ce73b42e` a las `.719Z`. HOST encoló la respuesta a las `.720Z`. A las `.729Z` seguía en `0x4a6ab0`, fase 32, dueño `0x4f7fa0`, profundidad 1 y dos contendientes. CLIENT pasó a `0x4a6b87`, fase 7, a las `.842Z`. La petición 7 del HOST todavía no existía.

El sitio nativo de acción 4 es `0x4c590c(20,32)`, con continuación `0x4c5911`. Se añade una cesión HOST IPX N=2 para ese sitio y acción, con las mismas guardas de la fase 10. La traza de handoffs admite el índice 32. La fase 7 queda en observación hasta comprobar la llegada de su petición original.

En `candidate2-main`, el HOST leyó `8e1f4622` una sola vez a las `05:41:18.273Z`. El callback publicó 32 y HOST lo consumió antes de que ambos retornaran a `0x4c5911`. HOST envió Finish7 `fb813ac8` a las `.412Z`. CLIENT lo leyó a las `.416Z`, publicó 7, emitió `e391775a` y retornó por `0x4c5573` a las `.423Z`. HOST encoló esa respuesta a las `.424Z`, pero seguía en `0x4a6ab0` a las `05:41:19.380Z`, con profundidad 1 y tres contendientes. Las retransmisiones ya aparecen como llamadas guest a `sendto` del CLIENT, sin lectura del HOST. Se habilita también el lado HOST del mismo scope Finish7, con las guardas HOST existentes de peer, gate, arena y ACK pendiente. Las dos direcciones quedan limitadas a `0x4c556e(120,7)` en IPX N=2.

`candidate3-main-1` y `final-main-1` completaron 32 → 7 y mostraron **Main Menu · Multiplayer Single Race** con los dos jugadores de la sesión. La orden Quit to Main Menu retorna a ese menú multijugador. Esc desde allí abre otro diálogo, «Disconnect?». Al confirmarlo HOST pasó a Game Setup y CLIENT recibió el aviso nativo Connection Lost. El OCR de `final-main-1` reconoció los botones de Game Setup, pero leyó mal su título y no siguió navegando. Se conserva como fallo del control de UI en la etapa posterior a la salida, con los retornos de 32 y 7 ya comprobados.

En `final-main-3` ambos menús volvieron a responder. HOST eligió Disconnect y creó otra partida desde Connect Players → Network (IPX) → Create Game. Al volver a Connect Players, el menú original conservó el nombre y abrió la selección de proveedor directamente. CLIENT volvió a Games Available, descubrió la nueva partida y se unió. A las `06:15:01.473Z`, HOST recibió el nuevo Join de 140 bytes `726e4800` en el socket `0x4005`. La respuesta original de 36 bytes `84e100b5` llegó a CLIENT a las `.475Z`. `0x49e9c2` confirmó la entrada de CLIENT al lobby a las `.836Z`. Las capturas `final-main-3-new-lobby-*` conservan ambos rosters y un solo arranque por ventana. Se mantuvieron las mismas páginas y el mismo relay. La selección de los menús posteriores a Disconnect se completó mediante teclas de Safari tras corregir el reconocimiento del paso que conserva el nombre.

## Quit to Race Results

La primera navegación dejó visible «Quit Race?» sin confirmar y se conservó como control de la interfaz. En una sesión independiente, `baseline-results-v2` eligió Race Results y confirmó Yes. HOST envió `778a2109` a las `05:29:43.851Z`. CLIENT encoló la petición a las `.852Z`, la leyó a las `.856Z`, publicó la fase 11 y respondió con `85d7c47b` a las `.878Z`. HOST encoló ese datagrama a las `.879Z`, con su hilo `0x4f7fa0` reteniendo la VM en `0x4a6ab0`, profundidad 1, fase 11. El siguiente tramo del CLIENT fue el poll de fase 7 a las `05:29:44.001Z`.

La acción 3 usa `0x4c594c(20,11)` y continúa en `0x4c5951`. Se añade solo el scope HOST IPX N=2 con ESI 3. El CALL de acción 5 en `0x4c5991(20,11)` sigue fuera de admisión. La build `menu-10-11-32` reúne los tres cambios después de reproducir independientemente sus esperas y comprobar las respuestas originales en cola.

`candidate1-results` se detuvo inicialmente en el reconocimiento OCR del nombre de la partida. La captura mostraba la partida seleccionada y Join resaltado. Se completó el Join con el teclado en los mismos contextos. La secuencia `candidate1-results-v2` confirmó el retorno de 11 por `0x4c5951` en ambos extremos a las `05:33:56.632–633Z`. CLIENT llamó `0x4c556e(120,7)` a las `.764Z`. HOST entró por el mismo CALL a las `.771Z` y emitió `85a17b7e`. CLIENT encoló la petición a las `.772Z` y siguió en `0x4a6b87` con profundidad 1 y dos contendientes. HOST esperaba en `0x4a6ab0`. CLIENT retenía la VM antes de publicar la petición y generar su ACK. La build `client-finish7` añade el scope exacto de fase 7 inicialmente para CLIENT, manteniendo la comprobación de pendiente y sin habilitar otras esperas.

`candidate3-results-1`, con Finish7 bilateral, mostró Race Summary en ambos. Los dos jugadores aparecen con el resultado nativo «Aborted». More abrió las estadísticas Performance en cada extremo. HOST consumió `3dd5aa5a` (ACK11) y `524052eb` (ACK7) una vez cada uno, y los dos retornaron por `0x4c5573`. La acción adicional de salir de Results, Esc → «Quit Race?» → OK, abrió una nueva espera de fase 33. A las `05:50:50.717Z` HOST envió `b897c87d`. CLIENT leyó la petición, publicó 33 a las `.718Z` y emitió `fee83478` a las `.729Z`. HOST mantuvo la VM en `0x4a6ab0` con profundidad 1 y dos contendientes y no leyó la respuesta encolada. El menú quedó en el diálogo.

El helper original `0x44e4c0` exige modo multijugador (`[0x6fd3b0] > 1` signed), sesión activa y cancelación a cero. HOST llama `0x44e4f4 → sub_4a6a10(40,33)` y continúa en `0x44e4f9`. CLIENT sigue la rama original `0x44e4fc → sub_4a65e0`. La candidata `summary33` envuelve únicamente el CALL HOST en la traducción del perfil IPX, comprueba también el modo multijugador al evaluar el poll y deja intacto el tramo CLIENT. CMake incorpora la unidad `nfs3hp.15.cpp` solo al generador de este perfil. El callback y el consumo originales se observan en `0x4a6c8b` y `0x4a6b60`. [Callsites auditados en el PE](net4s1-native-barrier-inventory.md)

En `final-results-1` el HOST entró por `0x44e510 → 0x44e4f4`. La petición `7540f810` y la respuesta `d05006df` recorrieron el relay y las dos colas. El HOST leyó el ACK a las `05:55:00.097Z`, lo publicó y lo consumió una vez, y retornó a `0x44e4f9` a las `.098Z`. Las dos capturas muestran el menú multijugador y los dos jugadores tras salir de Results. CLIENT retransmitió el datagrama una vez a las `.347Z`. El segundo `recvfrom` de HOST quedó en la capa de transporte y no se observó otra publicación ni consumo del ACK lógico de esa fase.

## Repetibilidad Safari

Cada fila abrió dos contextos MEMFS nuevos, con nodos IPX distintos. Se completaron Create/Join, Ready/Start y entrada en carrera antes de usar el menú original. El tramo de conducción alternó el acelerador real entre los participantes. Sus duraciones se midieron en el controlador con reloj monotónico. Los ticks, las presentaciones y el HUD de cada ventana se conservaron con las capturas. En las nueve transiciones las respuestas originales se publicaron y se consumieron una vez por fase en HOST. Los datagramas retransmitidos por IPX se distinguieron de las publicaciones del callback.

| Sesión | Fases observadas | Resultado |
| --- | --- | --- |
| `final-restart-1` | 10 → 5 → 6 | Nueva carrera en ambos. 67,009 s de conducción y retorno tras Continue a las 06:00:57.604–605Z. |
| `final-restart-2` | 10 → 5 → 6 | Nueva carrera en ambos. 67,138 s de conducción y retorno tras Continue a las 06:09:05.517–518Z. |
| `final-restart-3` | 10 → 5 → 6 | Nueva carrera en ambos. 67,151 s de conducción y retorno tras Continue a las 06:20:58.930–931Z. |
| `final-results-1` | 11 → 7 → 33 | Race Summary y Performance operativos en ambos. Vuelta al lobby a las 05:55Z. |
| `final-results-2` | 11 → 7 → 33 | Race Summary y Performance operativos en ambos. Vuelta al lobby a las 06:03Z. |
| `final-results-3` | 11 → 7 → 33 | Race Summary y Performance operativos en ambos. Vuelta al lobby a las 06:17Z. |
| `final-main-1` | 32 → 7 | Menú multijugador con ambos jugadores. El control por OCR se detuvo tras Disconnect. |
| `final-main-2` | 32 → 7 | Menú multijugador con ambos jugadores. Se conservó el fallo de navegación del controlador tras Disconnect. |
| `final-main-3` | 32 → 7 | Menú multijugador con ambos jugadores. Create/Join de otra partida en las mismas páginas a las 06:15Z. |

`validation/safari-final-native.txt` recoge los tiempos de CALL, retorno y siguiente hito por máquina. Los ficheros `final-*-menu-later-*.json` contienen las trazas completas de las ventanas en el instante de captura, sujetas a los límites existentes de retención. Los `*.png` documentan el selector, la confirmación y las pantallas resultantes. No se observaron traps durante las nueve transiciones.

## Regresiones automatizadas

| Prueba | Resultado comprobado |
| --- | --- |
| CMake/Ninja/Emscripten, perfil Modern Glide3 IPX en MEMFS | Compilación de `nfs3hp` y de los cuatro targets WASM. Se reutilizó `build/web-netipx3-iterative`. |
| `python3 -B tests/test_net_ipx2_profile.py` | 7/7. Comprueba anclas, envoltura del CALL y conservación del sitio de acción 5. |
| `web_netipx1_guest_test` en Node/WASM | PASS. Admisiones de 10/11/32/33 HOST y 7 en ambos roles, con negativas de sitio/argumentos, acción, modo de Summary33, fase de mailbox, rol y cardinalidad. Comprueba pila, propiedad y admisión efectiva del contendiente FIFO. |
| `web_config_test`, `web_glide3_threads_test`, `web_vm_admission_test` en Node/WASM | 3/3. ABI de configuración, hilos/lease gráfica y FIFO de VM. |
| `node --test tests/netipx1_relay.cjs tests/net4g6a_relay.cjs tests/net1_relay.cjs` | 19/19 en loopback. |
| `tests/test_net1_profile.py` y `tests/glide3_temporary_launcher.cjs` | Fallos preexistentes reproducidos. El primer fixture espera un `#endif` literal y el segundo ejecuta la plantilla con `@NFS_NETIPX1_SCRIPT@` sin resolver. El HTML empaquetado sí carga IPX. |

Se conserva el fallo intermedio de la prueba WASM del scope bilateral. El semáforo de observación de tickets se señala antes de liberar el mutex de metadatos y el predicado real utiliza una lectura no bloqueante. La prueba ahora confirma el ticket con `waitingCount()` tras el semáforo, sincronizando esa liberación en el fixture. Los puntos de control y las exigencias del código de producción permanecen iguales. La recompilación del test y las cuatro ejecuciones Node/WASM pasaron. Compilaciones, resultados y fallos en `local/netipx3-safari-review-v1/validation/`.

## Preview

[Abrir NET-IPX-3 en Safari](http://127.0.0.1:8001/glide3-game-preview/nfs3-net-ipx3-summary33-20261121T055201Z/nfs3hp.html). Ambos jugadores usan esa URL y el menú **Network (IPX)**. Uno elige Create Game → Client-Server y el otro Games Available → Join Game.

El relay utilizado ya estaba disponible en `127.0.0.1:8016` (`/netipx1/ipx2`). Su comando desde la raíz es `node experiments/netipx1/relay.cjs ipx2 8016`. El perfil se compiló con NETIPX1 y NETIPX2 activos, TCP experimental desactivado y almacenamiento MEMFS temporal sin raíz IDBFS. Las respuestas completas de HTML, JS, WASM y datos coinciden con los hashes del manifiesto. El paquete contiene `drivers/nglide/voodoo2a.dll` y Safari inicializó menús y carreras con ese paquete. Los hashes y las cabeceras COOP/COEP se comprobaron en `validation/summary33-http.log`.

## Archivos y límites

- `experiments/netipx1/guest.cpp` incorpora scopes para HOST 10/11/32/33 y Finish7 en ambos roles, con los argumentos y el contexto de cada espera. Todos reutilizan las guardas IPX N=2 y la retirada gráfica y readmisión FIFO existentes.
- `scripts/prepare-net-ipx2-profile.py` fija los CALL originales por encoding y añade observación acotada. `CMakeLists.txt` añade una sola unidad a la generación IPX para observar Summary33.
- `tests/netipx1_guest.cpp` y `tests/test_net_ipx2_profile.py` comprueban guardas, readmisión y anclas de la traducción. Este informe registra el contraste con las sesiones reales.
- La cobertura consta de sesiones locales de dos participantes IPX en Safari con Hometown, dos vueltas y Corvette. Quedan fuera la finalización natural, otras pistas, N=4, la ejecución entre máquinas físicas y la paridad gráfica completa.

## Conservación y espacio

Las tres builds de partida conservan sus tres manifiestos y los catorce artefactos HTTP verificados. Los nueve artefactos aún presentes del inventario histórico de 114 tras BUILD-CLEANUP-4 y los ocho archivos ajenos coinciden por SHA-256. El inventario inicial de esta tarea abarcó 1.725 rutas Git, incluidas las no ignoradas sin seguimiento. De ellas, 1.720 conservan su hash, cinco corresponden al cambio autorizado y el informe es nuevo. HEAD sigue en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` sobre `port-web`, con índice vacío y `git diff --check` limpio.

El espacio adicional contabilizado al final fue de **2,00 GiB** según `du -sk`. La compilación reutilizada ocupa 548.648 KiB, la preview final 489.356 KiB y las evidencias 1.063.260 KiB. Se retiraron exclusivamente los 24 archivos de las cuatro previews intermedias de NET-IPX-3, con sus manifiestos y trazas archivados. `validation/retired-previews.txt` conserva las rutas exactas. Se cerró la sesión WebDriver de la tarea y terminó su aserción temporal de reposo. El servidor y el relay preexistentes siguen disponibles.
