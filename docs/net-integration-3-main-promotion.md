# NET-INTEGRATION-3 — Glide3 FullHD + IPX en la ruta principal

**Estado: PROMOVIDO.** La build principal se compiló desde las fuentes de `port-web`, con los recursos verificados de la preview aceptada. La ruta principal está activa en el puerto 8001. [Comprobación HTTP posterior a la activación](../local/net-integration-3/http-live.log)

## Rutas y alcance

| Ruta | Build y uso |
|---|---|
| [Entrada principal](http://127.0.0.1:8001/nfs3hp.html) | Antes entregaba directamente Glide2 Texture Clamp, `nfs3-modern-texture-clamp-20261029T025113Z`. Con la promoción, responde 307 hacia la build FullHD + IPX. |
| [Destino versionado](http://127.0.0.1:8001/glide3-main/nfs3-glide3-fullhd-ipx-main-20261121T220745Z/nfs3hp.html) | Build principal `nfs3-glide3-fullhd-ipx-main-20261121T220745Z`, en `build/web-main-glide3-fullhd-ipx-v1`. Sus recursos se resuelven bajo el mismo prefijo versionado. |
| [Glide2 Texture Clamp](http://127.0.0.1:8001/nfs3hp.html?profile=glide2) | Acceso directo a la build original y sus recursos, con su comportamiento de almacenamiento. |
| [Preview MEMFS](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-vertex-layout-20261121T214638Z/nfs3hp.html) | Preview aceptada que se utilizó para los smoke tests. |

Connect Players muestra Network (IPX) primero. El menú empaquetado conserva el callback original IPX y omite la fila TCP. Los roles se eligen en los menús de Create Game y Games Available. El relay existente sigue en `ws://127.0.0.1:8016/netipx1/ipx2`. TCP se conserva como perfil técnico separado de compilación con `NFS_NET1=ON`, `NFS_GLIDE3_GAME_PREVIEW=ON`, `NFS_GLIDE3_IPX=OFF` y `NFS_GLIDE3_PERSISTENT_STORAGE=OFF`.

El manifiesto compara las fuentes de los dos builds. Las diferencias de contenido se limitan a `cmake/Web.cmake`, la plantilla del launcher y el empaquetador. Coinciden el paquete completo `.data`, el manifiesto de driver, la integración del juego y los metadatos IPX. La build principal reutiliza el drenaje local de `experiments/netipx1/guest.cpp` y el overlay original de `scripts/prepare-net-ipx2-profile.py`, incluido el fast path de INPUT-LAG-2. El contrato de vértices de SIM-STUTTER-4 también coincide por hash. Se conservan las fuentes y las guardas de VM/FIFO, física, temporización, ACK, orden IPX y finalización EA. [Unificación inicial](net-integration-1-fullhd-ipx.md) · [Drenaje IPX](input-lag-2-ipx-host-drain.md) · [Equivalencia del layout](sim-stutter-4-render-optimization.md)

## Persistencia

La build principal usa `/nfs3-glide3-user`, el perfil Glide3 existente, con el mismo controlador, esquema, restauración previa a Start y confirmación de guardado. Glide2 conserva `/nfs3-user`. Los perfiles no se importan entre sí y una reversión de URL no afecta ninguno. La activación y verificación de producción se hacen mediante HTTP, sin ejecutar el launcher persistente en el navegador. Los smoke tests Safari se ejecutaron en la preview MEMFS. En las dos instancias IPX se verificaron los montajes de raíz y `/proc/self/fd`, la ausencia de montajes IDBFS y de bases abiertas por el controlador. No se leyó ni se escribió almacenamiento privado durante la validación. [Perfil Glide3](modern-glide3-persistence.md) · [Capturas de validación local](../local/net-integration-3/safari-smoke-n2.log)

## Cambios y despliegue

- `scripts/serve-web.py` admite `--main-build`. Comprueba perfil, almacenamiento, proveedor, relay y hashes antes de abrir el puerto. La entrada usa una redirección sin caché. Bajo el prefijo nuevo solo se entregan los archivos de juego, símbolos y manifiesto. El directorio legado y las URLs de las previews conservan su resolución anterior.
- `scripts/stage-glide3-game-preview.py` añade `--main-manifest` para escribir en el directorio de compilación separado. El modo principal evita duplicar por staging el paquete de datos de 480.371.443 bytes. El directorio nuevo ocupa aproximadamente 532 MiB con los componentes WASM y los archivos de compilación.
- `cmake/Web.cmake` y `experiments/modern-glide3/game_preview.html` identifican el launcher principal de FullHD + IPX. Reutilizan el launcher y perfil persistente existentes.
- `tests/test_serve_web_main.py` comprueba selección, GET/HEAD, coherencia de una versión, alias Glide2, protección de archivos ajenos a la publicación y retorno al servidor legado. `README.md` enlaza esta guía.

Se compiló en Release con Emscripten, `NFS3_VARIANT=modern`, `NFS_GLIDE3_GAME_PREVIEW=ON`, `NFS_GLIDE3_IPX=ON`, `NFS_GLIDE3_PERSISTENT_STORAGE=ON`, `NFS_WEB_FLAVOR=glide3-fullhd-ipx-main`, `NFS_WEB_PERFORMANCE=ON`, `NFS_WEB_API_TESTS=ON` y `WITH_PEDANTIC_FPU=OFF`. Las tres entradas fueron `build/glide3-graphics-defaults-profile-v1`, `build/modern-glide3-driver-generation-1080-v1` y `local/web-data-glide3-five-fog-v1`. El manifiesto se creó con este comando desde la raíz.

```sh
local/modern-tools-py313/bin/python3 -B scripts/stage-glide3-game-preview.py \
  --main-manifest --build build/web-main-glide3-fullhd-ipx-v1 \
  --served-directory build/web-modern-texture-clamp
```

Se reinició únicamente el servidor web original, con el mismo script, puerto y directorio legado. El proceso 16767 fue sustituido por el 83106 después de comprobar la identidad del listener y la ausencia de transferencias activas. El relay IPX conservó su PID 28423. Su inicio con la promoción utiliza este comando. [Activación](../local/net-integration-3/activation.log)

```sh
python3 -B scripts/serve-web.py --directory build/web-modern-texture-clamp \
  --main-build build/web-main-glide3-fullhd-ipx-v1
```

### Reversión

Para usar Glide2 en una pestaña, basta el alias `?profile=glide2`. Para revertir la ruta principal de forma global, cerrar las pestañas de juego después de confirmar guardados normales y ejecutar desde la raíz `python3 -B local/net-integration-3/switch-main.py rollback`. El script comprueba el PID registrado, los argumentos, el directorio de trabajo y la ausencia de descargas activas antes de detener el listener identificado. Relanza `scripts/serve-web.py` con `--directory build/web-modern-texture-clamp` y sin `--main-build`. El relay 8016 continúa ejecutándose. Comprobar con `curl -fsSI http://127.0.0.1:8001/nfs3hp.html` que responde 200, con `X-NFS-Build-ID: nfs3-modern-texture-clamp-20261029T025113Z` y sin `Location`. Se conservan los archivos de ambas builds y los dos perfiles de guardado.

## Verificación

| Área | Resultado |
|---|---|
| Compilación WASM | PASS, juego FullHD + IPX principal y cinco componentes. |
| VM/FIFO, IPX y entrada | PASS en `web_vm_admission_test`, `web_netipx1_guest_test`, `web_pause_input_test`, `web_glide3_threads_test` y `web_config_test`. Reloj EA nativo PASS. |
| Relay y launcher | 23/23 de relay, 5/5 de launcher y captura, 7/7 de perfil IPX y 5/5 de logs de carrera. Persistencia del launcher probada con dobles. |
| TCP separado | Configuración actual aceptada por CMake y componente WASM Winsock compilado y ejecutado. El fixture histórico sigue en 13/14 por su expectativa literal de `#endif` en un bloque `#elif`, igual que NET-INTEGRATION-1. |
| Rutas | 3/3 pruebas de la nueva selección y de rollback. En preflight y en 8001 se verificaron el 307, los tamaños y SHA-256 de HTML, JS, WASM, data, símbolos y manifiesto, las cabeceras COOP/COEP, el alias Glide2 y el acceso a la preview existente. |
| WebGL2 | 7/7 probes técnicos en Safari. El probe de dibujo produjo los mismos 1.228.800 bytes RGBA de referencia de 640×480. SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. |
| Safari single-player | La preview MEMFS alcanzó el mundo con el driver Glide3 a 1920×1080, avanzó bajo entrada y mantuvo el backing al entrar y salir de fullscreen. HUD, minimapa y retrovisor en la captura de carrera. |
| Safari IPX N=2 | Dos instancias MEMFS independientes completaron Create/Join, Ready, Start y Loading y condujeron a 1920×1080. El HOST publicó y consumió los 12 ACK originales. La aceleración, el freno y la dirección del cliente volvieron a neutro en el mundo del HOST en 74,60–97,58 ms, sin reactivación durante los 2,14–2,15 s observados después de soltar cada eje. |

Se conservaron dos fallos de la inspección transitoria del controlador Safari. El primero consultaba un campo `FS.filesystems` que esta compilación no exporta. El segundo exigía el mismo tipo de filesystem para todos los montajes e incluía por error `/proc/self/fd`. Ambos recorridos habían alcanzado single-player y fullscreen. La comprobación final usa los montajes efectivos y los handles IDBFS. También se conservó el rechazo inicial del manifiesto previo al etiquetado final, corregido al volver a generar el manifiesto de la candidata. [Trazas de entrada](../local/net-integration-3/releases.txt) · [HTTP previo](../local/net-integration-3/http-preflight-final.log) · [Fixture TCP histórico](../local/net-integration-3/tcp-profile.log)

## Integridad

Las huellas anteriores y posteriores coinciden para las builds Glide2 Texture Clamp, Glide3 FullHD del 2 de noviembre e IPX N=2 `nfs3-net-ipx2-j1-host-continue1-20261121T041441Z`. También coincidieron las demás builds inventariadas, los ocho archivos ajenos y los nueve artefactos aún protegidos tras BUILD-CLEANUP. HEAD sigue en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`, el índice es idéntico por hash y los 1.731 archivos preexistentes ajenos al diff de promoción conservan sus bytes. Sin staging, commit, push ni limpieza. [Comprobación de integridad](../local/net-integration-3/integrity-after-activation.txt)

## Límites

- Persisten tirones visuales ocasionales. La mejora local de vértices mantiene la equivalencia comprobada y la irregularidad global sigue abierta.
- La persistencia real de extremo a extremo en Safari sigue sin certificación. Esta promoción preserva los namespaces y controladores existentes y la validación de navegador se hizo en MEMFS.
- N=5–8 y conexiones entre ordenadores físicos quedan pendientes. Se reutilizó la aceptación funcional existente. Esta fase probó una sesión N=2 y el modo individual y no ejecutó una finalización natural.
