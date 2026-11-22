# NET-4G4A — Auditoría nativa de HOST10 y HOST11

El PE Modern 1.6.1 permite formular la espera HOST de ambas operaciones con índices dinámicos. En el código local, NET-4E12N concede cesiones para ambas con N=3 y todos activos. HOST11 tiene además la ruta histórica NET-4E13B para N=2. Los bloqueos causales y la corrección por componente están demostrados en N=3. Falta ejecutar el componente de cada operación con N=4…8.

Se contrastaron el PE `local/web-data-modern/nfs3.exe`, SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`, y los hooks traducidos de NET-4E12N. El desensamblado dirigido leyó las secciones del PE por RVA con Capstone x86 de 32 bits. Las rutas ya auditadas de framing y de resultados se cotejaron con los informes previos. La base de trabajo es `port-web`, con HEAD y la referencia local `origin/port-web` en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` y los cambios locales G2/G3/G3A. [NET-4E12M](net4e12m-host-menu-transitions-audit.md), [NET-4E12N](net4e12n-host11-host10-n3-fix.md), [NET-4S4](net4s4-n4-native-sync-audit.md)

## Dos operaciones del coordinador

`4c4be0` recoge la acción mediante `44bac0` en `4c4c07` y llama a `4c5720` en `4c4c0c`. En el coordinador, `4c572b` copia EAX a ESI. El prólogo continúa con modo DWORD `[6fd3b0]` distinto de 0 y 1 y submodo DWORD `[6fd3a0]` **con signo** ≤1. Consulta la cola nativa en `4c5753 → 4cc970` antes de bifurcar por rol en `4c57a7..4c57b1`. El HOST procesa controles previos al despacho. Ese recorrido usa `6fd514`. El bucle de ACK posterior usa el count de sesión `7a2276`. Mantener ambos límites en sus propias rutas.

| Operación | Selección HOST en `4c5720` | Entrada CLIENT | Continuación nativa |
|---|---|---|---|
| **Restart Race** | Acción2 en ESI al despachar `4c587c`, tabla `4c5704` → `4c58c2`. EDX10 en `4c58c2`, EAX20 en `4c58c7`, CALL **`4c58cc`** (`e83f11feff`). | Con request10 ya publicado en WORD `[7a229c]`, `4c59bf..4c59c5` salta a `4c58c2`. Comparte CALL. La acción ESI de entrada de CLIENT no autentica una acción HOST. | `4c58d1 → 42d800`, devuelve acción2 en `4c58d6`. La rama `4c4c64` sale de la vuelta de mundo y escribe `[7d3698]=1`. `4a3787` decide el ciclo de reinicio. `4a37de → 4c63f0` inicia input5/6 en `4c6429/4c64c8`. |
| **Quit Race → Race Results** | Acción3 en ESI al despachar a `4c5924`. La rama marca DWORD `objeto+2c4=1` para los objetos del recorrido `5efa48/5efda4`. EDX11 en `4c5942`, EAX20 en `4c5947`, CALL **`4c594c`** (`e8bf10feff`). | Tras request11 publicado, `4c59cb..4c59cf` salta a `4c5a41`, que ejecuta su preparación original de objetos y llega a `4c5942`. Comparte CALL. | `4c5951 → 42d800`, devuelve acción3 en `4c5956`. La rama `4c4cee` limpia pausa/restart y fija la salida del mundo. La salida auditada `4a35d0 → 4c4830 → 4c64e0 → 4c5560` llega al teardown Finish7. |

Acción4 entra por `4c58e4` y ejecuta `4c590c(20,32)`. Acción5 entra por `4c5964`, pone ESI=1 en `4c598c), ejecuta **otro** CALL `4c5991(20,11)` y escribe cancelación en `4c59a0`. El valor 11 y el timeout 20 serían insuficientes para distinguir las acciones3 y5.

En las capturas NET-4E12M se completó Runtime8 y se activó pausa antes de la selección. Para el hook de 10/11 la fase acreditada es el CALL del coordinador y el ID guardado por la barrera. El PE no consulta un testigo de Runtime8 ni una fase de diagnóstico de pausa como precondición de esos CALLs. El control `[7d36c4]` sí puede redirigir el despacho a acción1 durante el recorrido previo. Se autentica la acción que realmente alcanza el CALL, antes de que la barrera reutilice ESI. [Matriz de callsites](net4g1-callsite-policy-matrix.md)

## Send, espera, publicación y consumo

| Dato nativo | Uso comprobado |
|---|---|
| WORD `7a2276`, WORD `7a2278`, ocho WORD con signo desde `7a227a` | N original, máquina local, mapa slot→máquina. La política exige HOST local0 y cada máquina original una vez. Slots vacíos son negativos. |
| DWORD `P[m]=[7a21f0+4*m]`, `status36=DWORD[P[m]+36]` | Conexión nativa HOST por máquina. Arena `7a22e8+108*j`, `0≤j<7`. El registro `7a22e8` en CLIENT representa su conexión HOST, con status en `7a230c`. |
| WORD `G[m]=[7a22ca+2*m]` | Gate por máquina. La selección inicial de espera usa gate0 además de status no cero. |
| WORD `A[m]=[7a22ba+2*m]`, WORD `R=[7a229c]` | Mailbox HOST por peer y request CLIENT. `4a6ab0` y `4a6b87` extraen la palabra alta con extensión de signo a partir de la lectura DWORD contigua. Para IDs positivos 10/11 el test de igualdad es el mismo sobre el WORD. |
| `55e71c=2`, `7a22e0=3`, `7a22e4=1`, WORD `7a22da!=0`, WORD `7a22dc=0` | Guardas del perfil para TCP, sesión establecida, CS, HOST y sin cancelación. El PE publica capacidad 8 en CS en `49e6ca` y 2 para topología0 en `49e6be`. |

1. `4a6a10` salva el ID en `[EBP-4]` y sale temprano si sesión0 o cancelación. Calcula un plazo común a la invocación con EAX×128 y el reloj `79c1a4`. El HOST llama a `4a60e0` con EAX0 en `4a6a74`. El broadcast CS recorre los siete registros y envía en `4a6369 → 4f5310` para cada `status36!=0`, sin filtrar por gate. La ruta de fallo de envío puede llegar a `4a6650 → 49ecf0`.
2. El conjunto de espera se obtiene de otra fuente. `4a6a79..4a6a83` relee N y acota ESI a los remotos 1…N−1. `4a6a89..4a6a9f` selecciona `P[ESI]`, comprueba status y gate. Una entrada inelegible limpia su celda en `4a6aa3` y avanza. El poll `4a6ab0` compara solo el ACK del peer ESI actual. Un mismatch va a `4e7630(0)` en `4a6ac9`, y después a cancelación, relectura de status y plazo. Esa vuelta no repite el test inicial de gate. Cancelación puede retornar, y la rama de inactividad o timeout puede dar lugar a retirada y avance. El timeout prepara tag4/ID12 y el camino CLIENT puede cancelar. El epílogo `4a6c38` por sí solo también es compatible con salidas sin éxito.
3. El framing de `4f7030` suministra longitud `00 04`, luego tag4, un byte de padding original e ID little-endian de 16 bits. NET-4E12M observó peticiones `00 04 04 dc 0a 00` y `00 04 04 dc 0b 00`, con replies `00 04 04 00 0a 00` y `00 04 04 00 0b 00`. Los bytes de padding se verifican conforme a su procedencia en cada ejecución. `4f68c0/4f6640 → 4a6440 → 4a6c40` entrega el callback. CLIENT publica en `4a6cc7`, revalida bajo la CS nativa `55ecb8`, limpia en `4a6c12` si coincide y envía al HOST en `4a6c33`. HOST usa `4a6650` para identificar el índice por igualdad de puntero en el mapa vigente y publica en `4a6c84`. Un origen desconocido no publica.
4. En HOST, un match en el poll conduce a la CS y puede cambiar antes del recheck de `4a6b5c`. Solo el store `4a6b60` con el valor correcto acredita el clear, antes de `4a6b67`. El bucle avanza en `4a6b74`, relee el límite y retorna por la rama original. No hay un contador fijo de ACK independiente de lo que ocurra en las ramas nativas. Para 11, el callback tag8/control3 en `4c5b00`, tramo `4c5bb3..4c5bd1`, puede escribir el mismo valor numérico. `4c57db..4c5825` procesa/limpia ese control antes del despacho HOST. Identificar el escritor y el frame, además del valor, para acreditar un **ACK de barrera**. [Arquitectura NET-4S1](net4s1-client-server-sync-architecture.md), [NET-4E12H](net4e12h-disconnect-symmetry-audit.md)

### Retirada y cambios de pertenencia

`49ecf0` puede escribir gate2 en `49ed44` y difundir el vector original por tag14 en `49ed92`. `49ec70` recorre su límite `6fd514`, llama a `49ecb0` para el cleanup y escribe gate1 en `49eca1`. Un peer con gate2 y status vivo puede ser destinatario de envío y quedar fuera de la selección de espera. Después de limpieza con status0 puede quedar fuera de ambos aunque N conserve el roster original. Un FIN o WebSocket cerrado por sí solo no demuestra ese recorrido. Incluso gate1/status0 requiere procedencia y contexto para certificar un caso de retirada. Ninguno se usa aquí para conceder cesiones de 10/11. Los créditos de Runtime8/Continue conservan sus contratos. [NET-4E12D](net4e12d-host9-predicate-verdict.md), [NET-4S4](net4s4-n4-native-sync-audit.md)

## Qué se observó en ejecución

| N=3, evidencia retenida | HOST | CLIENTS |
|---|---|---|
| NET-4E12M, Restart | CALL10 en 03:43:46.354240. En la muestra de 03:43:56.191680, PC `4a6ab0`, peer1, owner entrada `4f7fa0`, profundidad1, cuatro contendientes. Seis bytes originales pendientes en cada enlace, receptor stage3 previo a readmisión y cero publicación10. | Ambos consumen request10 original, responden, retornan y entran en la nueva espera input5. |
| NET-4E12M, Race Results | CALL11 en 03:40:09.753520. En 03:40:24.589680, mismo PC, peer1 y entrada, profundidad1, tres contendientes. Seis bytes por conexión, receptor stage3 y cero publicación11. | Ambos responden y retornan de11. Llegan a Finish7, sin request7 emitido desde HOST en esa ventana. |
| Componentes OFF de NET-4E12N, ambos órdenes por operación | Los cuatro resultados retenidos tienen profundidad1, dos contendientes, cola `[6,6]`, publicaciones y consumos `[0,0]`, cero retornos HOST. | Los dos CLIENTS retornan en cada caso. |
| Componentes G3, política N vigente, ambos órdenes por operación | Los cuatro resultados retenidos tienen colas `[0,0]`, publicaciones y consumos `[1,1]` y un retorno HOST. | Ambos retornan. La fixture llama a la barrera completa con entrada declarada. Su contador de continuación del coordinador queda en cero. |

Los datos de owner/profundidad son muestras durante el bloqueo. En código, al construir el scope se requiere VM poseída y binding del hilo. La profundidad y los contendientes se exigen al evaluar la cesión. No hay prueba de que la profundidad o el número de tickets sean constantes a lo largo de toda la llamada. La retención en los casos M antecede al consumo TCP y explica la falta de callback HOST. La evidencia sitúa al receptor en la readmisión de VM, después de la entrega TCP. [NET-4E12M](net4e12m-host-menu-transitions-audit.md), [NET-4G3](net4g3-finish7-dynamic-policy.md)

## Dependencias y límite de cobertura

| Tramo | Relación con HOST10/HOST11 |
|---|---|
| Create/Join, Start1/1, Loading e input5/6 iniciales | Preparan sesión y recursos del mundo. El componente directo valida la barrera en una sesión original preparada. El componente de coordinador requiere además la cola Win32 legítima ya auditada en S2A. |
| Runtime8 y Continue9/1 | Runtime8 aparece antes de ambos casos en Safari. Continue9/1 es la alternativa de acción1. Ninguno aporta un ACK10/11 ni autoriza el scope de menú. |
| Restart10 → reset → input5/6 | El retorno de10 habilita el tramo de reinicio. Ni su ACK ni las pruebas de input5/6 iniciales acreditan reinicialización de carrera, conducción o presentación. |
| Results11 → Finish7 → resultados | Results11 designa la acción3 aquí auditada. Finish7 es posterior en la ruta observada y ya tiene su propia política bilateral en G3. Las barreras34/35 y filas tag12 se evalúan por su rama propia. |
| Summary33 y EarlyQuit32 | Summary33 puede aparecer más tarde al salir de Results. EarlyQuit32 es otra acción del mismo coordinador. Un bloqueo en esos CALLs después del retorno de10/11 tiene diagnóstico independiente. |

S3 aporta aceptación Safari N=3 para escenarios concretos. NET-4G4A contrastó código, instrucciones y resultados conservados. No ejecutó nuevas partidas, componentes ni builds. Los veredictos y las condiciones de promoción figuran en el [diseño de políticas](net4g4a-dynamic-policy-design.md) y el [plan de validación](net4g4a-validation-plan.md).
