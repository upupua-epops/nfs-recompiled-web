# NET-INTEGRATION-1 — Glide3 FullHD con IPX

**La preview unificada MEMFS pasó la validación mínima.** En Safari se comprobó el arranque y la conducción individual, y el recorrido Create/Join → Ready/Start → conducción IPX N=2. Ambos modos se ejecutaron a 1920×1080.

## Base e integración

La integración parte de `port-web` en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, conservando los cambios locales. El perfil FullHD de referencia usa el driver Glide3 1080p, los recursos de cinco niveles de Fog, el launcher Glide3 y el almacenamiento independiente Glide3. NET-IPX-3/4/5 aportan el transporte IPX y las correcciones nativas de Winsock, Join, Loading, ACK y cesión de VM. [FullHD estable](modern-glide3-1080.md) · [NET-IPX-3](net-ipx3-safari-n2-race-transitions.md) · [NET-IPX-4](net-ipx4-safari-n3-scalability-validation.md) · [NET-IPX-5](net-ipx5-safari-n4-validation.md)

| Capa | Integración |
| --- | --- |
| Glide3 y datos | Mismo driver generado, mismo renderer y misma capa de recursos que FullHD. Se incluye el derivado de FullHD que añade los defaults nativos solo cuando falta una configuración válida. Antes del overlay IPX, su única unidad traducida distinta del perfil FullHD es `nfs3hp.20.cpp`. |
| Menú nativo | El paquete incluye una copia derivada de `fedata/menus/connect.mnu`. Se elimina la fila `codelink=tcp` y se coloca la fila `codelink=ipx` en la primera posición. Conserva el callback IPX y `nextmenu=ipx` originales. El empaquetador excluye la copia anterior de esa misma ruta. |
| Transporte, VM y protocolo | `NFS_GLIDE3_IPX=ON` selecciona el adaptador y generador IPX2 existentes y el relay `ws://127.0.0.1:8016/netipx1/ipx2`. Las 11 unidades traducidas IPX se reutilizan con los mismos callsites y guardas. TCP sigue disponible mediante su configuración técnica separada `NFS_NET1`. Ambas pilas son mutuamente excluyentes. |
| Launcher | El handshake IPX arranca desde el launcher existente. El modo individual depende de la preparación del almacenamiento y recursos. Si falla la conexión inicial, aparece un estado de relay no disponible y se conserva el acceso al modo individual. |
| Almacenamiento | Esta preview usa MEMFS. La opción de compilación puede combinarse con `NFS_GLIDE3_PERSISTENT_STORAGE=ON` para conservar el perfil `/nfs3-glide3-user`. La comprobación de dicha combinación fue de configuración y con dobles de almacenamiento. |

La compilación reproducible usa las opciones `NFS3_VARIANT=modern`, `NFS_GLIDE3_GAME_PREVIEW=ON`, `NFS_GLIDE3_IPX=ON`, `NFS_GLIDE3_PERSISTENT_STORAGE=OFF`, `NFS_WEB_API_TESTS=ON`, `NFS_WEB_FLAVOR=glide3-fullhd-ipx`, `CMAKE_BUILD_TYPE=Release` y `WITH_PEDANTIC_FPU=OFF`. Se reutilizaron `build/glide3-graphics-defaults-profile-v1`, `build/modern-glide3-driver-generation-1080-v1` y `local/web-data-glide3-five-fog-v1` como entradas verificadas. El destino de compilación fue `build/web-glide3-fullhd-ipx-v1`. El script de staging usa el Python del entorno `local/modern-tools-py313` y crea una ruta nueva en el servidor existente.

La verificación compara los bytes de las once unidades IPX con los de NET-IPX-5. En ambos paquetes históricos se observó una entrada ausente para `trk002/tr020.qfs` y offsets invertidos en `trk002/tr02.frd`. La compilación actual empaqueta ambos archivos desde los recursos preparados existentes y sus bytes coinciden con ese manifiesto. Entre los recursos comunes cuya comparación era posible, solo difiere `connect.mnu`. [Comparación de traducciones y recursos](../local/net-integration-1/resource-and-translation-compare.txt)

## Compilación y regresiones

| Verificación | Resultado |
| --- | --- |
| Release WASM | Juego y cuatro componentes compilados y enlazados con Emscripten. Advertencias conocidas de memoria creciente con pthreads y del tamaño de los recursos de 458 MB. |
| Paquete HTTP | HTML, JS, WASM, `.data` y símbolos coinciden con el manifiesto y se sirven con COOP/COEP. Almacenamiento temporal y DLL Glide3 incluida. |
| Node/WASM | 4/4 en IPX, configuración, hilos Glide3 y admisión VM. IPX incluye las 60 guardas de N=2, 3, 4 y 8. |
| Python | Perfil IPX 7/7, defaults gráficos 3/3, Fog 4/4, widescreen 5/5. Suite Glide3 con 45 comprobaciones superadas y cinco omitidas por sus fixtures opcionales. |
| Relay | 19/19 entre IPX, TCP y el relay dinámico. |
| Launcher, almacenamiento y fullscreen | Pasaron los tres fixtures de launcher y los contratos controlados de almacenamiento y fullscreen. Con IPX pendiente o rechazado, el fixture temporal habilita Start. El fixture persistente sigue esperando a la restauración sin depender de IPX. |
| Fixture TCP histórico | 13/14. Persiste `test_default_client_is_not_enabled`, que espera un `#endif` literal en un bloque con `#elif`. |

En los fixtures de launcher temporal y persistente, el fallo inicial de sintaxis venía del marcador crudo `@NFS_NETIPX1_SCRIPT@`. Ambos fixtures sustituyen ahora el marcador en sus entornos con dobles y pasan. Las fuentes del controlador de almacenamiento, la implementación IDBFS y la ruta de guardado se conservaron. Todas las pruebas reales de Safari usan MEMFS. [Verificación HTTP](../local/net-integration-1/preview-http.txt)

## Safari

La carrera individual Single Race en Hometown abrió el modo nativo `0x04380780`. El target, el canvas, el drawing buffer y el viewport fueron 1920×1080. La captura tras acelerar muestra 79 km/h, el HUD, el retrovisor y el minimapa. La entrada y salida de pantalla completa mantuvieron el backing a 1920×1080 y cambiaron el tamaño CSS. [Captura individual](../local/net-integration-1/fullhd-single-r2-driving.png) · [Registro de pantalla completa](../local/net-integration-1/fullhd-single-r2-fullscreen.json)

En los dos Safari, Connect Players mostró Network (IPX) como primera fila, con TCP ausente. La primera pulsación de flecha enfocó IPX desde el menú recién abierto. Se seleccionó la fila y el juego original mostró sus menús IPX de creación y búsqueda. En las capturas iniciales del controlador quedaron registrados el diálogo de nombre, una espera demasiado corta para dos muestras activas y un Enter enviado con el menú aún sin foco. La validación final usó la navegación nativa sin alterar la build. [Menú HOST](../local/net-integration-1/provider-menu-r3-player1.png) · [Menú CLIENT](../local/net-integration-1/provider-menu-r3-player2.png) · [Trazas del controlador](../local/net-integration-1/safari-controller.log)

HOST y CLIENT usaron los nodos IPX `0200000000f9` y `0200000000fa`, correspondientes a las máquinas EA 0 y 1. Create, Join y Ready completaron el lobby. Ambos retornaron de Loading por `0x4c64cd` y condujeron con avance del reloj nativo, presentación y backing 1920×1080. HOST publicó y consumió una vez cada uno de los 12 ACK originales de Start y Loading por invocación. Las dos invocaciones de fase 1 se contabilizaron por separado. [Validación Safari](../local/net-integration-1/safari-verification.txt) · [Captura HOST](../local/net-integration-1/fullhd-ipx-n2-r3-driving-host.png) · [Captura CLIENT](../local/net-integration-1/fullhd-ipx-n2-r3-driving-client.png)

La matriz Safari de esta build cubre N=2 y una carrera individual. N=3, N=4, los ciclos avanzados de partida y la persistencia real en Safari quedan para otra fase.

## Archivos

- `CMakeLists.txt` y `cmake/Web.cmake` seleccionan el perfil unificado y generan y empaquetan el menú verificado.
- `scripts/prepare-glide3-ipx-menu.py` deriva la copia a partir del manifiesto de recursos. `scripts/stage-glide3-game-preview.py` verifica la presencia y los bytes del único menú activo y registra el proveedor y la configuración en el manifiesto.
- `experiments/modern-glide3/game_preview.html` desacopla la conexión inicial del arranque individual en el perfil unificado.
- `tests/glide3_temporary_launcher.cjs` y `tests/glide3_persistent_launcher.cjs` resuelven el marcador CMake de IPX en el fixture y prueban los contratos de arranque temporal y restauración con negociación IPX pendiente.

## Preview aislada

Abrir la misma página en dos Safari. En el juego, elegir Connect Players → Network (IPX). Desde HOST, crear una partida Client-Server. Desde CLIENT, entrar con Games Available y pulsar Ready. HOST inicia la carrera. Para probar el modo individual, elegir One Player → Single Race desde Game Setup. [Preview FullHD con IPX (MEMFS)](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-20261121T182624Z/nfs3hp.html)

## Conservación y espacio

HEAD e índice conservan su estado inicial. La comparación de hashes confirmó 1.722 rutas iniciales intactas, incluidas las ocho ajenas, con seis ediciones y dos archivos nuevos descritos arriba. Los manifiestos y recursos de Glide2 Texture Clamp, Glide3 FullHD estable e IPX N=2 validada coinciden por hash y HTTP. Se verificaron también los nueve artefactos del inventario histórico que seguían presentes al inicio. El servidor HTTP 8001 y el relay 8016 permanecen en sus procesos anteriores. [Integridad local](../local/net-integration-1/integrity-after.txt) · [Integridad HTTP](../local/net-integration-1/protected-http-after.txt)

El espacio adicional medido con `du -sk` fue **1.060.948 KiB (1,01 GiB)**. La compilación ocupa 541.408 KiB, la preview servida 489.356 KiB y las evidencias locales 30.184 KiB. La comprobación de configuración persistente está incluida en las evidencias y solo generó archivos de configuración.
