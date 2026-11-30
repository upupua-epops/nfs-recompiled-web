# Build desde el disco de NFS III

La reproducción posterior de r9 desde tres clones HTTPS, con contenido opcional y carreras Safari, está en [reproducibilidad de r9](clean-clone-reproducibility-r9.md). Los resultados siguientes conservan su alcance histórico; no se trasladan automáticamente a builds posteriores.

La base de los ensayos es `819e6262398c1840fc26c73785c12949aa409c1e` de `origin/port-web`. Los ensayos aplicaron sobre un clon inicialmente limpio los cambios que introducen `./build.sh`. Las únicas entradas privadas de la build son `inputs/NFS3.iso` y `inputs/nfs3_modern_patch_v1.6.1.7z`. Los SDK, Capstone y los runtimes proceden de sus distribuidores públicos.

## Entradas y resultado

- CD de Windows, reedición europea en inglés, español y sueco. ISO comprobada de 549.447.680 bytes y SHA-256 `7737a864a4f5859daac2dff03867644d3e33cd7236cc70c4b8f49e44e672e7e6`. La prueba de compatibilidad compara el manifiesto de los 965 recursos extraídos y las DLL originales. El hash de la imagen completa se registra como evidencia del ejemplar empleado.
- `.7z` oficial de Modern Patch 1.6.1, SHA-256 `c023058bde17d1430d874c29dae71b61cf998a66e8a1b6994dae401205b444b3`. La receta extrae el archivo y verifica el ejecutable y la DLL THRASH requeridos antes de traducirlos.
- El paquete preparado desde la ISO contiene 38 archivos de música `.MAP` y `.MUS` con los mismos hashes que la base publicada. El recurso `.data` de ambos clientes tiene el SHA-256 `ac3a017a0179a5a1dc3521b1e59dce885a2b82ba2d5ce5f2f54ebb6433c48e36`, igual al de la base publicada. La imagen comprobada solo contiene la pista de datos.

`./build.sh` genera las traducciones y compila los dos clientes WebAssembly y el HOST dedicado. El directorio de salida es un paquete ejecutable que incluye Node y LiveKit. Los archivos fuente y las bibliotecas que requiere el HOST se verifican con el inventario de `./service verify`. Para instalar y ejecutar, usa el [README principal](../README.md).

## Validación

| Entorno | Build | Ejecución |
| --- | --- | --- |
| macOS 26.2 ARM64 nativo, CMake 4.4.4, Ninja 1.13.2 y 7-Zip 26.05 | `./build.sh --preview` generó los tres WASM y verificó los 1.029 archivos del paquete. La ejecución final usó la receta completa y un directorio de salida nuevo. | El paquete final abrió One Player en Chrome for Testing 143.0.7499.4. El creador entró a `tlinux` como jugador 0 con un Join nativo y salió por el diálogo del juego. El HOST salió por sí solo con código 0 y cero conexiones. La misma comprobación de One Player también pasó en Safari con la primera build. |
| Debian 13.8 x86-64 con QEMU TCG sobre Apple Silicon, kernel 6.12.118, CMake 3.31.6, Ninja 1.12.1 y 7-Zip 25.01 | El clon se creó desde un bundle Git dentro de la VM. `./build.sh` compiló y verificó los 1.029 archivos de `build/disc-20261127230109-2113/nfs3-linux-x64/`. Se volvió a verificar y arrancar una copia fuera del clon. | One Player abrió y el creador entró a `tlinux` con un Join nativo, secuencia 1 y plaza 0. Al salir, el HOST terminó solo con código 0 y cero conexiones. Tras detener LiveKit, se mantuvieron los hashes HTTP y el relay siguió admitiendo conexiones. `./service stop` cerró los cuatro PID observados y liberó los puertos TCP y UDP. |

El instalador de Homebrew Python 3.13 no pudo cargar `pyexpat` en el Mac de prueba. La instalación oficial del SDK funcionó con `EMSDK_OS=macos` y el entorno del traductor usó el Python 3.13.3 instalado por el SDK. Los intentos iniciales de Debian no llegaron a GRUB al añadir el disco de trabajo. El ensayo final arrancó con prioridad explícita para el disco de sistema Debian.

El primer arranque de la preview reveló que 8081 debía figurar también en la selección del perfil del relay y del HOST. Los puertos 8078 y 8079 ya estaban ocupados por otras previews. La configuración nueva admite 8081 para la preview dedicada de loopback, con las mismas condiciones de perfil y capacidad. El arnés de Safari perdió el foco al pasar al menú de salas. Se completó ese recorrido en Chrome for Testing, instalado en el directorio de validación. [Playwright](https://playwright.dev/docs/browsers)

Debian usó 8001 y 8074 dentro de la VM. La copia de fuentes para esa prueba se preparó antes de añadir 8081 a las listas de la preview. La receta de compilación y el flujo de arranque por defecto se conservaron. El navegador Chrome for Testing 143.0.7499.4 corrió en el Mac y cargó los artefactos servidos por Debian a través del puente de loopback. Se adaptaron las direcciones HTTP y WebSocket de la prueba. El HTML, JS, WASM y el tráfico IPX del paquete se entregaron sin cambios. El rótulo `Safari` del arnés de arranque y el nombre `safari-run.log` son históricos. El resultado del navegador identifica Chrome.

La evidencia está bajo `local/clean-disc-validation/`. `macos-sdk-install.log`, `macos-build-final.log` y `linux-r3/linux-serial.log` contienen la instalación y la build. `macos-smoke-r3/browser/safari/solo-one-player.png` conserva la primera captura de One Player. `macos-final-smoke/browser/result.json` contiene el Join del paquete final, junto a las capturas. `macos-final-smoke/host-exit.json`, `status.json` y `stop.json` registran el cierre y el apagado. La comprobación previa `macos-host-check/lobby.json` también registró el cierre de un HOST cuyo creador salió antes de unirse. En Debian, `linux-r3/browser/result.json` y las capturas se corresponden con `NFS_LINUX_LOBBY` y `NFS_LINUX_SHUTDOWN` en la consola serie.

Pasaron `git diff --check`, los 11 tests de paquete, directorio, creación y control de salas, y el test de generación de la liberación del lobby. La prueba sin entradas indicó dónde colocar `inputs/NFS3.iso`. Una ISO incompatible y un archivo Modern Patch con hash incorrecto se rechazaron antes de la extracción. Git ignora las dos entradas y los directorios de herramientas y salida.

Los hashes HTTP y los PID de 8001 y 8074 coincidieron antes y después de las comprobaciones de macOS. Los navegadores usaron un perfil de prueba para One Player, MEMFS para las salas y `NoMovies=1` solo en el sistema de archivos temporal. Chrome usó WebGL2 con SwiftShader. No se inició ninguna carrera. La validación conservó HEAD y el índice en su estado inicial.
