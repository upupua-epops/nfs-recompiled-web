# NFS Recompiled

Port para navegador de **Need for Speed III: Hot Pursuit** (PC, 1998), basado en recompilación estática del código x86. La rama `port-web` ofrece One Player, renderizado Glide3 sobre WebGL2, salas IPX con HOST dedicado y voz LiveKit integrada. El paquete sirve el juego y las salas en loopback.

El repositorio no distribuye el juego completo, sus recursos originales, su música ni Modern Patch. Incluye algunos binarios de referencia heredados para herramientas antiguas. Para compilar, aporta **tu propia ISO del disco** y **tu descarga de Modern Patch**. La build extrae los recursos y las DLL originales de la ISO y el ejecutable actualizado del parche.

## Archivos de entrada

Después de clonar, crea `inputs/` en la raíz y guarda allí los dos archivos con estos nombres.

```text
nfs3-web/
├── build.sh
└── inputs/
    ├── NFS3.iso
    └── nfs3_modern_patch_v1.6.1.7z
```

| Ruta | Formato y versión |
| --- | --- |
| `inputs/NFS3.iso` | Imagen ISO 9660 de la pista de datos del CD original de **NFS III: Hot Pursuit para Windows**, con sectores de 2.048 bytes. Se verificó la **reedición europea en inglés, español y sueco**. La build comprueba la identidad de sus recursos extraídos y de las DLL originales. Otras ediciones, discos de consola y descargas que ya contienen un juego instalado quedan fuera de esta receta. |
| `inputs/nfs3_modern_patch_v1.6.1.7z` | [Distribución oficial de Modern Patch 1.6.1 de VEG](https://veg.by/en/projects/nfs3/), fechada el **28 de octubre de 2016**. Si el navegador la guarda como `nfs3_modern_patch.7z`, renómbrala. El script comprueba el SHA-256 `c023058bde17d1430d874c29dae71b61cf998a66e8a1b6994dae401205b444b3` y extrae el `.7z`. No hay que aplicar el parche ni ejecutar el instalador. |

La imagen verificada solo tenía una pista de datos. Contiene música del juego en `GAMEDATA/AUDIO/PC` como pares `.MAP` y `.MUS`, que se copian desde el disco. ISO 9660 no conserva pistas de audio CD-DA separadas. Esta receta no acepta BIN/CUE ni extrae pistas de audio aparte. Si la copia de tu disco está en sectores crudos de 2.352 bytes, proporciona una ISO de su pista de datos.

## Herramientas de compilación

Usa un navegador con WebGL 2, WebAssembly SIMD y memoria compartida. Para **compilar**, instala Git, curl, CMake 3.20 o posterior, Ninja, 7-Zip y Python 3.11 o posterior. Emscripten está fijado a **6.0.13**, su port SDL3 a **3.4.2** y el traductor Python a **Capstone 5.0.7**. Se necesita Internet en la primera build para descargar el port SDL3 y los runtimes públicos verificados. Reserva al menos 12 GiB libres para herramientas, compilación y paquete; con todas las colecciones opcionales conviene disponer de 20 GiB.

Comprueba que `git --version` y `git rev-parse HEAD` funcionan dentro del clon.
El lanzador de Apple puede estar bloqueado por una licencia de Xcode pendiente:
completa ese requisito o selecciona en `PATH` un Git funcional ya instalado.
La build no instala Git ni acepta licencias automáticamente.

Clona la rama y crea los directorios de entradas y herramientas.

```sh
git clone --branch port-web --single-branch https://github.com/upupua-epops/nfs3-web.git
cd nfs3-web
mkdir -p inputs .build-tools
```

### macOS Tahoe ARM64

Si faltan las herramientas de línea de comandos de Xcode, ejecuta `xcode-select --install`. Instala las dependencias con Homebrew. [Homebrew](https://brew.sh/)

```sh
brew install git curl cmake ninja sevenzip python@3.13
git clone https://github.com/emscripten-core/emsdk.git .build-tools/emsdk
EMSDK_OS=macos EMSDK_PYTHON="$(brew --prefix python@3.13)/bin/python3.13" \
  .build-tools/emsdk/emsdk install 6.0.13
.build-tools/emsdk/emsdk activate 6.0.13
.build-tools/emsdk/python/3.13.3_64bit/bin/python3 -m venv .build-tools/python
```

Homebrew Python inicia la instalación del SDK. El entorno de traducción usa el Python 3.13.3 que instala el SDK. El binario fijado de LiveKit requiere macOS 26.0 o posterior en ARM64. La validación inicial se hizo en macOS 26.2; la reproducción de r9 se comprueba de nuevo en macOS 26.7.3 ARM64.

### Linux x86-64

En Debian con glibc, instala las herramientas de compilación en el sistema.

```sh
sudo apt-get update
sudo apt-get install git curl ca-certificates cmake ninja-build 7zip python3 python3-venv
git clone https://github.com/emscripten-core/emsdk.git .build-tools/emsdk
.build-tools/emsdk/emsdk install 6.0.13
.build-tools/emsdk/emsdk activate 6.0.13
python3 -m venv .build-tools/python
```

La validación de Debian 13.8 x86-64 se hizo en una VM emulada con QEMU TCG sobre Apple Silicon. Consulta el informe de build para el alcance de las comprobaciones.

### Traductor en ambos sistemas

Instala Capstone en el entorno que acabas de crear. Este paso solo se hace una vez por clon.

```sh
.build-tools/python/bin/python -m pip install --no-cache-dir capstone==5.0.7
```

## Compilar

Con los dos archivos en `inputs/`, ejecuta la build desde la raíz.

```sh
./build.sh
```

El comando comprueba y extrae las entradas, genera las traducciones, compila la principal, el cliente de salas y el HOST, y prepara un paquete de servidor autocontenido en `build/disc-*/nfs3-<plataforma>/`. Imprime la ruta exacta al terminar. Cada ejecución usa directorios nuevos. `inputs/`, `.build-tools/`, `local/` y `build/` están excluidos de Git.

La build incorpora **Node 24.19.0**, **LiveKit Server 1.13.11** y el **SDK de navegador LiveKit 2.25.0** con hashes fijados. Los archivos de salida incorporan recursos de tu copia del juego. Mantenlos fuera de Git. [Node](https://nodejs.org/dist/v24.19.0/) · [LiveKit Server](https://github.com/livekit/livekit/releases/tag/v1.13.11) · [SDK de navegador](https://www.npmjs.com/package/livekit-client/v/2.25.0)

### Contenido local opcional

`inputs/addons/` contiene un subdirectorio por paquete y puede faltar o
estar vacía. Las colecciones se aportan por separado: `Update_models` (38 reemplazos HD),
`NFS_CARS_TO_ADD` (49 coches) y, opcionalmente, `NFS_TRACKS_UPDATE` (seis
reemplazos visuales de circuito). Se usan las carpetas originales descargadas,
no `assets/`, VIV ya fusionados ni traducciones de otra build. Sustituye las
rutas de ejemplo por las de tus colecciones. Desde la raíz ejecuta:

```sh
python3 -B scripts/prepare-vehicle-addons.py "/ruta/a/Update_models"
python3 -B scripts/prepare-track-addons.py "/ruta/a/NFS_TRACKS_UPDATE"
python3 -B scripts/prepare-new-car-addons.py "/ruta/a/NFS_CARS_TO_ADD"
./build.sh --preview
```

`./build.sh` incluye el mismo contenido, usando los puertos operativos en lugar
de los de preview. Ninguna colección es necesaria para compilar: con
`inputs/addons/` ausente o vacío se conservan los coches stock.

Cada preparador es opcional. Si una colección ya está preparada en
`inputs/addons/`, reutiliza sus carpetas y ejecuta los demás preparadores que
necesites.

El preparador de vehículos requiere un destino vacío. Copia únicamente los archivos de
juego elegidos, imprime el origen de cada ID y explica los archivos de juego
que quedaron fuera. La compilación acepta igualmente paquetes individuales
preparados a mano. En cada carpeta, guarda un `CAR.VIV` y un `addon.json` en
UTF-8 como este ejemplo sin assets:

```json
{"schema": 1, "type": "replace-car", "target": "cout"}
```

| Tipo | Identificador | Estado |
| --- | --- | --- |
| `replace-car` | `target`, ID original, como `cout`, `traffic/0000` o `traffic/pursuit/0000` | Admitido |
| `replace-track` | `target`, carpeta original del juego como `trk000` | Admitido para texturas y cielo |
| `new-car` | `id` y `serial` propios, con premios automáticos | Admitido |
| `new-track` | `id` propio del catálogo de circuitos | Pendiente |

En un reemplazo, `CAR.VIV` debe ser BIGF e incluir geometría FCE3, `carp.txt` y `car00.tga`
BGRA sin comprimir en 256×256 o 512×512. El importador conserva la identidad
y los requisitos de desbloqueo del original e incorpora los modelos,
colores, texturas, prestaciones, colisión y audio presentes en la variante.
Admite los bancos sueltos del [inventario](docs/vehicle-addons.md), así como
archivos QFS de interfaz concretos en `overlay/` para sus IDs originales.
Extended Lights y las fuentes de edición quedan fuera.

Para añadir un coche, crea por ejemplo `inputs/addons/x042/` con su
`CAR.VIV` y un `addon.json` como este. Mantén los identificadores y el serial
una vez que hayas distribuido el paquete.

```json
{"schema": 1, "type": "new-car", "id": "x042", "serial": 160}
```

Al ejecutar `./build.sh`, cada alta recibe un requisito reproducible a partir
de su ID, clase y rol nativos. Puedes instalar de cero a 80 altas en la base
actual. En el cliente principal, abre **Game Setup → Garage** para consultar los
requisitos, el progreso y los modelos. Sus grupos **Locked Cars** y **Unlocked Cars**
se ordenan por nombre, y **Results** muestra un aviso al conseguir coches.
**Player Car** muestra primero los
coches disponibles para la modalidad y el filtro activos. IPX conserva el orden del catálogo
y la disponibilidad por reglas de sala.
[Garaje y avisos](docs/addon-garage.md).
Consulta la [política de premios](docs/addon-rewards.md) y el
[formato de coches nuevos](docs/new-car-addons.md).

En la versión web, **Options → Controls → Web Controls** describe los
atajos del navegador y **Xbox Controller** muestra las
asignaciones del mando y permite cambiar botones, sensibilidad y zona
muerta. En las salas IPX con **Voice Chat** habilitado, LiveKit se conecta
automáticamente con el micrófono silenciado.
[Web Controls](docs/web-controls.md) · [Controles Xbox](docs/xbox-controller.md) ·
[Voz IPX](docs/dedicated-ipx-livekit.md) · [Alcance de la integración](docs/full-preview-integration.md).

Para un circuito preparado a mano, crea por ejemplo
`inputs/addons/hometown-hd/addon.json` con
`{"schema":1,"type":"replace-track","target":"trk000"}`. En esa misma
carpeta guarda `tr000.qfs`, `tr001.qfs` y `sky.fsh` según lo que aporte la
variante. El ID es la subcarpeta original de `gamedata/tracks/`, y los
dos dígitos finales forman los nombres de los QFS. Se conserva el orden
nativo de las imágenes y se aplican únicamente las que coinciden por nombre
con entradas de EA. El preparador de circuitos añade sus carpetas junto a
los coches que ya estén en `inputs/addons/`. Los archivos FRD, COL, CCM,
HRZ y demás datos de carrera se conservan de la instalación original.
[Inventario y créditos de los circuitos](docs/track-addons.md)

Cliente y HOST se empaquetan a partir del mismo árbol de recursos. Con
contenido opcional, ambos calculan la huella de las entradas montadas y
el servicio dedicado verifica la coincidencia antes de admitir IPX. Los
paquetes de otros tipos se omiten con un motivo y los reemplazos duplicados
detienen la build. Para retirar uno, saca su subdirectorio de
`inputs/addons/` y vuelve a compilar. Cada ejecución prepara sus recursos desde
la ISO y el Modern Patch. Git ignora `inputs/`, `local/` y `build/`.

Los modelos de la colección son de **rata_536**. [Inventario y variantes](docs/vehicle-addons.md) · [Countach 25th](https://www.nfsaddons.com/downloads/nfshp/cars/lamborghini/6706/lamborghini-updated-lamborghini-countach-25th.html) · [Proyecto HD](https://www.nfsaddons.com/projects/nfshp/245/rata-536-nfs3-hd-stage-2.html)

## Arrancar y apagar

El alcance de r9 y la deuda de temporización se describen en el
[registro de integración](docs/r9-integrated-release.md). La aceptación
manual de los premios de la preview figura en el
[registro de pruebas de recompensas](docs/addon-rewards.md).

Entra en el directorio del paquete que imprimió la build para ejecutar el servicio.

```sh
./service verify
./service start
./service status
# Para apagar el servidor local
./service stop
```

Abre [la principal](http://127.0.0.1:8001/nfs3hp.html) para entrar en **One Player**. Usa el enlace **Salas dedicadas** en la principal o abre [las salas](http://127.0.0.1:8074/nfs3hp.html) para crear o unirte a una partida IPX. El servidor necesita una shell POSIX y los puertos locales 8001, 8074 y 7920 TCP, más 7922 UDP. El paquete incluye los ejecutables de Node y LiveKit. Arranca sin Docker, sin herramientas de compilación y desde un directorio que puedes copiar fuera del checkout. La principal guarda en el navegador. El cliente de salas usa almacenamiento temporal.

Para validar junto a una instalación local ya activa, `./build.sh --preview` genera un paquete separado para 8016 y 8081, con LiveKit en 7934 TCP y 7936 UDP. Para ensayos de persistencia de la principal, abre esa preview con `?storageTestRoot=/nfs3-storage-test-disc` y usa un perfil de navegador de prueba.

Para probar una build normal junto al servidor operativo, también puedes generar
un segundo paquete preview de sus mismos artefactos, sin recompilar ni editar
`settings.json` o `release.json`. En macOS ARM64, copia el `<tag>` que imprimió
`./build.sh`:

```sh
TAG=disc-<fechaUTC>-<pid>
.build-tools/python/bin/python -B scripts/package-dedicated-voice.py macos-arm64 \
  "build/$TAG/nfs3-macos-arm64-preview" --build-tag "$TAG" \
  --resources "$PWD/local/$TAG/assets" --runtime "$PWD/local/$TAG/runtime" --preview
```

En Linux sustituye `macos-arm64` por `linux-x64` en el target y el destino.
La preview requiere libres 8016/8081 y 7934/7936; comprueba el estado de cualquier
servicio anterior antes de arrancar y no detengas el operativo para liberar esos
puertos. No reutilices el mismo `storageTestRoot` para dos clientes persistentes.

## Controles táctiles Race Instruments

En móvil o tablet, **Touch controls** permite usar la detección automática,
mostrar u ocultar los mandos. En carrera, desliza el pulgar por la guía ovalada
para girar y usa los pedales de la derecha. **R** recupera el coche cuando
el juego lo permite. **Horn** corresponde al corredor. **Police Lights**
inicia la persecución y **Spike Strip** despliega la banda con un interceptor.
El volumen del juego está arriba, junto a **R** y la cámara. En IPX, el
micrófono y la escucha de LiveKit tienen mandos independientes.

**Expand game** está en la barra debajo del juego. Para cerrar la vista
expandida, arrastra hacia abajo desde el borde superior. Consulta
[los controles y su validación](docs/race-instruments.md).

## Comprobaciones y aislamiento

`./service verify` coteja los hashes del paquete completo. Los manifiestos
`main/build-info.json` y `build/ipx17b-client-release/build-info.json` identifican
los dos clientes; `release.json` fija commit, recursos y runtime. FullHD es el
perfil por defecto. Con las colecciones completas, `assets/game/vehicle-addons.json`
debe contener 49 entradas `newCars` y 38 `vehicles`; el catálogo EA enumera 65
registros, incluido `knoc`, que sigue siendo interno. Los cinco pools son
0/8/16/24/40, con las modalidades originales de EA. En MAIN elige «One Player
traffic» antes de pulsar Start; después de iniciar queda fijado para esa sesión.
En una sala IPX, el creador edita Traffic antes de marcar Ready.

El SDK, la venv y las descargas de runtime viven en `.build-tools/`; los puertos
SDL y bibliotecas generadas, en `local/dedicated-ipx/`. No se requiere un SDK
hermano del repositorio, un directorio `stable-*` ni árboles de datos preparados.
`NFS_EMSDK` y `NFS_BUILD_PYTHON` sólo seleccionan instalaciones explícitas si se
quiere cambiar la ubicación documentada; la ruta por defecto es la del clon.
No importes `PYTHONPATH`, `EM_CACHE`, `NET_IPX_*` o `NFS_VOICE_BASE` de otro laboratorio
para la reproducción. Las rutas absolutas de procedencia que aparecen en los
manifiestos generados describen ese clon; no son insumos de ejecución del paquete.

Ejecuta las pruebas de importación sin assets con:

```sh
.build-tools/python/bin/python -B -m unittest discover -s tests -p 'test_*addons.py'
.build-tools/python/bin/python -B -m unittest discover -s tests -p 'test_build_entrypoint.py'
```

La regresión opcional de lotes retirados acepta una traducción recién generada,
sin un archivo histórico del equipo de desarrollo. Sustituye `<tag>` por el
identificador `disc-...` impreso por tu build:

```sh
NFS_TEST_GENERATION="$PWD/local/<tag>/headless-translation" \
  .build-tools/python/bin/python -B tests/test_retired_glyph_batches.py
```

Las suites históricas de auditoría pueden necesitar sus capturas originales;
no equivalen al procedimiento de build desde el disco. Consulta los entornos
y el alcance de las comprobaciones en el [informe de build desde el disco](docs/build-from-disc-validation.md).
La [reproducción de r9 desde GitHub](docs/clean-clone-reproducibility-r9.md) recoge
los clones limpios, el ensayo con addons y la conservación del entorno.

## Migración del creador de una sala IPX

NET-HOST-MIGRATION conserva el HOST dedicado de EA y transfiere los controles
del creador al primer jugador superviviente cuando el creador abandona el lobby.
Las plazas se compactan y quien se reincorpora ocupa el final. La salida debe
haber sido reconocida por EA; cerrar la pestaña o perder la conexión puede
necesitar su plazo nativo de detección (unos 16 segundos en los ensayos).
No se transfiere autoridad durante una carrera.

MAIN e IPX deben proceder del mismo paquete actualizado. Tras la promoción,
recarga las pestañas antiguas antes de crear una sala. Los enlaces operativos
siguen siendo [One Player](http://127.0.0.1:8001/nfs3hp.html) y
[salas IPX](http://127.0.0.1:8074/nfs3hp.html).
Consulta el [registro de integración y promoción](docs/net-host-migration-release.md)
y las [pruebas de migración](docs/lobby-host-migration-preview.md).
