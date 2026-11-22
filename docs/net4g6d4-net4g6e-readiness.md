# NET-4G6D4 — Preparación para NET-4G6E

**REACHABILITY BLOCKED.** Con el core G6B y la fixture E2A observada, el primer fallo de Loading íntegro es `0x431a20 → [0x9ef96c]=0` en las seis VM probadas. El worker de entrada sí obtiene VM en el componente separado, pero la escena y el callback periódico que alimenta el muestreo siguen ausentes. La candidata de adquirir S antes de Input-CS conserva su clasificación de **CONDITIONAL DESIGN** de G6D2. Faltan los testigos nativos que permitirían decidir su seguridad.

[Alcanzabilidad](net4g6d4-input-consumer-reachability.md) · [Pause](net4g6d4-native-pause-witness.md) · [Envío parcial](net4g6d4-native-partial-send-witness.md)

## Resultados

| Capa | Evidencia y resultado |
|---|---|
| Infraestructura | Compilación Node/WASM de los dos ejecutables aislados. El primer build del observador falló porque el accessor guest requería conversión explícita a puntero. Se conservó su log y la segunda generación incorporó únicamente esa corrección. |
| Diagnóstico nativo | **5/5 controles** llegaron al límite definido, con `fullStartComplete=true`. El runner conserva los códigos no cero (**2, 2, 2, 1, 1**). El origen del límite se comprobó antes de comparar locks. |
| Vídeo | El probe de descubrimiento Glide3 devolvió 78 al no verificar contexto. SDL vídeo por defecto salió con 1 por el acceso a `window` ausente. Ambos resultados son diagnósticos del entorno Node disponible. |
| Transporte G6A e histórico | **21/21** con loopback efímero. |
| Componentes G6B | **48/48**, con resultado nativo específico. Incluye los componentes N=2, 3, 4 y 8 y los controles negativos fijados. |
| Políticas dinámicas | **15/15** adicionales en N=5, 6 y 7 para HOST10, HOST11, Finish7, Summary33 y EarlyQuit32. |
| CPU/WASM | **12/12** con binarios existentes. Incluye VM, input, hilos, configuración, almacenamiento, red y guardas. |
| Harnesses G6D3 | **6/6** del componente de transporte y **10/10** intercalados simbólicos. Ambas trazas coinciden byte a byte con las archivadas en G6D3. |
| NATIVE PAUSE REACHED | Pendiente. La ejecución de `0x4c55a0` fue una llamada aislada en el componente 5/6. |
| PARTIAL SEND DURING NATIVE PAUSE | **NOT REPRODUCED**. Se aplicó la regla de parada antes de D1–D5. |
| SAFETY OF CANDIDATE | Sin evaluación nueva sobre el mundo original. |

[Compilación inicial](../experiments/net4g6d4/evidence/build-harness.log) · [Compilación final](../experiments/net4g6d4/evidence/build-harness-v2.log) · [Testigos nativos y códigos](../experiments/net4g6d4/evidence/native-v2/results.json) · [Vídeo](../experiments/net4g6d4/evidence/video-results.json) · [CPU](../experiments/net4g6d4/evidence/cpu/results.json) · [Transporte](../experiments/net4g6d4/evidence/transport/results.json) · [Componentes](../experiments/net4g6d4/evidence/components/results.json) · [N=5/6/7](../experiments/net4g6d4/evidence/middle/results.json)

## Siguiente evidencia necesaria

El entorno para C necesita la vinculación THRASH real, creación de escena, registro del callback periódico y bucle de mundo, con entrada de usuario por la ruta original. El primer éxito debe incluir `0x4c682d` y la procedencia `0x4c4e20` después de Escape. A partir de ahí es posible comprobar la difusión y observar Runtime8 con sus ACK originales. La fase D requiere conservar por conexión el mismo proveedor, un retorno positivo corto, sus stores de pendiente y su vaciado antes de un reintento. La fase E y los cruces local/remoto dependen de esos resultados. Las pruebas GPU, la matriz histórica de Ready completa y las carreras Safari quedaron fuera de esta campaña.

La diferencia demostrada de `SetThreadPriority` identifica un punto de planificación a medir, sin causalidad acreditada sobre el ciclo G6C. El worker se ejecuta en el entorno medido y el Loading aborta antes de que su registro periódico sea aplicable. El grafo conserva ambos órdenes de locks en el PE. Por lo tanto el resultado no justifica cambiar prioridades, introducir otra ventana de VM ni implementar NET-4G6E.

## Archivos y reproducción

- `prepare.py` y `observer.h` derivan una fixture nueva, cotejan los bytes del PE y añaden un máximo de un registro por sitio. Las instrucciones originales, los imports y el controlador se conservan. Se marca de forma explícita cada anclaje ausente del componente.
- `run_reachability.py` reutiliza el runner E2A y el archivado de G6D3. Conserva los logs y resultados completos por máquina en ZIP y devuelve 2 si los controles identifican el bloqueo previsto.
- `video_environment.cpp` ejecuta el descubrimiento WebGL real y, como control separado, la inicialización SDL vídeo. No suministra sustitutos de esos servicios.

Desde la raíz, con un sufijo nuevo para cada ruta de salida.

```sh
source ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache" EM_PORTS="$PWD/local/emscripten-ports"
python3 -B experiments/net4g6d4/prepare.py build/net4e2a-fixture-native-ui-v1 \
  local/web-data-modern/nfs3.exe build/net4g6d4-fixture-repro
emcmake cmake -S experiments/net4e2a -B build/net4g6d4-harness-repro -G Ninja \
  -DNET4E2A_CORE="$PWD/build/web-net4g6b-v1/libnfs_core.a" \
  -DNET4E2A_FIXTURE="$PWD/build/net4g6d4-fixture-repro"
cmake --build build/net4g6d4-harness-repro --target net4e2a_loading -j2
python3 -B experiments/net4g6d4/run_reachability.py build/net4g6d4-harness-repro \
  build/net4g6d4-fixture-repro local/net4g6d4-repro
```

```sh
video_dir="$(mktemp -d)"
em++ -std=c++17 -O2 -pthread -sUSE_SDL=3 -sENVIRONMENT=node -sEXIT_RUNTIME=1 \
  -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sOFFSCREEN_FRAMEBUFFER=1 \
  -Iexperiments/modern-glide3 experiments/net4g6d4/video_environment.cpp \
  -o "$video_dir/video_environment.js"
node "$video_dir/video_environment.js" probe
node "$video_dir/video_environment.js" sdl
```

[Harness y evidencias](../experiments/net4g6d4/) · [Identidad del build y fixture](../experiments/net4g6d4/evidence/fixture-v2.json)

## Integridad

Los cambios de este trabajo se limitan a `experiments/net4g6d4/` y a los cuatro informes. El cotejo de hashes conserva los 1.346 archivos preexistentes rastreados o no ignorados, incluidos G6D3, `AGENTS.md` y las dos pruebas excluidas. Pasaron los hashes de los 114 artefactos protegidos, los ocho archivos ajenos, los ocho logs Safari y su manifiesto y los cinco artefactos servidos de G6B. Se comprobó la presencia de los 52 directorios de preview anteriores. Los builds estables, los guardados y la ruta principal quedaron fuera de las ejecuciones. `git diff --check` y `git diff --cached --check` pasaron y el índice está vacío. HEAD y la referencia local `origin/port-web` coinciden en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. [Huellas de la evidencia preservada](../experiments/net4g6d4/evidence/preserved-artifacts.txt)
