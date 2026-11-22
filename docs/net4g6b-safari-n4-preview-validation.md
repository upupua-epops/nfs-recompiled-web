# NET-4G6B — Preview experimental y preparación Safari N=4

**PREVIEW READY.** La build y el relay están verificados. La aceptación multijugador Safari N=4 queda pendiente.

- [Abrir la preview MEMFS](http://127.0.0.1:8001/glide3-game-preview/nfs3-net4g6b-dynamic-relay-preview-20261119T233033Z/nfs3hp.html)
- Build `nfs3-net4g6b-dynamic-relay-preview-20261119T233033Z`. SHA-256 del WASM `d77b36f5f0439fdcb3677c0f4fac84251a5ad2cfaf3e39c1ca7cc38e76c522f6`.
- Relay `ws://127.0.0.1:8014/net1`, capacidad8. Roles automáticos mediante Create/Join nativos. El juego establece el tamaño real de sesión. El launcher sirve la misma build para N=2…8.

## Build, archivos y aislamiento

Base publicada `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` con G2…G6A locales. Se reutilizaron el perfil traducido verificado G5C, el driver Glide3 y el paquete original de recursos. `nfs3hp.data` es idéntico byte a byte al de G5C. El perfil experimental es exclusivamente MEMFS. La comprobación de configuración rechaza persistencia y ausencia de las políticas necesarias. El arranque confirmó que el objeto de persistencia de usuario estaba ausente.

| Archivo | Cambio |
|---|---|
| `CMakeLists.txt` | Opción `NFS_NET4G6B_RELAY` desactivada por defecto. Exige la cadena dinámica MEMFS y activa el endpoint sólo en `nfs3hp`. |
| `experiments/net1/guest.cpp` | Selección explícita de 8014 y aviso diagnóstico del perfil. El inicializador WebSocket atómico, callbacks y protocolo EA se conservan. |
| `cmake/Web.cmake` | Aviso y parámetros de conexión para la nueva build. Los perfiles legados conservan sus avisos. |
| `scripts/stage-glide3-game-preview.py` | Manifiesto exclusivo de G6B con relay/capacidad/MEMFS, fuente G6A y registro de las políticas dinámicas. Verifica el endpoint en el binario antes de crear el directorio nuevo. |
| Este informe | Evidencia y pasos manuales. |

Se comprobó que el binario nuevo contiene 8014, no la URL 8004, y que G5C conserva 8004. El manifiesto apunta a los dos CALLs HOST32/33, los CALLs HOST10/11 y Finish7. Se verificaron las dependencias compiladas del mecanismo G2 y las tres cabeceras de admisión. El cambio preserva las decisiones de VM, las políticas de retirada existentes, las rutas originales y los defaults.

## Comandos ejecutados

Desde la raíz, con la configuración Release Modern/Glide3 generada a partir de G5C, sólo se cambiaron el nuevo directorio de build y el identificador de perfil, y se añadió `-DNFS_NET4G6B_RELAY=ON`. La línea completa de configuración se conserva en `local/net4g6b-review-v1/configure-command.json`.

```sh
. ../emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/emscripten-cache" EM_PORTS="$PWD/local/emscripten-ports"
python3 -B -c 'import json,subprocess; subprocess.run(json.load(open("local/net4g6b-review-v1/configure-command.json")),check=True)'
cmake --build build/web-net4g6b-v1 --parallel 6 --target nfs3hp \
  web_vm_admission_test web_pause_input_test web_glide3_threads_test \
  web_net1_guest_test web_net3_role_test web_net2a_lobby_test web_config_test \
  web_storage_test web_fog_test web_video_test
local/modern-tools-py313/bin/python -B scripts/stage-glide3-game-preview.py \
  --build build/web-net4g6b-v1 --served-directory build/web-modern-texture-clamp
```

La publicación ya ocupa su directorio único. Para reproducirla en otro momento, elegir un directorio de build nuevo y generar otro ID.

## Resultados automáticos

| Prueba | Resultado |
|---|---|
| Build y configuración | Build WASM Glide3 completo. Dos negativos de configuración rechazaron persistencia y ausencia de la política S2. |
| Componentes NET-4S2C | **38/38** con el factory experimental G6A en loopback, binario de componentes G5C fijado, incluidos Ready/Start, Loading parcial y caminos N=2/3. |
| Operaciones dinámicas adicionales | **10/10** con el mismo relay en N=4 y N=8. HOST10, HOST11, Finish7, Summary33 y EarlyQuit32. Cada prueba llegó mediante Start original y verificó retornos, callbacks y ACK de su componente. |
| CPU/WASM, auxiliares y perfiles | **21/21** suites, incluidos VM/FIFO, hilos, storage, launcher, roles, configuración y perfil NET-4B legado. |
| Transporte y Ready | **21/21** pruebas WebSocket y perfiles legados. En el relay activo 8014 se verificaron ocho HELLO/READY de transporte con dirección distinta y 503 para el noveno. Todos los sockets del smoke se cerraron. La matriz histórica G6A **33/33** se reutilizó. Los 48 componentes nuevos comprobaron Start original con G6A. |
| Paquete/HTTP | **5/5** artefactos y manifiesto íntegros por HTTP, con COOP/COEP. Se verificaron los tres recursos originales incluidos `drivers/nglide/voodoo2a.dll`, `glide3x.dll` y `thrash.ini`. La página y el manifiesto del build principal coincidieron por HTTP con su referencia. |
| GPU | **7/7** probes técnicos. Los 1.228.800 bytes RGBA coincidieron con G5C, SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. |
| Smoke Safari | Un Safari, un clic en Start de la página. Enlazó `drivers/nglide/voodoo2a.dll`, DllMain retornó1 y entró en `0x4f7fa0`. La introducción alcanzó 74 presentaciones a 640×480 en la captura. Sin navegación de menús ni entrada multijugador. |

Evidencia conservada en `local/net4g6b-review-v1/`. Los primeros intentos de staging, servicio y observación terminaron respectivamente por Python sin Capstone, procesos de fondo que no sobrevivieron al terminar el comando y una colisión del nombre de un script local con la biblioteca estándar. Se corrigieron con el Python de herramientas existente, una sesión propia para los servidores y otro nombre para el script. Los logs iniciales se conservaron. El paquete y las políticas probadas fueron los mismos en las verificaciones finales.

El cotejo SHA-256 del árbol de entrada confirmó los cuatro cambios de código enumerados entre 1.165 archivos preexistentes rastreados o no ignorados. Los 114 artefactos protegidos y los ocho archivos ajenos coincidieron con sus huellas. Se conservaron los 52 directorios de preview anteriores. HEAD y `origin/port-web` local permanecen en el checkpoint. `git diff --check` pasó. Sin staging de Git, commit, push ni limpieza.

## Servicios locales

8001 y 8014 estaban libres al comprobarlos. Se inició el servidor web desde `build/web-modern-texture-clamp`, el directorio preexistente de la ruta principal, y una instancia independiente del relay G6A. Los servicios quedaron activos para la prueba manual. Si se cierra la sesión que los aloja, verificar primero sus puertos con `lsof -nP -iTCP:8001 -iTCP:8014 -sTCP:LISTEN`. Si hay listeners, identificar sus propietarios antes de volver a arrancar.

```sh
# Una terminal para el servidor web, si el puerto está libre
python3 -B scripts/serve-web.py --directory build/web-modern-texture-clamp

# Otra terminal para el relay experimental, si 8014 está libre
node experiments/net4g6a/relay.cjs --port 8014 --max-endpoints 8 \
  --origin http://127.0.0.1:8001
```

Detener una instancia propia con Ctrl+C en su terminal. Los procesos iniciados durante la comprobación figuran en `services-live.txt`. El log activo del relay está en `relay-live.log` del directorio de evidencia. La ruta principal y los puertos de los relays legados conservan su configuración.

## Sesión manual de cuatro Safari

Abrir la URL exacta en cuatro ventanas Safari en el mismo Mac que el relay. Cada documento tiene su runtime y MEMFS propios. Mantener las ventanas visibles durante las observaciones. Usar la misma URL sin parámetros de rol. Identificar las ventanas por rol y máquina nativa en los logs. Los sufijos de descarga no son identidad.

| Caso | Secuencia y criterio manual |
|---|---|
| A. Entrada en carrera | HOST elige TCP/IP y Create Game → Client-Server (2–8 players). Los tres CLIENTS usan Join Game, TCP/IP y `10.0.0.1`. Confirmar cuatro participantes, Ready de todos y Start desde HOST. Cada ventana debe entrar al mundo, responder a conducción y mostrar progreso visible concordante. |
| B. Pause/Continue | HOST pulsa Esc. Confirmar la pausa en los cuatro. Emitir Continue una sola vez desde un participante activo. Comprobar que los cuatro recuperan controles, simulación y presentación. Repetir varios ciclos. |
| C. Restart | HOST usa Restart. Verificar el retorno nativo y que las cuatro máquinas vuelven al mundo con controles y conducción. |
| D. Quit Race / Results / lobby | HOST usa Quit Race → Race Results. Verificar pantallas de resultados y su salida. Comprobar el lobby en cada ventana, roster coherente y Ready de nuevo. Arrancar y conducir en una segunda carrera. Registrar cualquier destino distinto por rol. |
| E. Quit Main / nueva sesión | Desde carrera, HOST selecciona Quit to Main Menu. Verificar salida y cierre nativos. Crear otra sesión con los tres CLIENTS, Ready, Start y entrada al mundo. |

Después de cada caso, o ante el primer bloqueo, descargar los cuatro logs completos con el botón Download antes de recargar. Conservar el log del relay y las horas locales con zona horaria. Registrar build ID, SHA del WASM, máquina/rol, caso, secuencia exacta de acciones y primer síntoma observado. Usar identificadores como H/C1/C2/C3, sin nombres personales, tokens ni datos de guardado. Conservar evidencia de las cuatro ventanas aunque el bloqueo sea asimétrico. Ante un bloqueo, detener la secuencia en ese punto para preservar el diagnóstico.

Esta entrega acredita transporte, componentes y arranque de una instancia. Los casos A–E y el mundo real requieren las cuatro capturas Safari. Las desconexiones y retiradas durante carrera quedan fuera de la aceptación de G6B.
