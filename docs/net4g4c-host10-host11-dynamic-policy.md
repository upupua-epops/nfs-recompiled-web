# NET-4G4C — Política dinámica HOST10 y HOST11

**PASS para ambas políticas y el alcance de componentes.** La matriz histórica terminó en 32/33 por el fallo aislado de NET-3A descrito abajo.

HOST10 conserva `4c58cc → (20,10)` y acción2. HOST11 conserva `4c594c → (20,11)` y acción3. La política experimental admite HOST Client-Server con N=3…8 y todos activos. N=2 conserva la delegación histórica, incluido HOST11 NET-4E13B. Se preservaron las fuentes locales G2, G3, G3A y el mecanismo que G4B conectó a estos CALLs. [Diseño G4A](net4g4a-dynamic-policy-design.md), [Equivalencia G4B](net4g4b-host10-host11-generic-migration.md)

## Bloqueo anterior y predicado

Se ejecutaron HOST10 y HOST11 N=3 con el WASM G4B y se conservaron sus cuatro positivos y la comparación previa G4B. Luego se reprodujo cada bloqueo N=4 con el mismo WASM y el scope original. Las dos agendas por operación dejaron al HOST en `4a6ab0` con tres respuestas tag4 originales de seis bytes en cola, gates y mailboxes a cero y cero publicaciones, consumos o retornos HOST. Los tres CLIENTS retornaron. El propietario de VM era el hilo actual del fixture, entrada `600000`, profundidad1 y dos contendientes en las muestras N=4. El receptor original `4df730` estaba en stage3 con un despertar pendiente de readmisión. El mismo patrón se verificó en N=5…8. El orden inverso cambia el orden de respuesta tras publicarse la petición original, la cual siempre precede a la llamada CLIENT.

La candidata usa la identidad nativa bajo VM y compara N, máquina local, slots y direcciones escalares de conexión contra la entrada. La identidad del HOST se relee en cada poll. Requiere TCP2, sesión3, CS1, modo/submodo auditados, cancelación cero, HOST local0 y el frame y PC originales. La acción se captura antes del CALL y el ESI del poll identifica solo al peer pendiente.

El envío original recorre el arena de siete registros activos según `status36`. La selección de espera recorre remotos del mapa y además comprueba su gate. Para la cesión, cada remoto debe referenciar un registro distinto, alineado, contenido en el arena, mapeado para108 bytes, con `status36!=0` y gate0. Gate local también debe ser cero. El número de registros vivos en todo el arena debe coincidir con el número de remotos originales ya validados. Esto prueba igualdad de conjuntos en ese poll. El código EA decide los destinatarios, los ACK que consume y el retorno. No se usa el recuento como condición de finalización.

Se comprueban rangos de identidad, gates, mailbox y registros del arena. Un participante ausente, retirado, inválido, una conexión extra o un cambio de identidad impide ceder. La topología y el proveedor incorrectos, el contexto ajeno, anidamiento, reentrada, cancelación y terminación conservan sus rechazos. El peer actual debe estar dentro del N validado y su ACK seguir pendiente. Los scopes seleccionados y rechazados no prueban permisos alternativos. El helper G2 conserva propiedad, entrada, profundidad1 y contendientes reales, retirada gráfica antes del unlock, FIFO y CPU/frame. Las referencias a memoria guest y los permisos calculados se descartan antes de volver a evaluar.

## Resultado por cardinalidad

| N | Política anterior | Candidata | ACK HOST por operación e invocación |
|---:|---|---|---:|
| 2 | HOST11 retorna por NET-4E13B. HOST10 conserva la espera histórica. | Mismos resultados con el coordinador original. Cero scopes nuevos. | 1 para HOST11, 0 consumidos para HOST10 |
| 3 | Ambos CALLs retornan, ambos órdenes. | Mismos bytes, resultados de fase y estados observables. | 2 |
| 4 | HOST retenido en los cuatro controles. | 4/4 positivos, 4 retornos en cada caso. | 3 |
| 5 | HOST retenido en los cuatro controles. | 4/4 positivos, 5 retornos en cada caso. | 4 |
| 6 | HOST retenido en los cuatro controles. | 4/4 positivos, 6 retornos en cada caso. | 5 |
| 7 | HOST retenido en los cuatro controles. | 4/4 positivos, 7 retornos en cada caso. | 6 |
| 8 | HOST retenido en los cuatro controles. | 4/4 positivos, 8 retornos en cada caso. | 7 |

El comparador enlaza CLIENT con stream HOST a través del registro y accept del relay. Confirma petición y respuesta con los mismos bytes y hashes por conexión en A/B, incluido el prefijo EA de longitud y el padding original. En N=4…8 hay 50 ACK por operación sobre las diez ejecuciones positivas. Para cada peer se acredita callback tag4 en `4a6c40`, publicación después de `4a6c84` y consumo desde `4a6b60`. En HOST11 el valor11 proveniente de tag8 se excluye de la prueba de ACK. Las publicaciones pueden llegar invertidas y los consumos siguen el recorrido nativo por máquina. El retorno exige el epílogo original, el resultado de cada VM y ausencia de ramas de timeout, inactividad o cancelación en los positivos.

Los estados de los comandos con retorno y sus testigos nativos se comparan en A/B. La comparación comprueba que una diferencia de `dirty` ya estuviera presente en Start y se conservara en cada ejecución. No se compara un estado final HOST de una ejecución bloqueada con un retorno. La cantidad de handoffs varía con la contención.

## Regresiones y límites

- Las guardas de menú superaron **10.390** aserciones. Incluyen cardinalidades fuera del dominio, tuplas/acciones/roles incorrectos, peers inválidos, gates de retirada, registros no mapeados, punteros duplicados en todos los pares y las 2.048 combinaciones de las guardas de admisión. Los negativos de estado y VM se prueban con proyecciones escalares y las guardas heredadas, sin escribir estados en una carrera. S2 pasó 15.612 comprobaciones y las guardas heredadas, 34.898.
- Componentes **38/38**, incluidos Summary33, EarlyQuit32, HOST10/11 y Loading. Los tres resultados Summary33 N=3, incluido el control de bloqueo, conservan los contadores nativos de fase. Los cuatro controles OFF adicionales de HOST10/11 N=3 conservaron la retención esperada. Finish7 **17/17** en N=2…8, con dos controles unilaterales N=4 y contadores de fase iguales a G4B. Las fuentes de admisión de Finish7, Summary33 y EarlyQuit32 conservan sus huellas de entrada.
- CPU/WASM y auxiliares **17/17**. Juego y componentes compilados en builds nuevos. Los diez archivos traducidos del perfil final son idénticos a G4B. En el control de perfil pasan las cuatro comprobaciones aplicables. La comprobación histórica del árbol sigue fallando en la huella preexistente de `docs/net4d5b-loading-vm-admission.md`, igual que G4B.
- GPU **7/7** de probes técnicos en SafariDriver. Igualdad completa de 1.228.800 bytes RGBA de 640×480, SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`.
- Red/Ready histórica **32/33**. El caso33 `regression-net3a` falló en la segunda repetición de la secuencia CLIENT al comprobar que `7a229c` estaba vacío tras fase32. La traza muestra el callback y la publicación de la petición7 siguiente antes de la aserción. El binario E10 fijado, anterior a G4C, tiene el mismo SHA de WASM que en G4B, `f937b6e5a0025fd740158967b34db4a785be556261c7b369a4f95a3ccfbce4d3`. Es una intermitencia del control histórico fuera de HOST10/11. La ejecución dirigida posterior pasó y se conservó aparte. La matriz original queda en 32/33.
- Reinicio completo, mundo, Results → Summary33 → lobby y nueva carrera siguen **NOT_REPRODUCIBLE** con este componente. Requieren Safari y capacidad de transporte experimental para el tamaño correspondiente. Retiradas y otros iniciadores quedan fuera de la admisión nueva.

## Archivos y evidencia

- `experiments/net4e12n/admission.h` implementa el predicado todos activos de ambas tuplas. `experiments/net4e12n/observe.h` amplía la atribución de callback, publicación y consumo al N validado.
- `scripts/prepare-net4e12n-profile.py` declara el nuevo alcance de perfil. `scripts/run-net4e12n-loading.cjs` amplía el harness de menú y `scripts/run-net4e12r-loading.cjs` conserva la compatibilidad de su adaptador de pruebas Finish7 con el selector de tamaños compartido.
- `tests/net4e12n_guards.cpp` y `tests/test_net4e12n_profile.py` comprueban el nuevo alcance.

Logs, hashes, matriz, estados y 26 comparaciones A/B por conexión en `local/net4g4c-review-v1/`. Los perfiles, C++ derivado y builds se generaron en directorios nuevos. Se verificaron las huellas de los 114 artefactos protegidos y los ocho archivos ajenos. El estado inicial conserva `AGENTS.md`, los dos tests excluidos, los informes previos y los cambios locales ajenos a los archivos enumerados. HEAD y la referencia local `origin/port-web` siguen en el checkpoint `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. Sin preview, pruebas multijugador Safari, staging, commit ni push.

Para repetir el bloqueo HOST11 N=4 y después el positivo, desde la raíz y con directorios de salida nuevos:

```sh
NODE=../emsdk/node/24.19.0_64bit/bin/node
FIXTURE=build/net4s2-queue-fixture-v3
ASSETS=local/web-data-glide3-five-fog-v1
NET4_MENU_EXPECT_BASELINE=1 "$NODE" scripts/run-net4s2-queue.cjs \
  build/net4g4b-net4s2-components-v1/net4s2_loading.js "$FIXTURE" "$ASSETS" \
  local/net4g4c-fresh-old 4 C 1 host11 request-first
"$NODE" scripts/run-net4s2-queue.cjs \
  build/net4g4c-net4s2-components-v1/net4s2_loading.js "$FIXTURE" "$ASSETS" \
  local/net4g4c-fresh-new 4 C 1 host11 request-first
```
