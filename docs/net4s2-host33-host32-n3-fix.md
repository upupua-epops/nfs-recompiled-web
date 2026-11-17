# NET-4S2 — HOST33 / HOST32 N=3: harness parcial, integración detenida

## Resultado y decisión

**No hay integración en producción ni nueva preview.** Summary33 completa un
componente N=3 con callbacks y ACK originales. EarlyQuit32 no alcanza su CALL:
el coordinador original necesita una cola de entrada inicializada que este
fixture no proporciona. Se aplica la condición de parada de NET-4S2/P1; no se
sustituye esa dependencia por un mutex, retorno o estado artificial.

La aclaración del usuario autoriza conservar la identidad de entrada como
**procedencia escalar inmutable**, releyendo y validando siempre el estado actual.
Esto resuelve la ambigüedad inicial del informe. No se conservan referencias C++
a memoria guest ni decisiones de autorización durante el handoff.

Base: `port-web`, HEAD `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.
Las modificaciones NET anteriores se conservan. Los archivos nuevos S2 son
candidatos de harness, sin conexión al CMake raíz, launcher ni exportación del juego.

## Contratos implementados en el candidato

Se utilizan los cuatro informes NET-4S1, especialmente
[contrato P1](net4s1-sync-roadmap.md), y el mecanismo R existente.

| Operación | Procedencia y condiciones específicas |
|---|---|
| Summary33 | Caller `44e4c0`, CALL `44e4f4`, `(40,33)`, modo `6fd3b0>1`; no se exige un padre UI concreto. |
| EarlyQuit32 | Caller `4c5720`, CALL `4c590c`, `(20,32)`, ESI/action4 capturado **antes** del callee, modo>1, signed `6fd3a0<=1`. |

Ambas requieren HOST/local0, N exactamente3, proveedor2, sesión3, topología1,
cancel0, CPU/app/FS/hilo bound original, scope único, frame de entrada y
`[EBP-4]` correcto, PC HOST `4a6ab0`, peer actual1/2 y ACK pendiente.
Se releen identidad/slots/punteros y se comparan con la procedencia escalar.
Los dos peers deben estar activos, gates0, punteros distintos/alineados dentro
del arena de siete registros108; se comprueba mapping108 **antes** de leer+36.
Se exigen exactamente dos registros vivos, sin crédito de retirada.
Metadata VM disponible, propietario actual/entrada bound, profundidad1 y al
menos un contendiente real. Falta de cualquier guarda rechaza.

La cesión candidata utiliza únicamente `barriers::detail::handoff`; la prueba
verifica CPU arquitectónica y siete DWORD del frame al recuperar. Se respeta
terminación/cancelación originales. Fuera del scope seleccionado se delega en R
sin modificar sus predicados. No hay permiso CLIENT nuevo ni ampliación N4/8.
El control de política anterior existe únicamente con `NFS_NET4S2_HARNESS`.

Observación limitada: por operación/peer, callbacks, publicación/consumo de ACK,
retorno nativo, handoff/readmisión y primer rechazo de cada guarda. Buffer96,
primeros48 eventos impresos, contador de drops; sin trazas por draw/frame.

## Archivos nuevos

- `experiments/net4s2/admission.h`: dos scopes y guardas candidatas.
- `experiments/net4s2/observe.h`: observación acotada y snapshot del harness.
- `experiments/net4s2/CMakeLists.txt`: tres targets WASM independientes.
- `scripts/prepare-net4s2-profile.py`: overlay verificable de los CALL exactos;
  conserva las instrucciones nativas y las admisiones previas.
- `scripts/prepare-net4s2-components.py`: fixture derivado de R, helper Summary
  HOST completo, fragmento CLIENT33 original y coordinador `4c5720` completo.
- `scripts/run-net4s2-loading.cjs` y `scripts/net4s2-menu-component.inc.cjs`:
  reutilizan el runner R/N/D5B, transporte y frontend nativos; controles propios.
- `tests/net4s2_guards.cpp`, `tests/net4s2_baseline_guards.cpp` y
  `tests/net4s2_loading.cpp`: guardas nuevas/heredadas y componente.
- Este informe.

**Ningún archivo preexistente se ha modificado en esta tarea.** En particular,
no se cambia `CMakeLists.txt` raíz, `cmake/Web.cmake`, `net1/guest.cpp`, el
stager, R, Finish7, HOST10/11, Runtime8, Continue, relay, VM o persistencia.

## Compilación y pruebas ejecutadas

Evidencias completas: `local/net4s2-review-v1/`, incluyendo resultados JSON,
timeline y logs independientes de cada VM. No son archivos para versionar.

| Comprobación | Resultado y alcance |
|---|---|
| Perfil derivado `build/net4s2-host-menu-profile-v1` | Verificado; fingerprints de fuentes y procedencia R. |
| Fixture `build/net4s2-component-fixture-v2` | Generado; instrucciones de los callers añadidos contrastadas con bytes PE. |
| Configure/build `build/net4s2-harness-v1` | PASS, 6 pasos compilación/enlace; tres targets WASM, core R sin modificar. |
| Guardas S2 | PASS, 15.610 comprobaciones escalares, tuplas/roles/acciones/N/sesión/arena/pending/membership y combinaciones de guardas. |
| Guardas heredadas | PASS, 34.898 comprobaciones; esto no sustituye componentes ni carreras. |
| Summary33 N3 política anterior | Control causal reproducido: ambos CLIENTS responden, dos colas6 bytes, HOST retiene VM, sin publicación/consumo33 HOST ni retorno. Su `pass=true` acredita **el control del bloqueo**, no éxito funcional. |
| Summary33 N3 candidata, llegada1→2 | PASS: helper HOST retorna, scope sale, ambos CLIENTS retornan; por peer exactamente1 callback,1 publicación y1 consumo33. Finish7 previo original completa. Sin ramas timeout/cancel/inactive usadas como éxito. |
| EarlyQuit32 N3 política anterior | FAIL antes de CALL32: acceso fuera de límites en sección crítica de cola de entrada. No se afirma reproducido el bloqueo32 con este componente. |
| EarlyQuit32 candidata /32→7 | No ejecutado; condición de parada. |
| Orden inverso33, componentes N2/4/8, matriz33 de red, suite CPU/GPU completa | Pendientes; no se atribuye cobertura no ejecutada. |

Summary candidata registra20 handoffs en esta ejecución,2 callbacks33,2 ACK
publicados y2 consumidos,1 retorno y1 salida de scope. El número de handoffs
no constituye un requisito de éxito ni una métrica de rendimiento.
También pasan controles vivos de CPU distinta, PC CLIENT, scope anidado,
profundidad2 y reentrada, sin incrementar handoffs en esos controles.

### Fallos conservados y diagnóstico del runner

1. Fixturev1 falló al buscar part12 en el overlay disperso. La receta se corrigió
   para leer el archivo original verificado; v1 se conserva, v2 es independiente.
2. Primera invocación del runner: colisión de nombre `token` en su composición
   JavaScript. Se corrigió el nombre local; no cambió código guest.
3. Segunda invocación: sandbox rechazó escuchar en loopback (`EPERM`). El control
   v3 se ejecutó con autorización de red local; se conserva el error de entorno.
4. Primera Summary candidata: `result.json` conserva `pass=false` por una
   expectativa equivocada del **runner**, pese a retornar y consumir ambos ACK.
   Exigía otro poll de admisión cuando el código nativo puede consumir el ACK
   inmediatamente después de readmisión. Se corrigió esa expectativa por
   publicación antes de consumo y ausencia de otra solicitud de cesión entre
   ambos eventos del peer. `summary33-request-first-v2` pasa con ese criterio.
   No se modificó la política ni el binario para resolver esta aserción.
5. EarlyQuit32 falla de forma diferente, en ejecución guest; no se descarta ni
   reemplaza por una repetición exitosa. Se detiene la siguiente etapa.

## Bloqueo exacto de EarlyQuit32

Traza original conservada en:
`local/net4s2-review-v1/earlyquit32-old-request-first/N4D5B0.log`.

```text
sub_4c5720
  4c5753 -> sub_4cc970
    4cc97b: EDX = [7f7478]
    4cc981: push EDX
    4cc986: EnterCriticalSection
      win32::Mutex::lock: memory access out of bounds
```

El coordinador completo consulta la cola original de entrada **antes** de llegar
al CALL `4c590c`. El runner termina informando que no observó callback32; la
causa anterior está en el log HOST, no en el transporte ni en el predicado32.
No se ha volcado el valor concreto de `[7f7478]` en este fallo: no se inventa
su valor ni se presenta como una retención VM de HOST32.

En la traducción base `build/modern-glide3-game-generation-1080-v1`:

- `.30.cpp:29628`, `sub_4c5720`, conserva en ESI la acción y consulta los guards
  nativos; `4c5753` ejecuta `sub_4cc970` antes de los branches de acción.
- `.31.cpp:24760`, `sub_4cc970`, obtiene de `[7f7478]` la sección crítica y
  adquiere mediante `4cc986`; no crea ese objeto.
- `.32.cpp:5124`, `sub_4cd664`, ruta de inicialización de entrada; `4cd755` llama
  al constructor original `4eb2e0` y `4cd75a` publica el objeto en `[7f7478]`;
  después inicializa la cola/registra callbacks. Este bootstrap no lo ejecuta.

El setup de entradas de carrera que ya ejecuta el fixture (`4c63c0/4c63f0`)
no es esta inicialización de cola de frontend. Por tanto, no basta con sus
barreras5/6 ni con copiar un puntero de otra VM.

La siguiente etapa mínima es auditar si el bootstrap original `4cd664` puede
reutilizarse con sus dependencias reales en este componente y sus rutas de
salida. No se ha demostrado todavía. No llamar solamente al constructor y
escribir su resultado como parche de fixture, saltar `4cc970`, ni reducir el
coordinador a un retorno supuesto para acreditar acción4/teardown completos.
Si no es viable, el límite del componente debe conservarse y revisarse el plan
antes de continuar la integración.

## Integridad y pendientes

Se preservan las1119 huellas iniciales de fuentes/archivos preexistentes y los
ocho archivos ajenos. Se comprueban los114 artefactos del inventario protegido,
las previews adicionales y la metadata inicial de23898 archivos de build.
Resultados exactos en `integrity.json` y `build-integrity.json` del directorio
de evidencia. Los derivados S2 utilizan directorios nuevos; intentos fallidos
permanecen disponibles. No se accede a bases persistentes ni se abre Safari.

No hay staging, commit, push ni limpieza. No existe URL S2. Las regresiones
completas y la aceptación Safari de ambos flujos permanecen pendientes. La
prueba futura requiere las dos sesiones descritas en P1, logs de las tres
máquinas y verificación de lobby/roster/Ready/nueva sesión; un ACK de componente
no demuestra el ciclo de carrera ni un destino UI común.
