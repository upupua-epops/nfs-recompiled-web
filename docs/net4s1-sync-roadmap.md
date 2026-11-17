# NET-4S1 — Plan de cierre de sincronización Client-Server

## Decisión de esta auditoría

**No implementar nada en NET-4S1.** Se han creado únicamente los cuatro
informes autorizados. El [inventario](net4s1-native-barrier-inventory.md)
enumera26 CALL directos; la [arquitectura](net4s1-client-server-sync-architecture.md)
y la [matriz](net4s1-sync-coverage-matrix.md) separan binario, componentes y
ejecución real. Un CALL pendiente no es por sí solo la causa raíz.

La agrupación razonable es **dos alternativas HOST N=3 todos activos** con
infraestructura y regresiones compartidas, pero scopes, argumentos, controles
y aceptación independientes. No se propone una admisión global de barreras.
No se convierte este plan en autorización de implementación o publicación.

## Prioridades y veredictos

| Prioridad / candidato | Veredicto | Fundamento, límite y siguiente evidencia |
|---|---|---|
|P1 — Summary33 H N3 `44e4f4(40,33)`|**SAFE TO IMPLEMENT**, exclusivamente con el contrato de abajo|A: ambos C responden, seis bytes entregados por conexión, receptor bloqueado por VM, H pendiente33; S solo permite N2. Probar componente N3 y después retorno real al lobby/roster.|
|P1 — EarlyQuit32 H N3 `4c590c(20,32)`, acción4|**SAFE TO IMPLEMENT**, exclusivamente con el contrato de abajo|B: replies32 originales entregados, H retiene VM antes de7; C7 ya recibe cesiones. Probar32→7 y UX posterior; no modificar Finish7.|
|P2 — Validar ciclo completo N3 tras las dos alternativas|**MORE EVIDENCE REQUIRED** para declarar resuelto|Lobby común, opciones/Ready, nueva carrera, Main y cierre nativos en todos; no basta con ACK33/32 o framebuffer vivo.|
|P2 — Captura E11/O anterior a Runtime8 / posterior a Continue|**MORE EVIDENCE REQUIRED**|Existe ciclo estático input-CS/TCP-CS, no propietario/ciclo vivo demostrado. Usar P en una captura fallida, no introducir otro yield ni cambiar locks.|
|P3 — Acción5 `4c5991(20,11)`|**MORE EVIDENCE REQUIRED**|Otro CALL/acción/cancelación, sin captura causal. No reutilizar acción3/HOST11 ni la etiqueta «Quit» del usuario.|
|P3 — Resultados `4c7ed7/4c7f77(90,34/35)`|**MORE EVIDENCE REQUIRED**|Guardas6fd50c/mode y tag12 propios. Binario auditado, ejecución relevante no demostrada; no añadir permiso por anticipación.|
|P3 — Finish7/HOST10/11 después de retiradas|**MORE EVIDENCE REQUIRED**|Predicados actuales exigen todos activos; A/B no prueban discrepancia de roster en estos CALL. No copiar el crédito de Runtime8/Continue.|
|P3 — CLIENT2 primer retirado; varias retiradas; pérdida inesperada; HOST loss en mundo|**MORE EVIDENCE REQUIRED**|Simetría de expresiones no sustituye captura. Distintas etapas y condiciones nativas; no imponer N=1.|
|P4 — Expandir ciclo a N4/8|**MORE EVIDENCE REQUIRED**|Capacidad live2/3, runtime/admisiones desiguales y pruebas de componentes sin mundo. Avanzar primero a4, luego8 con protocolo original.|
|Global yield por PC, ID o todos los peers cerrados|**NOT SAFE**|Pierde procedencia/rol/orden/pertenencia; socket cerrado no autentica retirada; puede liberar profundidad recursiva incorrecta o un contexto no auditado.|
|Simular ACK, ready, entrada, retorno, reducir calidad o acelerar relojes|**NOT SAFE**|Oculta la causa y altera el juego; no resuelve los contratos de callbacks/VM.|

«SAFE TO IMPLEMENT» es un veredicto técnico para una futura modificación
conservadora, no éxito funcional ni afirmación de que todos los valores del
arena estén volcados en estos logs. La futura guarda debe leerlos y rechazar
lo desconocido; no asumir que una comprobación anterior los valida para siempre.

## P1 — Contratos mínimos propuestos

Conservar S y N=2 íntegros. Añadir autorización experimental solo mediante
scope C++ explícito alrededor del CALL traducido exacto. No leer direcciones
de retorno x86 ni ampliar `count==2` en el helper genérico. Un código común
puede evaluar las invariantes compartidas; la lista de tuples sigue cerrada.

### Autenticación de cada operación

| Condición | Summary33 | EarlyQuit32 |
|---|---|---|
|CALL y argumentos capturados antes del callee|`44e4f4`, EAX40, EDX33, caller `44e4c0`|`4c590c`, EAX20, EDX32, caller `4c5720`|
|Rol/cardinalidad/modalidad|HOST/local0, N exactamente3, TCP2, CS1|Los mismos|
|Contexto específico|Guardas originales de helper: modo6fd3b0>1, sesión activa, cancel0. No imponer una pulsación física concreta: `44e510` y `44e600` son padres legítimos auditados.|**ESI/action4 capturado en caller**, modo6fd3b0>1 y signed6fd3a0≤1. No usar ESI de peer en el callee como si siguiera siendo acción4.|
|PC/frame de espera|HOST `4a6ab0`, `[EBP-4]==33` y frame del scope|HOST `4a6ab0`, `[EBP-4]==32` y frame del scope|
|CLIENT counterpart|`4415d1` responde a request33 ya publicado; sin permiso nuevo|CALL compartido32 responde a request32; sin permiso nuevo, ESI0 no autoriza alternativa HOST|
|Siguiente tramo|Epílogo `44e4f9` y resultado/menu originales|`4c5911→42d800`, retorno acción4 y salida de mundo; después Finish7 R si corresponde|

En ambas alternativas exigir **todas** estas invariantes, evaluadas mientras
se posee la VM y sin conservar referencias guest durante su liberación:

1. App/CPU/FS/hilo bound de entrada original `4f7fa0`, frame esperado, scope
   no anidado/ajeno, ninguna reentrada de handoff ni `cpu.terminate`.
2. Proveedor2, sesión `7a22e0==3`, topología `7a22e4==1`, cancel word0.
   Identidad y mapa slot→máquina corresponden al snapshot del scope; exactamente
   un slot por máquina0/1/2. No aceptar sustitución/renumeración durante la espera.
3. HOST current peer ESI1 o2; gate local0. Los dos punteros de `7a21f0`
   son distintos, alineados y contenidos en los siete registros originales
   `[7a22e8,7a22e8+7*108)`, mapeados para108 bytes **antes de leer +36**.
   Ambos status no0 y gates0. Exactamente dos registros vivos en todo el arena.
   **Ningún crédito de retirada**, cierre o recuento compensado.
4. Mailbox de ACK del peer actual distinto del ID esperado, gate0 y frame
   válido. Un ACK ya publicado no requiere handoff: seguir consumo nativo.
   No se exige ACK recibido/publicado para que el receptor pueda publicarlo;
   tampoco se inspeccionan o extraen bytes de TCP desde el predicado.
5. Metadata VM disponible, propietario hilo actual/entrada bound, profundidad
   **exactamente1** y **al menos un contendiente real**. Si no se puede obtener
   la muestra o falta cualquier guarda, no ceder.
6. Reutilizar solo `barriers::detail::handoff`: retirada gráfica por el hook
   existente antes de unlock y readmisión FIFO. Conservar registros/frame,
   cancelación y terminación legítimas, sin restablecer flags del juego.

No compartir un scope vivo entre33 y32, ni guardar un «permiso de sesión» tras
retornar. Releer la identidad después de cada readmisión en el siguiente poll.
Un callback puede cambiar sesión/recursos; se retorna al código original, no se
restaura una pertenencia anterior. Nunca ceder a profundidad2 ni sin contendientes.

### Harness primero y pruebas negativas

Reutilizar los componentes NET-2S Summary, NET-3A Quit32 y la infraestructura
N3 de N/R con Create/Join, receptores y framing originales. El componente puede
aislar el helper/coordinador auditado con argumentos frontend declarados; eso
debe constar, sin simular clicks o carrera completa. Si necesita estado de mundo
que no puede obtener legítimamente, detener esa etapa y documentar el límite.

| Prueba propuesta | Criterio específico, no solo exit0 |
|---|---|
|Política anterior N3 Summary|Reproducir H33 retenido y ambos C retornados con replies originales pendientes; ningún callback HOST33 ni ACK consumido.|
|Candidata Summary, órdenes de llegada1/2 invertidos y H/C primero|Una request/response original por enlace; publicación/consumo33 una vez por peer; helper HOST y fragmento CLIENT retornan naturalmente, sin timeout/cancel/inactive usados como éxito.|
|Política anterior N3 EarlyQuit|H32 retenido; C retorna32 y espera7, con petición7 HOST aún no emitida.|
|Candidata EarlyQuit32→Finish7|ACK32 real por ambos peers y retorno acción4; solo entonces emisión7, respuestas7, ACK7 y teardown/epílogos originales. R sin cambios.|
|A/B de bytes|Padding, frame y orden por conexión conservados; wire send/receive son dos observaciones del mismo mensaje, no dos ACK. No forzar orden global entre sockets.|
|Caller/argumentos|Rechazo de otros sites, timeout/ID, C, acción3/5 en lugar de4, scope/CPU/FS/frame/hilo ajeno o anidado. CLIENT32 al CALL compartido no hereda permiso HOST.|
|Sesión y membership|Cancel/terminate, provider/topología/phase incorrectos, slots duplicados, cambios de identidad, punteros duplicados/fuera de arena/no mapeados, gate/status inválidos, arenaLive≠2 rechazan.|
|Pending y VM|ACK ya satisfecho, otro PC/peer, owner ajeno, depth0/2, metadata no disponible o waiting0 no generan handoff; original consumo/retorno continúa si procede.|
|Cardinalidad/otros flujos|N2 decisiones/bytes iguales al baseline; N4/8 no reciben permiso nuevo; Runtime8/Continue/HOST10/11/Finish7/acción5/34/35 no cambian.|
|Recuperación|CPU arquitectónica, stack y propiedad VM conservados al retornar, gráficos retirados antes del unlock; no borrar cancelación mientras estuvo liberada.|

Contabilizar por **operación, invocación y peer**. La suite de campos Booleanos
es necesaria pero no sustituye handoffs y callbacks reales de ambos receptores.
No exigir artificialmente que se ceda cuando el request/ACK ya llegó antes:
los controles de llegada temprana deben completar sin permiso innecesario.

### Regresiones y aceptación Safari posterior

Antes de cualquier nueva preview, tras autorización de implementación:

* CPU/WASM/ABI, VM/FIFO/pausa, hilos/retirada gráfica, rangos/memoria.
* Sesiones/roles/relay/transporte y Ready atómico; matriz de red completa con
  identidades de binario y resultados fallidos conservados. Un baseline antiguo
  no adquiere las correcciones actuales por compartir nombre de escenario.
* D3/D4B/D5B N2/3/4/8; Runtime8/HOST9/CLIENT1/HOST1 y sus tres créditos N3;
  N HOST10/11 y R Finish7, ambos órdenes y controles negativos.
* Launcher/MEMFS, persistencia con doubles/namespace de prueba, descarga sin
  entrar en VM, paquete/DLL y GPU RGBA frente al baseline pertinente.
* No usar `NOT_REPRODUCIBLE` de E15 como PASS; no repetir una matriz fallida
  hasta ocultarla. Separar fallo preexistente identificado de regresión real.

Dos sesiones nuevas de tres Safari, logs completos de las tres máquinas:

1. **A**: carrera → HOST Quit Race/Results → Results funcional en los tres →
   regreso. Comprobar33 publicado/consumido por cada peer y helper retornado;
   después lobby/roster/opciones/Ready coherentes y capacidad de una nueva carrera.
   No declarar lobby común si un CLIENT salió a otra pantalla legítima.
2. **B**: carrera → HOST Quit to Main → comprobar32 por peer, retorno HOST,
   posterior7 por los tres y pantallas originales esperadas; probar nueva sesión.
   Diferenciar Main, lobby y abandono completo, sin forzar un destino uniforme.

La variación CLIENT iniciador exige prueba aparte conforme al flujo nativo.
Una repetición Pause/Continue con **una sola orden** y controles positivos
Restart/Results/retirada ayudan a detectar regresiones; no se exige que ambos
supervivientes pulsen Continue. Si aparece otra espera, registrar PC/caller,
mailbox/transporte/VM y detener ampliaciones automáticas.

## P2/P3 — Diagnóstico y cobertura sin inflar instrumentación

Para33/32 ya hay evidencia causal suficiente; no pedir otra reproducción
genérica previa a un componente. La futura observación debe añadir solo
transiciones/contadores por peer para los dos scopes, guardas denegadas,
handoff/recovery, publicación/consumo y epílogo/continuación. Mantener drops,
edad y límites, no logs por frame ni capturas completas de payloads.

E11/O requiere otra clase de evidencia: slots actuales P de mundo/send/recv/
callback, propietarios de input-CS/TCP-CS/VM, generaciones de objeto, etapa
de adquisición y timestamps de medición. Para demostrar ciclo hacen falta los
dos dueños y las dos esperas simultáneas estables; `csOutstanding=0` o una
entrada antigua a send no lo demuestra. No cambiar orden de locks por intuición.

Para34/35 y acción5, primero observar el guard padre y CALL auténtico, identificar
mensajes/filas o cancelación, y reproducir el componente si sus datos originales
están disponibles. No introducir un driver/ACK/no-op de éxito para superar
la dependencia gráfica del harness. La extensión del mundo headless es otra
tarea de riesgo y tamaño desconocidos, no prerrequisito fingido ya cumplido.

Retirada debe probarse por rol y momento: pausa, conducción, Continue y menús;
primera máquina1, primera máquina2, siguiente retirada y pérdida inesperada.
Conservar gate/status/arena/membership actuales, no reciclar un snapshot de9
como dato de8/7/33 posterior. Validar nueva sesión/rejoin con identidades y
testigos reinicializados por rutas originales; épocas diagnósticas no son un
epoch de protocolo ni garantizan por sí solas ausencia de eventos tardíos.

## P4 — N=4 y N=8, solo después de cerrar el ciclo N3

El binario tiene capacidad CS8 y Loading usa índices dinámicos. El relay live
actual permite2/3; los harness4/8 usan un overlay de test, no el relay8004 de
Safari. Además HOST10/11, Finish7 y créditos de retirada solo contemplan3;
HOST33/32 solo2. No basta con ampliar `maxEndpoints` o quitar una comparación.

Antes de proponer cada ampliación, verificar loops/slots/unicidad completos,
ACK del último peer y orden invertido, recursos seleccionados, exclusión nativa
y count histórico, memoria/flow control, presupuesto CPU/GPU/VM y capacidad real
de navegador. Primero4 con pruebas por cada rol, después8. No reducir resolución,
calidad, rivales o física para ocultar sobrecarga. Ampliar buffers, pacing o
protocolo queda fuera de este plan sin una limitación medida independiente.

## Condición de cierre de NET-4S1

Los26 CALL directos están identificados y contrastados; los demás mecanismos
y lagunas están delimitados. Los dos nuevos fallos tienen dependencia causal
de VM demostrada, pero **no están corregidos**. El ciclo Client-Server completo
para todas las cardinalidades/modos sigue abierto. Este informe no autoriza
commit/push ni altera políticas, clocks, relay, gráficos o almacenamiento.
