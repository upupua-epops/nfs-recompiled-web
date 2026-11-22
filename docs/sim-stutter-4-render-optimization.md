# SIM-STUTTER-4 — Validación del layout Glide3 en el setter

## Coste identificado

SIM-STUTTER-3 vinculó una retención de VM de 21,90 ms en HOST N=3 al hilo principal `0x4f7fa0`. La escena `0x41cdc0` ocupó 10,98 ms y uno de sus tramos coincidió durante 7,36 ms con la espera del temporizador. El ámbito de escena incluye trabajo del productor EA y del adaptador al que llama. Los tiempos anidados del adaptador se estudian por separado y sus muestras no son tiempo de GPU. [Traza de origen](sim-stutter-3-vm-owner.md)

En la ruta agrupada de `grDrawTriangle`, una primitiva que alcanza el envío consulta el tamaño validado del mismo layout seis veces en el código fuente. Lo hacen la comprobación inicial de disponibilidad, la validación de rangos invitados, la decodificación de cada uno de los tres vértices y la comprobación del estado copiado al preparar el dibujo. Antes, cada consulta válida recorría los cinco campos y comprobaba sus diez pares de solapamiento. Únicamente `grVertexLayout` cambia esos offsets. Los contadores de la partida permiten observar por separado el trabajo de preparación, lectura y envío. [Entrada Glide3](../experiments/modern-glide3/draw_api_impl.h) · [Envío](../experiments/modern-glide3/draw_pipeline.h)

El backend ya reutiliza estado mediante `sameGPUState`, actualiza diferencias y agrupa vértices consecutivos compatibles en una transferencia `GL_STREAM_DRAW`. Alterar fronteras de lote o la vida de su estado exigiría demostrar equivalencia para cambios de textura, mezcla, orden y lease. La repetición demostrada está en la preparación CPU del backend, antes del envío GL.

## Cambio

`DrawState::layout` calcula el tamaño con las mismas comprobaciones al aceptar un setter. `vertexBytes()` lee ese entero, que forma parte de la misma copia de estado que los offsets privados. El valor inicial y el de un layout incompleto o solapado sigue siendo cero. Un setter rechazado deja intactos los offsets, el tamaño y la revisión. Un setter aceptado conserva el incremento de revisión, incluso cuando repite un valor.

Cada primitiva sigue comprobando sus direcciones invitadas y decodificando el contenido actual. Se mantienen las comprobaciones de datos, culling, niebla, profundidad, estados GL, transferencias y orden de lotes. El único cambio funcional está en el contrato interno de Glide3. La preparación EA, los límites de la lease, VM/FIFO, reloj, ticks, entrada, transporte y ACK IPX se ejecutan por los mismos caminos. [Implementación](../experiments/modern-glide3/draw_contract.h) · [Controles del contrato](../tests/glide3_draw_contract.cpp)

## Método de medida

A es la preview de detalle de SIM-STUTTER-3. B usa los mismos recursos, el mismo paquete de DLL y la misma configuración IPX y MEMFS. Los manifiestos A/B identifican `draw_contract.h` como única fuente distinta en la preview. El microbenchmark compara el header original y el actual en el mismo ejecutable con cuatro layouts válidos y las mismas lecturas. Alterna A/B y B/A, comprueba los valores y excluye la ronda de calentamiento.

La comparación en Safari abre una carrera nueva por caso con backing WebGL2 de 1920×1080. Repite la secuencia de controles y el orden de Join y Ready. Mantiene HOST en primer plano durante la medida IPX y activa los mismos observadores en A y B. Se descarta la transición de foco y se analizan ventanas completas dentro de 40 segundos registrados por caso. Las pruebas de entrada remota se ejecutan fuera de ese intervalo.

La media de escena corresponde al ámbito `nativeBlockPipeline` de `0x41cdc0`. Las retenciones detalladas muestran una selección acotada del hilo principal. Los percentiles de swap proceden del histograma de retorno nativo a retorno nativo. Las marcas de Safari rAF permiten contrastar la cadencia del navegador. Las trazas de dibujo muestrean 1 de cada 1.024 operaciones y separan rangos guest, decodificación, preparación y envío. Los escenarios reales pueden cambiar la cámara, los rivales o el trabajo visible entre ejecuciones. Los perfiles de coste por llamada y los recuentos permiten apreciar esas diferencias.

## Comparación CPU con los mismos datos

Mediana de diez rondas de 4.194.304 llamadas por versión y operación, intercaladas después del calentamiento. Las sumas de control coinciden en ambas implementaciones y arquitecturas. La decodificación consume los mismos bytes y verifica los mismos valores. El microbenchmark mide preparación aislada y sus porcentajes no se extrapolan al tiempo de una imagen.

| Entorno | Consulta del tamaño A → B | Decodificación A → B |
|---|---:|---:|
| Clang nativo | 20,981 → 3,740 ms (−82,2 %) | 36,456 → 13,116 ms (−64,0 %) |
| WASM en Node | 25,404 → 8,217 ms (−67,7 %) | 50,775 → 21,717 ms (−57,2 %) |

## Safari FullHD

Los valores de cada pareja indican A → B. La retención máxima procede de las muestras detalladas del hilo principal. El p99 global de retención quedó por debajo de 2 ms en el histograma de todas las adquisiciones, cuyo primer intervalo incluye las retenciones breves fuera de la escena.

| Escenario | Escena media, ms | Máx. retención principal, ms | p95 / p99 swap, ms | Swaps con ≥2 updates | Velocidad EA |
|---|---:|---:|---|---:|---:|
| Single-player | 2,80 → 2,61 | 22,84 → 26,14 | [17,18) / [18,19) → [17,18) / [17,18) | 0/1921 → 0/1922 | 1,000089× → 1,000143× |
| N=3 HOST | 1,96 → 2,37 | 14,18 → 17,42 | [17,18) / [17,18) → [17,18) / [18,19) | 0/1922 → 0/1922 | 1,000072× → 1,000212× |
| N=3 CLIENT 1 | 2,93 → 2,83 | 17,70 → 18,78 | [18,19) / [20,21) → [18,19) / [19,20) | 5/2237 → 1/1921 | 1,000057× → 1,000457× |
| N=3 CLIENT 2 | 4,07 → 2,67 | 19,30 → 17,12 | [18,19) / [21,22) → [19,20) / [21,22) | 65/2177 → 0/2241 | 1,000253× → 1,000066× |

En single-player, la media de escena bajó 0,19 ms con una carga de preparación parecida, 13,49 → 13,16 millones de llamadas. El mayor hueco subió de 19,96 a 28,24 ms. En HOST N=3, las llamadas de preparación subieron de 8,22 a 11,42 millones en 30 segundos (+39 %), con 541.387 → 894.800 envíos de lote. Su escena y su retención máxima aumentaron. El coste exclusivo observado del contrato bajó de 1,521 a 1,345 µs por muestra, y el de preparación subió de 0,513 a 0,569 µs. En single-player, la decodificación pasó de 0,299 a 0,258 µs y la preparación de 0,525 a 0,456 µs. Estos tiempos incluyen el sesgo del observador y la composición variable del trabajo.

En HOST N=3, el p99 de rAF siguió en [15,16) ms y el mayor hueco entre swaps fue de 19,60 → 21,34 ms. La frecuencia de simulación permaneció cerca de 1×. La equivalencia técnica y la eliminación de trabajo CPU redundante son comprobables. La muestra de Safari presenta una mejora en algunos indicadores y un empeoramiento en otros. Los huecos históricos de 101–166 ms no aparecieron en las ventanas comparadas y su causa sigue abierta.

La candidata N=2 llegó a carrera en ambas máquinas. HOST registró escena media de 2,99 ms, p99 de swap [17,18) ms y 0,999870×. El cliente registró [22,23) ms de p99 y dos huecos sobre 33 ms, con máximo de 35,56 ms, de los que 35,10 ms precedieron al swap. La sesión avanzó y se cerró desde el controlador. Las demás sesiones también terminaron la observación antes de una finalización natural.

## Entrada, red y regresiones

Se verificó aceleración, freno y dirección en el mundo nativo a partir de las transiciones del navegador y del comando EA. En single-player B se observaron las tres liberaciones en 2,38–22,90 ms. En IPX B, HOST aplicó las tres liberaciones remotas de N=2 en 44,92–60,56 ms y las seis de N=3 en 58,04–94,72 ms. Los ejes permanecieron neutros hasta la captura siguiente, 2,17–2,23 s después de cada liberación. El máximo de edad IPX en los intervalos de medida del HOST fue 13,92 ms en N=2 B y 12,02 → 15,84 ms en N=3. El análisis de los datagramas y del mundo conserva la distinción entre retirar de la cola y aplicar el mando en el tick original.

En N=3, A y B publicaron y consumieron 28 ACK de arranque en HOST, 14 por peer y con la misma secuencia de fases por peer. N=2 B publicó y consumió 12 ACK. Se comprobaron el emparejamiento publicación/consumo, el orden original y el avance de las VM hasta el mundo. La prueba cubre las carreras observadas y deja fuera la finalización natural.

| Verificación ejecutada | Resultado |
|---|---|
| Contrato de dibujo C++ con header original y actual, reloj EA nativo | PASS. Límites, solapamientos, layout incompleto, reactivación, revisiones, copias, decodificación y reloj. |
| Build WASM del juego y cinco componentes | PASS. Config/ABI, IPX guest, VM/FIFO, entrada y propiedad gráfica/hilos. |
| Relay | 23/23. Incluye IPX y regresiones TCP existentes. |
| Launcher, descarga de logs y captura | 5/5. Los tests de persistencia del launcher usan aislamiento de prueba. |
| Perfil IPX y log de carrera | 7/7 + 5/5. |
| WebGL2 técnico en Safari | 7/7. Igualdad de los 1.228.800 bytes RGBA del probe `draw-sampling-contract` de 640×480 frente a la referencia conservada. SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. |

El primer intento de iniciar los probes se detuvo al preparar el fixture reducido porque la ruta HTTP histórica había desaparecido. La segunda ejecución usó el HTML y manifiesto conservados en `local/net4g5b-review-v1/` y los binarios técnicos recién compilados. La primera traza se conserva. El fallo fue anterior a abrir Safari o ejecutar un probe.

## Preview e integridad

Glide3 FullHD + IPX, roles automáticos, relay `ws://127.0.0.1:8016/netipx1/ipx2` y MEMFS temporal. La URL normal deja apagados los diagnósticos detallados de cadencia, entrada y propietario. Para repetir la medición se pueden activar mediante `?stutterAudit=1&inputAudit=1&vmOwnerAudit=1`. [Abrir preview en Safari](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-vertex-layout-20261121T214638Z/nfs3hp.html)

HTTP 200 y hashes comprobados para HTML, JS, WASM, datos, símbolos y manifiesto, con COOP/COEP. El paquete de datos y el manifiesto del driver coinciden con INPUT-LAG-2. El preloader incluye `drivers/nglide/voodoo2a.dll` y las carreras alcanzaron un backing de 1920×1080. Safari abrió el menú original desde la URL normal y mostró `Running — temporary session`. [Arranque](../local/sim-stutter-4/smoke-default.log)

Los cambios del repositorio se limitan a `experiments/modern-glide3/draw_contract.h`, `tests/glide3_draw_contract.cpp` y este informe. Se preservaron por hash los otros 1.733 archivos preexistentes inventariados, ocho archivos ajenos, los nueve artefactos de protección vigentes después de BUILD-CLEANUP y nueve conjuntos de binarios publicados. HEAD permanece en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` y el índice conserva la misma huella. Se reutilizó el directorio de compilación de trabajo IPX para el juego y se creó un directorio pequeño para el probe. Las tres versiones conservadas y la ruta principal permanecen intactas.

Evidencia local en `local/sim-stutter-4/`, con mediciones por navegador, ACK por peer, trazas de entrada, logs de compilación y verificación HTTP. [Cadencia](../local/sim-stutter-4/pacing.txt) · [CPU de dibujo](../local/sim-stutter-4/backend.txt) · [Liberaciones](../local/sim-stutter-4/release-check.txt) · [ACK](../local/sim-stutter-4/acks.txt) · [Integridad](../local/sim-stutter-4/integrity.txt)
