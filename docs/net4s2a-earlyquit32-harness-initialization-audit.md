# NET-4S2A — Inicialización del harness EarlyQuit32

## Resultado y veredicto

**SAFE TO IMPLEMENT**, exclusivamente para preparar la cola original en el
**harness de componente**, ejecutando el prefijo nativo descrito abajo y sus
constructores reales. No autoriza integrar las admisiones, alterar Win32 ni
sustituir el inicializador completo por un retorno ficticio.

La causa identificada es una **precondición omitida del harness**: el coordinador
`4c5720` consulta una cola protegida por el objeto referenciado en `[7f7478]`,
pero la preparación actual no ejecuta su inicialización original. La excepción
ocurre antes de `4c590c(20,32)`. No demuestra un defecto de HOST32, FIFO o TCP.
No hay evidencia de que producción haya omitido esa inicialización.

Podemos corregir **solo el harness** y retomar NET-4S2 sin cambiar el diseño de
HOST33/HOST32. Alcanzar32, retornar de acción4 y completar7 deberán comprobarse
después; no se declaran demostrados por esta auditoría.

## Fuentes, identidad y método

Leídos AGENTS, los cuatro informes NET-4S1 y el
[informe NET-4S2](net4s2-host33-host32-n3-fix.md). Se inspeccionaron el runner,
control, fixture generado, código traducido y wrappers actuales, además del
fallo conservado. No se repitió Summary33 ni se ejecutó ningún harness/build.

- Rama `port-web`, HEAD `2aebc321510ad853b75c0c28bcc7e7c9cdb8181b`.
- PE `local/resource-audit-egqtxajs/patch-files/nfs3.exe`, SHA-256
  `240a083a78ac3b836f0bdf3fe643a1c6568c12eefa5a186a2f6edd808596dca6`.
  La copia `local/web-data-modern/nfs3.exe` tiene el mismo hash.
- Traducción de referencia: `build/modern-glide3-game-generation-1080-v1/`.
- Fallo: `local/net4s2-review-v1/earlyquit32-old-request-first/`.
- Binario `build/net4s2-harness-v1/net4s2_loading.wasm`, SHA-256
  `c67edd1b2e7ba99d0d9dd2914a7e9d2448c42c37a5aebc5022927b9107c267f7`.
- Fixture `build/net4s2-component-fixture-v2/net2h_fixture.h`, SHA-256
  `3e02651a4b52e0f003ec954ca692f8992f7a71fa4b29b78380077fa6c484b753`.

Se contrastaron **1.261 encodings únicos en14 funciones**, cero diferencias
con el PE, y los imports implicados. Evidencia de solo lectura y recetas de
inspección en `local/net4s2a-review-v1/`: `native-evidence.json`, extractos
`*-native.txt`, `queue-init-block.json`, `failure-inputs.json`. No son harness
nuevos ni archivos para versionar. Las líneas siguientes son de esa traducción;
las direcciones nativas son las referencias estables.

## Cadena y primer fallo exacto

```text
scripts/run-net4s2-loading.cjs
  → componente earlyquit32-old, N=3
  → HOST recibe comando34; CLIENTS aún no reciben ese comando
  → lobbytest::exercise, case34 (net4d4a_control.h:141)
      EAX=4 como argumento frontend declarado; política S2 desactivada
  → Methods::sub_4c5720 completo
      4c572b: ESI=EAX, conserva acción4
      guards de modo y submodo permiten entrar
      4c5753: CALL sub_4cc970
  → Methods::sub_4cc970
      4cc97b: EDX=[7f7478]
      4cc981: PUSH EDX
      4cc986: CALL [5344b8] = KERNEL32!EnterCriticalSection
  → Wrapper stdcall / Unpacker<Mutex**>
  → win32::kernel32::EnterCriticalSection
  → win32::Mutex::lock(): RuntimeError, memory access out of bounds
```

La primera operación nativa cuya ejecución termina fallando es **el CALL
indirecto `4cc986`**, `.31.cpp:24795`; no es el MOV `4cc97b` ni CALL32. El
acceso inválido concreto se produce dentro de la implementación host del mutex.
El log no contiene la instrucción de memoria efectiva WASM ni sus operandos:
no se asigna una dirección faulting inventada al objeto C++.

El stack conservado, `N4D5B0.log:244–258`, muestra `Mutex::lock`, wrapper de
`EnterCriticalSection`, `Methods::sub_4cc970` y `lobbytest::exercise`. No aparece
un frame separado de `4c5720`; la llamada está probada por el control y la
traducción compilados. La ausencia de ese frame no significa que se saltara el
coordinador.

El runner termina con «Original CLIENT callback32 not observed». Es un síntoma
posterior a la excepción HOST: no identifica una pérdida de paquetes32.
`result.json` conserva `pass=false`; no hay respuesta32/ACK32 que atribuirle.

### Cronología conservada, sin mezclar relojes

`timeline.json` usa recepción/completado monotónicos **del controlador**:

| Último progreso | Tiempo del controlador |
|---|---:|
| Los tres completan Start original, dos barreras1 | 1244,012–1245,137 ms |
| Comando16, setup nativo `4c63c0/4c63f0`, retorna en los tres | 1514,163–1515,394 ms |
| Se envía comando34 a HOST; excepción al consultar la cola | Después de ese progreso; no hay completado34 |

El HOST registra publicación/consumo/retorno6 inmediatamente antes de la
excepción. Sus marcas `emscripten_get_now` no están calibradas con el reloj del
controlador; no se restan entre sí para calcular latencias.

## Qué objeto falta y cómo se representa

Hay **dos niveles de puntero**, que no deben confundirse:

1. `[7f7478]` contiene la **dirección guest** `C` de un bloque original de
   sección crítica. No contiene directamente un `win32::Mutex*` host.
2. El wrapper convierte `C` en dirección de memoria guest; en ese bloque,
   `InitializeCriticalSection` guarda el puntero host al recurso `Mutex`.

Referencias: `include/winapi/types.h:372` define `LPCRITICAL_SECTION=Mutex**`;
`include/winapi/wrapper.h:204` convierte un argumento guest0 en `nullptr`.
`kernel32.cpp:831` crea el mutex y lo registra como recurso; `:213` lo adquiere,
liberando antes la VM por la ruta existente. No es una espera de barrera que
pueda corregirse concediendo permiso HOST32.

| Campo | Estado que establece el código original | Preparación actual |
|---|---|---|
| `[7f7478]` | Dirección del bloque devuelto por `4eb2e0` | Imagen inicial0; no se ejecuta su escritor original |
| `[C]` | Recurso host real creado por `InitializeCriticalSection` | No existe el objeto específico de esta cola |
| `[7f7480]` | Capacidad32 | Imagen inicial0; no se ejecuta el store original |
| `[7f7474]`, `[7f747c]` | Cursores de lectura/escritura0 | Imagen inicial0, que por sí sola no inicializa la cola |
| byte `[7f7490]` | Flag de inicialización1 | Imagen inicial0; no se ejecuta el store original |

Los ceros son lecturas de **`guest-image.bin`, no un volcado dinámico del
instante del crash**. Su SHA-256 es
`27934f814c398fcfdee17dda32113bff8343d20bb6f68bca1600b7b7bc276dc7`.
El generador conserva la zona no inicializada a cero. La ausencia del escritor
se comprueba en el fixture/control y en su bootstrap. El valor efectivo de `C`
y del puntero host no quedó registrado: no se afirma haberlo medido.

La atribución a preparación ausente se apoya conjuntamente en esa imagen,
la ausencia de inicialización, la cadena real y el punto de excepción. No se
ha observado destrucción previa ni un objeto válido que luego se corrompa.

`4cc970` no tiene lazy initialization: adquiere el objeto primero y luego
compara los cursores. Con cola vacía retorna0 por su recorrido nativo. Con
entradas reales lee `7f6fe0[read]`, puede llamar `4f0010` y avanza módulo
`[7f7480]`; por eso **crear solo un mutex no bastaría**.

## Inicialización original y dependencias

La entrada auténtica llamada por el ejecutable es **`sub_4cd6c0`**,
`.32.cpp:6306`. La traducción también contiene `sub_4cd664`, con NOPs iniciales
que desembocan en el mismo código; no son dos inicializadores independientes.
CALLs contrastables: `50844e → 4cd6c0` y `5246ef → 4cd6c0`. EAX/EDX son
anchura/altura y EBX selecciona la modalidad de ventana usada por el helper.

Primera inicialización:

1. `4cd6cf`: si `[561290]==0`, crea la sección crítica de la tabla de handlers.
2. `4cd6e2`: si byte `[7f7490]!=0`, sigue la ruta de ventana ya inicializada;
   no crea incondicionalmente otra cola.
3. Ruta fresca `4cd6ef..4cd750`: prepara WNDCLASS con `wndProc=4cd2d0`, consulta
   `LoadIconA`, `GetStockObject`, ejecuta **RegisterClassA** y conserva su rama
   nativa de error. El HINSTANCE procede de `[9f3d48]`, escrito originalmente
   por `4a3de7/GetModuleHandleA → 4a3ded`.
4. **`4cd755..4cd775`**: crea el objeto de cola y publica todos sus campos.
5. `4cd77c..4cd8f1`: registra27 mensajes originales mediante `4cc6d0`, usando
   la tabla `7f7060`, count `561268` y su sección crítica `[561290]`.
6. Después, `4cd939..4cda96` crea el hilo original `4cd4e0`, espera su evento,
   obtiene la ventana y configura su estado. El hilo llama `4cd350` para crear
   la ventana, publica `[9f3d24]` y procesa/dispatcha mensajes.

Bloque exacto de la cola, comprobado byte a byte:

```text
4cd755  call 4eb2e0
4cd75a  mov [7f7478],eax
4cd75f  mov [7f7480],32
4cd769  xor eax,eax
4cd76b  mov [7f7474],eax
4cd770  mov [7f747c],eax
4cd775  mov byte [7f7490],1
```

`4eb2e0`, `.38.cpp:11359`, obtiene un bloque del pool original, puede inicializar
el soporte de hilos mediante `4df740`, rellena el pool con `4eb260` si hace
falta, limpia24 bytes mediante `4e070c`, llama a
`[534584]=InitializeCriticalSection` en `4eb326` y retorna su dirección. Ya está
íntegro en el fixture y se utiliza para objetos de sesión/input existentes.
No recibe un participante, ACK o acción como argumento ni necesita un recurso
de coche, pista, framebuffer o DLL gráfica para construir este objeto.

El **inicializador completo de ventana** sí tiene dependencias adicionales.
`CreateWindowExA → Window::Window` llega a `SDL_CreateWindow` y, en WASM, accede
a `document`/canvas (`src/lib/window.cpp:81`). El harness solo inicializa
`SDL_INIT_EVENTS`; no debe ejecutarse todo ese camino suponiendo que Node
proporciona una ventana/WebGL. Es otra cobertura, no la solución mínima.

## Qué prepara realmente el harness

`net4d4a_control.h:53–72` instala métodos/imports, conserva el prefijo CRT
original, registra reloj/proveedor y ejecuta `net4d1b::prepare`: catálogo,
metadatos, thread data y widget Ready. Create/Join y Start son originales.
Comando16 prepara objetos **de entrada de carrera** mediante `4c63c0/4c63f0`.

Eso no ejecuta `4cd6c0`. El fixture ni siquiera contiene `Methods::sub_4cd6c0`,
`sub_4cd4e0` o `sub_4cc6d0`. Tener `4eb2e0` no equivale a invocarlo y publicar
su resultado en el slot correcto. Tampoco la sección crítica EA `[55ecb8]` o
la de input `[7d36d8]` sustituyen a `[7f7478]`.

Después del ACK32, `4c5911` ejecuta `42d800`, que usa objetos distintos:
`436d40` lee `[554f04]` y `42d940` usa `[5537a0]`. Sus constructores originales
son `436c40/42db70`, llamados por `42d790` desde las rutas de Create/Join
(`49e771/49e97a`). Hay que comprobar sus mappings y vida en el futuro test;
no añadir otro objeto sintético para anticipar un fallo que aquí no ocurrió.

## Propuesta mínima, solo para el harness

Reutilizar el patrón de **fragmento nativo explícito** ya utilizado por
`enterOriginalCrt`, no suplantar `sub_4cd6c0` ni fingir que retornó:

1. En una VM fresca, con CRT/pool/imports reales preparados y antes de comandos
   EarlyQuit, verificar `[7f7490]==0`, cola no creada y cursores vacíos. Si hay
   preparación previa o estado inesperado, fallar explícitamente: no resetearla.
2. Añadir al generador un helper de componente con el **prefijo original
   `4cd6c0` hasta la llegada a `4cd939` (antes de ejecutarlo)**. Preservar la
   rama fresca, constructores, RegisterClassA y registros de handlers completos;
   ejecutar el salto original `4cd8f6→4cd939` hasta ese límite declarado.
   La ruta de estado ya inicializado no debe convertirse en éxito del componente.
3. Incluir `4cc6d0` y las dependencias reales faltantes (`4fb300`, etc.) a través
   de la receta de cierre de funciones existente. Conservar llamadas reales a
   Win32 y la rama de error; no añadir implementaciones no-op ni callbacks falsos.
   Los punteros registrados siguen siendo los del PE; no es preciso despachar
   mensajes de ventana para consultar la cola vacía.
4. Mantener vivo el frame/almacenamiento nativo del prefijo durante el componente,
   como hace el prefijo CRT. No escribir una dirección de retorno x86, marcar
   `4cd6c0` como completado ni registrar el helper en su dirección original.
   EAX/EDX/EBX de entrada son argumentos de preparación declarados, no estados
   de participantes. No usar una invocación posterior del inicializador completo
   para aprovechar parcialmente su flag de inicialización.
5. Verificar el objeto mapeado24, mutex host registrado, capacidad32, cursores0,
   flag1 y tabla de handlers original, observándolos sin modificarlos. Después
   llamar a `4c5720` **desde su inicio**, como ya hace el componente, con acción4
   HOST y acción0 CLIENT. Mantener todo el resto de la ruta hasta su retorno.

El bloque de siete instrucciones demuestra qué estado necesita la cola. Se
propone el **prefijo más conservador**, que también conserva su contexto de
clase/tabla, en lugar de llamar al constructor desde C++ y parchear los globales.
Ninguna función necesaria para ese prefijo se sustituye o se omite. El límite
anterior a crear el hilo de ventana es una frontera de componente declarada,
no una rama nueva del ejecutable ni una afirmación de inicialización UI completa.

En el runtime actual, `LoadIconA` no usa HINSTANCE y `RegisterClassA` registra
el wndProc; no requieren video. No inventar un HINSTANCE para ellos. Si se
amplía el componente al hilo/ventana o se cambian esos contratos, se necesita
la preparación original completa y una auditoría distinta.

No requiere alterar el protocolo, admisiones, ABI, VM ni diseño Summary33/32.
No autoriza reinicializar una cola en uso, copiar punteros de otra VM o dar
por válidos menús/entrada de teclado que este componente no ejecuta.

## Pruebas futuras y criterios de reanudación

No ejecutadas en NET-4S2A; constituyen aceptación para una corrección posterior:

| Prueba | Evidencia exigida |
|---|---|
| Control sin preparación | Mantener el fallo conservado; diagnóstico de precondición antes de invocar el lector, sin convertirlo en PASS32. |
| Prefijo una vez por VM | Constructor y InitializeCriticalSection reales, stores originales, mapping24 y recurso válido; capacidad/cursors/flag/tabla correctos; sin ventana ni mundo declarados. |
| Estado ya inicializado/parcial | Rechazo del bootstrap de test, sin borrar cola, repetir constructor ni ocultar un fallo. |
| Lector vacío | `4cc970` adquiere/libera el objeto correcto y retorna0 por código original; pila y registros preservados, sin introducir entradas. |
| Procedencia | Eventos `4c5720→4c5753→4cc986`, retorno del lector y llegada **real** a `4c590c`, EAX20/EDX32/ESI4; scope/frame auténticos. |
| Política anterior N3 | HOST32 pendiente; ambos CLIENTS procesan request32, responden originalmente y pasan a esperar7. No usar timeout/cancelación como éxito. |
| Candidata N3 | Un callback/publicación/consumo ACK32 por conexión, retorno `4c5911`, reset y acción4; después Finish7 original/ACK7/teardown de los tres, sin modificar R. |
| Orden y aislamiento | Llegadas1→2 y2→1, ACK temprano sin yield innecesario, mismo stream/bytes/padding, N2 sin cambios y N4/8 sin permiso S2 nuevo. |
| Guardas/recuperación | Mantener todos los negativos P1, profundidad1, contendientes reales, CPU/frame/VM/FIFO y cancelación; ningún permiso de sesión cacheado. |

Si después de preparar la cola aparece otra precondición ausente, documentarla
y detener ese tramo; no rellenar estructuras de mundo o acciones con datos de
otra sesión. El prefijo no acredita carreras, menús, retorno al lobby o Main.

## Preservación

Solo se crea este documento en el árbol no ignorado. Las inspecciones nuevas
se guardan aparte en `local/net4s2a-review-v1/`. No se modifica el informe S2,
harness, fuentes de producción, admisiones o resultados fallidos originales.

Huellas iniciales de1.130 archivos preexistentes, inventario protegido114 y
ocho archivos ajenos contrastados al finalizar. Sin staging, commit, push,
limpieza, build, preview o navegador. La corrección propuesta no está implementada.
