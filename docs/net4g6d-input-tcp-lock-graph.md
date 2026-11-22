# NET-4G6D — Grafo Input-CS y CS compartida del proveedor TCP

El PE Modern 1.6.1, i386, base `0x400000`, tiene SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`. Se verificaron 114 instrucciones de rutas e inventario contra sus bytes originales. Entre ellas hay 12 referencias directas al slot Input y 63 al slot compartido, deduplicadas por PC en la traducción Modern completa. El inventario de referencias literales no cubre todos los usos de un puntero copiado o de un destino indirecto. Las dos capturas HOST, su contexto y los hashes del ZIP están en la auditoría anterior. [NET-4G6C, correlación](net4g6c-safari-n4-log-correlation.md)

## Identidades, inicialización y vida

| Objeto | Evidencia PE y runtime |
|---|---|
| Input-CS, `[0x7d36d8]` | Mundo `4c63e3 → 4c5520 → 4eb2e0`, publica almacenamiento en `4c552e` y marca `[560100]=1` en `4c5533`. `4eb2e0` obtiene un registro de un pool de stride `0x20`, limpia la parte de la CS y llama a `InitializeCriticalSection` en `4eb326`. En el teardown de Finish7, `4c5575/7a/80` desactiva la entrada y entrega el objeto a `4eb360 → DeleteCriticalSection` en `4eb36c`, que devuelve el registro al pool. El slot puede conservar el valor después del delete. Una dirección mapeada o un slot distinto de cero no acreditan vida. |
| CS compartida, `[0x564480]` | Se inicializa desde el arranque de hilos `4df78c/91`, y hay caminos alternos de inicialización cuando el slot es cero, por ejemplo `4f6470/75`, `4f78dc/e1`, `4ebb12/17` y `524706/0b`. Todos pasan por `4eb2e0`. Recibir, enviar, descargar pendientes y publicar sockets usan el mismo slot. También hay consumidores fuera de TCP, por ejemplo `4cd22d…4cd25e` rodea `BeginPaint/EndPaint`, y `52455f/524579` son adquisiciones/liberaciones en dos wrappers distintos. Los cierres de conexión examinados no destruyen esta CS. No se encontró un delete directo por ese slot en las referencias examinadas. Queda abierta la destrucción indirecta o final del proceso. |
| Representación efectiva | Ambos slots son DWORD con dirección de almacenamiento guest, no el dueño ni el objeto C++ en sí. El wrapper recibe `LPCRITICAL_SECTION = win32::Mutex**`; inicializa una instancia SDL y la registra como recurso. El hook de E12P empareja el almacenamiento recibido y registra el puntero host opaco de esa instancia. Mismo objeto en send/recv y en otros consumidores del mismo slot. Input y compartida son objetos distintos en ambas capturas. No asumir que direcciones repetidas entre carreras o procesos significan misma vida. |

La IAT identifica `534584` Initialize, `5344b8` Enter, `534588` Leave, `5344ac` Delete y `5344a4` CreateThread. `4eb340/4eb350` son wrappers originales de Enter/Leave que preservan ECX/EDX. La recursividad pertenece al hilo, con un Leave por cada Enter. [Wrapper de Win32](../src/lib/winapi/kernel32.cpp) · [Mutex](../src/lib/mutex.cpp) · [Tipos del ABI](../include/winapi/types.h)

## Ruta A — Mundo en HOST

```text
hilo original 4f7fa0
  mundo 4a3690:4a37e3 → 4c4e40:4c4fb9 → 4c4de0:4c4e20
  → 4c55a0
    Enter Input 4c564a
    escribe target y pending 4c565d/4c5667
    4c566d → 4a60e0 (EAX=0, EBX=12, tag 8/subtipo 0)
      broadcast Client-Server 4a633b…4a6378
      4a6369 → 4f5310 → 512770 → 512630 → 512530
      → dispatch de envío (fallback 5123b0:512450, provider+8)
      → 4f7030:4f709a Enter 564480 → 4f70d6 send
      Leaves 4f712f o 4f717f según resultado original
    4c5672 → Leave Input 4c5679
    poll objetivo 4c567f…4c56a2 → Runtime8 4c56c7 si corresponde
```

La otra llamada de `4c4e40` al coordinador es `4c52d4` con EAX=0. `4c4de0` toma el ramo sin consulta de nueva entrada y conserva EAX=0 hacia `4c55a0`. Las celdas del HOST bloqueado muestran EAX=1 y el buffer del ramo `4c566d`. Esto identifica la ruta de nueva orden. El provider TCP se confirma por la implementación ejecutada y por el método estático `[566e8c+8]=4f7030`; los testigos no enumeran la cadena de filtros instalada en cada conexión. El [grafo de G6C](net4g6c-second-race-root-cause-analysis.md) confirma el destino real de espera.

- Antes del primer Enter, `4c55a0` puede saltar toda la emisión por modo/submodo, falta de nueva acción, target/pending previo o umbral. CLIENT iniciador usa `4c5637` sin tomar Input en esa rama. HOST en `4c564a` protege la selección original del objetivo (`4c6970`, productor más dos en la rama observada), stores de coordinación y broadcast hasta Leave. El stack mantiene la carga de 12 bytes durante todo el CALL. Tras un retorno de envío, éxito o fallo, el caller llega al Leave de Input. Las ramas previas que nunca adquieren no tienen Leave. El polling y la barrera están fuera de la región.
- El proveedor comprueba capacidad de payload y TX pendiente antes de `4f709a` (`4f7044/4c`). Una salida por pendiente en `4f7053` no adquiere CS. La rama de longitud usa el diagnóstico original y vuelve a la comprobación `4f704c`. Tras adquirir, construye prefijo de dos bytes, copia payload y establece los campos TX `+6/+8` antes de `send`. Éxito positivo actualiza longitud pendiente y cursor, y libera en `4f717f` con resultado 1. Retorno no positivo o error distinto de `10035/10055` toma el epílogo original `4f717f`. `10035/10055` limpian pendiente en `4f7129`, liberan en `4f712f` y devuelven 0. La ruta de vaciado posterior `4f67b0` usa la misma CS y sus propios Leaves `4f6819/4f6843`. Esas diferencias importan al extender una región alrededor del envío.
- Después de un resultado cero por peer, el broadcast conserva su política nativa de reintento/estado. La rama de fallo llega a `4a6650 → 49ecf0` en `4a631a/20` cuando corresponde. `49ed31` puede tomar **otra** CS, `[55e864]`, para cambiar el gate. La suelta en `49ed5c` antes de emitir tag 14 en `49ed92`, o en `49eda0` si no hay transición. Si esta ruta se alcanza desde el broadcast de pausa, el Input externo aún está tomado. Una CS envolvente de TCP también seguiría tomada. Esa arista de error debe verificarse incluso si ambos envíos salen bien en una captura.
- Los epílogos descritos son los del PE. El perfil traducido añade comprobaciones de `cpu.terminate` después de CALLs. Si se contempla un scope adicional, cada salida traducida necesita una prueba de balance y vida propia. El inventario de epílogos del PE no demuestra el balance de una futura adaptación en esas salidas.

## Ruta B — Receptor y callback síncrono

```text
4f7521/26 pasa 4f68c0 a 4df7a0
  CreateThread 4df7d7 → 4df730:4df734 → 4f68c0
  select 4f6a1e → socket legible → 4f6b00 → 4f6640
    Enter 564480 4f6665
    peek cabecera 4f667a → peek frame completo 4f66fb
    hook opcional 4f6746 [contexto+40h], marca siguiente 4f6749
    4f6751 → 5126f0 → 512650 → 5125b0
      filtro indirecto 51260f o fallback 512470:51250b
      4a6440:4a645e → tabla 55ecbc[tag] → tag 6: 4c61e0
        HOST CS1: Enter Input 4c624b → 4a6650 → 4c66a0 → Leave 4c6267
    si el dispatch devuelve true: recv sin peek 4f6769
    Leave 564480 4f6695
```

- El proveedor valida el tamaño del payload contra el máximo de la conexión y exige el frame completo antes de invocar el dispatch. La cabecera y el frame viven en el stack del receptor. El opcional `4f6746` es un hook separado. `4f6749` sucede antes del dispatch efectivo `4f6751`. El PE instala `4a6440` en el slot de recepción `+0x20` en `4a641a`. Este despacho EA retorna 1 aunque salte el handler por cancel o tag fuera de rango. El genérico `5126f0` devuelve el resultado de su cadena, que `4f6756` utiliza para decidir consumo. El contrato de todos los filtros es más amplio que el de tag 6.
- Header incompleto, frame incompleto, tamaño inválido, FIN, error o callback que declina el frame convergen en el Leave común `4f6695`, con las diferencias de retorno originales. En particular, callback con resultado cero salta el recv consumidor, `10035` no equivale a cierre y cero o error fatal pueden elevar el estado para la ruta exterior `4f6b72 → 4f6870`. Esa ruta cierra socket, publica `−1`, retira el objeto de la lista y puede invocar `[conexión+18h]` en `4f68a4`. Dejar la región entre peek y consumo requiere demostrar identidad, cabeza de stream y vida ante cierre y reentrada.
- `4c61e0` comprueba `560100` y el rol/topología. HOST CS1 aplica el tag 6 a la entrada del peer resuelto por `4a6650`, a través de los cursores y rings de `4c66a0`. El Leave sigue al update. CLIENT CS1 recorre y aplica el agregado original por `4c6227 → 4c6530`, sin pasar por Input en `4c624b`. La rama non-CS toma otra ruta a `4c6272`. Input también se toma en `4c60f0`: las tres salidas HOST en `4c610d/4c6128/4c6146` se liberan antes del eventual broadcast agregado de `4c61cc`.
- El tag 8/subtipo 0 recibido desde CLIENT entra en `4c5b00 → 4c5b2e`. HOST toma Input, comprueba target==0 y, si procede, difunde en `4c5b53` antes de `4c5b5f`. Si el camino llega por `4f6640` ya posee la CS compartida, así que el Enter de envío sería recursivo del mismo hilo. Falta cerrar si todos los productores de este callback llegan con esa propiedad. Tag 8/subtipo 3 HOST toma ACK-CS `[55ecb8]` en `4c5bc3` y libera en `4c5be2`. El receptor tag 4 y las esperas de barrera usan también ACK-CS. Que esas rutas estén balanceadas localmente no basta para acreditar el orden de todos los locks de la pila.

## Ciclo observado y límites

| Intento | Hilo mundo Input→compartida | Hilo receptor compartida→Input | Tercera espera |
|---|---|---|---|
| I, Restart | Owner 7958360, Input storage `1140c00`, objeto 7588672, gen1, CS depth1. Etapa2 `4f709a`, seq 2681096. | Owner 135981296, compartida storage `1140fe0`, objeto 96761024, gen1, CS depth1. Etapa2 `4c624b`, seq 2681115. | Hilo 122510168, `4c60f0` espera Input. |
| II, Results/lobby | Owner 7958360, Input storage `1140c20`, objeto 120683656, gen3, CS depth1. Etapa2 `4f709a`, seq 17742612. | Owner 139594152, compartida storage `1140fe0`, objeto 96761024, gen1, CS depth1. Etapa2 `4c624b`, seq 17742622. | Hilo 122510456, `4f709a` espera compartida. |

Los dos hilos del ciclo están detenidos antes de obtener la segunda CS y antes de presentarse de nuevo a VM. G6C verificó las seis celdas de espera y sus dueños en tres snapshots por intento. Los contadores VM siguen aumentando. El tercer hilo aporta presión, no cierra el ciclo. Al margen del ciclo medido, el proveedor toca una lista de conexiones con CS en `50e9b0` antes de `select`, y el cierre usa callbacks. La CS de lista, ACK-CS, la de gates, la del transporte, el mutex de recursos y el gate gráfico deben distinguirse de los dos objetos observados. No se observó que un tercer lock fuera propietario necesario para bloquear esta pausa. E12P solo clasifica los dos slots y VM. [Evidencia G6C](net4g6c-second-race-root-cause-analysis.md) · [Semántica del port](net4g6d-pe-runtime-semantics-audit.md)
