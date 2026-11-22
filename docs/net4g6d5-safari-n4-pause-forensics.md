# NET-4G6D5 — Forense del primer Escape en Safari N=4

## Resultado

**A — Causa suficientemente demostrada. Confianza alta para el bloqueo observado.** HOST consume la orden de Pause en la primera carrera. Envía el objetivo **334** a máquinas 1 y 2. Cuando prepara el envío a máquina 3, el hilo de mundo queda en `0x4f709a` esperando TCP-CS mientras posee Input-CS. El receptor posee esa misma TCP-CS y queda en `0x4c624b` esperando Input-CS dentro de un callback de entradas **EA tag 6**. Los dos propietarios y las dos esperas se mantienen durante tres muestras, separadas por **10,000 s** entre la primera y la última. La tercera adquisición es el productor de entradas esperando TCP-CS. Los tres ya habían cedido la VM en el wrapper de Enter.

El bloqueo está **antes del send del tercer destino y antes de Runtime8**. Los otros dos envíos completan 14/14 bytes y sus destinatarios consumen el frame. Esta captura satisface **NATIVE PAUSE WITNESSED** y **DEADLOCK REPRODUCED**. Quedan **INCONCLUSIVE** el riesgo de envío parcial y el orden entre dos órdenes genuinas de Pause. La causa justifica diseñar una intervención mínima. La adquisición anticipada de TCP-CS sigue siendo un diseño condicional, sin validación suficiente para NET-4G6E. [Criterios de decisión](net4g6d5-net4g6e-decision-gates.md)

## Procedencia, identidad y duplicado

Los cinco originales corresponden a la preview `nfs3-net4g6d5-pause-lock-witness-20261120T011644Z`. Las referencias `H:L935` o `C2:L948` apuntan al número de línea del archivo original. Las horas se expresan en UTC. Dentro de una VM se ordenan los hitos por la secuencia y el tiempo monotónico del testigo. Entre VM se correlacionan roster, dirección, socket, ordinal de protocolo, objetivo y bytes por stream. Los tiempos de ventanas distintas sitúan la captura de forma aproximada, sin medir latencia ni orden total.

| Referencia | Sufijo del archivo | Identidad nativa y línea de control | Intervalo de captura |
|---|---|---|---|
| H | `-5.txt` | Máquina 0, HOST, `hostRole=1`, D5 L912 y lobby L957 | 01:41:09.231–01:43:07.380 |
| C1 inicial | `-3.txt` | Máquina 1, CLIENT, D5 L928 y lobby L969 | 01:41:11.404–01:43:05.591 |
| C1 | `-4.txt` | Máquina 1, CLIENT, mismos D5 L928/L953, lobby L974 | 01:41:11.404–01:43:05.650 |
| C2 | `-2.txt` | Máquina 2, CLIENT, D5 L910 y lobby L962 | 01:41:13.364–01:43:04.339 |
| C3 | `.txt` sin sufijo | Máquina 3, CLIENT, D5 L911 y lobby L953 | 01:41:15.408–01:43:03.018 |

Las cuatro VM conservan `machineCount=4`, mapa `[0,1,2,3,-1,-1,-1,-1]`, huella de sesión compartida `359701456` excluyendo la máquina local, y `session=1/race=1` en D5. El HOST asocia los streams virtuales 65542/65543/65544 a los CLIENTS 1/2/3 por las direcciones de los eventos `Accepted` y por el `READY` de transporte de cada CLIENT. Los handles Winsock HOST son 134265/136081/137794. H:L573–574, L663–664 y L747–748. Confirmación independiente mediante los totales y hashes RX de los tres CLIENTS.

`-4.txt` comienza con los **1.492.468 bytes exactos** de `-3.txt` (973 líneas). Añade 152.172 bytes en L974–978, un segundo volcado 59 ms después, sin evento nuevo de juego. Repite las cuatro cachés de lobby, transición, barreras y reloj con sus edades y otro registro de descarga. Cotejados los JSON, la última muestra periódica de barreras de esa VM sigue siendo L964, 01:43:01.518. Las dos descargas no son dos pausas ni dos participantes.

<details>
<summary>SHA-256 de los cinco originales</summary>

| Archivo | SHA-256 |
|---|---|
| Sin sufijo | `bbe3bbbc85c321c6a0feda6e6285e1b1d9c6dcf9a5ed1edca11287d5c8e84ed5` |
| -2 | `065b406983c31b595532d976a8e09183a89f7ca99b05eb69e862a5473a205131` |
| -3 | `bcba3aa9d8881160b1cccd5fe0c3841d1dabc6310e548cb80eaf0df10f0bceb0` |
| -4 | `60fa08a22764a7892ff1c169af716ab8d8bd2ee8f3fc9eceab0fab8f4ac31a83` |
| -5 | `2c628783cd6aacfd2235bf368232e0b938881a2ce84ce2a960be79bea25b78d8` |

</details>

## Cronología causal

| Hito | Evidencia |
|---|---|
| Start y primera carrera | H:L885 aún muestra 10/10 scopes. D5 registra la preparación de input `0x4c64ac` alrededor de 01:42:42.264–42.266 en cada VM (H:L912, C1:L928, C2:L910, C3:L911). Las cuatro llegan a 12/12. En H:L911, el ring de barreras conserva tres callbacks/publicaciones/consumos para la fase 6 y el retorno nativo a 01:42:42.270, secuencia de barreras 143. La fase 6 es la última completada en el observador Loading. Las secuencias de ese ring pertenecen a otro contador que el D5/E12P. |
| Progreso previo | En H:L911→L925 el reloj del timer pasa de 8341 a 8924, el tick de mundo de 205 a 497 y el consumidor de 103 a 249. Objetivo, pending y pausa siguen a 0. C1:L940, C2:L935 y C3:L925 documentan mundo y consumo ya activos. H:L925 tiene un `csOutstanding=1` transitorio del productor y una adquisición S del receptor, mientras I aparece libre. Es una muestra anterior a Escape sin el ciclo de esta traza. |
| Escape llega y se consume la acción | H:L935 E12P conserva key-down `WM_KEYDOWN=256/VK27` en etapa navegador 10, sec 1382764 a 01:42:53.392360. Las etapas SDL/Win32 11–15 llegan a sec 1382809 a 53.396560. H:L936 D5 observa EAX=1 a `0x4c4e20`, sec 1383292 a 53.418600, después de `0x4c4e1b → 0x48f7b0`. Esto acredita el flanco de acción además de la entrega registrada. No hay traza independiente del buffer interno de DirectInput. La ruta de teclado aún entrega key-up durante el bloqueo. |
| Rama local HOST e Input-CS | H:L936 sec 1383296 en `0x4c55d7` observa target=0/pending=0. El consumidor 331 ya supera el límite inicial 64. I se adquiere con profundidad 1, sec 1383300 a 53.418620 (H:L935). En `0x4c565d`, sec 1383326, aparece objetivo 334 desde productor 332. En el CALL `0x4c566d`, sec 1383329 a 53.419180, pending=1. E12P sec 1383327 verifica EDX=EBP−12, EBX=12 y los tres DWORD del buffer original `8,0,334`. Es tag 8/subtipo 0. EAX=0 pide difusión. |
| Primeros dos destinos | H:L936 `0x4f70d6/db/7158`. La operación 1383413 retorna 14/14 y pendiente 0 en socket 134265. La operación 1383550 retorna 14/14 y pendiente 0 en socket 136081. Ambas pertenecen al CALL de difusión 1383329. Los resultados se miden a 53.420400 y 53.421460. En cada CLIENT destinatario se observa publicación y consumo de la orden original. |
| Coincidencia con recepción | En el intervalo del segundo send aparece la espera S del productor, sec 1383542 a 53.421340. Luego el receptor adquiere S, sec 1383564 a 53.421480. E12P capta peek/dispatch, con callback `0x4c61e0` y tag 6 (H:L935 sec 1383585 y 1383593). H:L934 conserva también `0x4a645e`, ECX=6, con VM del receptor a profundidad 1 antes de su espera. |
| Tercer destino y cierre del ciclo | H:L935 muestra entrada a proveedor `0x4f7030`, sec 1383578, EAX=8004544 (`0x7a23c0`), el registro del tercer remoto, y EBX=12. Mundo alcanza etapa 2 en `0x4f709a`, sec 1383581 a 53.421480. El receptor llega a etapa 2 en `0x4c624b`, sec 1383596 a 53.421540. Falta el send para ese destino porque el Enter anterior sigue bloqueado. El scope del broadcast permanece en entrada. |
| Ventana estable | H:L935/L945/L954 a 01:42:55.354, 01:43:00.354 y 01:43:05.354 conservan idénticas posesiones y esperas, etapas 2 y profundidad 1 en ambos objetos. El timer sigue obteniendo VM y el ingreso TCP sigue creciendo. El mundo permanece en tick 662. Los CLIENTS agotan sus entradas y siguen evaluando el poll de coordinación. |

## Tres adquisiciones del HOST

Ambos locks se identifican por **slot del PE, storage guest, identidad de objeto del port y generación**, dentro de la VM HOST. Los tres hilos coinciden en los snapshots H:L935/L945/L954. Los IDs de host se repiten a veces entre Safari separados y no establecen identidad entre procesos.

| Hilo y entrada guest | Posee al quedar bloqueado | Espera original, etapa 2 | Último progreso de adquisición y release acotable |
|---|---|---|---|
| Mundo 8059912, `0x4f7fa0`, FS 16904192 | **I** slot `0x7d36d8`, storage `0x1140c00`, objeto 121898336, gen 1, profundidad 1. Inicio sec 1383300, 53.418620. | **S** en `0x4f709a`, sec 1383581. Dueño 139696256. | I está adquirido en la rama de `0x4c564a`. La difusión solo libera I al pasar `0x4c5679`, después del retorno. Las dos tomas previas de S del recorrido Pause concluyeron con send y actualización de pendiente. La adquisición posterior de S por el receptor prueba que el mundo soltó S del segundo destino, por el camino de éxito `0x4f717f`. La última fila de lock del mundo conserva la espera actual y ya no conserva aquella fila de release. |
| Receptor 139696256, `0x4df730`, FS 68509696 | **S** slot `0x564480`, storage `0x1140fe0`, objeto 96862832, gen 1, profundidad 1. Inicio sec 1383564, 53.421480. | **I** en `0x4c624b`, sec 1383596. Dueño 8059912. | Tomó S en la ruta de recepción y avanzó hasta el callback tag 6. El release I `0x4c6267` previo sí aparece completado con etapa 10 en H:L925, sec 1328498. Corresponde al callback anterior. En el bloqueado, ni el Leave I de ese callback ni la vuelta al consumo y al Leave S pueden llegar antes de la adquisición de I. |
| Productor 122612504, `0x4df730`, FS 58011648 | Ninguna de las dos CS. El tag 6 saliente viene de `0x4c60c0`, que libera I antes de `0x4c61ce → 0x4a60e0`. | **S** en `0x4f709a`, sec 1383542. En la ventana estable, dueño 139696256. | H:L935 conserva entrada `0x4c60c0` sec 1383261 y broadcast de 33 bytes sec 1383310. Su ruta original `0x4c6146` libera I antes del send. H:L911 conserva un Leave anterior del proveedor `0x4f717f`, etapa 10, sec 829289. Su espera actual no añade otra arista de posesión al ciclo. |

El recuento de etapas cierra con una toma de I pendiente de completarse y dos de S: I `stage2/3=1190/1189`, S `4383/4381`. Los respectivos recuentos de posesión/liberación observadas quedan en 1189/1188 y 4352/4351. Los contadores preservan cobertura acumulada, mientras cada lane de hilo guarda solo el último evento. No se usan para inventar una cuarta espera ni un último epílogo sin testigo.

```text
Mundo HOST 8059912 ──espera S (4f709a)──► S ──poseída por──► Receptor 139696256
      ▲                                                                     │
      └──posee I (4c564a)──────────── I ◄──espera I (4c624b, callback tag 6)─┘

Productor 122612504 ──espera S (4f709a)──► S
```

En ambas llamadas Enter, la etapa 2 sucede después de `unlockContext` y antes del lock SDL de la CS. La readmisión VM posterior solo empieza en etapa 4. En trazas de entrada, el mundo o el receptor aún son dueños de VM a profundidad 1, como se espera antes de esa cesión. En las tres muestras bloqueadas la celda de VM tiene dueño 0, profundidad 0 y muestra de unos 4–5 ms de antigüedad. Los contadores de adquisiciones/liberaciones observadas de VM pasan de 44019/44019 a 47282/47282 y a 50482/50482. El reloj HOST avanza 9621→10261→10901 en otro hilo. Esto demuestra cesiones y progreso de VM, aunque una muestra puntual libre no implica que quede libre de forma continua. No hay una arista duradera de espera por VM en el ciclo.

[Enter/Leave Win32](../src/lib/winapi/kernel32.cpp#L213) · [Retirada antes del unlock de VM](../src/lib/winapp.cpp#L361) · [Cobertura de propietarios E12P](net4e12p-pre-runtime8-passive-diagnostics.md)

## Transporte, callbacks y último progreso por máquina

| Destino | Datos HOST → CLIENT | Ejecución EA y efecto |
|---|---|---|
| C1, stream HOST 65542 | Send 14/14, pendiente 0, socket 134265 (H:L936). H TX y C1 RX coinciden en **16196 bytes/hash 247557602** (H:L934, C1:L951). | C1:L953, receptor 131833248. `0x4c5b67` sec 1638295 lee 334, `0x4c5b79` sec 1638296 observa pending=1, `0x4f6769/6e` sec 1638315/1638317 consume los 14 bytes a 53.453100 local. |
| C2, stream HOST 65543 | Send 14/14, pendiente 0, socket 136081 (H:L936). H TX y C2 RX **15692/hash 3465683343** (H:L934, C2:L946). | C2:L948, receptor 131901160. Sec 1563222/1563223 lee objetivo 334 y publica pending=1. Sec 1563240/1563244 consume 14 bytes a 53.423060 local. |
| C3, stream HOST 65544 | Proveedor del tercer remoto llegó a `0x4f709a` mientras I seguía poseída. H TX y C3 RX **15041/hash 3902843915** (H:L934, C3:L935) son todo lo que se transfirió hasta esa ventana. | C3:L935/L947 intercambia entradas y drena su RX a 0 bytes en cola. Tag 8 acumulado=0, objetivo/pending 0 en C3:L936/L948. La orden **no llegó a enviarse** a ese destino. No queda un Pause sin despachar en su FIFO. |

El prefijo de longitud que construye el proveedor es de dos bytes big-endian para los 12 de payload. Los DWORD del HOST y el PE permiten reconstruir el frame esperado `000c08000000000000004e010000`. Los logs no incluyen una captura de payload del socket para recitar como medición independiente. Sí incluyen retorno de send, objetivo recibido, despacho, publicación, longitud consumida y comprobación cruzada de hashes agregados por stream.

H:L934/L944/L953 conserva los TX fijos y los RX en aumento. Los bytes pendientes en HOST pasan de **640/624/608** a **1920/1904/1888** y **3200/3184/3168** en los tres streams. El consumo queda fijo en **3034/2696/2614** y las llamadas recv/peek tampoco avanzan. Estado de conexión establecido, `error=0`, transporte `dead=0`. El receptor ya entró a un callback tag 6, pero éste no llega a su actualización bajo I ni retorna para que se consuma ese frame. Las llegadas posteriores quedan en la cola antes de despacho. No es posible asignar un tag a todos los bytes acumulados a partir de sus totales. El contador de dispatch tag 6 HOST queda fijo en 861.

C1 y C2 publican y consumen la coordinación **tag 8**, luego su poll retorna sin activar la pausa porque `consumidor=332 < objetivo=334`. Las 12 llamadas/12 salidas por VM son anteriores a esta orden. Los contadores Runtime8 quedan en cero para CALL, callbacks, solicitudes, publicación y consumo de ACK8, respuestas y retornos. Con el CALL HOST aún por delante, no existe un ACK8 publicado y pendiente de consumo. H registra 48 consumos de ACK de preparación ya concluidos, sin nuevos timeouts/cancelaciones. C3 retorna de su poll con objetivo y pending a cero. Las fases 10/11 y Continue quedan sin invocar. El hecho de que dos callbacks de coordinación genuinos retornaran no implica que el juego entrara en el menú.

| Safari | Último progreso verificable y muestra posterior |
|---|---|
| H | El mundo entra en `0x4c55a0` y alcanza la espera de S descrita arriba. Tick mundo 662, consumidor/productor 331/332, `pause=0`, pending/target 1/334. El timer sigue hasta 10901 a 01:43:05.348720 (L954). Presentaciones por ventana 246→141→0→0 (L920/L930/L940/L949). |
| C1 | Después de consumir Pause, el mundo llega a tick 664 y consumidor/productor 332/332. El poll `0x4c55a0` sigue retornando, incluido 01:43:01.509900 (L964), pending/target 1/334, `pause=0`. El timer 9504→10144 y TX 3978→5258 (L951/L963) siguen avanzando. Presentaciones 91→0 (L947/L959). |
| C2 | Mismo punto nativo, tick 664, 332/332 y pending/target 1/334. Nuevo retorno del poll a 01:43:03.356820, timer 9489→10129 (L947/L959). TX 4096→5376 (L946/L958). Presentaciones 3→0 (L942/L954). |
| C3 | Tick 662, 331/331, pending/target 0/0. El poll vuelve a retornar hasta 01:43:00.389320, timer 8997→9637 (L936/L948). TX 3238→4518 (L935/L947). Presentaciones 142→0 (L931/L943). |

Los contadores Glide3 son por ventana, no acumulados. Los resúmenes de rendimiento de reloj excluyen intervalos según foco y otras condiciones. La prueba de avance o detención de mundo procede de los campos guest muestreados por E12P y del contador de presentaciones, con independencia de que una descarga indique una caché antigua. En los CLIENTS `csOutstanding=0` en las muestras finales y el poll, los timers y las liberaciones cambian. Su detención de mundo encaja con el cese de las entradas del HOST.

## Cotejo nativo y límites de la prueba

Se cotejaron los tramos pertinentes del PE Modern 1.6.1, SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`, con la traducción del perfil D5. `0x4c564a` toma I antes de escribir target/pending y llamar a `0x4c566d → 0x4a60e0`. El broadcaster consulta estado del remoto y llama a `0x4f5310` desde `0x4a6369` con la dirección `0x7a22e8 + índice*108`. `0x7a23c0` es la tercera de esos registros remotos. En `0x4f7030` el proveedor comprueba el pendiente en WORD +6 antes de `0x4f709a`. El salto al Enter requiere haber pasado esa comprobación. Solo después del Enter queda accesible `0x4f70d6`. La recepción usa el mismo slot S en `0x4f6665`, hace peek, llama al dispatch `0x4f6751 → 0x4a645e` y el tag 6 entra en `0x4c61e0`. El lock I en `0x4c624b` precede a la actualización original `0x4c625b`, al Leave I y al recv consumidor `0x4f6769`. `0x4c56c7` se ejecutaría solo después del retorno de difusión y de alcanzar el objetivo de input.

La implementación actual de cesión G2 y las políticas Runtime8/Continue se llaman dentro de los polls auditados de `0x4a6a10`, con scope, PC, owner, depth y contendientes. El bloqueo observado llega antes de ese CALL. Los wrappers de CS ya ceden VM. Una admisión de barrera adicional, un ACK producido artificialmente o un cambio en FIFO no resuelve que cada dueño esté esperando la CS que posee el otro. [Ruta PE de Escape](net4g6c-escape-pause-native-audit.md) · [Recursividad y reintentos del proveedor](net4g6d2-expanded-lock-graph.md) · [Política Runtime8](../experiments/net4e2b/admission.h) · [Mecanismo G2](../experiments/net1/barrier_vm_handoff.h)

- **Retención D5.** El HOST conserva los 11 ordinales 1–11. C1 y C2 conservan uno de mundo y cuatro de recepción cada uno. C3 conserva su único hito de preparación. Todas las publicaciones D5 tienen `overwritten=0` e `incoherent=0`. `slotOverflow=0` y drops de barreras/transición 0 en las muestras relevantes. E12P retiene estados actuales por lane. Sucesos intermedios pueden quedar reemplazados aunque el contador de pérdidas sea 0. El ring general HOST conserva 128 eventos de barrera y la consola inicial solo 64. El cero de Runtime8 está respaldado también por sus contadores dedicados y la ruta HOST interrumpida.
- **Frescura.** Las celdas de dueños y esperas relevantes son individualmente coherentes en H:L935/L945/L954 y no constituyen un snapshot global atómico. I/S tienen edad aproximada de 1,93→6,93→11,93 s. Los mismos dueños, generaciones, secuencias, contadores y etapas permanecen mientras avanzan la VM, el timer y el ingreso TCP. Esta combinación acredita una posesión persistente. Los volúmenes `-final` son copias JS con edad explícita. En C1 L974–978 no sustituyen L963/L964.
- **Coste.** El nuevo JSON D5 HOST de L936 ocupa alrededor de 1,3 kB de texto y el de cada CLIENT receptor alrededor de 0,8 kB por publicación relevante. El coste estructural del ring es de unos 99 KiB. El `appendMs` HOST de L938 es 0,08 ms para 10 registros de todos los canales. Mide el append agregado del launcher y no mide la serialización ni el coste del hook bajo contención. Esta sesión carece de un control emparejado que permita atribuir el momento exacto de la contención o su aparición en la primera carrera al observador. El grafo de espera original sí queda demostrado.

[Formato de testigos](net4g6d5-passive-witness-design.md) · [Implementación del historial D5](../experiments/net4g6d5/witness.h) · [Semántica del wrapper E12P](../experiments/net4e12p/state.h)

## Decisión y evidencia pendiente

**A para el incidente, NET-4G6E pendiente de validar el diseño.** Los tres snapshots estables confirman la misma inversión de locks observada en G6C. Aquí aparece en la primera carrera, por lo que Restart y Results no son prerrequisitos del mecanismo. La pérdida de teclado, una espera de ACK8, una retención global de VM, una desconexión del relay o una presentación bloqueada como primera causa quedan contradichas por el recorrido observado. El tercer hilo se frena por S y no se necesita para cerrar el ciclo.

**Envío parcial.** Las dos operaciones de esta difusión devolvieron 14/14, con pendiente cero. La tercera esperaba S antes del send. No se capturó un pendiente anterior ni un vaciado del mismo proveedor durante los reintentos de esta difusión. El máximo TX acumulado por conexión en HOST fue 16196 bytes frente a una ventana virtual de 65536 bytes. Eso da contexto para esta captura, sin excluir envíos cortos en otras condiciones. El caso D3 de transporte aislado conserva su alcance. Aquí no se cumple **PARTIAL SEND DURING PAUSE WITNESSED**.

**Orden local/remoto.** La orden observada es local en HOST. El receptor que cierra el ciclo procesa tag 6, y las dos publicaciones CLIENT corresponden a la difusión HOST. No hay una segunda solicitud genuina tag 8/subtipo 0 ni testigo de `0x4c5b34/0x4c5b53` que mida su carrera contra la prelectura local. Aquí no se cumple **LOCAL/REMOTE ORDER WITNESSED**. Tampoco se observan rutas de error, cierre, cancelación o adquisición de terceros locks que validen la ampliación de S.

El siguiente experimento útil para decidir la envolvente es **capturar el antecedente de envío corto**, usando D5 primero. En el baseline, conservar por conexión un `0 < sendResult < requested`, su cursor y pendiente, su coincidencia con `0x4f704c` durante Pause, y `0x4f67d3/0x4f67e9/0x4f683d` de un worker que lo vacía **antes** de `0x4a62af`. Un intercalado así demostraría la dependencia de progreso que la posesión anticipada de S impediría. Si esa evidencia necesita control de entrega, aplicarlo en una prueba autorizada con crédito original, conservando el orden y los bytes. Si la envolvente sigue siendo viable, medir aparte una orden CLIENT auténtica coincidente con la prelectura HOST y contrastar callbacks, publicaciones y consumos. Repetir únicamente Escape hasta obtener otro ciclo aportaría poco al riesgo pendiente.

[Condiciones de decisión D5](net4g6d5-net4g6e-decision-gates.md) · [Prueba de envío acotado D3](net4g6d3-partial-send-experiment.md)

## Integridad

Análisis de las cinco capturas en copias temporales y cotejo del PE existente. El único archivo añadido al árbol es este informe. Se verificaron las huellas de los 114 artefactos protegidos, los ocho archivos ajenos y el checkpoint `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. Pasaron `git diff --check` y `git diff --cached --check`.
