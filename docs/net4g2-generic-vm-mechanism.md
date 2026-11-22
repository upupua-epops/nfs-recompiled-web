# NET-4G2 — Mecanismo compartido de cesión VM

**PASS para el piloto Summary33 HOST N=3.** Base publicada `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. La extracción conserva la decisión por poll y el resultado nativo en los componentes probados. Ninguna otra operación usa el mecanismo extraído. [Diseño NET-4G1](net4g1-generic-sync-architecture.md)

## API interna y alcance

`net1::barriers::vm::sample(app, cpu, expectedEntry)` proyecta una sola muestra no bloqueante a `owner`, `depth` y `contenders`. El caller ya verificó propiedad de la VM y el mapping de FS mediante `executionContextHeld`. Se conservan propietario del hilo actual, entrada original, profundidad exactamente 1 y al menos un contendiente. Una muestra no disponible deja las tres comprobaciones en falso. El handoff original conserva su segundo muestreo de profundidad y contendientes.

`handoffPreservingFrame(app, cpu, handingOff)` recibe un contexto y rango de frame ya validados. Copia la CPU y siete DWORD del frame, activa la protección de reentrada y delega en `barriers::detail::handoff`. La retirada gráfica, unlock, tickets FIFO y recuperación siguen a cargo de la implementación existente. Al volver comprueba CPU arquitectónica y frame con la misma excepción de terminación. Solo devuelve el número de contendientes devuelto por esa primitiva. Las copias escalares sirven para verificar la recuperación. El siguiente intento pasa de nuevo por `guards` y relee el guest bajo VM. La ejecución nativa vuelve inmediatamente al PC original, que comprueba su mailbox y conserva las ramas originales de cancelación y terminación. No se conserva una decisión de cesión, ni referencias a registros guest entre handoffs.

El piloto cambia únicamente el muestreo y handoff de `44e4c0 → 44e4f4`, EAX40/EDX33, HOST/local0, N exactamente3. Se mantienen ambos padres nativos del helper, modo `6fd3b0>1`, sesión3, TCP2, CS1, cancel0, scope y frame autenticados, gates/status y dos conexiones válidas conforme a la guarda S2. `4a6ab0` y el ACK pendiente del peer ESI siguen gobernando el punto de cesión. La pertenencia de entrada es procedencia escalar y se contrasta con la actual en cada poll. Se preservan precedencia, delegación N2, condiciones de rechazo y observadores de S2C. EarlyQuit32 conserva su cuerpo anterior. El helper reutiliza `net4d3::sameArchitecturalCPU` y no contiene reglas de lobby, barrera o cardinalidad.

## Línea base y comparación

Antes de editar se ejecutaron los ocho casos de Summary33/EarlyQuit32 de S2C con el binario conservado y la fixture `net4s2-queue-fixture-v3`. Los ocho completaron sus resultados esperados. El caso Summary33 OFF comprueba la retención original del HOST, con dos respuestas reales entregadas, cero publicaciones o consumos y ningún retorno HOST. Se repitieron estos controles en la candidata.

| Summary33 N3 | Publicación HOST | Consumo HOST | Handoffs A → B | Retornos |
|---|---|---|---:|---|
| Respuesta m1 primero | m1, m2 | m1, m2 | 17 → 20 | HOST y ambos CLIENTS |
| Respuesta m2 primero | m2, m1 | m1, m2 | 21 → 20 | HOST y ambos CLIENTS |
| Política anterior (OFF) | Ninguna | Ninguno | 0 → 0 | Ambos CLIENTS, HOST pendiente |

Cada positivo conserva exactamente un callback, una publicación y un consumo por CLIENT. Los ocho pares coinciden en frames de la operación por stream, incluyendo padding, y en resultado, estado guest de sesión y callbacks nativos de los participantes que retornan. En la salida, la VM pertenece al hilo que ejecutó el comando y su profundidad es 1. Se excluyen de la comparación exacta los IDs de comandos, horarios y muestras de tickets pendientes. La traza acotada registra hasta las dos primeras cesiones por peer. En ambos positivos coincide la identidad HOST y la secuencia observada por peer, y el orden inverso deja el ACK de m2 publicado mientras se satisface primero el de m1. Los totales de cesiones, rechazos por falta de metadata y polls sin contendientes varían con la ejecución. No se observó una diferencia en el orden de consumo, la restauración de CPU/frame o el resultado nativo.

## Validación

| Resultado | Cobertura |
|---|---|
| PASS, builds CPU/WASM | Juego y core aislados `build/web-net4g2-v1`; tres targets de componente en `build/net4g2-components-v1`. Verificado el perfil `build/net4g2-profile-v2`; sus diez archivos traducidos coinciden byte a byte con S2C. |
| PASS, 38/38 componentes | 8 de menús S2C y controles; 24 de Create/Join, Ready y Loading por componentes N2/3/4/8; 6 de HOST10/11 y Finish7 N3. Los casos de fallo esperado conservan su propio significado. |
| PASS, 20/20 suites CPU y auxiliares | VM/FIFO, entrada de pausa, hilos Glide3, ABI guest, roles, lobby, configuración, guardado de prueba, recursos, launcher, descarga y guardas. Suite S2: 15.612 comprobaciones. Guardas heredadas: 34.898, incluida Runtime8. |
| PASS, guardas Continue | Compiladas y ejecutadas las pruebas escalares HOST9 (430), CLIENT1 (527) y HOST1 (435). |
| PASS, rechazos Summary33 | Selectores para cardinalidad, argumentos, caller, acción/rol, estado de sesión, provider y cancelación. Pruebas de gates/status/arena/slots/membership, ACK satisfecho y las 2.048 combinaciones del orden de rechazo. Controles vivos en ambos perfiles de CPU copiada, PC de CLIENT, scope anidado, recursión y reentrada. La prueba de recuperación distingue el cambio legítimo de `terminate` de una alteración de EAX. No inducimos cancelación/terminación durante una partida real. |
| PASS, GPU | Siete probes técnicos Safari con el core candidato y fixture HTTP efímero. Igualdad completa con S2C en 640×480 RGBA, 1.228.800 bytes, SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. |
| NOT_REPRODUCIBLE con estos componentes | El ciclo de mundo Runtime8 → Continue y los menús completos en Safari. Los tests de guardas y el componente de barrera no acreditan esas rutas de mundo. |

La primera compilación falló porque `auto*` no deduce el tipo de puntero desde `MemoryAccessor`. Se corrigió a la conversión explícita usada por S2 y se regeneró un perfil separado. El primer intento GPU falló al conectar con SafariDriver aún sin escuchar. Tras iniciar el servicio local se completaron los probes. Se conservan ambos fallos y sus logs; no queda una prueba requerida en estado `BLOCKED` ni una regresión observada en el piloto.

## Archivos y evidencia

- `experiments/net1/barrier_vm_handoff.h` contiene la API interna y las comprobaciones de recuperación.
- `experiments/net4s2/admission.h` conecta solo Summary33 con el mecanismo extraído.
- `scripts/prepare-net4s2-profile.py` registra la huella del nuevo header. Los binarios S2C anteriores siguen siendo la referencia; un nuevo build requiere un perfil regenerado.
- `tests/net4s2_guards.cpp` verifica la excepción de terminación del comparador de CPU y el rechazo de la alteración de un registro.
- Evidencia reproducible en `local/net4g2-review-v1/`: comandos y huellas de binarios, `baseline/`, `candidate/`, `comparison.json`, logs de builds, `cpu-results.json`, probes GPU y `rgba-comparison.json`.

La extracción deja separados los contratos históricos de cada política. Los 114 artefactos protegidos, los ocho archivos ajenos, `AGENTS.md`, las dos pruebas excluidas y los informes NET-4S4/NET-4G1 se verificaron por hash. Se usaron builds separados y el fixture técnico temporal. Sin preview de juego, staging, commit ni push. Cualquier otra migración, incluido Finish7 N4, requiere una tarea y evidencia propias.
