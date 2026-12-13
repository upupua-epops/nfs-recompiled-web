# Voz LiveKit en salas IPX dedicadas

El HOST conserva la simulación y las barreras de EA. El relay encamina el IPX y
LiveKit transporta la voz. El lobby usa un canal común. En carrera, **Full**
mantiene un canal común, **Team** usa los roles publicados por el HOST y
**Proximity** usa las posiciones nativas. Cuando Voice Chat está habilitado,
el navegador se une automáticamente al canal de su sala. El micrófono
empieza silenciado al entrar en otra partida y solo se activa al elegirlo
explícitamente. El cliente conserva las preferencias durante reconexiones,
cambios de canal y migraciones del creador. La recepción de voz se puede
silenciar durante toda la sesión de la pestaña. Si el navegador bloquea
la reproducción automática, **Enable audio** levanta ese bloqueo sin
volver a ingresar al canal. **Voice Chat Off** desconecta la voz. Si
LiveKit falla, el juego sigue disponible.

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

Al confirmar el nombre, se inicia un HOST exclusivo de esa sala. Tras el
Create de EA, el HOST comprueba sus puertos virtuales y el roster nativo vacío.
El relay autentica al HOST de esa reserva, confirma la disponibilidad al
creador y el cliente ejecuta el Join nativo. El anuncio SAP conserva su papel
de respaldo. La sala se publica a otros jugadores cuando EA admite al
creador. [Ruta de creación y mediciones](ipx-create-production.md) Salir del
menú invalida la creación pendiente. Si el creador nunca entra, el HOST se
cierra al vencer su plazo de admisión.

## Reconstrucción

En el checkout de la revisión, sigue el README del código fuente para instalar
las dependencias y colocar `inputs/NFS3.iso` y
`inputs/nfs3_modern_patch_v1.6.1.7z`. Ejecuta `./build.sh` en la raíz del
checkout. La receta descarga y verifica Node 24.19.0, LiveKit Server 1.13.11 y
LiveKit Client 2.25.0. El empaquetador y `./service verify` comprueban los
archivos de arranque de salas y el catálogo de recursos.

`./build.sh --preview` usa el puerto aislado 8016. La página
`/nfs3hp.html` sirve ambos modos desde Game Setup. El WebSocket IPX se
mantiene desde Connect Players hasta la carrera y al regresar al lobby.
Volver a Game Setup libera la conexión. Para pruebas de persistencia usa
`?storageTestRoot=/nfs3-storage-test-voice` en el origen aislado.

## Arranque

Desde el directorio del paquete:

```sh
./service verify
./service start
./service status
./service stop
```

El juego y el relay escuchan en 8001. LiveKit usa 7920 TCP y 7922 UDP,
todo por loopback. El supervisor genera credenciales efímeras y las retira al
apagar. El inventario fija los manifiestos y los artefactos del paquete.
Conserva el origen y el perfil del navegador para recuperar los guardados
Glide3. Guarda la versión previa y sus dependencias hasta comprobar el
arranque de la revisión.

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
node --test tests/test_web_native_room_name.cjs tests/test_web_touch_controls.cjs
c++ -std=c++17 -fsyntax-only tests/dedicated-ipx/test-normal-race-plan.cpp
c++ -std=c++17 tests/test_ipx_created_room_refresh.cpp -o /tmp/test_ipx_created_room_refresh
/tmp/test_ipx_created_room_refresh
python3 -B tests/test_lobby_release_generation.py
python3 -B tests/test_retired_glyph_batches.py
```

### Cliente táctil y prueba de voz en la red local

La principal usa el perfil persistente de Glide3. Las salas IPX del paquete normal y
de la preview usan MEMFS. Para probar IDBFS de la principal en un origen aislado, añade
`?storageTestRoot=/nfs3-storage-test-r16-integration` y espera a **Saved locally**
antes de cerrar. Abre la misma URL y el mismo perfil del navegador para
comprobar la restauración del nombre.

El servicio de salas sigue escuchando por loopback de forma predeterminada.
Para una prueba en una LAN privada, proporciona la configuración TLS y TURN
en un JSON externo al paquete. Los dispositivos deben confiar en el
certificado de esa dirección. Ejemplo de configuración, con rutas de
ejemplo para los archivos proporcionados por el operador

```json
{
  "address": "192.168.1.10",
  "certificate": "/path/to/certificate.pem",
  "key": "/path/to/private-key.pem"
}
```

```sh
NFS_VOICE_LAN_CONFIG=/path/to/lan.json ./service start
./service status
./service stop
```

HTTPS, TURN y su rango UDP se definen en `lanVoice` de
`production-ports.json` y se incorporan al paquete al compilar. El JSON de
arranque selecciona la IP privada y los certificados. Consulta
[la configuración de distribución](production-build.md) para los valores
predeterminados y el perfil de diagnóstico.


Abre la URL `lan` impresa por el servicio. La señalización WebRTC se
publica por el mismo HTTPS de las salas. LiveKit conserva su API de gestión
en loopback. El TURN usa credenciales temporales y autoriza como destino
la dirección del servidor. En modo LAN, LiveKit limita candidatos y sockets
de medios a la dirección anunciada. Reserva el puerto de medios de
`settings.json` para UDP y TCP, el puerto UDP de TURN y su intervalo de reservas.
El volumen de escucha va de 0 a 100 %. El deslizador queda debajo del juego y
conserva su nivel al silenciar la escucha o al cambiar de canal.

La validación de R16b en la preview de desarrollo registró voz en ambas
direcciones con dos Safari en un Mac. Con TURN local, Safari seleccionó
candidatos UDP reflejados de la LAN. La prueba de conversación con el paquete
en un iPad requiere una comprobación en el dispositivo. Cerrar las dos pestañas
durante una carrera es una prueba separada del Quit nativo.

Para probar el teclado del iPad, edita el nombre en **Create Game** y confirma
con **OK** mientras el campo sigue enfocado. Desde otro navegador, comprueba
el nombre exacto en **Games Available**. Repite con **Done** tras cerrar la
primera sala. Comprueba que el nombre del piloto se conserva.

En **Single Race** dedicado, **Full Grid** completa hasta ocho pilotos con
rivales IA y deja disponibles las 16 plazas humanas. Con **None**, el mínimo
sigue siendo de dos humanos. El cupo de tráfico de Hometown es independiente.
En **Rush Hour**, dos humanos con **Full Grid** cargan seis rivales y 40
coches de tráfico. El HOST dedicado y la IA quedan fuera del recuento de vacancia.

### Reversión de una prueba local

Detén el paquete candidato con `./service stop` desde su propio directorio.
El paquete anterior se vuelve a iniciar con `./service start` desde su
directorio, si estaba detenido. Mantén el mismo origen del navegador para
volver a usar su perfil persistente.
