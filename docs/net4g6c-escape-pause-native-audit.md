# NET-4G6C — Auditoría del PE de Escape y pausa

PE original contrastado: `local/web-data-modern/nfs3.exe`, i386, base `0x400000`, SHA-256 `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`. Se desensamblaron los tramos pertinentes y se cruzaron con los puntos de observación del perfil E12P que conserva G6B. Las direcciones son VA del PE. Los IDs de objeto y de hilo en las trazas identifican instancias locales del runtime.

## Del teclado al menú

| Tramo | Condición, operación y continuación original |
|---|---|
| Entrada | Navegador/SDL/Win32 registra VK Escape `0x1b` y mensajes 256/257. En el mundo `4c4ae8 → 48f8d0` consulta la tecla nativa `0x3b` de esa ruta; `4c4af1–f6` usa VK `0x1b` y `4c4b3d` escribe su estado en `5600fc`. La decisión de coordinación es independiente del timestamp de descarga. |
| Decisión mundial | Con `7d369c=0`, `4c4fa4` consulta `7d36a0`: pausado llama al controlador de menú en `4c4fad → 4c4be0`; sin pausa `4c4fb9 → 4c4de0` consulta condiciones de carrera y entrada. `4c4e1b → 48f7b0` obtiene la acción nativa y `4c4e20 → 4c55a0` la coordina. |
| Coordinación previa | `4c55a0` exige modo de red elegible, una nueva petición con EAX distinto de 0, objetivo y pending limpios, y consumidor mayor que `published+32` para emitir. HOST entra en Input CS en `4c564a`. `4c5650 → 4c6970` fija el objetivo en la rama `produced+2`, escribe `target` y `pending=1`, y `4c566d → 4a60e0` difunde tag 8, subtipo 0, 12 bytes nativos. `4c5672/79` es la continuación y liberación de Input CS. CLIENT iniciador usa `4c5637` hacia HOST con objetivo inicial cero. El receptor tag 8 `4c5b00` despacha por subtipo: en CLIENT `4c5b67…4c5b6f` aplica el objetivo recibido; en HOST `4c5b2e` toma Input CS para asignar y difundir objetivo si falta. |
| Runtime8 | `4c567f…4c56a2` exige pending, objetivo distinto de cero y consumidor ≥ objetivo. `4c56b3/4c56bb` fija `published=target` y deshabilita entrada. Solo entonces `4c56c7 → 4a6a10(EAX=30,EDX=8)`. Callee HOST espera el ACK del peer en `4a6ab0`; CLIENT espera la publicación del request en `4a6b87`. Para HOST el store de ACK es `4a6c84` (testigo posterior `4a6c8b`), el store de consumo es `4a6b60` (testigo posterior `4a6b67`) y el epílogo es `4a6c38`. |
| Activación de pausa | Tras retornar a `4c56cc` se ejecuta `42d800`, se limpian target/pending y se agota la salida pendiente de `4f0100/4e7630`. Cuando el coordinador devuelve 1, `4c4e2d → 4c4d80` establece la pausa (`4c4dbe`) y el latch de entrada, y fija el umbral de menú en `7d36a4`. `4c4be0` comprueba el umbral y `5600fc`; llama a `44bac0` en `4c4c07` y al coordinador de acción `4c5720` en `4c4c0c`. |
| Continue | HOST `4c588d → (20,9)` y `4c58af → (20,1)`; CLIENT `4c59f0 → (20,9)` y `4c5a0c → (20,1)`. El retorno de acción 1 limpia `560108` y `7d36a0` en `4c4c2b/31`; `4c4c37 → 470f80` sigue al mundo. Cualquier transición anterior al CALL Runtime8 queda también antes de esa pausa y de la lectura de Continue. |

El PE distingue tag 8, coordinación del objetivo, de la barrera EA con ID 8. Preparar o recibir la coordinación no genera el ACK de la barrera. En el intento II los CLIENT 1 y 2 se quedan dos entradas por debajo del objetivo observado. En el intento I los tres CLIENT terminan sin objetivo pendiente en la muestra disponible.

## Secciones críticas y VM

| Objeto | Ciclo de vida y usos comprobados en el PE |
|---|---|
| Input CS, puntero en `7d36d8` | `4c63e3 → 4c5520 → 4eb2e0` obtiene la CS y `4c552e` publica el puntero. `4c5575…4c5580` toma ese puntero y lo devuelve a su ruta original de liberación al final de Finish7. `4c564a` toma Input CS en HOST para preparar y enviar la coordinación tag 8. El callback tag 6 `4c61e0` exige entrada activa y, con CS1, intenta Input CS en `4c624b`, actualiza entradas y la libera en `4c6267`. El ramo `4c60c0` también tiene adquisición en `4c60f0`. |
| TCP CS, puntero en `564480` | La inicialización del proveedor `4f6470 → 4eb2e0` publica el objeto en `4f6475`. La recepción `4f6640` toma la CS en `4f6665`, lee cabecera y frame con peek, y entrega el payload a `5126f0` desde `4f6751` mientras conserva la CS. El testigo `4f6749` antecede esa llamada, después del callback opcional `4f6746`. El dispatch EA `4a645e` indexa la tabla `55ecbc`: las entradas nativas 6/8 apuntan a `4c61e0/4c5b00`. Si retorna, la ruta original consume el frame en `4f6769` y libera la CS en `4f6695`. |
| Envío proveedor | `4a60e0` comprueba cancelación y recorre los destinos en HOST Client-Server. Pasa por `4f5310 → 512770` y llega al proveedor TCP `4f7030`. Este toma TCP CS en `4f709a` antes de `4f70d6 → send`. Una espera en `4f709a` todavía no es una espera de la API de socket. |
| VM traducida | `EnterCriticalSection` suelta el contexto VM, ejecuta el lock de la CS y luego readmite en VM. El wrapper E12P registra etapa 2 justo antes de la adquisición original y etapas 3/4/5 al obtener CS, antes de readmisión y al recuperar VM. Una adquisición bloqueada en etapa 2 puede coexistir con un lock anterior del mismo hilo. La cesión de VM que hacen esos wrappers permite que otros hilos, incluido el timer, sigan ejecutándose. |

Los imports comprobados son `[5344b8]` Enter y `[534588]` Leave. La [evidencia de propietarios](net4g6c-second-race-root-cause-analysis.md) une los dos objetos por identidad, almacenamiento y generación de observador. Se distingue esa evidencia de las celdas de contención de VM. Las generaciones de observador no son IDs de sesión EA. Implementación de referencia [kernel32.cpp](../src/lib/winapi/kernel32.cpp), [state.h](../experiments/net4e12p/state.h), [observe.h](../experiments/net4e12p/observe.h) y [perfil E12P](../scripts/prepare-net4e12p-profile.py).

## Campos nativos solicitados

| Campo | Semántica y anclaje PE |
|---|---|
| `nativeClock79c1a4` | Reloj original de 128 Hz. `48eb90` avanza el contador y despacha callbacks registrados. El testigo de timer `48ed30` lo muestrea. Sigue avanzando en ambas capturas. |
| `raceTicks7d3684` | Contador del flujo de mundo, incremento `4c4a9c`. `4c4a84` comprueba `pause` antes de una actualización del mundo en `4ceae0`. Pasar el tiempo de host o ejecutar callbacks de timer no implica llegar a `4c4a9c`. |
| `pause7d36a0` | Pausa nativa activada por `4c4dbe`, usada para seleccionar el controlador de menú y borrada al reanudar en `4c4c31`. Permanece 0 en el incidente. |
| `inputDisabled560108` | Latch de inhibición de entrada también usado en preparación. Se activa antes de Runtime8 en `4c56bb` y en la activación de pausa `4c4db8`; se limpia en `4c64cd` al preparar mundo o en `4c4c2b` al reanudar. Permanece 0. |
| `pending7d36c0` | Coordinación tag 8 pendiente. HOST la marca en `4c5667` y CLIENT al recibir objetivo en `4c5b6f`. Se borra junto con target en `4c56d7` tras Runtime8. Vale 1 en HOST justo antes del bloqueo. |
| `target7d36c8` | Objetivo en unidades del consumidor de entradas. HOST lo escribe en `4c565d`; valor observado = 268+2=270 (I) y 299+2=301 (II). El consumidor HOST queda en 267/298. |
| `published7d36cc` | Marca del último objetivo alcanzado, usada para separar solicitudes (`4c55f2`). `4c5540` la inicializa en 32 y `4c56b3` la actualiza antes de entrar en Runtime8. Sigue en 32 en el mundo 2 de ambas capturas. |
| `consumed7d5714` | Índice consumidor. `4c69a0` devuelve el valor y `4c64a0` lo reinicia en preparación original. Los CLIENT agotan las entradas disponibles y el índice se estabiliza. |
| `produced7d5718` | Índice productor, avance en `4c65ed` y lectura en `4c69b3`; base de objetivo en la rama observada de `4c6970`. Queda estancado junto con la coordinación del mundo. |
| `cancel7a22dc` | Word de cancelación de sesión comprobado en `4a60ef` y en las esperas EA. Vale 0 en la ventana del bloqueo, con cuatro máquinas. |
| `request7a229c` | Word de petición de acción del menú, leído en `4c59b9` y escrito por el receptor de coordinación (p. ej. `4c5b97/4c5ba5`). Difiere de pending/target tag 8 y del mailbox ACK por peer. Vale 0. |
| `go7d3680` | Latch nativo de inicio de carrera. `4c4903…4c491c` lo fija al llegar a 512 ticks si sigue en 0; `4c48f5` comprueba el latch. Vale 1 al bloquearse, con 534/596 ticks HOST. El usuario sitúa el primer caso cerca de GO y el segundo después de conducir. |

## Cambio de carrera

- **Restart**, callsite `4c58cc(20,10)`, devuelve acción 2 al controlador. `4c4c64–4c4c9f` ejecuta la ruta de reinicialización del mundo. El intento I contiene HOST10 con ACK originales y después Loading fases 5/6. El contador de carreras aumenta con epoch de preparación inicial invariable.
- **Quit Race → Race Results** usa acción 3 en `4c594c(20,11)`. El mundo vuelve por su salida original, `4a3670 → 4c4830 → 4c64e0 → 4c5560`, cuyo `4c556e(120,7)` precede al desmontaje. El helper de Summary `44e4c0`, padres `44e510/44e600`, ejecuta HOST33 `44e4f4(40,33)` y CLIENT usa `4415d1`. El intento II registra esa secuencia y luego vuelve a preparación de lobby. EarlyQuit32 `4c590c(20,32)`, acción 4, es otra ruta.
- Al preparar mundo `4a37de → 4c63f0` contiene `4c6429(90,5)`, reinicio de los buffers/índices originales, `4c64ac → 4c5540` y `4c64c8(60,6)`. `4c5540` borra los 16 bytes desde `7d36c0` y deja `published=32`. La preparación restablece pending/target y la segunda carrera avanza antes de la nueva petición. El objeto Input CS observado mantiene generación 1 en I y es generación 3 al fallar en II. El ciclo se observó con ambos historiales.
