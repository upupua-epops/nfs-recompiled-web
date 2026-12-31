# NFS III: Hot Pursuit · NFS Recompiled Web

[English](README.md) · **Español**

Juega en el navegador a **Need for Speed III: Hot Pursuit** para PC (1998). Este port no oficial recompila a WebAssembly la lógica x86 del juego original y renderiza Glide3 mediante WebGL 2. Compílalo localmente con tu propio disco de PC y una descarga independiente de Modern Patch 1.6.1.

![Carrera individual en Hometown, renderizada en Full HD](docs/screenshots/fullhd-race.jpg)

## Qué puedes jugar

- **Conversion.** Elige este modo en **Game Setup → Custom Event** o en el lobby IPX. La primera multa válida convierte a un corredor en interceptor. La carrera termina cuando los corredores restantes escapan o son convertidos. Antes de cargar se sortean interceptores compatibles de la clase de cada corredor. El HOST IPX comparte el reparto con todos los clientes y **Restart** lo conserva. [Reglas y configuración de Conversion](docs/conversion.md)

- **Renderizado nativo hasta 4K UHD.** Full HD (1920 × 1080) es el valor inicial. **Options → Graphics → Screen Size** ofrece 640 × 480, 800 × 600, 856 × 480, 1280 × 720, 1920 × 1080, 2560 × 1440 (QHD) y 3840 × 2160 (4K UHD), según los límites WebGL 2 del navegador y la asignación de los framebuffers. La vista se adapta a la pantalla de forma independiente.
- **Teclado, táctil y Xbox.** Usa las teclas nativas, los controles táctiles **Race Instruments** o un **mando Xbox** configurable con dirección y gatillos analógicos. El minimapa y la tabla de rivales suben mientras Race Instruments está visible y vuelven a su posición habitual cuando se oculta. Consulta las asignaciones, la sensibilidad y las zonas muertas en **Options → Controls**. [Controles web](docs/web-controls.md) · [Controles táctiles](docs/race-instruments.md) · [Mando Xbox](docs/xbox-controller.md)
- **Lanzador para jugadores.** Ajusta el volumen del juego y de la voz debajo del juego, con controles independientes para el micrófono y la escucha. La pantalla completa se adapta a la pantalla. Race Instruments aparece automáticamente en pantallas táctiles y tras el primer toque en equipos híbridos. En pantallas táctiles, desliza hacia abajo desde el borde superior para salir de la vista expandida. [Lanzador y diagnósticos](docs/production-build.md#controles-del-lanzador)
- **Música personalizada.** Coloca MP3 en `music/menu/` y `music/race/`. En **Options → Audio** puedes elegir música de EA, una pista concreta o una colección aleatoria. Reabre el juego después de editar la colección. El navegador descarga progresivamente la pista elegida y conserva la caché de recursos del juego. [Música personalizada](docs/custom-music.md)
- **Configura tu catálogo.** Importa de 0 a 80 coches adicionales y reemplazos HD opcionales. En One Player, los coches adicionales empiezan bloqueados. La build genera desafíos según su categoría y su rol civil o policial, y usa los resultados nativos y el historial de carreras. El requisito publicado de cada coche se conserva por ID al añadir, quitar, reordenar o reinstalar paquetes. Todos los premios se pueden conseguir con coches originales. Los retos nuevos de clase A ofrecen suficientes circuitos distintos del juego base para completar ambos objetivos. En **Game Setup → Garage** se consultan los requisitos, el número de circuitos distintos, las variantes admitidas y el progreso, con los coches bloqueados y desbloqueados ordenados alfabéticamente. **Results** avisa de los nuevos desbloqueos. IPX aplica las reglas de la sala sin exigir desbloqueos de One Player. [Recompensas](docs/addon-rewards.md) · [Catálogo de 51 coches](docs/addon-rewards-catalogue.md) · [Garage](docs/addon-garage.md)
- **Circuitos y eventos personalizados.** Conserva los nueve circuitos originales de EA y añade hasta 55 paquetes privados compatibles. **Game Setup → Custom Event** ofrece Single Race, Hot Pursuit, Tournament, Knockout y Conversion. Los eventos locales admiten hasta 16 corredores; Tournament permite 2–15 rondas y Knockout calcula 2–16 corredores a partir de 1–15 rondas. Los eventos y premios originales de One Player conservan sus calendarios de EA. IPX comprueba que todos tienen la misma revisión del circuito. [Importación y configuración](docs/custom-tracks.md) · [Validación y límites](docs/track-catalogue-64-audit.md)
- **Clasificación de carrera IPX.** La tabla muestra hasta ocho filas. Con nueve o más participantes se conserva el líder y las otras siete filas siguen la posición del jugador local. EA mantiene la clasificación completa de las 16 plazas. [Estabilidad y validación de IPX](docs/ipx-stability-8306.md)
- **Cinco niveles de tráfico.** Custom Event y el lobby IPX ofrecen Off, Original, Medium, High y Rush Hour: 0, 8, 16, 24 y 40 vehículos de tráfico. Custom Event ejecuta sin tráfico las rondas cuyos circuitos carecen de rutas válidas y recupera el nivel elegido en las rondas compatibles. El One Player original conserva el ajuste de EA. [Detalles de Custom Event](docs/custom-event-advanced.md) · [Tráfico y modalidades](docs/r9-integrated-release.md)
- **Salas IPX dedicadas con voz LiveKit.** Cuando el creador abandona el lobby y el juego reconoce su salida, el primer jugador que permanece recibe sus controles de sala. El servidor dedicado sigue activo. El traspaso se realiza en el lobby. Si **Voice Chat** está habilitado, los jugadores se conectan automáticamente con el micrófono silenciado. El micrófono y la escucha tienen controles independientes. [Migración de sala](docs/net-host-migration-release.md) · [Chat de voz](docs/dedicated-ipx-livekit.md)
- **Ping del lobby y Global Chat.** El lobby IPX muestra el tiempo de ida y vuelta de cada jugador al relay del juego. **Global Chat** comunica a los jugadores de ambos modos y muestra cuántos están conectados. Puedes enviar mensajes como `Player1` desde que se inicia el juego. Al cambiar el nombre dentro del juego, el chat se actualiza en la misma sesión. Los mensajes recientes se conservan en la memoria del servidor.
- **Voice Chat Participants.** El panel aparece debajo del juego cuando la voz del lobby está conectada y hay al menos un participante remoto. Cada fila muestra su nombre en NFS, si está hablando, el volumen y el silencio individual. Estos ajustes solo afectan a tu escucha y se combinan con los controles globales de voz. El panel sigue disponible durante la carrera mientras dure la conexión y se oculta al salir. En pantalla completa usa la franja existente bajo el juego. Se probó con entrada táctil emulada y Gamepad API. Quedan pendientes las pruebas con mando Xbox físico y Safari móvil.
- **Guardados locales.** One Player conserva los guardados nativos compatibles, la configuración, el historial y los premios en el navegador. Para recuperar los datos, usa el mismo perfil de navegador, nombre de host y puerto. La misma página conserva tus preferencias al entrar en IPX. El HOST dedicado mantiene el estado temporal de cada sala. [Cobertura de guardados](docs/modern-glide3-save-coverage.md) · [Persistencia de premios](docs/addon-rewards.md)

Una auditoría visual comprobó los siete tamaños en One Player e IPX con dos jugadores mediante 96 capturas de las dos builds. En una prueba breve en One Player, Chromium en Apple M2 Pro presentó unos 64 fotogramas por segundo en Full HD, QHD y UHD. El percentil 95 del intervalo entre fotogramas fue de 17,30, 17,48 y 18,22 ms, respectivamente. El rendimiento depende del dispositivo y de la escena.

| Race Instruments | Hot Pursuit |
| --- | --- |
| ![Controles táctiles Race Instruments desde la cabina](docs/screenshots/race-instruments.jpg) | ![Interceptor policial y banda de clavos en Hot Pursuit](docs/screenshots/hot-pursuit.jpg) |
| **Lobby multijugador** | **Garage** |
| ![Lobby IPX dedicado con dos jugadores y tráfico Original](docs/screenshots/ipx-lobby.jpg) | ![Garage con un coche adicional bloqueado y el progreso de los desafíos](docs/screenshots/garage.jpg) |

[Notas sobre las capturas](docs/screenshots/README.md)

### Capacidad multijugador

El perfil dedicado admite **16 plazas para jugadores humanos**, además del HOST dedicado. Hot Pursuit admite **hasta 20 vehículos policiales en una carrera**, entre interceptores humanos y policías de IA, con **hasta ocho asignados a un objetivo**. La combinación de roles determina cuántos vehículos de IA entran. Con 16 corredores humanos y sin interceptores humanos, el juego puede añadir 20 policías de IA y 40 coches de tráfico, para un total de **76 vehículos**.

La prueba de Hometown con 76 vehículos llegó a GO y ejercitó los controles y el tráfico con **dos clientes Safari y 14 clientes ligeros de prueba** en loopback. Las builds de producción y diagnóstico pasaron pruebas focalizadas con dos clientes Chromium. El resultado de 16 plazas corresponde a la configuración mixta. Una carrera con 16 navegadores completos y el juego por Internet quedan fuera de la cobertura verificada. [Capacidad y resultados](docs/net-ipx-pursuit-rush-hour.md)

## Descarga y caché del navegador

La build clasifica los coches nuevos en A, B o C comparando cinco medidas de prestaciones con doce coches originales de EA. Conserva `inputs/addon-identities.json` en privado para mantener las clases aprobadas, las identidades y las revisiones de los premios. Si un cambio de física sugiere otra clase, puedes aprobarlo explícitamente. [Clasificación y revisión](docs/car-performance-classification.md)

La build de producción precomprime los recursos iniciales con Brotli y Gzip. Los bloques identificados por contenido permiten reutilizar los datos que no cambian mediante la caché HTTP habitual. La primera visita tras actualizar desde una build anterior descarga los bloques nuevos. El navegador gestiona su retención. El progreso y las preferencias siguen usando el almacenamiento existente del mismo origen web.

En Chromium a 100 Mbit/s, la descarga en frío bajó de 474,52 a 467,80 MB. Una actualización posterior que desplazó los recursos necesitó 4,11 MB frente a 218,95 MB. Las cifras dependen del contenido, el navegador y la red. [Mediciones y limitaciones](docs/startup-transfer.md)

## Música personalizada

El paquete privado de Docker incluye las carpetas vacías `music/menu/` y `music/race/` junto a `compose.yaml`. En el paquete tradicional, puedes crearlas junto a `service`. Copia tus MP3 en esas carpetas, reemplaza una canción con el mismo nombre para conservar su selección o elimina el archivo para retirarla. Reabre el juego para actualizar la colección. El servidor y el contenedor recogen los cambios sin recompilar ni reiniciar. En **Options → Audio**, usa **Menu Tune** y **Racing Tune** por separado. Sirve únicamente música que tengas permiso para compartir. Las listas de música y los selectores del catálogo ampliado utilizan rangos de IDs de texto independientes, incluso con 80 addons. [Guía de música personalizada](docs/custom-music.md)

## Compilar y jugar

### 1. Comprueba los requisitos

- **Compilación y servidor:** macOS 26 o posterior en Apple Silicon, o Linux x86-64 con glibc. El binario fijado de LiveKit para Mac requiere macOS 26. El paquete Linux anterior se compiló y arrancó en una VM emulada con Debian 13. Los perfiles de producción y diagnóstico se verificaron en macOS ARM64.
- **Navegador:** WebGL 2, WebAssembly SIMD y memoria compartida. Se han probado Safari, Chromium y Firefox de escritorio. El modo táctil está destinado a móviles y tablets con esas capacidades. La cobertura varía según el dispositivo y el navegador.
- **Herramientas:** Git, curl, CMake 3.20+, Ninja, 7-Zip (`7zz` o `7z`), Python 3.11+, Emscripten **6.0.13** y Capstone **5.0.7**. Hace falta Internet para las descargas iniciales y al menos 12 GiB libres, o unos 20 GiB con las colecciones opcionales completas. La build descarga SDL3 **3.4.2**, Node **24.19.0**, LiveKit Server **1.13.11** y LiveKit Client **2.25.0**. [Validación de compilación](docs/build-from-disc-validation.md)

En macOS, instala las herramientas de línea de comandos de Xcode con `xcode-select --install` si faltan y comprueba que Git funciona. Instala las dependencias del sistema correspondientes a tu plataforma.

```sh
# macOS with Homebrew
brew install git curl cmake ninja sevenzip python@3.13

# Debian 13
sudo apt-get update
sudo apt-get install git curl ca-certificates cmake ninja-build 7zip python3 python3-venv
```

```sh
git clone --branch port-web --single-branch https://github.com/upupua-epops/nfs-recompiled-web.git
cd nfs-recompiled-web
mkdir -p inputs .build-tools
git clone https://github.com/emscripten-core/emsdk.git .build-tools/emsdk
```

En macOS:

```sh
EMSDK_OS=macos EMSDK_PYTHON="$(brew --prefix python@3.13)/bin/python3.13" \
  .build-tools/emsdk/emsdk install 6.0.13
.build-tools/emsdk/emsdk activate 6.0.13
.build-tools/emsdk/python/3.13.3_64bit/bin/python3 -m venv .build-tools/python
```

En Linux:

```sh
.build-tools/emsdk/emsdk install 6.0.13
.build-tools/emsdk/emsdk activate 6.0.13
python3 -m venv .build-tools/python
```

En ambas plataformas:

```sh
.build-tools/python/bin/python -m pip install --no-cache-dir capstone==5.0.7
```

### 2. Coloca los archivos del juego

| Ruta dentro del clon | Contenido |
| --- | --- |
| `inputs/NFS3.iso` | Pista de datos ISO 9660 de tu CD original para Windows, con sectores de 2048 bytes. Se verificó la reedición europea en inglés, español y sueco. El script comprueba los recursos y DLL de EA que extrae. Los discos de consola, las imágenes BIN/CUE y las copias preinstaladas quedan fuera de la receta de compilación. |
| `inputs/nfs3_modern_patch_v1.6.1.7z` | Archivo oficial de VEG del 28 de octubre de 2016. Renombra la descarga si es necesario. La build comprueba su SHA-256 y la extrae directamente. [Modern Patch 1.6.1](https://veg.by/en/projects/nfs3/) |

### 3. Añade contenido opcional

Puedes dejar `inputs/addons/` vacío. Para instalar paquetes individuales compatibles, coloca cada uno en su propio subdirectorio con un `addon.json` y sus archivos de juego. Los paquetes de coches usan `CAR.VIV`. Cada coche nuevo necesita un serial único y estable. La build resuelve las colisiones entre IDs solicitados y guarda los IDs efectivos en `inputs/addon-identities.json`. Guarda una copia privada junto a la colección para conservar recompensas y progreso. Puedes añadir un `loading.qfs` junto a `CAR.VIV`. Un reemplazo HD indica el ID al que sustituye.

También puedes dejar `inputs/tracks/` vacío. Para añadir un circuito, coloca `track.json` y sus recursos de mundo compatibles en un subdirectorio propio de `inputs/tracks/`. La compilación importa hasta 55 paquetes activos y conserva los nueve circuitos de EA. Guarda `inputs/track-identities.json` junto a tu colección privada para mantener los IDs entre compilaciones. Los reemplazos visuales de circuitos originales van en `inputs/addons/track-trkNNN/` y conservan el circuito original, sus récords y desbloqueos. [Paquetes y variantes de circuitos adicionales](docs/custom-tracks.md) · [Formato de reemplazos HD](docs/track-addons.md)

Abre **Custom Event...** desde **Game Setup** para jugar localmente a Single Race, Hot Pursuit, Tournament, Knockout o Conversion. Configura de 0 a 15 rivales de IA donde la modalidad lo permita; Knockout calcula un corredor más que rondas y bloquea Number. Elige el tráfico en **Opponent Car...**. Hot Pursuit local ha cargado 16 corredores, 20 policías de IA y 40 coches de tráfico (76 vehículos) en un circuito compatible; el rendimiento prolongado con ese máximo aún no está verificado. La cadencia gráfica se adapta a la carga en carreras locales e IPX. El cliente conserva la última imagen completa, usa niveles de detalle según el tamaño proyectado también en el retrovisor y prepara lotes de geometría en varios hilos cuando el dispositivo lo permite. [Implementación y validaciones de Custom Event](docs/custom-event-advanced.md) **One Player...** original permanece separado. En el lobby IPX, **Custom Event...** publica su propio plan mediante **Apply Event**; el HOST dedicado admite actualmente hasta siete pilotos en una serie personalizada y hasta 16 en una carrera individual. Los resultados personalizados se guardan aparte de la progresión y los récords de EA. Este paquete privado incluye 18 circuitos: nueve originales, seis con texturas HD, y nueve adicionales.

Estos importadores de colecciones son opcionales. Sustituye las rutas de ejemplo por las de tus descargas extraídas. Si usas el importador HD, ejecútalo primero porque requiere un destino vacío. Las colecciones revisadas completas incluyen 51 coches adicionales y 38 reemplazos HD. El importador de circuitos incorpora reemplazos visuales de texturas y cielo.

```sh
python3 -B scripts/prepare-vehicle-addons.py "/path/to/Update_models"
python3 -B scripts/prepare-new-car-addons.py "/path/to/NFS_CARS_TO_ADD"
python3 -B scripts/prepare-track-addons.py "/path/to/NFS_TRACKS_UPDATE"
```

[Formato de coches nuevos](docs/new-car-addons.md) · [Formato de reemplazos HD](docs/vehicle-addons.md) · [Reemplazos de circuitos](docs/track-addons.md) · [Autores y permisos](docs/addon-credits.md)

### 4. Configura los puertos y compila

Edita [production-ports.json](production-ports.json) antes de compilar si necesitas otros puertos. La build valida el archivo y guarda la configuración seleccionada en el paquete. La página del juego y el relay WebSocket de IPX comparten el puerto principal.

| Perfil | Juego e IPX TCP | Control de LiveKit TCP | Media de LiveKit UDP |
| --- | ---: | ---: | ---: |
| Predeterminado | 8001 | 7920 | 7922 |
| Preview | 8016 | 7934 | 7936 |

```sh
./build.sh                # Production, diagnostics disabled
./build.sh --diagnostics  # Development, with diagnostic logs and capture tools
```

Añade `--preview` a cualquiera de los comandos para usar puertos separados. Producción conserva registros acotados de errores críticos. La [guía de compilación](docs/production-build.md) explica cómo configurar HTTPS, TURN y un archivo alternativo de puertos.

### 5. Arranca los servicios y juega

Entra en el directorio del paquete que imprime la build, en `build/disc-*/nfs3-<plataforma>/`, y ejecuta:

```sh
./service verify
./service start
./service status
```

Abre [NFS Recompiled](http://127.0.0.1:8001/nfs3hp.html). En **Game Setup**, elige **One Player** o **Connect Players → Network (IPX)**. Puedes volver a **Game Setup** y cambiar de modo en la misma página. Si cambiaste los puertos, usa la URL que muestra `./service status`. Al terminar, ejecuta `./service stop` desde el mismo paquete. Node y LiveKit vienen incluidos. [Versión unificada y migración de guardados](docs/unified-browser.md)

En el ensayo A/B en macOS ARM64, el lobby visible pasó de **4,41 a 2,27 s** en la primera creación y de **4,20 a 2,23 s** en la mediana caliente. El pico de RAM de cada HOST dedicado bajó de **4,0 a 1,05 GiB**. Los procesos HOST se crean bajo demanda. [Método y resultados](docs/ipx-create-production.md)

El HOST actual lee por rangos los recursos inmutables y deja que el sistema operativo reutilice páginas de archivos. El RSS en carrera medido fue de **451–456 MiB en macOS ARM64** y **587 MiB en Linux AMD64 en una VM Ubuntu**. Son valores observados para un proceso HOST con el contenido probado. [Mediciones, validación y limitaciones](docs/host-memory-optimization.md)

El servicio escucha en loopback por defecto. Usa la configuración HTTPS documentada para voz en LAN. Algunos déficits del temporizador de simulación en carrera siguen en investigación. En pantallas táctiles, arrastra hacia abajo desde el borde superior para cerrar la vista expandida. La verificación de ese gesto en Safari móvil sobre hardware físico sigue pendiente. [LAN y voz](docs/dedicated-ipx-livekit.md) · [Simulación y temporización](docs/r9-integrated-release.md)

### LOD automáticos de vehículos

Blender es opcional. `--lod=auto` (predeterminado) genera o corrige los LOD necesarios si Blender está disponible. Si falta Blender y no hay una entrada válida en la caché, avisa y continúa. `--lod=on` detiene la compilación si no consigue un resultado válido cuando es necesario. `--lod=off` omite Blender por completo. Los tres modos conservan los LOD originales válidos y reutilizan las entradas verificadas de la caché privada.

```sh
./build.sh
./build.sh --lod=off
./build.sh --docker --lod=on
./build.sh --docker --lod=off
```

El constructor Docker AMD64 intenta instalar Blender para `auto` y `on`. La imagen final se ejecuta sin Blender. Para exigir niveles funcionales en una compilación de distribución, usa `./build.sh --docker --lod=on` con tus recursos y tu registro privado de identidades. Consulta [la generación y la caché de LOD](docs/reviewed-vehicle-lods.md).

## Genera una imagen Docker privada para Ubuntu

Con Docker Engine y Buildx disponibles, coloca los archivos originales y las colecciones opcionales en `inputs/` como se indica arriba. La build reúne One Player, IPX, el HOST dedicado, el relay y LiveKit en una imagen Linux amd64. Apple Silicon necesita un entorno de compilación Linux compatible con amd64. Producción desactiva la captura diagnóstica por defecto.

```sh
./build.sh --docker
./scripts/export-docker.sh nfs-recompiled:local build/nfs3-portable
scp -r build/nfs3-portable user@ubuntu-host:~/
```

Para compilar una imagen de diagnóstico con una etiqueta local independiente, ejecuta:

```sh
NFS_DOCKER_IMAGE=nfs-recompiled:diagnostics ./build.sh --docker --diagnostics
```

El enlace antiguo `/play/` lleva a la página unificada. [Actualiza una instalación existente](docs/docker-deployment.es.md#actualiza-una-instalación-existente)

En el host Ubuntu x86-64, instala Docker Engine con Compose, Python 3 y OpenSSL. Sustituye la IP de ejemplo por la IPv4 del host.

```sh
cd ~/nfs3-portable
sha256sum -c SHA256SUMS
gzip -dc nfs-recompiled-linux-amd64.tar.gz | docker image load
./docker/configure.sh 192.168.1.42
docker compose up -d
```

Confía en `deployment/ca.pem` desde tus dispositivos cliente. Con el puerto HTTPS predeterminado, abre `https://192.168.1.42:8083/nfs3hp.html` y elige el modo en **Game Setup**. Mantén la imagen y el archivo exportado en privado. La guía explica los puertos, los certificados, WebRTC, TURN y la operación de los servicios. [Guía de despliegue con Docker](docs/docker-deployment.es.md)

## Origen, créditos y permisos

- **Juego original:** *Need for Speed III: Hot Pursuit* es un juego de Electronic Arts. Este port es no oficial. Aporta tus propios archivos obtenidos legalmente y mantén en local los paquetes generados con datos del juego salvo que tengas derechos de redistribución.
- **Proyecto de origen:** el repositorio original `motor-dev/nfs-recompiled`, con commits atribuidos a **TryCatch2022**, aporta la traducción estática de x86 a C++, el runtime x86 virtual y la capa de compatibilidad Win32. **upupua-epops y los colaboradores de `port-web`** desarrollaron el target web para Modern Patch, el renderizador Glide3/WebGL 2, los controles web, IPX dedicado con voz, los addons, las recompensas y la persistencia local. [Proyecto original](https://github.com/motor-dev/nfs-recompiled) · [Fork web](https://github.com/upupua-epops/nfs-recompiled-web/tree/port-web)
- **Modern Patch:** obra de **VEG** y de los colaboradores que acredita el proyecto del parche. Descarga allí el archivo original. [Modern Patch](https://veg.by/en/projects/nfs3/)
- **Addons:** gracias a **NFSAddons** por alojar modelos HD y coches adicionales. La colección HD incluye el trabajo de **rata_536**. El Datsun 240Z es de **Justin Martin (IH8COPS)**, convertido junto con **Skoti**, con sonido de motor atribuido a **PedroBLR**. El Ferrari F40 es de **Thomas Egelkraut**. Cada descarga puede tener sus propias condiciones. Conserva sus avisos y comprueba los permisos antes de redistribuirla o modificarla. [NFSAddons](https://www.nfsaddons.com/) · [NFS3 HD](https://www.nfsaddons.com/projects/nfshp/245/rata-536-nfs3-hd-stage-2.html) · [Créditos y condiciones de addons](docs/addon-credits.md)
- **Licencias:** el proyecto original y el fork web carecen actualmente de un archivo de licencia general del repositorio. El aviso de SDL se conserva en el árbol de fuentes. El paquete incluye los avisos de Node.js (MIT y avisos de terceros) y de LiveKit Server y Client (Apache 2.0) en `licenses/`. Sus condiciones corresponden a cada componente. [Aviso de SDL](sdl3/include/SDL3/SDL_copying.h)
