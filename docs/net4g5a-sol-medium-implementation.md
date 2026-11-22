# NET-4G5A — Secuencia de implementación para Sol Medium

El primer cambio futuro es migrar **solo EarlyQuit32 N=3** al mecanismo G2 ya usado por Summary33. Mantener ambos predicados, los tamaños autorizados y el comportamiento de N=2 durante esa etapa. Los veredictos de la auditoría permiten diseñar una ampliación con todos activos para ambos CALLs, con pruebas independientes antes de integrarla. Este informe no modifica el código. [Auditoría PE](net4g5a-host32-host33-native-audit.md), [Predicado](net4g5a-dynamic-policy-design.md)

## 1. Fijar la referencia

- Conservar HEAD y el working tree G2…G4C por separado. Fijar los hashes de inputs, del perfil y del WASM, y preservar toda salida de prueba en builds/directorios nuevos. Registrar la cobertura histórica y el 32/33 de la matriz E10 sin reemplazar el fallo.
- Ejecutar el componente actual de Summary33 y EarlyQuit32→Finish7 en N=2 y N=3, con las dos agendas para N=3 y el control OFF. Recuperar evidencias de decisión, release/readmisión, callback, publicación, consumo, retorno y estado final. El fixture `build/net4s2-queue-fixture-v3` conserva la preparación nativa de la cola. Usar su verificación existente. [NET-4S2A](net4s2a-earlyquit32-harness-initialization-audit.md)
- Si la referencia o la preparación original fallan, conservar el fallo y tratarlo antes de tocar la política. Una salida cero o un timeout que no llegue al CALL no acredita el componente.

## 2. Migración mecánica EarlyQuit32

- En `experiments/net4s2/admission.h`, sustituir la toma manual de metadata para EarlyQuit32 por `net1::barriers::vm::sample(a,c,net4d3::mainEntry)`. Sustituir el bloque manual de preservación de CPU/frame y handoff por `vm::handoffPreservingFrame(a,c,handingOff)`. Son las mismas operaciones que la ruta Summary33 ya llama a través de `experiments/net1/barrier_vm_handoff.h`. Conservar el orden de guardas, las condiciones de uso, muestra no bloqueante, retornos del helper y contabilidad. Eliminar duplicación interna si ambos caminos son idénticos tras el reemplazo.
- Preservar `Scope`, `CallKind`, selección, procedencia, validación S2 N=3, eventos y delegación a `net4e12r::pendingAdmission`. No cambiar los wrappers en el perfil. La aserción de frame conserva su excepción legítima para terminación. El retorno de la función de handoff vuelve a la ruta de poll original.
- Comparar decisión con operandos iguales y los testigos nativos A/B del [plan](net4g5a-validation-plan.md). Summary33 sirve de control ya migrado. Detener si cambia una decisión, se lee un frame distinto, se modifica el orden de retirada/readmisión, difieren los bytes o no se acredita el mismo resultado nativo.

## 3. Extensión experimental del componente

1. **Reproducir primero el bloqueo anterior.** En `scripts/net4s2-menu-component.inc.cjs`, ampliar solo la rama Summary33/EarlyQuit32 para que mida N=4…8 mediante la infraestructura existente Node/WASM. Hay checks fijos de N=2/3, longitud2 de colas y contadores condicionados por N=3. Mantener la distinción entre OFF (control N=3 dentro del scope S2) y el binario anterior (en N>3 con scope originalmente no seleccionado). El coordinador `scripts/run-net4s2-queue.cjs` es la entrada del fixture de cola. `scripts/run-net4s2-loading.cjs` delega al runner compartido. Reusar sus tamaños y el overlay de test que ya usa G3/G4C. Conservar los límites de acceso del relay de Safari.
2. **Preparar B sin publicar.** En `experiments/net4s2/admission.h`, emplear un único lector/predicado S2 del conjunto activo con límite físico ocho, según el [diseño](net4g5a-dynamic-policy-design.md). Evaluar solo mientras la VM esté en propiedad, validar mappings antes de leer y comparar con procedencia escalar de entrada. Rechazar la siguiente cesión cuando cambie la pertenencia en el scope seleccionado. Separar las dos tuplas y sus guardas. En particular, mantener el contexto firmado de Summary33 para la ampliación y confirmar el tratamiento de ambos padres. Preservar las decisiones vigentes de N=3 y dejar N=2 en la política histórica. Se puede reutilizar un helper de lectura puro si comprueba las mismas invariantes, sin ampliar un predicado compartido de otra familia.
3. **Atribuir evidencia.** En `experiments/net4s2/observe.h` y `Stats/Scope` de `admission.h`, las tablas por peer, los límites `j<3` y offsets `edx<6` son N=3. Llevar únicamente la instrumentación S2 necesaria al máximo auditado, comprobar índices contra N válido, separar cardinalidad activa de capacidad, mantener acotados los eventos y distinguir publicación de consumo. `4a6c40`, `4a6c8b`, `4a6b60→4a6b67` y retornos del caller son los testigos. Validar cobertura de la ventana de tracing. El observador no participa en el permiso ni ajusta decodificación, mailbox, retorno o pertenencia. El control previo debe medir esa misma ruta también cuando el scope S2 no se active.
4. **Probar en la entrada existente.** Usar `tests/net4s2_guards.cpp` para los operandos escalares y controles de N y `tests/net4s2_loading.cpp` para los comandos, precondiciones y testigos de componente. Reutilizar `experiments/net4s2/CMakeLists.txt`, `scripts/prepare-net4s2-components.py` y `scripts/prepare-net4s2-queue-fixture.py`. Dejar los CALLs del perfil `scripts/prepare-net4s2-profile.py` fijados a los dos ya auditados. Si cambian inputs o etiquetas de alcance, actualizar su evidencia de perfil a partir de fuentes verificadas, sin editar C++ derivado ni repetir los encodings no afectados.
5. **Separar aceptación por operación y tamaño.** Demostrar primero N=4 en ambas agendas y controles del plan, luego N=5…8. El núcleo del predicado itera los participantes nativos, sin casos específicos para m1, m2, N=4, etc. Una etapa experimental puede limitar tamaños ya demostrados fuera del predicado nativo. No generalizar el permiso a otra fase para alcanzar el componente. Registrar un prefijo legítimo faltante como bloqueo de cobertura.

Puntos de partida para los componentes existentes, usando el Node del SDK fijado, el WASM S2 del build G4C y directorios de salida nuevos.

```sh
NODE=../emsdk/node/24.19.0_64bit/bin/node
WASM_JS=build/net4g4c-net4s2-components-v1/net4s2_loading.js
QUEUE=build/net4s2-queue-fixture-v3
ASSETS=local/web-data-glide3-five-fog-v1
"$NODE" scripts/run-net4s2-queue.cjs "$WASM_JS" "$QUEUE" "$ASSETS" \
  local/net4g5-summary-n3 3 C 1 summary33 request-first
"$NODE" scripts/run-net4s2-queue.cjs "$WASM_JS" "$QUEUE" "$ASSETS" \
  local/net4g5-quit-n3 3 C 1 earlyquit32 client-first
```

El runner usa nombres históricos para las agendas. En esta rama ambos esperan publicación original de request antes de que el CLIENT ejecute su respuesta. `client-first` invierte el orden de los dos CLIENTS. Los comandos son propuestas de repetición, sin ejecución nueva en G5A.

## 4. Condiciones de parada y alcance posterior

- Detener si no se reproduce causalmente la retención anterior, si aparecen problemas en CS/recursos, si se pierde la correlación por peer, si el retorno sano depende de un timeout/retirada o si cambia una ruta N=2/3. Documentar cuál fue el último testigo. Una ejecución dirigida posterior se conserva junto con el fallo inicial.
- Detener el permiso vivo si falta prueba de reinicio/reentrada, de algún padre de Summary33 o de una condición de sesión o cierre en el alcance propuesto. Las retiradas, cuarentena, cierre en vuelo, pérdida, orden CLIENT, acción5 y resultados34/35 quedan como auditorías separadas. No cambiar los predicados de Finish7 G3 ni HOST10/11 G4C para admitir32/33.
- Antes de solicitar una preview o integración Safari futura, completar regresiones pertinentes, comprobar la capacidad de transporte aislada y conservar integridad, paquete y perfiles. Probar en cuatro Safari en dos sesiones separadas: Results→lobby→nueva carrera y Main→nueva sesión. Añadir controles de mundo y registrar el destino original por rol. Un componente positivo solo habilita la siguiente etapa. [Matriz y pruebas Safari](net4g5a-validation-plan.md)
