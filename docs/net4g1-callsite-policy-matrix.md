# NET-4G1 — Políticas para los 26 callsites

Vale para el PE Modern 1.6.1 y el checkpoint `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. Las tuplas son `(EAX=timeout, EDX=id)`. Las direcciones y ramas proceden del [inventario NET-4S1](net4s1-native-barrier-inventory.md), contrastado aquí con las políticas del código S3 y la [auditoría NET-4S4](net4s4-n4-native-sync-audit.md).

## Espera y participantes que hereda cada fila

**H** significa `4a6ab0`, espera por `ACK[k]==id` para el peer actual `k=ESI`. El código nativo visita los remotos elegibles del mapa vivo `1..N−1` con el filtro inicial `status36!=0 && gate==0`. Remotos anteriores o posteriores tienen sus propias celdas. No hay ACK del HOST a sí mismo. **C** significa `4a6b87`, espera por `request==id` del HOST, con una sola conexión de barrera desde el punto de vista C. La capacidad nativa es 2…8 en CS y cada fila puede añadir condiciones sobre ese dominio. Cuando la tabla dice «C ya publicado» se refiere a la rama observada del caller y al motivo por el cual no se añade una cesión, no a una promesa de que nunca cambie el mailbox antes del poll. El consumo nativo, la inactividad, el timeout y la cancelación conservan sus propios desenlaces. [Arquitectura NET-4G1](net4g1-generic-sync-architecture.md)

| Marca | Clasificación | Lectura |
|---|---|---|
| V | `GENERIC MECHANISM + VERIFIED POLICY` | Hay política existente y evidencia en el subconjunto señalado. La mecánica común puede reutilizarse conservando ese alcance. |
| E | `GENERIC MECHANISM + POLICY REQUIRES EVIDENCE` | La espera usa la misma primitiva nativa, pero el nuevo permiso carece de necesidad y ejecución demostradas. |
| S | `SPECIAL CASE REQUIRED` | La rutina de cesión sigue siendo común. El CALL necesita una regla de contexto, orden o índice que no se deduce del roster y el ID. |
| U | `UNSAFE / UNKNOWN` | La extensión sugerida sería insegura o no se conoce el contrato suficiente para autorizarla. |

`S` en la columna «clase» no es el nombre de la política estable **NET-1**. Las políticas D3, D4B/D5B, E2B/E4/E6/E8, 13B, N, R y S2 corresponden a sus etapas NET-4. Las variantes E/G/L de retirada son NET-4E12E/G/L. Las diferencias de tamaño de las guardas se indican aparte de la cardinalidad que admite el binario.

| # | Caller → CALL y argumentos | Espera y conjunto nativos, con guarda específica | Clase y política por N |
|---:|---|---|---|
|1|`441040 → 4415d1 (40,33)`|C, HOST único. La rama comprobada observa request33 publicado y cancelación cero antes de entrar.|**E.** Componente S2C N2/3 y continuidad N3 probada para ese caso; sin scope de cesión C33. Requiere un stall C propio para añadir permiso.|
|2|`44e4c0 → 44e4f4 (40,33)`|H, remotos elegibles. Modo `6fd3b0>1`, sesión y cancelación; puede venir de `44e510` o `44e600`.|**V H N2/3; E N≥4.** NET-1 N2, S2 N3 todos activos. Sin diferencia nativa de N en el bucle de ACK. No trasladar ESI/acción o submodo de Quit32.|
|3|`474ca0 → 474cae (60,13)`|H/C. Rama de escena `4a3690`, `6fd3a0!=2` y `55d000!=1`.|**V** NET-1/D5B. Componentes N2/3/4/8. Sin condición fija de N en la rama auditada; el éxito de otra rama de carga requiere su propia evidencia.|
|4|`49abd0 → 49acb1 (60,1)`|H/C. Primer Start1 tras Ready nativo, mapas válidos y limpieza de gates. Primer C N>2 parte del request publicado en la ruta probada.|**S.** NET-1 N2 y D3 H N3…8, C D3 observa el predecessor. No convertir ambos roles ni las dos fases1 en una regla de ID.|
|5|`49abd0 → 49acc0 (30,1)`|H/C. Segundo Start1, C requiere consumo, respuesta y retorno del primero, misma identidad/época y seriales válidos.|**S.** NET-1 N2, D3 H/C N3…8. Evidencia N2/3/4/8. El serial de C distingue dos mensajes del mismo ID.|
|6|`49acd0 → 49acea (30,31)`|H/C, después de `49bab0`, antes de configurar la carrera.|**V** NET-1/D5B. Componentes N2/3/4/8. Carrera y transferencia de recursos enteras quedan fuera de ese PASS.|
|7|`49bab0 → 49bb07 (60,15+i)`|H, `ECX=i`, `0≤i<N`. Espera a los remotos elegibles en cada vuelta, aunque i sea0 u otro peer.|**S.** Límite nativo por N y match del índice salvado. NET-1 N2, D4B i0/1, D5B demás i válidos. Componentes N2/3/4/8.|
|8|`49bab0 → 49bb83 (60,15+i)`|C, mismo i, tras envío condicional de recurso propio. Espera al HOST.|**S.** Mismos límites y capas de #7. Tags15/16 de recursos no son un ACK de barrera.|
|9|`49bab0 → 49bc3b (60,23+i)`|H, redistribución condicional, `0≤i<N`, remotos elegibles para cada i.|**S.** NET-1 N2, D5B demás tamaños. Componentes N2/3/4/8. Límite nativo por N.|
|10|`49bab0 → 49bc5c (60,23+i)`|C, misma vuelta i, HOST único. Tags17/18 son transferencias independientes.|**S.** Igual a #9, autenticación C y ECX/slot salvado.|
|11|`4c5560 → 4c556e (120,7)`|H/C. Teardown del mundo con input inicializado; `4c5520`/5/6 crean el recurso. C puede entrar antes de request7.|**V N2/3; E N≥4.** NET-1/R bilateral para casos probados. R exige N3, dos remotos vivos/gates cero en H, registro HOST en C. Sin aritmética N3 en la barrera nativa. Probar ambos roles y cleanup por separado.|
|12|`4c55a0 → 4c56c7 (30,8)`|H/C. Tag8, target ECX igual al salvado y a los cursores de coordinación, consumido al menos hasta target, input deshabilitado.|**S.** NET-1 N2, E2B N3…8. Guardia de cursor, no de índice de participante. L: crédito H N3 con retiro probado. Capturar la espera previa y el tramo posterior a8 en pruebas de mundo.|
|13|`4c5720 → 4c588d (20,9)`|H, acción1, pausa e input deshabilitado; luego retorno y reset original.|**S.** NET-1 N2, E4 N3…8. E solo para crédito H/N3 tras limpieza. El cliente ejecuta #19.|
|14|`4c5720 → 4c58af (20,1)`|H, HOST9 y `42d800` acreditados, EDX1 preservado, pausa/input/control, misma identidad y época.|**S.** NET-1 N2, E8 N3…8. G solo H N3 con un retiro. No usar contadores de Start1 para autorizar Continue1.|
|15|`4c5720 → 4c58cc (20,10)`|H acción2 Restart, con modo/submodo de carrera original. C entra por request10 publicado. Después se reinicializa input5/6.|**V H N3; E H demás N y C.** N scope H: restricciones de N3, dos conexiones y acción2 del port. Sin diferencia de N en `4a6a10`; falta demostrar dependencia en cada N adicional.|
|16|`4c5720 → 4c590c (20,32)`|H acción4 Main, modo/submodo, retorno/reset por `4c5911 → 42d800`, posible Finish7. C entra por `4c5a1f → 4c5902` con request32.|**V H N2/3; E H N≥4 y C.** NET-1/S2. Capturar ESI en caller; ESI de la espera ya es peer. S2A inicializa cola Win32 para el componente.|
|17|`4c5720 → 4c594c (20,11)`|H acción3 Race Results; C por `4c5a41 → 4c5942`. Acreditar ACK tag4, no control11 tag8; Finish7 puede seguir.|**V H N2/3; E H N≥4 y C.** 13B/N. Misma cardinalidad nativa de barrera. La coincidencia de ID/timeout con #18 no autentica esta ruta.|
|18|`4c5720 → 4c5991 (20,11)`|H acción5. La rama prepara objetos y carga `ESI=1` en `4c598c`; después reset y cancelación según ruta.|**U** para reutilizar HOST11. Sin permiso ni captura causal. Requiere evidencia propia con el CALL de acción5, no copiar la guarda ESI3 de Results ni atribuir al ESI1 una cardinalidad.|
|19|`4c5720 → 4c59f0 (20,9)`|C, HOST único, entra con request9 ya publicado en la rama observada. Predecessor de #20.|**V N2; E N3…8 para un permiso nuevo.** NET-1 N2. Pruebas anteriores N3 acreditan respuesta/retorno normal sin esa ampliación.|
|20|`4c5720 → 4c5a0c (20,1)`|C tras consumo, reply, epílogo y retorno9; reset, época, pausa/input/control. Puede esperar antes de request1.|**S.** NET-1 N2, E6 N3…8. Testigos de cadena C propios, sin crédito HOST de retirada.|
|21|`4c5e80 → 4c5f05 (90,3)`|H/C, rama de configuración `4a33f0/477f60`, `6fd3a0==0`; precede a transferencia tag5.|**V** NET-1/D5B N2/3/4/8 en componentes. Copy cursor y ACK de barrera son observables distintos.|
|22|`4c5e80 → 4c5f9e (30,4)`|H/C después de envío/copia de configuración. Verificar el cursor y los bytes tag5 en aceptación.|**V** NET-1/D5B. Componentes N2/3/4/8; la cantidad de bytes es contrato del caller, sin `N` fijo en el bucle de ACK.|
|23|`4c63f0 → 4c6429 (90,5)`|H/C en rama de entrada de red. Aparece en Loading y en una nueva inicialización tras Restart.|**V** NET-1/D5B. Componentes N2/3/4/8. Distinguir ordinales y precondiciones de input.|
|24|`4c63f0 → 4c64c8 (60,6)`|H/C tras crear rings/credit, antes de producir entradas del mundo.|**V** NET-1/D5B. Componentes N2/3/4/8; retorno6 no prueba conducción.|
|25|`4c7ea0 → 4c7ed7 (90,34)`|H/C si `6fd50c!=0` y `6fd3b0>1`, antes de filas de resultados tag12.|**E.** Sin política. Comprobar que la rama padre corre y de qué depende el primer bloqueo. Los destinatarios de las filas no sustituyen el conjunto de barrera.|
|26|`4c7ea0 → 4c7f77 (90,35)`|H/C tras publicar filas propias y, en H, adicionales. Callback de filas `4c7f90`.|**E.** Sin política. Auditar payload de filas, redistribución y relación con 34 antes de diseñar permiso. Casos N3 del menú no acreditan esta ruta.|

## Decisión para los cinco huecos de NET-4S4

Finish7, HOST10, HOST11, HOST32 y HOST33 pueden compartir una vista de roster y un predicado parametrizado de conexiones HOST todos activos. La selección sigue siendo por CALL y rol, con cardinalidades expresamente admitidas y evidencia independiente. Finish7 necesita dos políticas por rol y prueba de orden C-first/H-first. Los otros cuatro hooks son HOST y tienen cuatro procedencias distintas. N=3 en N/R/S2 limita el permiso del port; los cinco CALL ejecutan el mismo bucle nativo para otros tamaños. No se deduce un permiso nuevo para los CLIENTS de menú, para miembros retirados ni para otros tamaños solo porque el helper acepte representarlos.

Las ramas S cubren diferencias reales de **contexto nativo**, como índice `i<N`, target de entrada, primera/segunda Ready o predecessor de Continue. Son extensiones de la política, no implementaciones distintas de FIFO. La pérdida del HOST, Join/Ready del socket, transferencias de recursos, barrera de cursores previa a Runtime8, espera post8 y el ciclo posible de CS necesitan sus propios modelos de diagnóstico fuera de la rutina `4a6a10`.
