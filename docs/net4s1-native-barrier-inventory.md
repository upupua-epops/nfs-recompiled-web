# NET-4S1 — Inventario nativo de barreras y esperas

## Universo, notación y prueba de completitud

**Una implementación `sub_4a6a10`, 26 CALL directos, 12 funciones llamadoras.**
Coinciden el barrido de toda la traducción base y la búsqueda independiente
`E8 rel32 → 4a6a10` en las secciones ejecutables del PE identificado en la
[arquitectura](net4s1-client-server-sync-architecture.md). Los 26 encodings
coinciden con el PE; no aparecen candidatos E8 adicionales ni un puntero
literal al destino. No se afirma excluir todo destino indirecto calculado.

Las 12 funciones son `441040`, `44e4c0`, `474ca0`, `49abd0`, `49acd0`,
`49bab0`, `4c5560`, `4c55a0`, `4c5720`, `4c5e80`, `4c63f0`, `4c7ea0`.
No se cuentan sus llamadores indirectos como CALL adicionales a la barrera.

Los argumentos son registros **EAX=timeout, EDX=id**; ECX solo es un índice
en los dos bucles de recursos y un target en Runtime8. El timeout usa el
reloj original128Hz, no un temporizador nuevo. H=HOST, C=CLIENT. «Ambos»
significa ejecución por cada máquina, no una conexión directa C↔C.

Al expandir el universo de identificadores para cada N:

| N | Identificadores distintos posibles en estos CALL | Invocaciones por máquina en Loading con todas las ramas indicadas |
|---:|---:|---:|
|2|20|12|
|3|22|14|
|4|24|16|
|8|32|24|

Los IDs son `1,3,4,5,6,7,8,9,10,11,13,15..14+N,23..22+N,31,32,33,34,35`.
Son posibilidades estáticas mutuamente condicionadas, no una carrera que deba
recorrerlos todos. No hay CALL normal para2,12 o14; **12 viaja como cancelación
dentro de tag4**, y tag14 de EA es retirada, no barrera14.

## Contratos comunes a todas las filas

Estos campos se heredan por cada fila; las excepciones/contextos se indican en
la tabla para no fingir 26 implementaciones diferentes.

| Campo requerido | Contrato nativo / implementado |
|---|---|
|Sesión nativa|`4a6a1d/4a6a36`: sin sesión o con cancelación retorna. Rol en `7a22da`; N original `7a2276`, capacidad de sesión CS8/P2P2. No todas las funciones vuelven a validar N por sí mismas.|
|Participantes|H: `m=1..N−1`, tabla `7a21f0+4*m`; status en `P[m]+36`, gate en `7a22ca+2*m`. Status0 o gate no0 se excluyen y se limpia la celda. C: conexión HOST `7a22e8`, status `7a230c`.|
|Mensaje|Tag4, cuatro bytes `[04,padding,idLE16]`; `4f7030` añade longitud `00 04`. Padding real preservado. H difunde petición; C envía respuesta al HOST. No es un ACK del relay.|
|Callback|Worker/recv `4f68c0/4f6640 → 4a6440 → 4a6c40`. H usa `4a6650` para identificar la conexión; publica `ACK[m]` en `4a6c84`. C publica request en `4a6cc7`.|
|Espera y consumo|H PC `4a6ab0`, ACK esperado en `7a22ba+2*m`; consumo real `4a6b60`. C PC `4a6b87`, request en `7a229c`; consumo `4a6c12`, respuesta `4a6c33`. Epílogo normal compartido `4a6c38`; C tiene también RET excepcionales `4a6bd4/4a6bf6`.|
|Salidas excepcionales|Cancelar/cerrar, status inactivo, deadline y sesión ausente no equivalen a ACK consumido. El timeout HOST emite cancel12 y retira peer por ruta original. C timeout/cierre establece cancelación.|
|VM/CS|El caller conserva su VM en el bucle; receptor/timer necesitan adquirirla. `4e7630(0)` no cede mutex. Publicación y consumo usan CS `55ecb8`; no se suelta esa CS artificialmente. Profundidad/propietario reales dependen de ejecución: no se deducen del CALL estático.|
|Admisión segura|Contexto explícito de caller, app/CPU/FS/frame/hilo, tuple/rol/PC, sesión/pertenencia/conexiones/orden, mailbox pendiente, propiedad real, profundidad1, contendientes>0, cancelación/terminate/reentrada rechazadas. Retirada gráfica antes de unlock y recuperación FIFO; registros/frame conservados.|

## Los 26 callsites contrastados

Líneas de referencia de `build/modern-glide3-game-generation-1080-v1/`;
son las líneas del comentario CALL, no necesariamente la siguiente llamada C++.
La dirección nativa prevalece si otra generación desplaza las líneas.

Políticas: **S**=`experiments/net1/barrier_admission.h` (admisión N=2);
**D3** readiness; **D4B/D5B** Loading; **E2B/E4/E6/E8** Runtime/Continue;
**13B** HOST11 N2; **N** HOST10/11 N3; **R** Finish7 N3. Los prefijos
corresponden a `experiments/net*/admission.h` o sus observadores. Existencia
de scope/contador no es concesión de admisión.

| # | Caller; CALL; base:línea | EAX / EDX; rol y condición original | Política actual y cobertura / límite |
|---:|---|---|---|
|1|`441040`; **4415d1**; `.12.cpp:2406`|40/33; C solo después de request33 publicado, sesión no cancelada.|Sin admisión específica; consume/responde normalmente con request presente. **SAFARI A** retorna33. No autoriza C33 indiscriminado.|
|2|`44e4c0`; **44e4f4**; `.15.cpp:1527`|40/33; H, modo multijugador>1, sesión y cancelación válidas. Callback UI `44e510` o update `44e600` pueden llegar al helper.|S, **solo N2**. HARNESS N2/NET-2S y Safari histórico acotado; **SAFARI A N3 bloqueado**. C que entra al helper toma `4a65e0`, no este CALL.|
|3|`474ca0`; **474cae**; `.21.cpp:4627`|60/13; ambos, escena bajo guardas de `4a3690` (`6fd3a0!=2`, `55d000!=1`).|S/D5B. Componentes N2/3/4/8; Safari N3 en Loading probado. Ramas de carga/error no universalmente cubiertas.|
|4|`49abd0`; **49acb1**; `.25.cpp:6460`|60/1; ambos; Ready/player mappings originales válidos, tras limpiar gates.|S/D3. H N>2 puede ceder; primer C parte de request1 ya publicado. Matriz N2/3/4/8; Safari N3.|
|5|`49abd0`; **49acc0**; `.25.cpp:6468`|30/1; ambos; segundo rendezvous distinto con el mismo ID.|S/D3. C N>2 verifica consumo/respuesta/retorno del primer1 y seriales/identidad; no reutiliza el primer ACK. Harness/Safari como #4.|
|6|`49acd0`; **49acea**; `.25.cpp:6527`|30/31; ambos, después de `49bab0`, antes de construir configuración de carrera.|S/D5B. Componentes N2/3/4/8; Safari N3; no prueba por sí solo transferencia de coches personalizados.|
|7|`49bab0`; **49bb07**; `.25.cpp:10757`|60/(15+i), ECX=i; H, `0≤i<N`.|S para i0/1 N2; D4B para15/16 N>2; D5B resto. Cada i espera los ACK de todos los peers elegibles, no solo máquina i.|
|8|`49bab0`; **49bb83**; `.25.cpp:10898`|60/(15+i), ECX=i; C, después de su envío condicional de recursos.|Misma cobertura #7: bucle N2/3/4/8 en componentes, Safari N3; metadatos/chunks tags15/16 son protocolo separado.|
|9|`49bab0`; **49bc3b**; `.25.cpp:11071`|60/(23+i), ECX=i; H, redistribución condicional de recursos antes del CALL.|S/D5B; i<N. Tags17/18 no son IDs de este rendezvous. Componentes N2/3/4/8, Safari N3.|
|10|`49bab0`; **49bc5c**; `.25.cpp:11113`|60/(23+i), ECX=i; C, mismo bucle nativo.|S/D5B; cobertura #9. Validar recursos y callbacks además de ACK.|
|11|`4c5560`; **4c556e**; `.30.cpp:29223`|120/7; ambos, teardown de inputs después de salir del mundo, antes de deshabilitar/eliminar CS.|S N2 bilateral; **R N3 bilateral solo todos activos**. Componentes R con tres órdenes y controles H-only/C-only. **SAFARI A** 1 retorno por máquina; **B** C espera petición aún no emitida por H. Sin extensión N4/8/retiradas.|
|12|`4c55a0`; **4c56c7**; `.30.cpp:29559`|30/8, ECX=target no0; ambos, coordinación tag8, target acordado/alcanzado y entradas deshabilitadas.|S N2; E2B N3..8 con orden/cursor. Alternativa L solo H N3 con una retirada limpia. Safari N3 y evidencia de segunda pausa; el harness N-VM no reproduce naturalmente el mundo/target32+.|
|13|`4c5720`; **4c588d**; `.30.cpp:30071`|20/9; H acción1 Continue.|S N2; E4 N3..8, pausa/input-disable; alternativa E solo H N3 una retirada limpia. Safari histórico retorna9; no activado en los seis logs actuales.|
|14|`4c5720`; **4c58af**; `.30.cpp:30089`|20/1; H después de9, reset `42d800`, EDX1 preservado.|S N2; E8 N3..8 con testigos del predecessor9/reset/época y pausa; alternativa G N3 una retirada limpia. Sin prueba mundial headless.|
|15|`4c5720`; **4c58cc**; `.30.cpp:30124`|20/10; H acción2 Restart; C salta aquí al observar request10.|**N únicamente H N3 todos activos**. Sin permiso especial H N2/N4/8; C responde a petición ya publicada. Componentes N3; **SAFARI B** H consume1/2, retorna, todos reinicializan5/6 y vuelven a carrera observada.|
|16|`4c5720`; **4c590c**; `.30.cpp:30196`|20/32; H acción4 Main; C con request32 entra por `4c5a1f→4c5902`.|**S únicamente H N2**, captura ESI4/mode; C no obtiene scope válido nuevo. **SAFARI B N3 H bloqueado**, C retorna32 y espera7.|
|17|`4c5720`; **4c594c**; `.30.cpp:30268`|20/11; H acción3 Results; C con request11 entra por `4c5a41→4c5942`.|13B H N2; **N H N3 todos activos**. C consume/responde sin nueva admisión. Componentes N3 y **SAFARI A**, ACK1/2 únicos/retorno. N4/8 no admitidos.|
|18|`4c5720`; **4c5991**; `.30.cpp:30342`|20/11; H acción5, guarda ESI1 antes del CALL y establece cancelación después.|**Sin scope/admisión específica N2 ni N>2.** No confundir con acción3 por compartir ID11; sin captura causal nueva. Auditoría adicional de acción5, no copiar HOST11.|
|19|`4c5720`; **4c59f0**; `.30.cpp:30472`|20/9; C con request9 ya publicado.|S N2. **Sin ampliación N>2 CLIENT9**; en capturas E3–E7 consume/responde y retorna sin necesitarla. Predecessor de CLIENT1.|
|20|`4c5720`; **4c5a0c**; `.30.cpp:30488`|20/1; C tras9 y reset, puede entrar antes de petición1.|S N2; E6 N3..8 con testigos de9/consumo/respuesta/reset, época/pausa y pending. Safari N3; no acredita por sí solo retorno H.|
|21|`4c5e80`; **4c5f05**; `.30.cpp:31936`|90/3; ambos, modo de configuración de red en `4a33f0/477f60`, `6fd3a0==0` y demás guardas originales.|S/D5B. Config transfer tag5, base6fd39c, cursor7d36d0. Componentes N2/3/4/8 y Safari N3.|
|22|`4c5e80`; **4c5f9e**; `.30.cpp:32116`|30/4; ambos tras envío/copia de configuración.|S/D5B. Componentes verifican2192 bytes/11 chunks antes de restauración local del C; ACK4 solo no prueba esa copia.|
|23|`4c63f0`; **4c6429**; `.30.cpp:33556`|90/5; ambos bajo rama nativa de red/input.|S/D5B. Crear recurso/rings mediante código nativo; también se ejecuta después de Restart. Safari B distingue esa segunda invocación de Loading.|
|24|`4c63f0`; **4c64c8**; `.30.cpp:33692`|60/6; ambos tras inicializar rings/credit y antes de habilitar producción.|S/D5B. Componentes N2/3/4/8; Safari N3. No demuestra consumo de entradas ni mundo después del retorno.|
|25|`4c7ea0`; **4c7ed7**; `.31.cpp:2390`|90/34; ambos si `6fd50c!=0` y modo6fd3b0>1.|**Sin scope/admisión**. Antes de enviar filas de resultados tag12. Binario verificado; sin reproducción/ejecución34 identificada en los seis logs.|
|26|`4c7ea0`; **4c7f77**; `.31.cpp:2516`|90/35; ambos después de publicar resultados locales y filas HOST adicionales.|**Sin scope/admisión**. Callback tag12 `4c7f90`, distinto de cancel12/tag4. Misma laguna #25; no inferir éxito porque existe pantalla Results.|

No son callsites de barrera `4c54ee` ni `4c63e9`: el primero es un byte interior
del JMP de `4c54eb`, el segundo del CALL de `4c63e8` a `4c6a40`. Se conserva
la corrección de direcciones de [E12M](net4e12m-host-menu-transitions-audit.md).

## Auditoría de políticas actuales

| Familia | N=2 | N=3 | N=4/8 | Guardas especiales / huecos |
|---|---|---|---|---|
|Ready/Loading12 sites|S|D3/D4B/D5B|D3/D4B/D5B|Índice i separado de ESI peer; primera/segunda1 con procedencia distinta. Roster vivo estricto, sin crédito de retiradas.|
|Runtime8|S|E2B; L H una retirada|E2B todos activos|Target/cursor/control auténticos; no admitir fuera de ese contexto.|
|HOST9 / HOST1|S|E4/E8; E/G una retirada|E4/E8 todos activos|HOST1 requiere testigos9/reset y época local de pausa; no equivalentes al ID1 de Start.|
|CLIENT1 / CLIENT9|S/S|E6 / sin ampliación|E6 / sin ampliación|CLIENT9 llega con request9 publicado; CLIENT1 puede esperar una petición nueva.|
|HOST10|Sin permiso especial|N todos activos|Sin permiso especial|Tupla20/10/action2; no es Runtime8.|
|HOST11 acción3|13B|N todos activos|Sin permiso especial|Tupla20/11/action3; acción5 no incluida.|
|Finish7|S bilateral|R bilateral todos activos|Sin permiso especial|120/7 y caller exacto; no hereda predicado de menús/retiradas.|
|HOST33 / HOST32|S/S|**Sin permiso N3**|Sin permiso|Scopes pueden contar llamadas y aun así S rechaza count!=2. C33/C32 pueden responder por ruta ya publicada.|
|Acción5/11; resultados34/35|Sin permiso|Sin permiso|Sin permiso|No añadir por analogía: contexto/orden propios, sin causa de ejecución nueva.|

La unión tiene permiso especial para **22 de26 direcciones en alguna
cardinalidad/rol**, no22 rutas completamente validadas. N2 tiene21 direcciones
(incluido HOST11/13B); N3 tiene19; N4/8 tienen16. Estos recuentos son del código
opt-in actual y omiten deliberadamente llamadas que pueden completar sin ceder.
N2 HOST10, por ejemplo, no queda validado ni refutado por ese recuento.

S conserva la validación N2 más antigua: peer1, rango de40 bytes y status no0;
las capas N añaden identidad/arena108/unicidad y topología CS explícita. Es una
diferencia de fuerza de guardas, no una razón para debilitar las nuevas ni un
fallo N2 demostrado. Handoff vuelve a comprobar profundidad/contención.

Las capas nuevas en general fallan cerradas para scopes seleccionados inválidos
y delegan si no corresponde el scope. Los scopes inválidos enmascaran a los
padres; la cadena R excluye también un scope estable anterior. No se encontró
un permiso global por coincidencia de PC o fase. Sí quedan dependencias del
perfil generado/defines: incluir el header por sí solo no autentica un caller.

Los tres predicados de retirada son escalares separados, con misma forma
de compensación pero orden/pending/contexto distintos. No autorizan status0
universal, N4/8, múltiples retirados ni cero contendientes. No cambian el arena
ni el count; se recalculan bajo VM en cada poll. Los testigos predecessor y
las épocas observadoras no son generaciones transmitidas por EA.

## Callback table completa: tag ≠ identificador de barrera

Tabla `55ecbc`, 19 DWORD leídos del PE; dispatch `4a6440`.

| Tag EA | Callback original | Función / dependencia |
|---:|---|---|
|0|`4a6df0`|Negociación/versionado de conexión.|
|1|`4a68d0`|Publica sesión124 bytes y latch; libera la espera Join `49e91f`.|
|2|`49b2b0`|Opciones de sesión.|
|3|`49b310`|Registros de jugadores/ready; distinto del mapa de conexiones.|
|4|`4a6c40`|Request/ACK de la tabla anterior; id12 cancela en C.|
|5|`4c6080`|Copia ordenada de configuración por cursor.|
|6|`4c61e0`|Entrada de conducción/rings, requiere inicialización y CS de inputs.|
|7|`4c4190`|Estado auxiliar20 bytes a7d3650, word7a22a2. No barrera7.|
|8|`4c5b00`|Coordinación de cursor/control; puede publicar control11 de retirada. No ACK8 por sí mismo.|
|9|`43dab0`|Tres DWORD de configuración por jugador.|
|10|`42d710`|Queue/forwarding y word7a22a8, no barrera10.|
|11|`4c7d30`|Historial/control temporal de participante, no ACK11 de Results.|
|12|`4c7f90`|Fila de resultados y posible redistribución HOST, no cancelación12 de tag4.|
|13|`4c7e80`|Estado del objeto de jugador +2c4=3, no rendezvous13.|
|14|`49edb0`|Vector nativo de gates de retirada.|
|15 /16|`49b3e0` / `49b500`|Metadatos/chunks de coches originados en CLIENT.|
|17 /18|`49b470` / `49b520`|Metadatos/chunks redistribuidos por HOST.|

La celda `7a22ba[m]` es mailbox compartido de ACK/control, no un contador
monótono exclusivo de barrera. Su escritura a11 desde tag8/control3 no prueba
recepción de ACK11/tag4. Repeticiones de ID1/8 necesitan ordinal/scope/peer,
no comparar valores acumulados entre snapshots como mensajes nuevos.

## Otras sincronizaciones y cobertura estática pendiente

| Espera / funciones | Condición y dependencia | Estado de auditoría |
|---|---|---|
|Join `49e800/49e91f`|Latch de sesión7a2296 publicado por negociación/callback; receptor debe recuperar VM.|NET-1 y lobby N documentados; admisión Join separada de barreras, no nuevo CALL tipo4.|
|Lobby/Ready `49a520/49abd0`|Mapas de máquina/jugador y registros ready; UI puede seguir bombeando.|No confundir con Ready del WebSocket ni fabricar ready para Start.|
|Recursos `49b540/49b5f0/49b800/49b9b0`|Tamaños, archivos, recepción acumulada de chunks, estado de carga.|ACK de barrera no acredita recurso válido, transferencia personalizada o fallo de disco resuelto.|
|Carga local `4a33f0`, `4a3514..3529`|Progreso/UI `495230`, flags de carga, driver real.|Dependencia gráfica demostrada en harness; no otra barrera de red.|
|Producción/consumo `48f550/48fa10/4c60c0/4c61e0/4c6530/4c66a0/4c67a0`|Crédito y rings128 slots, callbacks periódicos/CS, cursors originales.|No reemplazar con ACK, entradas fabricadas o descarte de deuda. Continúa fuera del universo26.|
|Runtime8 antes del CALL|Tag8, target/consumo y umbral nativo32; `4c55a0`.|NET-4E2A no llega legítimamente al CALL con mundo; Safari sí.|
|Runtime8 después del CALL `4c56dd..56ed`|Consulta `4f0100`/callback registrado5651d0 hasta que devuelve0.|Espera distinta; sin nueva retención causal demostrada en estos seis logs.|
|Transporte `select/recv/send`|Disponibilidad/EOF/crédito por socket y CS TCP.|Recv libera VM mientras espera transporte, luego debe readmitirse. Seis bytes en cola no equivalen a callback.|
|CS input/TCP y VM|Orden de locks y profundidad recursiva; FIFO solo VM.|Ciclo estático opuesto E11/O sigue sin prueba viva; ver arquitectura y P.|
|Retirada/cierre `49ecf0/49ec70/4a6470/4a65e0/4a6390`|Gate2→limpieza→1, cancelación, liberación de recursos y reset.|No hay un CALL adicional a4a6a10 escondido en esos helpers. Historial voluntario y loss se distinguen de estado ya retirado.|

Inventario directo completo no equivale a auditoría completa de cada función
de Win32, callback indirecto, cancelación excepcional, modo de carrera o ruta
de recursos. Acción5,34/35, pérdidas en transiciones, reentrada y espera
post-Runtime8 siguen con cobertura dinámica incompleta. Esas lagunas quedan
explícitas en la matriz y no se resuelven concediendo permiso general a todos
los IDs de este documento.
