# Distribución, puertos y diagnósticos

Prepara la ISO original, Modern Patch 1.6.1 y las colecciones opcionales
según el [README](../README.md). Las dos compilaciones usan los mismos
recursos, protocolos y perfiles de guardado.

```sh
./build.sh                          # Producción, puertos operativos por defecto
./build.sh --preview                # Producción, puertos de preview
./build.sh --preview --diagnostics  # Desarrollo, puertos de preview
```

Usa `./build.sh --lod=on` para exigir LOD válidos. Conserva la caché privada y las excepciones con los insumos si necesitas reproducir las mallas en otra plataforma. Consulta la [guía de LOD](reviewed-vehicle-lods.md).

Cada llamada genera un paquete nuevo. Ejecuta `./service verify`,
`./service start` y `./service status` desde el paquete. Usa
`./service stop` para cerrarlo.

## Formato de las entradas

La imagen verificada es la pista de datos del CD de PC en formato ISO
9660 y sectores de 2048 bytes. Si tu copia usa sectores crudos de 2352
bytes, prepara una ISO de la pista de datos. La música del juego viene
en pares `.MAP` y `.MUS` dentro de `GAMEDATA/AUDIO/PC`. La receta no
procesa BIN/CUE ni pistas CD-DA separadas.

El SHA-256 esperado de `inputs/nfs3_modern_patch_v1.6.1.7z` es
`c023058bde17d1430d874c29dae71b61cf998a66e8a1b6994dae401205b444b3`.

## Configuración

[production-ports.json](../production-ports.json) contiene los endpoints.
Edita el archivo antes de ejecutar la build. Puedes elegir una copia con
`NFS_PORTS_FILE=/ruta/a/ports.json ./build.sh --preview`. El compilador y
el packager comparten la misma instantánea. `settings.json` queda fijado
en el manifiesto del paquete. Vuelve a empaquetar con las herramientas de
build para cambiar una configuración verificada.

| Perfil | Juego e IPX TCP | LiveKit HTTP/TCP | LiveKit media/UDP |
|---|---:|---:|---:|
| production | 8001 | 7920 | 7922 |
| preview | 8016 | 7934 | 7936 |
| archivePreview, repaquetado histórico | 8014 | 7920 | 7922 |

`mainPort` publica `/nfs3hp.html`, los recursos compartidos y el relay
WebSocket. `roomsPort` se reserva para aceptar los archivos de
configuración anteriores. El servicio unificado no abre un listener en ese
puerto.

El HOST nativo usa el mismo relay de IPX. Se comprueba el origen y la ruta
del WebSocket. La API de control del servicio usa un socket Unix privado.
IPX virtual conserva sus puertos, direcciones y framing EA. Los escenarios
históricos de pruebas llevan endpoints propios y conservan sus contratos.

`lanVoice` define HTTPS, TURN y el rango de relay TURN. Los defaults son
8083, 7948 y 7952–7967. En LAN, el puerto de media de LiveKit escucha
también en TCP. Para habilitarlo, usa el JSON separado de IP privada y TLS
descrito en [la guía de LiveKit](dedicated-ipx-livekit.md). Los servicios
localhost arrancan sin ese JSON. La configuración admite puertos entre
1024 y 65535. Se comprueban colisiones y el rango TURN antes de compilar.

## Controles del lanzador

El lanzador muestra Game Volume, Voice Chat Volume, Microphone Mute
y el silencio de recepción debajo del juego. Las preferencias de volumen
y de escucha se guardan localmente por origen. LiveKit se conecta después
de la admisión al lobby y solicita el micrófono mediante un gesto. La
pantalla completa conserva el control de salida y el gesto táctil.

Race Instruments se habilita automáticamente en dispositivos con puntero
táctil y tras el primer toque real en un híbrido. El modo diagnóstico ofrece el selector táctil manual y el override de tráfico
para One Player. El lanzador de producción usa el ajuste nativo de tráfico. El lobby público
muestra los errores que requieren una acción del jugador.

## Diagnósticos

`--diagnostics` propaga `NFS_DIAGNOSTICS=ON` a CMake y a la compilación
del HOST. El modo por defecto propaga `OFF`. La configuración del paquete
conserva ese valor para el supervisor, relay y HOST. Los experimentos
compilados directamente conservan sus opciones de diagnóstico.

| Componente | Producción |
|---|---|
| Navegador y WebAssembly | Hasta 32 mensajes críticos de hasta 2048 caracteres en memoria. El lanzador de producción excluye Download log, capturas y muestreo periódico. Usa `--diagnostics` para esas herramientas. |
| C/C++ y renderer | Salidas diagnósticas descartadas en compilación, contadores de rendimiento y trazas de comandos opcionales desactivados. Se conservan mensajes críticos y comprobaciones funcionales. |
| Relay y HOST dedicado | Sin resumen periódico ni trazas de paquetes. El relay confirma su arranque mediante IPC y verificación HTTP. Los errores de HOST se recogen en el stderr acotado del relay. |
| Supervisor y LiveKit | Se crean archivos solo al recibir errores. LiveKit usa nivel error. Cada archivo crítico tiene un máximo de 64 KiB. Se conservan dos sesiones anteriores y la actual. |

El modo diagnóstico conserva la instrumentación y los ficheros de
evidencia. El límite por archivo de proceso es 16 MiB. Se conservan hasta
cuatro sesiones anteriores y la actual. Los HOST se conservan en hasta
nueve archivos por sesión al rotar antes de crear uno nuevo. Las descargas
explícitas del usuario conservan sus datos en el perfil de diagnóstico.
Los mensajes de compilación siguen disponibles para localizar errores
de dependencias o de preparación de los originales.

La salida del HOST descarta los avisos rutinarios de `mprotect` y de
`FS.analyzePath` del SDK fijado cuando los diagnósticos están desactivados.
Se omite la traza de apertura cuando una lectura devuelve `ENOENT`.
El juego sigue recibiendo el mismo fallo para aplicar su alternativa.
Las comprobaciones de memoria de la aplicación y los errores de ejecución
siguen activos. Todas esas trazas se pueden consultar en desarrollo.

## Validación de los paquetes

Antes de unificar la entrada web, en macOS ARM64 un clon independiente de `port-web` con las entradas
documentadas generó los paquetes completos con `./build.sh --preview`
y `./build.sh --preview --diagnostics`. Se usaron archivos alternativos
mediante `NFS_PORTS_FILE` para comprobar que clientes, relay y voz respetan
la configuración seleccionada.

| Perfil | One Player TCP | IPX/relay TCP | LiveKit TCP | LiveKit UDP |
|---|---:|---:|---:|---:|
| Producción | 8021 | 8118 | 7950 | 7951 |
| Desarrollo | 8022 | 8119 | 7970 | 7972 |

`./service verify` cotejó 1114 archivos por paquete. También se
compararon los hashes de los clientes servidos por HTTP y la presencia de
trazas seleccionadas en los WASM de ambos perfiles. Los conjuntos de 49
coches adicionales y 38 reemplazos HD se conservaron en ambos.

En Chromium se validaron el arranque y los controles de One Player, la
creación y el inicio de una carrera IPX con dos clientes y la conexión
automática de voz. Con un micrófono de prueba se confirmó la pista de
audio remota y el silencio posterior. La sesión sana de producción no
generó archivos de log. Al impedir el arranque de LiveKit en el puerto
aislado de la preview, ambas páginas siguieron disponibles y el
supervisor escribió un registro de 31 bytes. En desarrollo se conservaron
las trazas y capturas. Pasaron 53 pruebas de componentes y tres de
configuración.

La cobertura se limita a loopback. Un ensayo temprano de IPX en
desarrollo falló durante la entrada a carrera en un cliente y la traza
inicial no conservó la causa. Los paquetes verificados posteriormente
completaron el ensayo. La reproducción Linux del empaquetado anterior y
su alcance se recogen en el [informe de build desde disco](build-from-disc-validation.md).
