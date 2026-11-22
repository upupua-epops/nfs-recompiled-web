# NET-4G6D2 — Grafo del intervalo ampliado

**Resultado.** El Enter anticipado elimina la arista observada en `4f709a` si ese Enter es recursivo sobre el mismo objeto. Extiende, además, la posesión de la sección compartida sobre `4a629f → SleepEx`. En ese intervalo el proveedor original puede necesitar que otro hilo vacíe un envío pendiente con **la misma sección**. El PE y el runtime demuestran la dependencia y el cambio de orden bajo esa condición. Falta demostrar que ese antecedente ocurre durante una orden Pause de esta ruta. [Grafo establecido en G6D](net4g6d-input-tcp-lock-graph.md) · [Dos ciclos observados](net4g6c-second-race-root-cause-analysis.md)

## Objetos y perímetro

`I` designa el objeto Input-CS referido por `DWORD[7d36d8]`. `S` designa el objeto compartido referido por `DWORD[564480]`. Las direcciones son slots guest. Cada valor apunta a storage de CRITICAL_SECTION. En WASM el storage contiene el `win32::Mutex*` que el wrapper Win32 registra como recurso. En el PE, `4f6657`, `4f67cc`, `4f69d1`, `4f7094` y la rama de pintura en `4cd226` leen literalmente el mismo slot `564480`. El objeto que G6C llama TCP-CS **es S** en ambas capturas. Input y S son distintos.

| Objeto | Vida confirmada | Límites para una adquisición envolvente |
|---|---|---|
| I | `4c63e3 → 4c5520 → 4eb2e0`, init real `4eb326`, publicación `4c552e`. Finish7 `4c5575/7a/80 → 4eb360 → 4eb36c` desactiva la entrada, elimina la CS y devuelve storage al pool. | I mantuvo storage `1140c00`, gen1 en Restart, y usó `1140c20`, gen3 en la reentrada desde Results. El mismo valor de storage puede volver a usarse. |
| S | Primera infraestructura `4df78c/91`, inicializaciones condicionales por slot vacío `4f6470/75`, `4f78dc/e1`, `4ebb12/17`, `524706/0b`. El cierre de stream `4f6870` no elimina S. | S aparece como storage `1140fe0`, objeto 96761024, gen1 en cada HOST. Esa igualdad entre procesos es local a cada VM. No está probado un contrato global de vida para shutdown, sustitución o cancelación durante una readmisión nueva. |

El candidato se ubica en `4a37e3 → 4c4e40:4c4fb9 → 4c4de0:4c4e20 → 4c55a0`, rama HOST que pasa `4c561a` a `4c563e`. En la entrada polling `4c52d4` EAX=0 y no se toma esa rama por una nueva orden. Los retornos por modo/submodo incorrecto, EAX=0, target/pending previo o cursor insuficiente están antes de `4c564a`. Los CLIENT iniciadores siguen `4c5637`. El poll de target, Runtime8 y menú están después de `4c5679`. [Precondiciones de Pause](net4g6c-escape-pause-native-audit.md)

```text
Original, HOST nuevo Pause
  decisión 4c55d7…4c5602 → Enter I 4c564a
    target/pending 4c565d/4c5667 → broadcast 4c566d
      por cada peer, 4f7030:
        si TX pendiente: retorna 0 sin Enter S
        si envía: Enter S 4f709a → send → Leave S 4f712f/4f717f
      si retorna 0: SleepEx y reintentos originales, sin S del sender
    Leave I 4c5679 → poll 4c567f

Candidato, mismos CALLs y decisiones del PE
  decisión 4c55d7…4c5602 → Enter S antes de 4c564a → Enter I 4c564a
    target/pending y broadcast originales
      si envía: Enter S recursivo 1→2 → send → Leave S 2→1
      si retorna 0: SleepEx y reintentos originales, aún con S del sender
    Leave I 4c5679 → Leave S añadido 1→0 → poll 4c567f
```

Los niveles son relativos al camino normal de entrada sin S ni I. Los Leaves del PE siguen balanceados incluso cuando `4f7030` no adquiere. No hay demostración de balance de un scope envolvente en las salidas traducidas por `cpu.terminate`. Una adquisición real adicional exige su Leave propio. La ubicación mínima de análisis es antes de leer/empujar el operando Input en `4c563e`, con la salida antes de `4c567f` y después del Leave original de Input.

## Aristas relevantes dentro de carrera

| Quién y fase | Poseído → solicitado | Camino, profundidad y release | Alcanzabilidad |
|---|---|---|---|
| Mundo HOST, nueva pausa | I → S original, S → I propuesto | `4c564a → 4c566d → 4a6369 → 4f5310 → 512770/512530 → 4f709a`. I en profundidad 1 observada. La adquisición envolvente haría recursivo solo el Enter del proveedor que resuelva el mismo S sobre el mismo hilo. Leaves `4f712f/717f` y `4c5679`. | La inversión original está observada. La arista local se elimina en el candidato con identidad y vida válidas. |
| Receptor durante conducción/pausa | S → I | `4f6665 → 4f6751 → 5126f0 → 4a6440:4a645e` y tag6 HOST CS1 con entrada activa `4c624b`; retorna por Leave I `4c6267`, luego consume si el dispatch aceptó y hace Leave S en `4f6695`. | Observada con ambos dueños en profundidad 1. La cadena del tag6 no entra en VM G2. |
| HOST recibe orden tag8/0 | S → I → S recursiva si proviene del receptor TCP | En `4c5b2e` toma I, `4c5b34` vuelve a leer target y solo con cero difunde en `4c5b53 → 4a60e0`, luego Leave I `4c5b5f`. `4f6695` sigue siendo el release exterior del receptor. | El PE muestra la ruta y su orden. Las capturas no fijan todos los filtros/procedencias del handler. Si accede por otro caller sin S exterior, se conserva otra posible arista I→S. |
| Timer de entradas HOST | I y después S, sin I en el CALL de envío | `48fa8f → 4c60c0 → 4c60f0` en CS1/HOST. `4c610d/6128/6146` sueltan I en cada camino. Solo el último seguido de `4c61cc` llama al broadcast agregado tag6. | La rama es de carrera, y G6C observó el hilo adicional esperando I o S. No inferir I retenida a partir de esa última espera S. |
| Worker de socket escribible | S para descargar pendiente | `4f65e1` añade el socket a escritura si WORD del proveedor `+6>0`. `4f69d8/69e5` cruza S antes de `select`. Luego `4f6b2d → 4f67b0`, Enter `4f67d3`, envía la cola original en `4f67e9`, actualiza pendientes/cursor `4f6836/3a`, Leaves `4f6819/6843`. | Puede coexistir con carrera por diseño. La candidata lo excluye incluso si hay crédito disponible y el sender está entre reintentos. El testigo de TX parcial en esta fase falta. |
| ACK y acción remota | S → ACK-CS `[55ecb8]` | Receptor tag4 `4a6c5b` y tag8/subtipo3 `4c5bc3/5be2`. El consumo HOST `4a6b45/6e` y clear CLIENT `4a6bfe/6c20` sueltan ACK-CS antes de la respuesta CLIENT `4a6c33`. | Aristas sintácticas. Runtime8 correspondiente todavía no empezó. No se demostró un camino inverso ACK-CS→S en esos clears. |
| Retiro o fallo de send | I → gates original. S+I → gates candidato | EAX=0 broadcast, envío cero/reintentos agotados o estado cambiado. `4a6320 → 49ecf0` con sesión3. `49ed31` toma `[55e864]`, deja gate2, suelta en `49ed5c/49eda0`; tag14 sale en `49ed92` después de Leave gates. Otra rama `4a6327/33` escribe cancelación. | `49ed31` puede coincidir con recepción/cierre. El caso complementario `49ecf0` libera gates antes de reenviar. No se verificó la identidad ni el orden de todos sus subcalls indirectos. |
| Lista de sockets del proveedor | L → función de recorrido. S → listas/filtros en dispatch o retiro | `4f69cc → 50e9b0` toma `L=[9f2628+18h]` en `50e9bc`, llama a `50e8e0`. El Leave `50e90b` elimina su nivel interno, mientras el nivel exterior sigue durante el callback `50e932 → 4f6570`. `4f6570` solo prepara fd sets. Leave L exterior `50e9d7` precede a `4f69d8`. Cierre `4f688c → 50e150` suelta L en `50e171/50e1bf` antes del callback `4f68a4`; reinserción `50de50` vuelve a tomar L tras el callback. La tabla de filtros usa su propia CS en `50e47c/50e499` antes del dispatch indirecto `51260f` o de envío. | **Sin L→S** en el recorrido fd_set concreto ni en el callback de cierre después de la retirada de lista. La infraestructura de recorrido acepta otros callbacks. Identidad de lista/filtro y targets en cada estado no quedan certificados por un recorrido. |
| Ventana, gráficos y recursos host | VM → G habitual. S → espera host/VM en el candidato. S → UI en el PE | `4cd22d/4cd25e` usa S alrededor de BeginPaint/EndPaint. Las implementaciones del port son stubs sin adquirir `graphicsGate`. `524550` toma S con parámetro no cero (`52455f`) y su rama con cero suelta S (`524579`), con la vida entre invocaciones por acreditar. Glide3 retira G en `beforeExecutionRelease` antes de soltar VM. El shim emite por proxy WS síncrono sin el mutex interno de transporte. | Alias de S comprobado en pintura. El par Begin/End auditado no aporta G→S. No hay prueba de ciclo gráfico alcanzable. Falta cerrar otros consumidores de S, lifecycle/recursos y la readmisión bajo S extendida. |

La fase de Quit Race/Results/Main iniciada por el mismo hilo del mundo es secuencial con su propio `4c55a0`. Finish7 no corre simultáneamente en ese hilo. No se puede extender esa exclusión al cierre remoto de un socket, a `4f6870`, a EOF/FIN o a la cancelación de otro hilo. Tampoco se debe convertir la coincidencia sintáctica `S→L, L→S` en un ciclo si el usuario concreto de L ya la suelta antes de pedir S.

## Dependencia nueva demostrada para un envío pendiente

El contador `WORD[proveedor+6]` y cursor `[proveedor+8]` son estado del **proveedor EA**, distintos del crédito del relay. `4f70d6` puede retornar una cantidad positiva inferior al frame. `4f714e/7158` dejan pendiente y cursor, `4f717f` libera S y el original devuelve 1. El shim `Transport::send` acepta hasta el mínimo de tamaño, chunk y crédito vivo. Un CREDIT solo cambia `outstanding` del stream. El vaciado del resto se hace posteriormente con los bytes del cursor en `4f67e9`, bajo S. El socket TCP usa la configuración original nonblocking `4f651c/652b`; comprobar su estado en cada prueba real. [Shim y crédito](../experiments/net1/stream.h) · [Winsock traducido](../experiments/net1/guest.cpp)

Si hay pendiente en ese proveedor al intentar Pause, `4f704c/7053` devuelve 0 **antes** de tomar S. El broadcast recorre hasta nueve reintentos tras el primer intento fallido (`4a62af…4a62bf`). `4a629f → 4df8e5 → SleepEx` recibe `10 + 50·i` ms, con `i=0…8` cuando se recorre todo el presupuesto. `SleepEx` suelta VM y la recupera. En la base deja que el worker tome S y vacíe el pendiente, conservando I del mundo. En la candidata ese worker queda impedido **por S del mundo** durante todos los reintentos del mismo envío. Si los guards se mantienen, el camino acaba alcanzando retiro/cancelación en vez de enviar el tag8 a ese peer. Es una inversión de dependencia con un presupuesto nativo de reintentos. Puede cambiar bytes y estado de sesión, aunque no sea un ciclo infinito. Mantener el mismo número de CALLs no preserva ese contrato. La difusión remota que ya entra a `4c5b53` bajo S puede compartir esa limitación en la base. La envolvente traslada la limitación a la difusión **local**, cuya base permite vaciar durante la espera. [SleepEx](../src/lib/winapi/kernel32.cpp)

Las tres conexiones del HOST en el ZIP no superan 32.483 bytes TX acumulados en I ni 30.105 en II. Con una ventana virtual de 65.536 y esos mismos IDs, las capturas no acreditan una presión de crédito que deje un send corto al entrar en Pause. Los tests de `Transport` ya documentan short send/credit en aislamiento, sin alcanzar este CALL del mundo. La evidencia faltante queda acotada en el [plan](net4g6d2-net4g6e-exact-plan.md). [Componente de transporte](../tests/net1_stream.cpp)
