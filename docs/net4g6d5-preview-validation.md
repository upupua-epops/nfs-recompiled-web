# NET-4G6D5 — Validación de preview Glide3

**PREVIEW READY.** Esta aceptación cubre el paquete servido y el arranque técnico de un Safari. La prueba de carrera N=4 queda pendiente.

- [Abrir preview Glide3 MEMFS](http://127.0.0.1:8001/glide3-game-preview/nfs3-net4g6d5-pause-lock-witness-20261120T011644Z/nfs3hp.html)
- Build `nfs3-net4g6d5-pause-lock-witness-20261120T011644Z`. WASM SHA-256 `eb142550e7f3a5dc0adc2d9f4c4e4b98a8109e617e1903bf23b0b8c7601ba53f`.
- Relay `ws://127.0.0.1:8014/net1`, capacidad experimental 2–8. El juego selecciona la cardinalidad nativa. Roles automáticos y almacenamiento MEMFS temporal.

## Pruebas

| Comprobación | Resultado |
|---|---|
| Build | Compilación y enlace completos. Perfil nuevo derivado de G5C, con 37 anclajes cotejados. |
| Componentes | **48/48** G6B y **15/15** para N=5/6/7, con las fixtures fijadas y sus afirmaciones nativas. |
| Transporte | **21/21** G6A y legados. Relay 8014 activo, ocho registros neutrales con direcciones distintas y rechazo HTTP 503 del noveno. |
| CPU/WASM | **12/12** con probes existentes. |
| Unidad del observador | **PASS**. Retención 48, sobrescritos 3, una lectura incoherente detectada, secuencia, ID de operación y generación conservados en el formato y publicación desactivable. La fixture alimenta metadatos diagnósticos. Las generaciones vivas y el enlace provider/worker se validarán con la sesión real. El primer enlace del test aislado omitió el core (símbolo `pauseaudit::entry`), quedó archivado y pasó al enlazar el core del build. |
| Equivalencia de fuente | **PASS**. Retirar exclusivamente observadores y exports nuevos recupera el perfil G5C byte a byte, incluidas las llamadas a callbacks y sus guardas. |
| GPU | **7/7** probes técnicos con el artefacto gráfico fijado de G6B. RGBA 640×480 idéntico al baseline, 1.228.800 bytes, SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. |
| Paquete y HTTP | **5/5** artefactos cotejados con el manifiesto por HTTP con COOP/COEP. `voodoo2a.dll`, `glide3x.dll` y `thrash.ini` verificados en el paquete. HTML y manifiesto de la ruta principal conservados. |
| Safari técnico | WebGL2, MEMFS, testigo D5 activo, binding real de `voodoo2a.dll`, DllMain retornó 1 y se alcanzó la entrada original `0x4f7fa0`. La introducción llegó a 75 presentaciones. Se pulsó solo Start de la página. |

[Build](../experiments/net4g6d5/evidence/build.log) · [Componentes](../experiments/net4g6d5/evidence/components/results.json) · [N=5/6/7](../experiments/net4g6d5/evidence/middle/results.json) · [Transporte](../experiments/net4g6d5/evidence/transport/results.json) · [CPU](../experiments/net4g6d5/evidence/cpu/results.json) · [GPU](../experiments/net4g6d5/evidence/gpu.log) · [HTTP](../experiments/net4g6d5/evidence/http-artifacts.json) · [Safari](../experiments/net4g6d5/evidence/startup-result.json)

## Captura manual

Abrir la misma URL en cuatro ventanas Safari independientes, sin `netRole`. Iniciar el juego. En HOST, Create Game → Client-Server. En los tres CLIENTS, Join Game → TCP/IP `10.0.0.1`. Completar Ready y Start.

1. **A, primera carrera.** Conducir, pulsar Escape una vez en HOST y observar Pause. Seleccionar Continue si el menú responde.
2. **B, segunda carrera tras Restart.** Partir de una carrera y elegir Restart desde HOST. En la segunda carrera conducir y pulsar Escape una vez en HOST.
3. **C, segunda carrera desde Results.** HOST Quit Race → Race Results. Regresar al lobby, Ready/Start, conducir en la segunda carrera y pulsar Escape una vez en HOST.

Si una sesión contiene la evidencia decisiva, guardar esa captura antes de iniciar otra. Ante un bloqueo, dejar transcurrir unos 10 segundos para obtener dos muestras periódicas, descargar los cuatro logs completos sin recargar, guardar el tramo del relay si está disponible y anotar el último paso. Para desactivar solo los testigos D5 en una sesión de control se puede usar `?pauseWitness=off`. Mantener parámetros iguales en los cuatro participantes. [Criterios de correlación](net4g6d5-safari-evidence-guide.md)

## Archivos e integridad

Se añadieron el observador, su prueba, el generador y sus evidencias bajo `experiments/net4g6d5/`. Las dos integraciones son el colector opcional en `experiments/modern-glide3/game_preview.html` y la identificación del paquete en `scripts/stage-glide3-game-preview.py`. Las únicas traducciones instrumentadas son las partes 27, 30 y 42 del perfil nuevo ignorado. El relay, las admisiones y las fuentes funcionales conservan el contenido de entrada.

Se comprobaron las huellas de los 114 artefactos protegidos, los ocho archivos ajenos y los ocho logs Safari anteriores con su manifiesto. El cotejo del árbol encontró solo las dos integraciones previstas entre 1.521 archivos preexistentes. HEAD y la referencia local `origin/port-web` conservan `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. Pasaron las comprobaciones de diff y el índice permanece vacío.
