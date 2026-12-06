# Despliegue con Docker

[English](docker-deployment.md) · **Español**

## Genera y exporta en el equipo de origen

Usa Docker Engine con los complementos Buildx y Compose. Apple Silicon necesita un compilador Linux con emulación amd64 habilitada. Ubuntu sobre Intel o AMD compila y ejecuta de forma nativa. El compilador del contenedor instala Emscripten y las demás herramientas de build. [Build multiplataforma de Docker](https://docs.docker.com/build/building/multi-platform/)

Coloca la pista de datos del disco de PC en `inputs/NFS3.iso` y el archivo oficial de Modern Patch en `inputs/nfs3_modern_patch_v1.6.1.7z`. La build del contenedor carga las carpetas preparadas en `inputs/addons/`. También importa las colecciones opcionales extraídas en `inputs/Update_models/`, `inputs/NFS_CARS_TO_ADD/` e `inputs/NFS_TRACKS_UPDATE/`. Proporciona cada addon a través de una sola fuente.

```sh
./build.sh --docker
./scripts/export-docker.sh nfs-recompiled:local build/nfs3-portable
```

Para compilar y exportar una imagen de diagnóstico independiente, usa:

```sh
NFS_DOCKER_IMAGE=nfs-recompiled:diagnostics ./build.sh --docker --diagnostics
./scripts/export-docker.sh nfs-recompiled:diagnostics build/nfs3-portable-diagnostics
```

`--preview` selecciona los puertos de preview con cualquiera de los dos perfiles. `./build.sh` genera el paquete tradicional. Usa un entorno de compilación Docker local de confianza. Conserva la imagen y el archivo exportado en almacenamiento privado porque contienen datos del juego y addons.

## Copia, importa y arranca en Ubuntu

Copia la carpeta completa `build/nfs3-portable` a tu equipo, por ejemplo mediante `scp -r`. Instala Docker Engine con Compose, Python 3 y OpenSSL. Ejecuta los comandos desde la carpeta copiada y sustituye la dirección IPv4 por la asignada a la interfaz del host Ubuntu.

```sh
sha256sum -c SHA256SUMS
gzip -dc nfs-recompiled-linux-amd64.tar.gz | docker image load
./docker/configure.sh 192.168.1.42
docker compose up -d
docker compose ps
```

Coloca tus MP3 en `music/menu/` y `music/race/`, junto a `compose.yaml`. Docker monta la carpeta en solo lectura. Reabre el juego tras editar los archivos. [Música personalizada](custom-music.md)

`configure.sh` usa Python 3 y OpenSSL para crear una autoridad local y un certificado de servidor. Antes de entrar al juego, confía en `deployment/ca.pem` desde los dispositivos cliente. La clave temporal de firma se descarta. La clave del servidor queda en `deployment/` con permisos restringidos. Si ya tienes un certificado, indica en `deployment/lan.json` las rutas de contenedor de `certificate` y `key` dentro de `/etc/nfs3` y configura `hostname` con el nombre del certificado. El generador admite ese nombre como segundo argumento. El repositorio incluye `docker/lan.example.json` con valores de ejemplo y rutas de certificados.

Con el puerto HTTPS predeterminado, abre **One Player** en `https://192.168.1.42:8083/play/` o **IPX** en `https://192.168.1.42:8083/nfs3hp.html`. IPX y la señalización de LiveKit usan WSS en ese mismo origen. Los guardados de One Player se almacenan en el navegador bajo ese origen. Las salas IPX usan almacenamiento temporal.

## Puertos, operación y voz

Compose ejecuta un solo contenedor en la red del host Linux. Abre a tus clientes el puerto HTTPS en TCP, el puerto de medios de LiveKit en UDP y TCP, el puerto TURN en UDP y el intervalo de reservas TURN en UDP. Los valores predeterminados son **8083/TCP**, **7922/UDP y TCP**, **7948/UDP** y **7952–7967/UDP**. El HTTP interno de One Player, el HTTP del relay y la gestión de LiveKit escuchan en loopback. El host Linux debe tener asignada la IPv4 anunciada y los clientes deben poder alcanzarla. Esta configuración cubre LAN o IPv4 directamente enrutable. Si usas DNS, el nombre debe resolver a una dirección alcanzable desde los clientes. [Red del host en Docker](https://docs.docker.com/engine/network/drivers/host/)

Edita `deployment/production-ports.json` y ejecuta `docker compose restart` para cambiar los puertos manteniendo la misma imagen. Los puertos efectivos se validan al arrancar. Cambiar el origen HTTPS cambia el origen de almacenamiento del navegador. Reserva puertos libres en el host si ejecutas dos instalaciones.

La política de Compose reinicia el contenedor si cae el relay. El supervisor en primer plano reintenta LiveKit de forma independiente. El healthcheck comprueba las rutas HTTPS del juego y el estado de LiveKit. Usa `docker compose logs` para consultar los mensajes del supervisor y `docker compose exec nfs3 ./service status` para ver la sesión activa. `docker compose stop` concede tiempo al supervisor para cerrar el relay, el HOST dedicado y la voz.

## Política de logs

La imagen de producción desactiva la captura diagnóstica en One Player, CLIENT y HOST. Una sesión sana queda sin archivos de diagnóstico. Docker conserva los mensajes operativos con el controlador `local` y hasta tres archivos de 8 MiB.

El supervisor conserva hasta 64 KiB por sesión. En producción el relay y LiveKit usan un escritor de 64 KiB por proceso, y LiveKit registra a nivel de error. Cada reintento de LiveKit abre otro escritor sobre el mismo archivo y puede añadir otros 64 KiB. Los archivos de sesión comparten el `tmpfs` de 512 MiB montado en `/opt/nfs3/run`. Las builds diagnósticas activan la captura del navegador y usan hasta 16 MiB por escritor de relay, LiveKit o HOST dedicado.
