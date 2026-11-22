# NET-4G5A — Auditoría nativa de HOST32 y HOST33

**HOST32: SAFE WITH EXPLICIT NATIVE LIMITS.** La maniobra normal de acción 4 coordina la salida del mundo antes de cualquier cierre de sesión del frontend. La espera puede sufrir pérdida o retirada de un remoto mientras está activa. El permiso propuesto cubre el poll con todos activos y deja esas ramas al PE.

**HOST33: SAFE WITH EXPLICIT NATIVE LIMITS.** El helper admite dos entradas del frontend y en el lado HOST coordina la salida de Summary sin ejecutar el cierre general. La reanudación del lobby depende de la ruta que tome cada máquina después. Ambos contratos permiten un predicado dinámico de participantes activos, condicionado a pruebas causales por tamaño antes de integrar. [Diseño de políticas](net4g5a-dynamic-policy-design.md)

Se leyó el PE Modern 1.6.1 `local/web-data-modern/nfs3.exe`, SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`. El desensamblado dirigido usó las secciones por RVA y Capstone x86 de 32 bits. Se verificaron las dos instrucciones CALL, el CALL de respuesta33, ramas del coordinador, continuaciones, bucle de ACK y cierre. HEAD y la referencia local `origin/port-web` de `port-web` apuntaban a `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. Se trabajó sobre los cambios locales G2…G4C. [Inventario NET-4S1](net4s1-native-barrier-inventory.md)

## HOST32 — EarlyQuit, acción 4

| Tramo | Evidencia PE |
|---|---|
| Entrada de menú | `44bac0` tiene el retorno original de acción4 en `44bd1b..44bd2a`. El mundo llama a la UI en `4c4c07` y al coordinador `4c5720` en `4c4c0c`. |
| Contexto | `4c572b` copia la acción de EAX a ESI. `4c572d..4c5747` exige `[6fd3b0]` distinto de 0 y 1 y `int32([6fd3a0])<=1` para entrar en coordinación. `4c5753 → 4cc970` consulta la cola Win32. `4c57a7..4c57b1` separa roles. Antes del despacho HOST, el recorrido de controles usa `6fd514`. Puede procesar retiradas o redirigir a Continue. |
| CALL HOST | La tabla `4c5704` y el salto `4c587c` envían acción4 a `4c58e4`. El bucle `4c58e6..4c5900` marca `objeto+2c4=1` para las entradas originales de `5efa48/5efda4`. `4c5902` pone EDX32, `4c5907` pone EAX20 y **`4c590c`** ejecuta `e8ff10feff` hacia `4a6a10`. En el caller, ESI todavía contiene la acción. |
| CLIENT | Si la rama CLIENT de `4c5720` no toma su camino propio de acción5 y ya tiene request32 en WORD `7a229c`, `4c59d1..4c59d5` lleva a `4c5a1f`, prepara sus objetos y llega a `4c5902`. El CALL es el mismo. En la ruta coordinada del fixture el CLIENT entra con acción0. Su propia orden de abandonar sin request32 puede emitir tag8/subtipo3 en `4c5a90..4c5aa7` y cancelar en CS. Esta señal pertenece a un camino de salida diferente. |
| Retorno y mundo | Desde `4c5911` el coordinador llama a `42d800` y prepara el retorno **EAX4** en `4c5916`, con RET en `4c5923`. `42d800` llama `436d40` y `42d940`. Este último usa su CS de cola en `42d950` y `42d996`. La rama de acción4 de `4c4be0` en `4c4c9f` limpia pausa y restart, fija salida de mundo `7d369c=1` y, en submodo0, escribe `7d36b4=2` en `4c4cde`. La continuación y los recursos posteriores deben validarse por separado del retorno de la barrera. |

La cadena de salida de mundo `4a35d0 → 4c4830 → 4c64e0` puede ejecutar `4c650c → 4c5560` si `55e88c==0` y el submodo firmado es ≤1. Allí `4c556e(120,7)` usa la coordinación bilateral Finish7. El HOST de la captura S1 B aún no había publicado request7, mientras ambos CLIENTS habían retornado de 32 y ya esperaban 7. El retorno y la limpieza de input de `4c5573..4c559d` forman otro tramo. `4c5598 → 4f5280` está condicionado por cancelación o `7d36b4==1`. En particular, acción4 con submodo0 escribe el valor2 y puede completar un teardown sin ejecutar ese cierre condicional.

El cuerpo normal de HOST32 emite request32 y espera ACK. El cierre completo está en `4a65e0`: si es HOST intenta enviar el control tag4/ID12, después llama a `4f5280`, ejecuta las limpiezas originales y llega a `4a6390`. El reset pone count1, limpia request, ACK y gates, inicializa el flag de rol y pone cancelación y sesión a cero. Un punto comprobado que llama al cierre es `452f9c` en la ruta frontend `452f80`, cuando la sesión sigue presente. También hay cierres condicionados en otras ramas, como el error de preparación de carrera en `4a3735` y el frontend con cancelación en `44edfb`. La secuencia real de cierre después de acción4, los FIN por conexión y la nueva sesión necesitan testigos de mundo y frontend. [Ruta NET-3A](net3a-early-quit-barrier32.md), [Componente 32→7](net4s2-earlyquit32-harness-validation.md)

En el port, el `close` del transporte marca el stream cerrado, incrementa la revisión y despierta esperas antes de emitir el evento `Close`. Su wrapper libera el handle y carece de un handoff de barrera. Una espera bloqueante de send/recv/select usa la vía existente `net1::wait`, con release y reacquisición de VM cuando aplica. Esto son contratos del port. La evidencia de owner, profundidad y contendientes retenida para32 corresponde al poll anterior al cierre. El harness no mide esos valores en el cierre frontend posterior. Para cerrar ese tramo, observar allí el hilo/entrada y owner/depth/waiting, junto con conexión, evento Close/FIN, reset y próxima creación.

## HOST33 — Salida de Summary

| Tramo | Evidencia PE |
|---|---|
| Helper y rol | `44e4c0` comprueba **`int32([6fd3b0])>1`** en `44e4c4..44e4cb`, sesión no cero, cancelación cero y rol HOST. `44e4ea` pone EDX33 y `44e4ef` pone EAX40. **`44e4f4`** ejecuta `e817850500` hacia `4a6a10`. Desde `44e4f9` solo restaura el frame y retorna. Si no es HOST, el helper toma `44e4fc → 4a65e0` con las mismas precondiciones iniciales. |
| Padres | `44e53b` dentro de `44e510` se alcanza en la rama de evento EAX1 tras `4446c0` cuando su resultado difiere de 1. Ese padre devuelve código de frontend 11 tras el helper. En `44e600`, el HOST llama a `4cf090` y, si devuelve cero, `44e630` llama al mismo helper antes del código 11. La UI instala `44e600` en `44f447`. El CALL admite ambos padres y carece de una condición de acción ESI, gesto físico o submodo de entrada como la de HOST32. |
| Respuesta CLIENT | En `441040`, la rama `4415a9..4415c5` exige CLIENT, cancelación cero y WORD `[7a229c]==33`. `4415c7/4415cc` fija EDX33/EAX40 y **`4415d1`** ejecuta `e83a540600` hacia `4a6a10`. El camino posterior llama a `445f10` en `4415d6` para reiniciar campos de UI y retorna código11. El corto fragmento CLIENT del harness termina antes de ese reset. |
| Lobby y carrera siguiente | El valor11 del frontend es un código de retorno de flujo, no una confirmación de roster. La tabla de `4a3d94` lo dirige a `4a3ec6 → 4730d0`, y el destino real depende del flujo frontend y de la sesión vigente. La rama alternativa de `441040` puede seguir a `4415fb → 49abd0` cuando se cumplen sus precondiciones de arranque y luego a `441635 → 49acd0`. Un retorno de33 no valida Ready, los dos CALLs de Start ni Loading. Si EAX/roles, pantalla o sesión divergen legítimamente, se documenta el destino por máquina. |

En la sesión S1 A se observó HOST11/acción3, Finish7 completo y Results visible antes de Summary33. Finish7 pertenece al teardown. Los dos CALLs de filas de Results, `4c7ed7(90,34)` y `4c7f77(90,35)`, dependen de su rama `4c7ea0` y de `6fd50c` y el modo, y prueban transferencias tag12 distintas. La evidencia S1 A no acredita que esa rama se ejecutara. El helper33 carece de testigos de Finish7, HOST11 o filas como parte de su predicado local. El componente inicializa input5/6, ejecuta Finish7 y después llama al helper o al fragmento CLIENT por separado. [NET-2S](net2s-host-race-summary-barrier33.md), [Cobertura NET-4S1](net4s1-sync-coverage-matrix.md)

## Participantes, mensajes y retornos

| Vista | Campo y uso |
|---|---|
| Roster original | WORD `7a2276` (N), WORD `7a2278` (máquina local), ocho WORD con signo en `7a227a+2*s` (slot→máquina). La espera extrae el N del WORD alto con `sar`; el rango CS válido contiene solo valores positivos hasta 8. La reconstrucción nativa en `4a66c0` reinicia count/local y reedifica el mapa, asocia arena vivo a `P[m]` en `4a6774` y aumenta count en `4a67e0`. El slot de jugador y el índice de arena tienen funciones distintas. |
| Conexiones de envío | En el HOST, `4a6a74` llama a `4a60e0` con destino broadcast. `4a633b..4a6369` recorre **siete registros** de108 bytes desde `7a22e8` y llama `4f5310` si DWORD `registro+36` es distinto de cero. No consulta los gates para esa selección. |
| Máquinas elegibles para esperar | `4a6a79..4a6a9f` relee el límite de sesión en cada vuelta de selección con ESI desde1. Para `k=ESI` consulta el puntero DWORD `P[k]=[7a21f0+4*k]`, `DWORD[P[k]+36]` y `WORD[7a22ca+2*k]`. Un status cero o gate no cero alcanza `4a6aa3`, limpia la celda y avanza sin esperar ese ACK. |
| Peer pendiente | `4a6ab0` compara su WORD `[7a22ba+2*k]` con el identificador en `[EBP-4]`. Un mismatch bombea `4e7630(0)` y da paso a cancelación, status actual y plazo, contado desde un solo reloj `79c1a4` por invocación con EAX×128 ticks. El camino interno no repite el test inicial de gate en cada vuelta. Se puede avanzar por inactividad o salir por cancelación. El timeout puede enviar tag4/ID12 y retirar. |
| CLIENT | `4a6b87` usa request WORD `7a229c` y el registro de su HOST `7a22e8` con status `7a230c`. La rama normal hace recheck bajo CS, clear en `4a6c12` si coincide y envía la respuesta original en `4a6c33`. También hay retornos excepcionales. |

`4f7030` enmarca el body EA de cuatro bytes con longitud `00 04`. El body tiene tag4, padding nativo e ID de 16 bits little-endian. Las capturas S1 observaron para32 peticiones `00 04 04 dc 20 00` y replies `00 04 04 00 20 00`. Para33 se observó `00 04 04 00 21 00` en ambos sentidos. Comparar bytes y padding por enlace y ejecución, sin fijarlos para el juego.

`4f68c0/4f6640 → 4a6440 → 4a6c40` lleva el frame al callback. El CLIENT publica en `4a6cc7`. HOST identifica el peer por puntero con `4a6650`, que busca en el mapa vivo y puede devolver −1, y publica en `4a6c84`. En HOST, `4a6b5c` vuelve a comprobar la celda bajo la CS `55ecb8`. Solo el store `4a6b60` y su testigo posterior acreditan consumo. `4a6b74` avanza a la siguiente selección. Alcanzar `4a6c38` también puede seguir a cancelación, omisión o a una salida inicial por sesión ausente. El PE nunca decide el retorno mediante un agregado de ACK desconectado de esas ramas.

### Cambios legítimos durante la espera

En CS y sesión3, un fallo de envío del broadcast o un callback de pérdida `4a6470 → 4a64b3` puede llamar a `49ecf0`; este marca gate2 en `49ed44` y difunde tag14 en `49ed92`. La limpieza `49ec70 → 49ecb0` recorre su límite `6fd514`, ejecuta el cierre original y escribe gate1 en `49eca1`. Gate2 con un registro todavía vivo permite divergencia entre envío y espera. Tras cleanup el count original puede permanecer aunque status0 quite al registro del conjunto activo. El abort/timeout tiene sus propias ramas. Los callbacks de roster y la reconstrucción de lobby también pueden modificar datos de pertenencia en sus rutas nativas. Ningún FIN aislado acredita que se ejecutó cleanup. [Arquitectura NET-4S1](net4s1-client-server-sync-architecture.md), [Retirada N4](net4s4-n4-native-sync-audit.md)

En el camino normal todos activos, el cierre de Main es posterior a la espera32. En una espera ya iniciada, pueden cambiar ACK, gates, status y cancelación por rutas legítimas. La estabilidad exigida por el predicado es un requisito para otra cesión en el alcance auditado, no una obligación del juego de retener conexiones. Un cambio invalida las guardas correspondientes y deja proseguir la instrucción original. No se congela el conjunto ni se reusa una pertenencia de una sesión anterior. Si un superviviente sigue bloqueado tras cambio de roster, se necesita un diagnóstico independiente antes de añadir permiso.

## Evidencia de ejecución y dependencias

| Operación | Safari causal retenido de S1 | Controles Node/WASM retenidos |
|---|---|---|
| HOST32 | Sesión B, CALL a 02:13:36.58554. A 02:13:42.58862, HOST en `4a6ab0` esperando a m1, VM propia `4f7fa0`, profundidad1, tres contendientes, receptor `4df730` stage3 y 6 bytes pendientes por peer. Los dos CLIENTS terminaron32 y esperaban7. | G4C N=2 completó 32→7 por la ruta histórica. N=3 activo completó dos órdenes con un ACK32 y un ACK7 por peer. Con S2 deshabilitado, HOST quedó pendiente32 con colas `[6,6]`; ambos CLIENTS retornaron32 y entraron7, aunque ningún comando encadenado terminó. |
| HOST33 | Sesión A, CALL a 02:10:27.95038. A 02:10:52.13656, HOST en `4a6ab0` esperando a m1, mismo tipo de owner/profundidad, tres contendientes, receptor `4df730` stage3 y 6 bytes por peer. Ambos CLIENTS habían retornado de33. | G4C N=2 completó Finish7 y33 por la ruta histórica. N=3 activo completó las dos agendas con dos ACK33 consumidos. Con S2 deshabilitado, ambos CLIENTS retornaron33 y HOST quedó con dos replies pendientes. |

Se compararon en lectura ocho resultados de componente G4B y G4C. Coincidieron bytes/orden por enlace y los contadores de fase del componente. En los dos OFF N=3 de G4C la VM de HOST era del hilo del fixture `600000`, profundidad1 y dos contendientes. La VM es una propiedad del port y del harness medida en ejecución, no un campo inferible del PE. La aceptación comunicada para S3 se limita a sus casos Safari N=3. Esta auditoría no inició ejecuciones nuevas. [NET-4S2C](net4s2c-host33-host32-integration.md), [Evidencia Safari de S1](net4s1-sync-coverage-matrix.md)

```mermaid
flowchart TD
    A["Sesión nueva: Create / Join"] --> L["Lobby, roster y Ready EA"]
    L --> S["Start 1 / 1 y Loading"]
    S --> W["Mundo en carrera"]
    W --> P["Pausa Runtime8"]
    P --> C["Continue 9 / 1"]
    C --> W
    P --> R["Restart: HOST10, acción 2"]
    R --> I["Reset, input 5 / 6 y reinicio"]
    I --> W
    P --> Q["Race Results: HOST11, acción 3"]
    Q --> F["Salida del mundo y Finish7"]
    W -->|"Final natural donde proceda"| F
    F -->|"Ruta de Results"| RR["Resultados, 34 / 35 si aplica"]
    RR --> H["Summary33 desde el frontend"]
    H -->|"Sesión y destino compatibles"| L
    H -->|"Rama de salida CLIENT donde proceda"| E["Cierre / otras pantallas nativas"]
    P --> M["Quit to Main: HOST32, acción 4"]
    M --> T["Reset, salida del mundo y Finish7 donde proceda"]
    T --> E
    E -->|"Cierre y reset acreditados, nueva creación"| A
```

Los componentes ejecutan tramos de preparación, barreras y funciones originales aisladas. Main → nueva sesión, Results → lobby → carrera, vuelta al mundo tras Restart, Pause/Continue real y retiradas durante carrera requieren sesiones de Safari con el tamaño bajo prueba. [Plan de validación](net4g5a-validation-plan.md)

El cotejo SHA-256 del estado de entrada validó los 1.155 archivos preexistentes rastreados o no ignorados, incluidos `AGENTS.md`, las dos pruebas excluidas y los cambios G2…G4C. Los 114 artefactos protegidos y los ocho archivos ajenos coincidieron con sus huellas de referencia. El conjunto agregado se limita a los cuatro informes de G5A. Sin build, preview, cambios de índice ni publicación.
