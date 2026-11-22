# NET-4G5A — Diseño de la admisión dinámica para HOST32 y HOST33

**SAFE WITH EXPLICIT NATIVE LIMITS para cada CALL.** El PE justifica una comprobación común del roster activo de Client-Server y del ACK pendiente del peer que está esperando. La autorización queda ligada al CALL y al frame de esa invocación. Es un diseño para probar por etapas. Todavía falta reproducir y verificar cada operación en N=4…8. [Auditoría nativa](net4g5a-host32-host33-native-audit.md)

## Separación de responsabilidades

| Capa | Qué decide |
|---|---|
| PE original | Destinatarios, framing, orden por conexión, elegibilidad de espera, captura y consumo de cada ACK, omisiones, plazos, cancelación, retorno y destino de frontend. |
| Política S2 por operación | Autenticidad del caller, rol, fase, contexto de menú, pertenencia inicial, roster vivo y ACK del peer pendiente en este poll. |
| Mecanismo G2 | Muestra de owner/entrada, profundidad1 y contendientes. `vm::handoffPreservingFrame` comprueba CPU y frame alrededor de `detail::handoff`. El mecanismo vigente retira gráficos antes de liberar y readmite por FIFO. |

La muestra de VM se toma bajo propiedad, con FS y objeto válidos. El port comprueba que owner es el hilo SDL actual y que la entrada es la registrada para el hilo EA `4f7fa0` (el fixture usa `600000`). Profundidad exactamente1 y al menos un contendiente real. Si no hay una muestra válida, el candidato no cede. Contender cuenta hilos esperando VM, no identifica por sí mismo al receptor de un ACK. [NET-4G2](net4g2-generic-vm-mechanism.md)

## Selección y condiciones específicas del CALL

La selección requiere el scope C++ en el CALL traducido exacto. Vincular App, CPU, FS, hilo bound, tipo de CALL y frame de la invocación. Rechazar scopes ajenos, anidados, reentrada y `cpu.terminate`. La instancia que selecciona el permiso queda fijada al entrar. Una evaluación rechazada dentro de ella permanece cerrada aunque un callback cambie el recuento o la identidad. Los CALLs no seleccionados mantienen la delegación histórica.

| Condición | Summary33 | EarlyQuit32 |
|---|---|---|
| Caller y CALL | `44e4c0 → 44e4f4`, EAX40, EDX33, `CallKind::Summary33` | `4c5720 → 4c590c`, EAX20, EDX32, `CallKind::EarlyQuit32` |
| Rama original | El helper entra con `int32([6fd3b0])>1`, sesión no cero, cancelación cero y HOST. Acepta los padres `44e53b` y `44e630`. | ESI de **entrada al CALL** igual a4, `[6fd3b0]` distinto de 0 y 1 y `int32([6fd3a0])<=1`. En el poll, ESI es el índice remoto. |
| Poll y orden | `4a6ab0`, frame de la llamada y DWORD `[EBP-4]==33`. | Mismos PC y relación de frame con DWORD `[EBP-4]==32`. |
| Continuación nativa que debe observarse | Epílogo de barrera y vuelta al helper `44e4f9`. El CLIENT original responde en `4415d1` y tiene una continuación frontend separada. | Barrera retorna a `4c5911`, reset `42d800`, EAX4 y retorno del coordinador. El CALL compartido en CLIENT conserva su ruta sin un nuevo permiso. Finish7 y el cierre se observan en sus propios tramos. |

El código S2 usa `uint32_t(mode)>1` en su guarda de sesión común. Para EarlyQuit32 coincide con las comparaciones nativas. Para Summary33 el PE usa comparación **firmada**. La migración mecánica debe preservar el predicado S2 N=3, incluidos sus rechazos. En la ampliación experimental se exige además el dominio firmado del helper Summary33. Cubrir el bit alto como frontera y verificar el modo en ambos padres legítimos. Si aplicar la comprobación firmada a entradas existentes cambia una decisión N=3 o impide demostrar paridad, mantener esa ruta en la política comprobada y documentar la discrepancia antes de ampliar. Durante esta auditoría no se observó que un padre nativo válido introdujera un modo fuera de dominio. [Integración S2C](net4s2c-host33-host32-integration.md)

## Predicado común para el conjunto activo

Evaluar en cada poll con VM propia. El límite físico es el roster de ocho slots y los siete registros remotos. Inicialmente N=2 mantiene su delegación histórica completa. N=3 conserva sus permisos actuales y sirve de referencia de equivalencia. Una vez acreditada la ampliación, una misma política parametrizada por el N leído del juego cubre los tamaños experimentales demostrados. No se infiere autorización de Finish7 o HOST10/11 en el mismo tamaño.

1. Leer bajo VM y validar rangos de los campos antes de acceder. Exigir TCP2 (`DWORD[55e71c]==2`), sesión3 (`DWORD[7a22e0]==3`), Client-Server (`DWORD[7a22e4]==1`), `WORD[7a22dc]==0`, HOST (`WORD[7a22da]!=0`) y máquina local0. Exigir el modo y el contexto propios de la operación.
2. Leer N y local de `7a2276/7a2278`, el mapa de ocho slots de `7a227a` y las direcciones de `P[m]=DWORD[7a21f0+4*m]` para los remotos. Representar la procedencia de entrada mediante copias escalares inmutables de N, local, mapa completo y direcciones numéricas. Validar que los valores vivos coinciden con ellas y que los slots ocupados contienen exactamente una aparición de cada máquina `0…N−1`. Respetar los slots libres según la representación auditada. Tratar la copia como testigo de procedencia del scope, sin punteros host a memoria guest, epoch de protocolo ni permiso persistente.
3. Validar WORD `[7a22ca+2*m]==0` para todas las máquinas, incluida la local. Cada `P[m]` remoto es distinto, pertenece a `{7a22e8 + 108*j | 0<=j<7}` y está mapeado para108 bytes antes de leer `DWORD[P[m]+36]`. Exigir status no cero. Comprobar el rango de los siete registros y contar cuantos tienen status no cero. Exigir que ese recuento coincida con los `N−1` registros remotos ya validados. Por unicidad, rango y status, la igualdad del recuento acredita igualdad del conjunto vivo del arena y los punteros del roster en **ese poll**. El recuento solo valida el arena.
4. Exigir `EBP == ESP_preCALL−24` verificable y mapping de 28 bytes desde `EBP−8`, con fase guardada correcta. Para `k=ESI`, comprobar `1<=k<N`, conexión y gate válidos y `WORD[7a22ba+2*k] != fase`. Si el ACK ya fue publicado, el PE lo consume. El ACK pendiente se observa por mailbox. La guarda no requiere datos en el buffer TCP ni los lee para revisar el payload.
5. Usar la misma muestra de VM y el mismo `handoffPreservingFrame` para las dos operaciones. Mantener los resultados y las aserciones de recuperación, incluidos CPU, pila, FS y propiedad. Conservar cancelación y terminación legítimas ocurridas durante el handoff. Devolver el control al poll nativo original para que procese lo que ocurrió. Si después vuelve a alcanzar el punto de admisión, repetir la lectura y la evaluación completas.

En el PE, `send = {p del arena | status36(p)!=0}`. La selección de espera visita los remotos en orden de máquina e incluye solo los de status no cero y gate0 en el momento de seleccionarlos. Un gate puede cambiar durante la espera. Un peer es pendiente cuando la celda de su ACK no contiene el ID. La comparación del predicado habilita la cesión para el **peer actual**. Usar los conjuntos para verificar topología deja intactos el envío, la selección y el término nativos. En un positivo controlado todos activos, una publicación y un consumo por remoto son criterios de observación de esa ejecución.

## Estados que cierran el permiso

| Estado observado | Efecto |
|---|---|
| Otro CALL, argumentos/rol/PC/acción no autenticados, fase o frame incorrectos, geometría/FS ilegibles | Rechazar el permiso de esta política. CLIENT32, CLIENT33, acción5 y Results34/35 quedan en sus rutas actuales. |
| Sesión ausente, cancelada o en cierre, cambio de tipo, cardinalidad/slot/identidad distinta de la de entrada | Rechazar una cesión nueva. El juego puede completar un cierre legítimo. Una nueva sesión usa un scope nuevo y su propio estado nativo. |
| Puntero nulo, repetido, no alineado, fuera del arena o no mapeado, status0, gate1/2, arenalive distinto, retirada parcial o pérdida inesperada | Rechazar. Ninguno de los dos permisos reclama crédito de retirada. Un socket cerrado no acredita abandono nativo. Un gate de retirada tampoco acredita por sí solo que sea seguro reanudar el poll con otro roster. |
| ACK publicado, cambia peer, expectativa satisfecha, owner ausente, depth0/2, espera sin contendientes o reentrada | Seguir el consumo original cuando corresponda. La siguiente cesión exige un poll completo y válido. |

Durante el handoff se permiten actualizaciones legítimas como publicación del ACK, pérdida de una conexión, gate2, cleanup con gate1, cancelación o terminación. Un cambio válido para EA puede dejar al siguiente poll fuera de la admisión auditada. No revertirlo, congelar el estado, forzar retorno ni arrastrar un permiso calculado. La copia escalar detecta cambios visibles de identidad. El PE auditado no ofrece un epoch que permita demostrar que una reutilización indistinguible representa la misma sesión. Una traza de generación de diagnóstico puede ayudar a correlacionar si ya existe, sin usarla para autorizar.

Para Main, esta política cubre la coordinación anterior al teardown. Si un cierre o pérdida modifica sus precondiciones durante el CALL, se observa progreso nativo o se documenta el nuevo bloqueo. Para Summary, el roster puede quedar vivo para la siguiente ruta frontend, o un extremo puede tomar una rama legítima de salida. Validar la pertenencia durante el CALL no garantiza un lobby posterior coherente. La elegibilidad con retiradas, cierres en vuelo, nueva pertenencia en el mismo scope, iniciador CLIENT o cambios idénticos de identidad fuera de la evidencia queda pendiente de auditoría. [Plan de validación](net4g5a-validation-plan.md)
