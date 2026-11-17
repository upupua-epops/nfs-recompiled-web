# NET-4E12Q — Finish7 nativo después de Race Results, N=3

## Conclusión y alcance

**Causa demostrada:** los dos CLIENTS entran en el teardown original antes que
HOST y esperan la petición7 reteniendo sus respectivas VM. HOST termina HOST11,
entra en el mismo teardown y transmite la petición7 original a ambos. Los seis
bytes llegan a cada CLIENT, pero sus receptores quedan esperando la VM del
hilo principal. No pueden ejecutar `sub_4a6c40`, publicar la petición7 ni generar
la respuesta original. HOST espera el primer ACK7, que **todavía no ha sido
emitido**, también con su VM retenida.

El callsite está instrumentado, pero la admisión bilateral Finish7 existente
exige **exactamente N=2**. Ninguna alternativa experimental admite Finish7 N=3.
No es un fallo demostrado de FIFO, transporte, HOST11 ni una espera de sección
crítica en el punto final observado.

**Veredicto: SAFE TO IMPLEMENT**, exclusivamente para una futura admisión
experimental bilateral de `0x4c556e → sub_4a6a10(120,7)`, **N=3, todos los
participantes activos y válidos**, con las guardas independientes descritas
abajo y reproducción de componentes antes de integrarla. No autoriza ampliar
la condición global `N==2`, introducir compensaciones por retiradas, admitir
N=4/8 ni otras barreras. Esta auditoría no modifica código ni valida que las
tres máquinas lleguen finalmente a resultados.

## Entradas, identidades y método

Se analizaron los tres logs completos del ZIP suministrado, sin sustituirlos por
capturas anteriores. ZIP SHA256:
`05a1c8c952d82de0c87bedc9f95c900da7e46dcb38c971bc193999c5083991f1`.
Preview común: `nfs3-net4e12p-pre-runtime8-preview-20261116T175844Z`.

| Archivo dentro del ZIP, abreviado | Identidad nativa | Líneas | SHA256 del log |
|---|---|---:|---|
| `HOST-…browser-log-10.txt` | HOST, máquina0 |950|`b3f443fd58e838b1855e3440633400b9fe49e52cf3779811d9f6c01ccee0e87f`|
| `CLIENT-1-…browser-log-9.txt` | CLIENT, máquina1 |936|`5d64055613301b619a5de58115efb69f1271faa771dba324d5bac4e70d0d01cb`|
| `CLIENT-2-…browser-log-8.txt` | CLIENT, máquina2 |930|`68a508001e145c7a3cf41b0ed5db1ae33fe4dbc43948f44c74bcc8d7a4af8037`|

Las identidades se comprueban con `net4e12p.machine/machines/hostRole`,
`net4d3.localMachine/nativeSlots` y el estado nativo del lobby: N3, slots0/1/2,
época observadora Start1 y sesión compartida coincidente. Los números de hilo
son locales a cada instancia; su igualdad numérica entre navegadores no indica
un hilo compartido.

Se usan los timestamps monotónicos **embebidos en las mediciones**, expresados
abajo en su coordenada UTC del 17-11-2026, no la publicación de la línea. No se
presupone sincronización submilisegundo entre procesos. Los resúmenes finales
son caches explícitas: HOST `cachedForMs=3077.740`, CLIENT1 `4867.280`, CLIENT2
`1269.520` para barreras. No son nuevas observaciones al pulsar Download log.
Se deduplicaron los eventos repetidos en snapshots; no se sumaron contadores
acumulados ni tiempos de espera entre hilos.

Evidencia y verificaciones offline conservadas en
`local/net4e12q-review-v1/`: `inputs.json`, `events.json`, `summary.json`,
`transport-proof.json`, `native-audit.json`, `assembly.txt` y scripts de lectura.
Los logs permanecen locales e ignorados por Git.

## Cronología de las tres máquinas

| Máquina | Tiempo medido UTC | Operación original demostrada |
|---|---|---|
| HOST0 |00:42:30.305980–30.328420|Runtime8 `(30,8)`, target291; dos callbacks/ACK8 publicados y consumidos; retorno y activación nativa de pausa.|
| CLIENT1 |30.319740–30.322360|Callback/request8, consumo, respuesta, retorno y pausa nativa.|
| CLIENT2 |30.324380–30.327220|Mismo recorrido Runtime8 original y pausa.|
| HOST0 |34.628500–34.628740|Acción3: scope HOST11 `4c594c`, llamada `(20,11)` y broadcast `04dc0b00`.|
| CLIENT2 |34.632140–34.632780|Callback11, publicación, consumo, respuesta original `04000b00` y epílogo11.|
| HOST0 |34.633180–34.633380|Callback original de máquina2 y publicación ACK11 de ese peer.|
| CLIENT1 |34.636460–34.637440|Callback11, publicación, consumo, respuesta `04000b00` y epílogo11.|
| HOST0 |34.637980–34.638780|Callback/publicación ACK11 de máquina1; consumo nativo ACK11 de1 y después de2.|
| HOST0 |34.638980–34.639240|Epílogo11, scope-exit y continuación original `4c5951`.|
| CLIENT2 |34.780900|Scope Finish7 en `4c556e`; entrada real `4a6a10` con EAX120/EDX7.|
| CLIENT1 |34.788720|Mismo callsite y argumentos Finish7, antes de HOST.|
| HOST0 |34.800180–34.800340|Finish7, entrada `(120,7)`; envío `04010700`; el scope de envío/proveedor retorna.|
| Tres |Desde aproximadamente35–38 hasta50–53|Nuevas muestras mantienen HOST en `4a6ab0`, CLIENTS en `4a6b87`, fase esperada7; no retorno7.|

Anclas: HOST `[net2i-barriers-final]` línea948, `[net2b-transition-final]`947;
CLIENT1 líneas934/933; CLIENT2 líneas928/927. Sus anillos conservan el call7
final y los eventos originales del intercambio11. El objeto HOST
`net4e12n.operations[phase11]` tiene calls/exits/returns/continuations1,
callbacks/publicados/consumidos **uno por cada peer1/2**, handoffs39, drops0.
No hay llamada HOST10 en esta sesión.

Los tres totales `14 calls / 13 scopeExits` incluyen un Finish7 pendiente;
no significan una pérdida de mensajes. HOST11 tiene su contabilidad propia,
separada del contador heredado. Cada rol tiene Finish7 calls1, exits0,
nativeReturns0 y handoffs0. Runtime8 registra un retorno por máquina. Los
contadores exactos de callback heredados para fase7 permanecen en0.

## Reconstrucción contra el ejecutable original

Se verificaron directamente **4977 encodings de instrucciones en23 funciones**
contra `local/web-data-modern/nfs3.exe`, SHA256
`240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`,
y se desensamblaron con la herramienta Capstone ya instalada en el proyecto.
Esto incluye menú, transición del mundo, teardown, barrera, mapeo de peers,
callback, broadcast y framing TCP. No se recompiló ni ejecutó el juego.

Referencias de la traducción **P realmente preparada**:

- `build/net4e12p-passive-profile-v9/nfs3hp.30.cpp:29668`, `sub_4c5720`:
  acción3 alcanza `4c5942: EDX=11`, `4c5947: EAX=20`, CALL `4c594c`;
  después `4c5951 → 42d800` y retorno de acción3.
- Mismo archivo, línea26615, `sub_4c4be0`: la rama de acción3 en `4c4cee`
  ejecuta la salida original del mundo. Es distinta de acción4/barrera32 y
  de Restart/acción2/barrera10. No se interpreta el rótulo padre Quit Race
  como abandono de sesión.
- `sub_4a35d0 → sub_4c4830 → sub_4c64e0`; `.30.cpp:33835`:
  `4c64e4/4c64ed` comprueban error/modo, `4c64f6..6501` deshabilitan entrada,
  `4c6507 → 4c7bb0`, `4c650c → 4c5560`.
- `.30.cpp:29228`, `sub_4c5560`: guarda EDX/EBP, **`4c5564: EDX=7`,
  `4c5569: EAX=120`, `4c556e: CALL 4a6a10`**. Se ejecuta en ambos roles.
  Solo después del retorno, `4c5573..5580` deshabilita `560100` y elimina
  la sección crítica de entrada de `[7d36d8]`; después viene el epílogo.
  El PC `4c54ee` no es este callsite y no debe reutilizarse.
- `.27.cpp:13006`, `sub_4a6a10`: barrera genérica con un identificador7,
  no un tipo de paquete7 ni una consulta de tiempos de resultados.

### Barrera7 y callback, por rol

| PC nativo | Contrato verificado |
|---|---|
|`4a6a1a`|Guarda fase en `[EBP-4]`. Sale si no hay sesión o hay cancelación. Deadline = reloj`79c1a4` + `(120<<7)`.|
|`4a6a4a..4a6a74`|HOST construye cuerpo EA de4 bytes: tipo4, padding nativo, word7; broadcast original `4a60e0`.|
|`4a6a79..4a6a9f`|Itera peers remotos ESI1..N−1. Conexión nativa `P[j]=[7a21f0+4*j]`, estado `[P[j]+36]`; excluye inactivos y gates`[7a22ca+2*j] !=0`.|
|`4a6ab0..4a6ac1`|HOST espera `ACK[j]=word[7a22ba+2*j] ==7`. En la captura sigue en peer1, ACK0.|
|`4a6b3f..4a6b74`|Al cumplirse ACK: entra en CS nativa`[55ecb8]`, revalida, borra en`4a6b60`, sale y avanza peer. No posee esta CS durante el bucle pendiente anterior.|
|`4a6b87..4a6bb0`|CLIENT espera `word[7a229c] ==7`; reloj/cancelación/conexión HOST constituyen salidas originales alternativas.|
|`4a6bf7..4a6c33`|Solo después de publicar petición7: entra en CS, revalida y consume petición, sale de CS, envía respuesta original tipo4/word7 al HOST.|
|`4a6c38`|Epílogo original de barrera; por sí solo no acredita éxito frente a una cancelación/timeout.|
|`4a6c40`, `.27.cpp:13614`|Callback original tipo4. En CLIENT, publica petición en`4a6cc7`; en HOST mapea conexión con`4a6650`, publica ACK por peer en`4a6c84`.|
|`4a6650`, `.27.cpp:11880`|Busca igualdad de puntero en la tabla original1..N−1; desconocido devuelve−1 y no publica ACK. No debe inventarse peer ni deducirlo del socket sin corroboración.|

No existe una condición adicional de “todos han terminado físicamente la
carrera” dentro de este Finish7. Lo que falta en estas esperas es su intercambio
original. Los efectos de limpieza y la UI de resultados son posteriores.

## Transporte: qué llegó y qué aún no existe

Antes de HOST11, snapshot HOST de00:42:33.695200, ambas colas están vacías.
Después, los deltas son exactamente dos peticiones de6 bytes hacia cada
CLIENT y una respuesta de6 bytes desde cada CLIENT:

```text
HOST → CLIENT1/2: 00 04 04 dc 0b 00   (petición11)
CLIENT1/2 → HOST: 00 04 04 00 0b 00   (respuesta11)
HOST → CLIENT1/2: 00 04 04 01 07 00   (petición7)
CLIENT1/2 → HOST: aún no se ha emitido respuesta7
```

El byte `dc`/`01` es padding observado en la pila original, no un opcode nuevo.
La cabecera TCP de longitud es big-endian; la fase es un word little-endian.
Se verificó la actualización FNV1a de los hashes acumulados con esos bytes,
los deltas12/6 y los hashes/bytes opuestos entre HOST y cada CLIENT. Es
corroboración del flujo registrado, no un volcado directo de la cola ni una
prueba criptográfica de ausencia universal de colisiones.

| Flujo final | HOST socket | HOST TX / RX consumido | CLIENT RX / consumido / pendiente | CLIENT TX |
|---|---:|---:|---:|---:|
|Máquina1|65584|13969 /2552|13969 /13963 /**6**|2552|
|Máquina2|65585|13465 /2398|13465 /13459 /**6**|2398|

Hashes finales HOST-TX/CLIENT-RX: `4282832086`, `183728502`;
HOST-RX/CLIENT-TX: `3244222691`, `2090494769`. HOST tiene **cero bytes
pendientes** por conexión. Los bytes de petición11 están consumidos; los únicos
seis restantes en cada CLIENT corresponden a petición7. El receptor no ha
vuelto a efectuar select/recv para esos bytes: readChecks/recvCalls quedan
fijos. Esto no demuestra un defecto de select; no obtiene la VM para ejecutarlo.

En ambos CLIENTS, `request229c=0`, callback7=0 y no se registra respuesta7.
Por tanto no se puede decir “HOST tiene ACK7 recibido pero sin consumir”.
HOST espera legítimamente un ACK inexistente todavía, mientras el bloqueo de
admisión CLIENT impide generarlo. La futura admisión HOST sería preventiva
respecto al siguiente tramo **demostrable por código y por NET-2P N=2**;
esta captura N=3 no muestra aún una respuesta7 retenida en HOST.

## VM, secciones críticas y relojes

Últimas muestras reales del hilo principal; no horas de publicación:

| Máquina | Muestra UTC | PC | Owner / entrada | Depth / contendientes | Retención inclusiva | Reloj / deadline |
|---|---|---|---|---|---:|---|
|HOST0|00:42:53.380320|`4a6ab0`|7543840 /`4f7fa0`|1 /2|18580ms|7787 /23147|
|CLIENT1|00:42:50.080640|`4a6b87`|7543840 /`4f7fa0`|1 /2|15291.96ms|7387 /22747|
|CLIENT2|00:42:51.887100|`4a6b87`|7543840 /`4f7fa0`|1 /2|17106.24ms|7264 /22624|

Cada navegador tiene su VM independiente. Esas duraciones se solapan y **no se
suman**. Al menos cuatro muestras periódicas por máquina mantienen el mismo
reloj, ACK/gates0 y cancel0, mientras aumenta la retención y siguen las
observaciones de polls. El deadline nativo no ha vencido; su reloj necesita los
hilos que compiten por esa VM. No hay razón para acelerarlo ni cambiar el timeout.

Los receptores nativos `4df730` están en stage3, “transporte despertó,
adquiriendo VM”: HOST hilo135931440 wake2104/reacquired2103; CLIENT1
131730560 1426/1425; CLIENT2 131581960 1036/1035. La VM pertenece al principal,
no a un callback. El testigo P coincide en owner/entrada/depth/waiting.
Sus celdas de último cambio pueden ser anteriores al snapshot; las muestras
repetidas de `net2b-transition` aportan la continuidad de la espera.

`csOutstanding=0`, `slotOverflow=0`; TCP-CS tiene owner0/depth0 y todos sus
intentos registrados completan. En HOST la CS de entrada también está libre;
en CLIENTS esa identidad es **no disponible**, no se inventa un owner0.
La barrera está antes de la adquisición de la CS`55ecb8` de consumo, y el
envío original del HOST ya retornó. No se observa el ciclo input-CS/TCP-CS
considerado en O/E11. Ello no descarta otros interbloqueos en otras sesiones;
sí identifica esta espera como retención VM en la barrera.

## Política actual y comparación con N=2 / HOST11

`experiments/net1/barrier_admission.h:32` registra el callsite bilateral
Finish7; `:104` autentica aplicación, CPU, FS, frame, hilo y argumentos.
`admit()` **`:167–169` exige `word[7a2276]==2` antes de llegar a la cesión**.
Con3, rechaza ambos roles aunque el scope sea válido y se contabilice la llamada.
No hay contador específico del motivo de este rechazo heredado: la condición
exacta se prueba leyendo el predicado servido, no interpretando un contador
`connection` de otro scope.

La traducción P `.30.cpp:29244` usa `BarrierCallScope(..., Finish)` en el CALL
literal. No crea scopes D5B/Runtime8/Continue/N allí. Los pending-PC delegan por
las capas sin scope aplicable hasta la política estable; D5B tiene una lista
cerrada de Loading **sin `4c556e`**. Las fuentes y hashes pertinentes coinciden
con el manifiesto de la preview analizada.

Con N=2, [NET-2P](net2p-race-finish-barrier7.md) validó HOST7 y
[NET-2R](net2r-hot-pursuit-client-barrier7.md) añadió CLIENT7 ante el orden
inverso: CLIENT puede entrar antes de la petición. La aceptación Safari N=2
queda en esos antecedentes; **no se repitió ahora**. La captura actual
reproduce precisamente ese orden con dos CLIENTS. No se deduce cobertura N3
de las pruebas pareadas antiguas.

HOST11 es otro callsite, timeout20, acción3 y solo HOST. Sus guardas de
`experiments/net4e12n/admission.h:6–66` no se pueden copiar como permiso de
Finish7: aquí timeout120, roles bilaterales, CLIENT espera request y HOST ACK
por peer; ESI al entrar **no conserva la acción3**. No exigir ESI3 ni reutilizar
un contexto HOST11 ya destruido. Las respuestas11 ya fueron consumidas una vez
por peer; no sirven como ACK7.

## Predicado mínimo propuesto para una implementación posterior

Mantener la ruta N=2 byte-equivalente y añadir una alternativa experimental
separada que acepte **solo** la conjunción siguiente. Es una especificación
de revisión, no código implementado ni prueba de los operandos futuros:

1. **Procedencia:** scope explícito no anidado alrededor del CALL original
   `4c556e`, clase Finish, EAX120/EDX7 al entrar; misma aplicación, objeto CPU,
   FS, hilo principal vinculado y frame (`EBP == ESP_entrada−24`). Sin lectura
   de direcciones de retorno x86. A `4a6ab0/4a6b87`, rango del frame comprobado
   y `[EBP−4]==7`; cancelar/reentrada/terminate rechazan.
2. **Sesión:** `dword[55e71c]==2`, `dword[7a22e0]==3`,
   `dword[7a22e4]==1`, `word[7a22dc]==0`, `word[7a2276]==3`.
   Capturar identidad al entrar y exigir `net4d3::members(actual,inicial,rol)`
   en cada evaluación: count/local/slots/punteros o conexión HOST estables,
   cada máquina0/1/2 presente una sola vez. Cambio de sesión/pertenencia rechaza.
3. **HOST:** rol nativo HOST y local0, PC`4a6ab0`, ESI **1 o2**.
   Punteros `P[1]`, `P[2]` distintos, dentro del arena
   `7a22e8 + k*108`, `0<=k<7`, rangos108 mapeados, `dword[P[j]+36]!=0`.
   Recuento del arena `Σ(status36!=0)==2`; gates0/1/2 iguales0.
   **Sin compensación por retiradas.** Para peer actual j:
   `word[7a22ba+2*j] !=7` (ACK realmente pendiente).
4. **CLIENT:** rol CLIENT, local1 o2, PC`4a6b87`; estructura HOST original
   `[7a22e8,7a22e8+108)` mapeada, `dword[7a230c]!=0` y pertenencia estable;
   `word[7a229c] !=7`. Este último es **request pendiente de publicación**,
   no “ACK pendiente del CLIENT”. No exigir ACK7 recibido o bytes TCP>0 para
   ceder: el receptor puede necesitar VM antes de que haya bytes observables.
5. **VM:** contexto efectivamente poseído; metadata disponible; owner = hilo
   actual, ownerEntry = principal vinculado (`4f7fa0` en juego), profundidad
   **exactamente1**, **waiting>0 real**. Sin contendientes o metadata no
   disponible: no cesión. Comprobar las guardas de nuevo en cada oportunidad.
6. **Mecanismo:** usar sin modificar la retirada gráfica y
   `net1::barriers::detail::handoff`/readmisión FIFO existentes. Ninguna referencia
   guest debe sobrevivir a la liberación. Comparar CPU arquitectónica y frame
   al regresar sin borrar una terminación legítima. No conservar un permiso
   después de terminar el scope ni ejecutar limpieza en su lugar.

La comprobación HOST es por **cada índice**, no solo ESI1. El CLIENT conserva
la topología real Client-Server: solo su conexión a HOST, sin exigir sockets
directos entre CLIENTS. No se permite interpretar un socket cerrado o status0
como retirada legítima. Fuera de N3/este scope, delegar exactamente la política
anterior. Tampoco se introducen guardas de pausa/target Runtime8: son propias
de otro protocolo local y ya no describen este teardown.

Los logs no exponen todos los punteros/rangos del arena en el instante de
Finish7. Por eso el futuro código **debe evaluarlos**, sin asumir que HOST11
los validó para siempre. Esto no impide una alternativa conservadora que
rechace lo desconocido; sí impide anunciar de antemano que aceptará toda salida
N3 o todo caso con retiradas. Tras handoff se vuelve al flujo original; no se
preserva artificialmente una sesión modificada por un callback.

## Pruebas necesarias y límites del veredicto

Antes de integrar, ampliar el componente original de teardown para tres VM,
sin fabricar ACK/estados de finalización ni implementar un mundo artificial:

| Caso futuro | Condición de aceptación/rechazo |
|---|---|
|Política actual, CLIENTS entran primero|Reproducir retención observada: petición7 real llega, request0, receptor contendiente, sin respuesta7.|
|Nueva alternativa, N3 todos activos|Ambos CLIENTS procesan callback original, publican/consumen request7 y emiten una respuesta; HOST procesa ACK por1/2 y consume cada uno exactamente una vez; retornan los tres.|
|HOST primero / CLIENTS primero / orden1↔2|Mismo flujo y bytes originales; ACK2 puede publicarse antes que ACK1 aunque el bucle HOST espere1 primero. Contabilidad por conexión, sin sumar snapshots repetidos.|
|Solo CLIENT admitido, solo HOST admitido|Controles para distinguir falta de respuesta de falta de consumo posterior; no presentar éxito por una sola cesión.|
|Timeout/ID/site/kind/rol/PC incorrectos; scope anidado/CPU/FS/frame/hilo ajeno|Rechazo, ninguna cesión. Incluir otro callsite que también use fase7.|
|Cancelación/terminate/cambio de sesión o pertenencia|Rechazo o salida nativa; no restaurar una cancelación borrándola.|
|Puntero duplicado, fuera de arena, rango inválido, status0, gate no0 o recuento distinto2|Rechazo; no crédito de retiradas.|
|ACK7 HOST ya satisfecho / request7 CLIENT ya publicado|No cesión de ese poll; continuar instrucciones originales de consumo.|
|Owner distinto, profundidad0/2, metadata no disponible, waiting0|Rechazo; preservar recursividad y FIFO.|
|N2, N4, N8, Runtime8, HOST11/HOST10, Continue, EarlyQuit32, Summary33 y resultados34/35|N2 byte-equivalente; no nueva autorización en otros tamaños/callsites; ejecutar regresiones aplicables sin llamar éxito funcional a una ruta no cubierta.|
|Después de retornar7|Comprobar input-disable/eliminación original del recurso y epílogo; no liberar recursos antes de7. ABI/registros/frame, retirada gráfica antes de VM unlock y FIFO conservados.|

La validación Safari posterior imprescindible es una sesión nueva de tres
participantes: carrera → pausa → HOST Quit Race → Race Results; descargar los
tres logs y comprobar petición7, respuestas, callback/ACK publicado/consumido
una vez por peer, retorno7 y **pantalla original esperada en los tres**.
Una barrera completada no acredita por sí sola todas las fases posteriores:
Summary33 y resultados34/35 siguen separadas y no se autorizan aquí.

No se ejecutó un harness N3 modificado ni una nueva carrera durante esta
auditoría. NET-4E15 no reproduce el mundo y conserva `NOT_REPRODUCIBLE` para
la acción completa. No se necesitan nuevas trazas para demostrar la primera
causa; las actuales bastan para proponer el componente bilateral acotado.
La recuperación completa y posibles bloqueos posteriores siguen pendientes.

## Conservación

Único archivo de proyecto añadido: este informe. Evidencias offline nuevas en
`local/` ignorado; sin cambios funcionales, builds, preview, navegador, staging,
commit, push ni limpieza. Se verifican hashes de los114 artefactos protegidos,
ocho archivos ajenos, previews previas y todos los archivos preexistentes.
Las comprobaciones de esta tarea son lectura/consistencia de logs, binario,
fuentes y conservación; no se atribuyen nuevas regresiones de ejecución.
