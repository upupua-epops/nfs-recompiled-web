# NET-4G5C — Políticas dinámicas HOST33 y HOST32

Base local NET-4G5B sobre el checkpoint publicado `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. Evidencia, logs originales, órdenes, hashes y resultados por VM en `local/net4g5c-review-v1/`. Alcance de componente. [Auditoría nativa G5A](net4g5a-host32-host33-native-audit.md)

## Etapa A — HOST33: PASS

La línea base G5B pasó los ocho casos S2 en N=2/3 antes de editar. Incluye los dos órdenes de ambos CALLs en N=3, los controles OFF y la ruta histórica N=2. El WASM G5B `26482e1486a679be1d313bb4006d1e2afbe5086fa3b95c342070613dfa30b67e` reprodujo el bloqueo de HOST33 en **32/32 casos** N=4…8. Cada remoto respondió con sus seis bytes originales. El HOST quedó en `4a6ab0` con el mailbox pendiente, VM propia, profundidad1 y contendientes. El receptor original `4df730` había despertado y esperaba readmisión, sin callback HOST, publicación, consumo ni retorno33.

Solo el scope `44e4c0 → 44e4f4(40,33)` se amplió en esta etapa. Se exige la comparación firmada original `int32([6fd3b0])>1`. El PE Modern 1.6.1 auditado, SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`, confirma la rama `44e4c4/44e4cb` y los dos padres legítimos `44e53b` y `44e630`. El componente ejecuta el helper y el fragmento CLIENT `4415d1`, con retorno original, y deja las transiciones completas de frontend para Safari.

El WASM de etapa A `b6341834f6f9cd81f30e6e2fcc0f6322358bda29a719a5145b87594a97c70981` completó los **32/32** casos correspondientes. Hubo un callback, una publicación y un consumo original por remoto, **166 ACK33** en total. Se verificó el orden de respuesta en el wire, los bytes y padding por stream A/B, el orden de consumo nativo y el retorno de todas las VM en cada caso. N=4 cubrió sus seis permutaciones. N=5…8 cubrieron orden directo, inverso y rotaciones que hicieron terminar último a cada remoto. N=2/3 preservó bytes, contadores, retornos y estado final proyectado. Las guardas S2 pasaron 42.125 comprobaciones, incluida la frontera firmada. Quedó registrado este resultado antes de habilitar EarlyQuit32.

## Etapa B — HOST32: PASS

El binario de etapa A todavía limitaba EarlyQuit32 a N=3. En los controles N=4…8, todos los CLIENTS respondieron y retornaron de32. Después esperaron7. El HOST quedó en `4a6ab0` con VM propia, profundidad1, gates y mailboxes a cero y seis bytes originales por stream. No registró callback, publicación o consumo de ACK32, retorno32 ni envío de Finish7. La campaña inicial confirmó el testigo estricto de receptor `4df730` en etapa3 en **31/32** agendas. En N8-6712345 la primera muestra mostró etapa4 con contadores de despertar/readmisión 160/160, aunque las siete respuestas estaban en cola y el HOST conservaba VM con tres contendientes. La repetición dirigida de esa agenda confirmó el testigo etapa3. Se conservan ambos resultados por separado.

La ampliación autentica `4c5720 → 4c590c(20,32)`, con ESI/action4 capturado en el caller, modo original distinto de 0/1 y submodo firmado ≤1. En `4a6ab0` ESI identifica al remoto del poll. El componente usa la inicialización original de cola Win32 auditada en S2A, ejecuta el coordinador y comprueba el reset `4c5911 → 42d800` y retorno acción4. Después invoca Finish7 de forma explícita. [Inicialización del componente](net4s2-earlyquit32-harness-validation.md)

La candidata final `14403147b0b367f9fc526408a550011cb155d078456dd050c2bf14c33959e0b3` pasó **32/32** agendas con la misma distribución por tamaño de Summary33. Se verificaron **166 ACK32 y 166 ACK7**, con una sola publicación y un solo consumo por fase/remoto, los retornos originales y todas las VM en la sesión esperada. Se comprobó por stream que HOST32 antecede a la petición Finish7. El comparador correlaciona el registro y accept del relay de pruebas con el índice de máquina. Los frames de cada emisión coinciden con su recepción y los hashes completos se conservan.

La comparación estricta de bytes de fase32 encontró diferencias en el byte de relleno en 137 frames de 19 agendas N=4…8. En `4a6a4a…4a6a58` se escribe el tag en `[EBP-8]` y el ID en `[EBP-6]`. El byte intermedio `[EBP-7]` conserva lo que había en la pila. El envío HOST en `4a6a74` precede al poll donde puede ceder. Las dos capturas N8-6712345 del mismo binario anterior muestran valores de padding distintos con los mismos campos de protocolo. Se conservaron el fallo del comparador estricto y todos los frames originales. Al comparar longitud, tag e ID por enlace y orden, el único byte variable fue el padding nativo. N=2/3 mantuvo también el padding exacto.

## Predicado común y equivalencia

Ambos scopes exigen HOST local0, TCP2, sesión3, CS1 y N nativo entre 3 y 8. Los slots ocupados identifican una vez a cada máquina, con identidad escalar igual a la de entrada. Antes de consultar estado se validan mappings de tablas y registros. La guarda compartida de conexiones verifica registros remotos distintos y alineados dentro del arena de siete entradas, status36 activo y gates cero, incluido el local. La igualdad del conjunto vivo con los remotos comprobados excluye conexiones adicionales. El recuento sirve para verificar el arena. La rutina original decide a quién espera y cuándo retorna.

El contexto mantiene App, CPU, FS, hilo, frame y fase autenticados. Solo se cede si el peer ESI es válido, el ACK sigue pendiente, la VM es propia del hilo bound, la profundidad es1 y hay contendientes reales. Se usa G2 para retirada gráfica, readmisión FIFO y conservación de CPU/frame. El siguiente poll relee el guest bajo VM. Tras un ACK publicado, el PE procede a consumirlo sin otra cesión para ese peer. Un cambio de identidad, cancelación, terminación, gate de retirada o pérdida de actividad puede invalidar otra cesión. Los caminos originales conservan los cambios legítimos que se produzcan durante la espera.

Se compararon seis positivos N=2/3 entre G5B y la candidata final. Coincidieron bytes completos, contadores de ACK y retornos, además de sesión, roster, configuración y ownership final. Las diferencias de `dirty` ya estaban presentes al entrar y se conservaron dentro de cada trayectoria. Se preservó la delegación histórica N=2. Summary33 pasó además dos órdenes N=4 y el orden inverso N=8 con el binario final, conservando bytes completos A/B y ACK originales.

Los controles de componente rechazan CPU ajena, PC incorrecto, scope anidado, profundidad recursiva y reentrada. Los casos escalares cubren tuplas, roles, modos firmados, proveedor, fase, submodo, cancelación, N/slots, arena, punteros duplicados o fuera de mapping, estado/gates y ACK satisfecho. Se prueban cambios de slots y de punteros con respecto a la entrada, también con rosters válidos por sí solos. Metadata ausente, propietario ajeno y falta de contendientes conservan el rechazo. La recuperación de CPU conserva la semántica de terminación. Los controles escalares de retirada y cambio de identidad no recrean una desconexión de mundo.

## Regresiones con la candidata final

| Prueba | Resultado |
|---|---|
| S2C y Loading | **38/38**, incluidos los controles Summary33/EarlyQuit32 N=2/3 y los 24 casos Loading. |
| Finish7 N=2…8 | **17/17**, incluidos los controles unilaterales y la variante de orden invertido N=4. |
| HOST10/11 N=2…8 | **26/26**. HOST10 N=2 conserva su espera esperada. HOST11 N=2 y ambos CALLs N=3…8 retornaron. |
| CPU/WASM y auxiliares | **20/20**. Incluye 42.125 comprobaciones S2, 34.898 heredadas, pruebas VM/FIFO, hilos, almacenamiento, configuración y launcher. Builds aislados del juego y los componentes completados. |
| GPU técnico | **7/7**. Igualdad completa de 1.228.800 bytes RGBA de 640×480 frente a G5B. SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. |
| Red/Ready histórica | **33/33 en la campaña G5C completa** con los binarios E10 fijados. Las campañas G4C y G5B permanecen en **32/33** cada una. |

Se conservaron los fallos iniciales de sintaxis del adaptador, compilación por ambigüedad de nombres, testigo del receptor en N8-6712345 y comparación estricta de padding. Los logs identifican cada ejecución. No se sustituyeron los resultados históricos. Los diez archivos C++ traducidos del perfil se verificaron idénticos a G5B.

## Archivos y cobertura pendiente

- `experiments/net4s2/admission.h` y `observe.h` contienen la selección de los CALLs, relectura del roster y observación por peer hasta ocho máquinas. Reutilizan la verificación de conexiones todos activos y el mecanismo G2 existentes.
- `scripts/prepare-net4s2-profile.py` registra el alcance del perfil. `scripts/run-net4s2-loading.cjs` y `scripts/net4s2-menu-component.inc.cjs` habilitan en el harness los tamaños y órdenes medidos y distinguen la política previa del control OFF.
- `tests/net4s2_guards.cpp` amplía los controles de guardas. Este informe registra resultados y límites.

La auditoría SHA-256 de los 1.160 archivos preexistentes rastreados o no ignorados detectó solo los seis cambios indicados. Los 114 artefactos protegidos y los ocho archivos ajenos coincidieron con sus huellas. HEAD y la referencia local `origin/port-web` conservan el checkpoint, y `git diff --check` pasó.

**Pendiente en Safari:** Results → lobby → nueva carrera, Main Menu → cierre → nueva sesión y los ciclos de Restart y Pause/Continue en el mundo. La ejecución de los padres del helper en sus pantallas originales y la conducta ante retiradas o pérdidas en plena transición requieren evidencia propia. El relay de Safari sigue con capacidad de tres endpoints. Los componentes usaron su transporte efímero de pruebas. Los probes técnicos no ejecutaron partidas. Sin preview, staging, commit ni push.
