# SIM-STUTTER-8 — Promoción de la candidata C

**PROMOVIDO.** La entrada principal responde 307 y sirve la build `nfs3-glide3-fullhd-ipx-main-20261122T024250Z`. La versión operativa anterior, `nfs3-glide3-fullhd-ipx-main-20261121T220745Z`, queda disponible para reversión. [Entrada principal](http://127.0.0.1:8001/nfs3hp.html) · [Nuevo destino versionado](http://127.0.0.1:8001/glide3-main/nfs3-glide3-fullhd-ipx-main-20261122T024250Z/nfs3hp.html) · [Verificación HTTP en servicio](../local/sim-stutter-8-main-promotion/http-live.log)

## Identidad y alcance

Se aplicó `host-range-candidate.diff`, SHA-256 `7d0130b6da4c5a0583d4f17b8b34fb8374e3c4a3a280f9d5394ec5e9c685c510`, de la preview validada `nfs3-glide3-fullhd-ipx-host-range-phase-20261122T011211Z`. Los 12 archivos aplicados coinciden por SHA-256 con el archivo de procedencia de C. Las 320 entradas de fuentes del manifiesto nuevo coinciden con el de C al normalizar el directorio de traducción generado. En comparación con la build principal anterior solo cambian las 11 fuentes de compilación del parche. El duodécimo archivo es el test del control de rangos. [Informe de C](sim-stutter-8-host-client-phase.md) · [Parche exacto](../local/sim-stutter-8/host-range-candidate.diff) · [Huellas de las fuentes aplicadas](../local/sim-stutter-8/candidate-source-sha256.json) · [Identidad de la build de producción](../local/sim-stutter-8-main-promotion/provenance.log)

- `CMakeLists.txt` y `cmake/Web.cmake` contienen la opción y la guarda de la preview C.
- `experiments/modern-glide3/draw_api_impl.h`, `race_clock_bridge.h` y `race_clock_observer.h` seleccionan el muestreo para el HOST IPX Client-Server durante la carrera original.
- `include/lib/memmap.h`, `include/lib/mutex.h`, `include/lib/webperformance.h`, `src/lib/memmap.cpp`, `src/lib/mutex.cpp` y `src/lib/webperformance.cpp` aplican el muestreo al mutex de rangos bajo las condiciones exactas de C.
- `tests/web_range_validation.cpp` conserva el test de la candidata. Este informe es el archivo nuevo visible a Git.

La opción del parche sigue reservada a previews MEMFS. La configuración local de publicación añade `NFS_GLIDE3_HOST_RANGE_TIMING=1` solo al objetivo `nfs3hp` del perfil principal FullHD + IPX, con las comprobaciones de perfil y contadores explícitas. La lista de compilación verifica la definición en sus 116 unidades de traducción y su ausencia en los demás objetivos. El perfil principal conserva el controlador y el namespace `/nfs3-glide3-user`. Su HTML es idéntico al anterior al sustituir el identificador de build. Se conservan el perfil IPX, el relay 8016, el manifiesto del driver, los datos, INPUT-LAG-2, el perfil TCP técnico y el acceso Glide2. [Configuración local reproducible](../local/sim-stutter-8-main-promotion/enable-validated-c.cmake) · [Configuración efectiva](../local/sim-stutter-8-main-promotion/configure.log)

## Compilación y comprobaciones

| Comprobación | Resultado |
|---|---|
| Emscripten Release, objetivo `nfs3hp` | PASS en el directorio nuevo `build/web-main-glide3-fullhd-ipx-s8-v1`. JS y WASM pasan comprobación de sintaxis y validación de módulo. La marca compilada `hostRangeTiming` confirma la inclusión del selector. |
| Integridad y carga HTTP | PASS en preflight y puerto 8001. GET/HEAD de la entrada, redirección versionada, cabeceras de aislamiento y SHA-256 de HTML, JS, WASM, data, símbolos y manifiesto. El alias Glide2 y la preview C siguen accesibles. |
| Safari, carga inicial aislada | PASS con JS, WASM y data recién compilados, contexto aislado y DLL nativa `drivers/nglide/voodoo2a.dll` de 69.120 bytes. Se usó una página de comprobación en un puerto efímero con `noInitialRun=true`, raíz MEMFS y el montaje interno `/proc/self/fd`. El primer comprobador exigía el mismo tipo para ambos montajes y rechazó una carga correcta. Se conservó su traza y se corrigió el comprobador. |

La comprobación del HTML principal se hizo por HTTP. La comprobación de navegador se limitó a cargar los binarios en MEMFS. No se ejecutó el juego ni se abrió ninguna partida, lobby, sesión Create/Join o Ready/Start. Tampoco se ejecutaron benchmarks ni pruebas de conducción. [Compilación](../local/sim-stutter-8-main-promotion/build.log) · [Preflight](../local/sim-stutter-8-main-promotion/http-preflight.log) · [Primer comprobador](../local/sim-stutter-8-main-promotion/initial-load-first.log) · [Carga inicial final](../local/sim-stutter-8-main-promotion/initial-load.json)

## Integridad y reversión

La activación reemplazó únicamente el proceso del servidor HTTP verificado, PID 83106, tras comprobar su ruta, argumentos y ausencia de transferencias activas. El servidor nuevo usa la misma raíz Glide2 y el PID 99834. El relay 8016 conserva el PID 28423. Coinciden las huellas de las builds históricas protegidas, los datos originales EA, los ocho archivos ajenos, HEAD y el índice. Se verificaron los 113 archivos inventariados en 19 directorios de builds, además de nueve artefactos retenidos, 18 archivos originales y las seis copias de la build operativa anterior. [Activación](../local/sim-stutter-8-main-promotion/activation.log) · [Inventario y huellas de la copia](../local/sim-stutter-8-main-promotion/before.json) · [Cotejo final](../local/sim-stutter-8-main-promotion/integrity-final.log)

La build intacta anterior está en `build/web-main-glide3-fullhd-ipx-v1`. Su HTML, JS, WASM, data, símbolos y manifiesto se copiaron por clonación a `local/sim-stutter-8-main-promotion/previous-main` y se cotejaron byte a byte mediante SHA-256. Los guardados permanecen en su namespace original.

Para revertir la ruta desde la raíz del repositorio, esperar a que no haya transferencias web activas y ejecutar:

```sh
python3 -B local/sim-stutter-8-main-promotion/switch-main.py rollback
curl -fsSI http://127.0.0.1:8001/nfs3hp.html
```

La respuesta esperada es 307 hacia `/glide3-main/nfs3-glide3-fullhd-ipx-main-20261121T220745Z/nfs3hp.html`. El controlador verifica ambas builds, identifica el proceso actual y relanza el servidor con la ubicación anterior. Para revertir también los cambios de fuentes, comprobar primero que los 12 archivos conservan las huellas de C y aplicar `git apply --reverse --check local/sim-stutter-8/host-range-candidate.diff` seguido de `git apply --reverse local/sim-stutter-8/host-range-candidate.diff`. La reversión de ruta usa la build anterior ya compilada y es independiente de este paso de fuentes.
