# Voz LiveKit en salas IPX dedicadas

El HOST conserva la simulación y las barreras de EA. El relay encamina el IPX y
LiveKit transporta la voz. El lobby usa un canal común. En carrera, **Full**
mantiene un canal común, **Team** usa los roles publicados por el HOST y
**Proximity** usa las posiciones nativas. El jugador activa el micrófono
voluntariamente. El cliente mantiene el silencio al cambiar de canal.

La acción **Return to lobby** del creador reutiliza Results y vuelve a la misma
sala. Usa Summary33 cuando la carrera es compatible y permanecen los dos a siete
participantes del roster original. El segundo Start reutiliza la sala y espera el
GO nativo. El cierre mediante **End race for everyone** sigue disponible.

Un Quit individual libera exclusivamente la pertenencia IPX y de voz que el HOST
confirmó. El navegador puede reutilizar su WebSocket para volver a listar,
unirse o crear. El relay coteja la secuencia nativa de Join y reserva cada sala por
separado. EA cierra la carrera vacía tras la vacancia de 20 segundos y el relay
retira el anuncio cuando sale el HOST.

## Lista y creación de salas

**Games Available** consulta el directorio del servicio y muestra las salas
disponibles en el menú original. **Join Game** vuelve a comprobar el ID de la
sala y el nodo del HOST antes de entregar la selección a EA. Si falla la
consulta, el menú permite reintentar con **Refresh Game List**.

Al confirmar el nombre de una sala, el creador espera el primer anuncio IPX
válido del HOST asignado. El servicio confirma la disponibilidad para ese ID y
el cliente ejecuta el Join nativo. El refresco nativo por anuncio queda como
respaldo y comparte con la ruta directa la selección de un solo Join. Salir del
menú invalida la creación pendiente. Si el creador nunca entra, el HOST se
cierra al vencer su plazo de admisión.

## Reconstrucción

Se necesita un checkout limpio de la revisión. Usa Emscripten 6.0.13 y los insumos
verificados de la base consolidada 6984d07, con los recursos del juego obtenidos
localmente. Proporciona también el UMD de LiveKit Client 2.25.0 y la distribución
local de Node 24.19.0 y LiveKit Server 1.13.11 para la arquitectura del paquete.
La compilación verifica el SHA-256 del UMD y el empaquetador verifica los binarios
de ejecución. El repositorio contiene la receta y el código del servicio.
El empaquetador y `./service verify` comprueban los archivos del arranque
de salas, incluidos el transporte compartido que lee el HOST y el
catálogo de recursos del juego.
La receta verifica el manifiesto del control de colisiones archivado y usa su
ruta en la copia de trabajo del manifiesto del driver.

```sh
export NFS_VOICE_BASE=/ruta/a/stable-6984d07
export NFS_EMSDK=/ruta/al/emsdk
export NET_IPX_VOICE_SDK=/ruta/a/livekit-client.umd.js
bash scripts/build-dedicated-voice.sh
python3 -B scripts/package-dedicated-voice.py linux-x64 /ruta/a/paquete \
  --resources "$NFS_VOICE_BASE/assets" --runtime /ruta/a/runtime-linux-x64
```

Usa `macos-arm64` con el runtime correspondiente. `--preview` prepara el mismo
binario para los puertos aislados 8014 y 8079 y sustituye el enlace en la respuesta
del servidor. Para un smoke test de persistencia usa el parámetro
`storageTestRoot=/nfs3-storage-test-voice` en el origen aislado. Las salas
dedicadas siempre usan MEMFS. El perfil de salas de producción genera
`roomDirectory` y `directCreate` en su manifiesto.

## Arranque

Desde el directorio del paquete:

```sh
./service verify
./service start
./service status
./service stop
```

La principal escucha en 8001, las salas en 8074 y LiveKit en 7920 TCP y 7922 UDP,
todo por loopback. El supervisor genera credenciales efímeras y las retira al
apagar. El inventario fija los manifiestos y los artefactos del paquete. La
principal conserva el origen y el directorio de guardados Glide3. Guarda la
versión previa y sus dependencias hasta comprobar el arranque de la revisión.

## Validación

La evidencia experimental de r5 cubre Full, Team, Proximity, el retorno al lobby
con micrófonos silenciados y el segundo GO. La candidata de salas de 8076 añadió
dos creaciones simultáneas, nuevo Join desde la misma página tras Quit y el
cierre autónomo tras dos Quit individuales. Esos ensayos se hicieron en
loopback. La comprobación en Linux x86-64 usa el paquete completo y distingue el
arranque y apagado de una prueba de juego entre equipos.

```sh
node --test tests/test_netipx_livekit_*.cjs tests/test_netipx17a_room_frames.cjs tests/test_netipx17d_named_rooms.cjs
node --test tests/test_netipx_voice_package.cjs
node --test tests/test_netipx_room_directory.cjs tests/test_netipx18a_room_controls.cjs
c++ -std=c++17 tests/test_ipx_created_room_refresh.cpp -o /tmp/test_ipx_created_room_refresh
/tmp/test_ipx_created_room_refresh
python3 -B tests/test_lobby_release_generation.py
python3 -B tests/test_retired_glyph_batches.py
```
