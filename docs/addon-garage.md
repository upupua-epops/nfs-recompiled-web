# Garage y avisos de recompensas

Desde **Game Setup → Garage**, el menú permite consultar los
coches adicionales de la colección instalada. **Locked Cars** y **Unlocked
Cars** muestran todos sus coches por nombre, con el ID permanente para
resolver empates. La clase figura en la ficha de cada coche. **Back**
o **Escape** devuelve a Game Setup con la configuración de partida intacta.

El preparador deriva la entrada de Load en Game Setup, reutiliza recursos
MNU de Player Car y Car Compare, y emite el inventario
de lectura del Garaje. Los fondos, marcos, listas, sonido de navegación y
tipografía se cargan mediante las rutas originales. Las etiquetas y el panel
de requisitos están en inglés. El estado y el color distinguen los grupos.
La representación 3D del Garaje usa el visor de Player Car con un índice de
inspección independiente. Cambiar de sección conserva una sola entrada del
Garaje en el historial de menús.

Los requisitos se consultan en la política de recompensas ya compilada. El
progreso proviene del mismo historial que concede los premios. Los cambios
de elegibilidad del Garaje se aplican al actualizar ese historial. El selector
Player Car conserva su orden previo de disponibles y bloqueados. El archivo
auxiliar y los guardados de EA conservan sus formatos.

Un premio nuevo obtenido al resolver los resultados de One Player activa una
notificación en el menú nativo **Results**. Cada página presenta hasta dos
coches durante 4,4 segundos, con nombre y clase. El lote reproduce el sonido
nativo de confirmación. La vista 3D se consulta en Garage para que Results
pueda seguir mostrando y gestionando sus propios recursos. Salir de Results
descarta los avisos de esa pantalla. Las importaciones y reevaluaciones al
abrir el perfil conservan el estado de los premios sin emitir otro aviso.

La extensión se activa en la compilación persistente de One Player. Un cliente
IPX temporal conserva el menú Game Setup original.

## Preview local

Ejecuta `./build.sh --preview` con los originales y addons descritos en el
[README](../README.md). Desde el directorio del paquete ejecuta
`./service verify` y `./service start`. La preview abre One Player en 8016,
el cliente IPX en 8081 y su propia instancia de LiveKit en 7934 TCP y 7936 UDP.
El perfil para revisar el Garaje es `storageTestRoot=/nfs3-storage-test-addon-garage-review`.

- [One Player con perfil de revisión](http://127.0.0.1:8016/nfs3hp.html?storageTestRoot=%2Fnfs3-storage-test-addon-garage-review)
- [IPX](http://127.0.0.1:8081/nfs3hp.html)

## Pruebas sin carreras

```sh
.build-tools/python/bin/python -B -m unittest discover -s tests -p 'test_addon_rewards.py'
node tests/addon_rewards_persistence.cjs
. .build-tools/emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/dedicated-ipx/emscripten-cache"
export EM_PORTS="$PWD/local/dedicated-ipx/emscripten-ports"
fixture_dir=$(mktemp -d)
em++ -std=c++17 -Itests/fixtures/car_catalogue -Iinclude \
  -sENVIRONMENT=node -sFORCE_FILESYSTEM=1 tests/addon_garage.cpp \
  -o "$fixture_dir/addon-garage.js"
node "$fixture_dir/addon-garage.js"
```

El fixture WASM cubre inventarios de 0, 1, 10, 49 y 80 coches, una distribución
mixta y los seis extremos de clase y rol. Comprueba el cambio de grupo,
requisitos y progreso, además de la expiración, paginación y deduplicación de
los avisos. La prueba IDBFS comprueba los bytes del guardado nativo.

En navegador, los catálogos de 0 y 80 se prepararon desde los originales.
Los de 1 y 10 se montaron como subconjuntos de la colección de 49 en MEMFS.
El ensayo de 80 concentró todas las altas en Class C, incluyó nombres
repetidos y seleccionó la última fila. El ID del coche cargado en el visor
fue `z079` y el índice de Player Car se conservó.

El ensayo de Results usó una compilación con `NFS_GARAGE_RESULT_FIXTURE`
y una pantalla derivada del recurso original de Post Game. La prueba pasó
un avance de Knockout al evaluador de carrera, comprobó el aviso de `a003`
cuando `a026` ya estaba concedido y el aviso conjunto de ambos en un perfil
limpio. Verificó el acuse de IndexedDB, la salida con aviso visible, la
expiración y la reapertura sin duplicados. La preview de revisión se compila
sin el fixture y se valida solo por los menús. La concesión con una carrera
real consta en la [aceptación de Knockout](addon-rewards.md#aceptación-manual-en-safari).
