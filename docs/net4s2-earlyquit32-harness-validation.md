# NET-4S2 — Preparación nativa del harness y validación 32→7

**PASS para la preparación y el componente 32→7.** Sin integración en
producción ni preview. No equivale a validación de una carrera o sus menús.

## Cambio aplicado

La causa de NET-4S2A era la ausencia de preparación de la cola de ventana
referenciada por `[7f7478]`, antes de `4cc986/EnterCriticalSection`. El fixture
nuevo ejecuta el prefijo original `4cd6c0 → 4cd939` (límite exclusivo), tal como
autoriza la [auditoría](net4s2a-earlyquit32-harness-initialization-audit.md).

Conserva constructores, Win32 real, registro de clase, 27 handlers y el salto
original al límite del componente. No ejecuta el worker/ventana posterior ni
finge un RET de `4cd6c0`. Su frame permanece vivo durante el componente.

Se comprueban, antes de consultar la cola: estado fresco, mapping24 del objeto,
mutex registrado como recurso real, capacidad32, cursores0, flag1 y los27 pares
mensaje/handler del prefijo. El estado ya preparado deja de satisfacer el
predicado de frescura; no se reinicializa ni borra una cola existente.

El lector completo `4cc970` ejecuta Enter/Leave reales y retorna0 con cola vacía.
Se mantiene el control de pila del driver existente. El coordinador `4c5720`
se ejecuta desde su entrada, con argumentos frontend declarados; después se
ejecuta el teardown original `4c5560`. No se simula el padre de mundo intermedio.

## Archivos nuevos; ninguno preexistente modificado

- `scripts/prepare-net4s2-queue-fixture.py`: deriva otro fixture del S2 previo;
  incorpora el prefijo y cuatro funciones originales faltantes, incluido el
  comparador `4cc650`, con sus bindings. Añade verificaciones y testigos pasivos
  de CALL32/retorno. No cambia ninguna admisión.
- `scripts/run-net4s2-queue.cjs`: reutiliza el runner S2 y conserva sus criterios;
  únicamente retiene sus líneas `NET4S2-*`, que el filtro stdout anterior omitía.
- Este informe, separado para preservar también los informes anteriores.

Los derivados y logs permanecen en directorios nuevos `build/net4s2-queue-*`
y `local/net4s2-queue-review-v1/`. No se editan salidas generadas a mano.
Los headers de admisión/observación S2 y todas las políticas anteriores tienen
las mismas huellas que al comenzar.

## Builds y resultados ejecutados

Se usó el CMake real de `experiments/net4s2`, Emscripten del SDK local, core R
existente e intacto y recursos `local/web-data-glide3-five-fog-v1`. El target
compilado fue únicamente `net4s2_loading`. No se recompiló el juego.

| Comprobación | Resultado |
|---|---|
| Generación final `net4s2-queue-fixture-v3` | PASS; prefijo y4 helpers originales,333 encodings incluidos contrastados con PE. No se repitió la auditoría completa de1261. |
| Configure y build `net4s2-queue-harness-v3` | PASS, compilación/enlace2/2; solo advertencia existente pthread+memory growth. |
| N3, política anterior, `earlyquit32-old-request-first-v3` | Control causal PASS: llega a HOST32, CLIENTS responden32 y esperan7, dos respuestas de6 bytes pendientes en HOST, sin consumo ni retorno HOST32. No es éxito de transición. |
| N3, candidata, respuestas1→2 | PASS: ACK32 y ACK7 publicados/consumidos una vez por peer; retorno32 y7 de las tres VM.20 handoffs S2. |
| N3, candidata, respuestas2→1 | PASS: mismos criterios, retornos de las tres VM.22 handoffs S2. |
| N2, candidata, mismo componente | PASS: retorno32→7 en ambas VM; cero llamadas/handoffs S2, usa política anterior. |
| Guardas S2 existentes, WASM anterior intacto | PASS,15610 comprobaciones. |
| Guardas heredadas existentes, WASM anterior intacto | PASS,34898 comprobaciones. |

Los handoffs son contadores de estas muestras, no condiciones de éxito ni
comparaciones de rendimiento. Los casos positivos no usan timeout, cancelación
o inactividad como sustituto de ACK. Se mantienen las comprobaciones CPU/frame
y propiedad de VM de las admisiones originales.

### Evidencia directa

Los logs de las tres VM de cada caso positivo conservan:

```text
NET4S2-QUEUE-READY object=11976544 resource=131162 capacity=32 read=0 write=0 handlers=27 freshRejected=1 worker=0 window=0
NET4S2-QUEUE-READ PASS original Enter/Leave and empty return0
NET4S2-CALL32 machine=0 host=1 eax=20 edx=32 action=4
NET4S2-RETURN32 machine=0 host=1 eax=3 edx=4 action=4
NET4S2-ACTION4-RETURNED
```

Las direcciones/handles son locales a cada VM aunque coincidan numéricamente.
`RETURN32` observa registros tras la barrera, **antes** del reset/retorno del
coordinador; EAX3 en ese punto no es la acción final. El driver comprueba que
el coordinador retorna EAX4 por la ruta nativa.

`component-summary.json` conserva contadores originales por máquina y peer.
En ambos N3 positivos: HOST publica/consume `[1,1]` para32 y para7; cada CLIENT
responde una vez por fase. Las tres VM tienen un CALL y un retorno de cada
fase. El runner comprueba además callbacks, epílogo y salida del scope32.
Por tanto, desaparece el fallo de adquisición previo a HOST32 y se demuestra
el tramo32→reset/acción4→7 del componente, sin modificar Finish7.

### Intentos fallidos conservados

- Buildv1: `-Werror` detectó el label de entrada sin referencia. Se conservó
  el salto C++ de entrada de la traducción; no se cambió una instrucción guest.
- Buildv2 compiló, pero su ejecución falló registrando handlers: faltaba el
  binding del comparador original `4cc650`, pasado indirectamente por `4cc6d0`.
  Se incorporó esa función real y su binding, sin sustituir la comparación.
  No fue una pérdida de Ready ni un fallo de HOST32.
- V3 incluye esa dependencia y pasa. No hubo reintentos sin un cambio causal.
- El primer control V3 pasó con el runner anterior, pero este filtraba los
  testigos stdout nuevos. El adaptador nuevo conserva esas líneas; no modifica
  orden de comandos, timeouts o criterios. Los casos positivos conservan las
  capturas explícitas de inicialización y CALL32.

Todos los logs, resultados fallidos y versiones se conservan; no se sobrescriben
los fallos de S2/S2A ni se presentan como pruebas satisfactorias.

## Reproducción y límites

Configuración final: core `build/web-net4e12r-v1/libnfs_core.a`, fixture
`build/net4s2-queue-fixture-v3`, build `build/net4s2-queue-harness-v3`.
Comando del caso positivo principal, con loopback autorizado y salida nueva:

```sh
../emsdk/node/24.19.0_64bit/bin/node scripts/run-net4s2-queue.cjs \
  build/net4s2-queue-harness-v3/net4s2_loading.js \
  build/net4s2-queue-fixture-v3 local/web-data-glide3-five-fog-v1 \
  local/net4s2-queue-review-v1/earlyquit32-request-first \
  3 C 1 earlyquit32 request-first
```

No reutilizar ese directorio de salida para una ejecución nueva.
Los resultados completos, hashes del binario/fixture y la integridad están en
`local/net4s2-queue-review-v1/`. Este alcance no incluye una carrera, navegación
UI, retorno real a Main/lobby ni una nueva sesión Safari. No se ejecutaron
GPU, navegadores o la matriz completa de red: no se alteró producción y esta
entrega está limitada a preparar el harness y comprobar32→7. Esas comprobaciones
siguen pendientes antes de integrar/publicar NET-4S2.

## Integridad y veredicto

Referencia inicial:1131 archivos preexistentes, incluidos los1130 identificados
en S2A y el propio informe de auditoría. Ninguno modificado. Se comprueban
también los114 artefactos protegidos, previews adicionales y ocho archivos ajenos.
Sin cambios de admisiones, VM, protocolo, física, temporización, recursos
estables, guardados o configuración. Sin staging, commit, push, limpieza ni
preview.

**PASS de esta entrega de harness.** La preparación y32→7 quedan comprobados;
la integración y aceptación funcional de los flujos completos siguen pendientes.
