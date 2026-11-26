# Hot Pursuit y Rush Hour en IPX dedicado

El perfil experimental de Hot Pursuit para Hometown se integra en el árbol de trabajo de `port-web`. El cliente y el HOST usan la misma arena de 76 vehículos y conservan las 16 plazas de mandos. El perfil requiere MEMFS y el relay de loopback en 8074. El valor predeterminado del servicio es **Off**. Solo una petición explícita de `NET_IPX_17D_TRAFFIC=rush-hour` activa el cupo de 40. La principal conserva su build Off.

## Ensayos de la referencia

Los ensayos en carrera usaron `pursuit-rush76-r1`, dos Safari y 14 clientes ligeros. Constituyen evidencia en loopback. No se probaron 16 clientes completos ni juego por Internet.

| Reparto | Resultado observado |
|---|---|
| 12 corredores humanos, 4 interceptores humanos, 2 policías de IA, 40 coches de tráfico | GO con 58 vehículos. Misma parrilla compacta de 12 corredores en las tres instancias. Ocho coches de tráfico en movimiento en las trazas de ambos Safari. El HOST consumió la secuencia aceleración, neutro, giro y neutro solo para el interceptor de la plaza 16 en los ticks 1455, 1501, 1571 y 1635. El interceptor volvió a Game Setup y liberó el audio. |
| 16 interceptores humanos, 8 perseguidos de IA, 40 coches de tráfico | GO con 64 vehículos, la misma parrilla tradicional y ocho perseguidos en los dos HUD. Tráfico en movimiento observado en las dos simulaciones y mandos exclusivos de la plaza 16. |
| 16 corredores humanos, 20 policías de IA, 40 coches de tráfico | GO con 76 vehículos. Parrilla, mandos, tráfico y ritmo comprobados. El ensayo posterior confirmó una persecución activa en las tres instancias. |

«Terminar para todos» cerró las carreras antes de su final natural. Los Safari volvieron a Game Setup y los HOST salieron por sí solos con código 0 y cero conexiones. El primer ensayo mixto había terminado antes de comprobar la circulación y los mandos por un fallo del verificador. Se conservó la primera traza. El arnés ahora usa `configFlags` y `worldFlags`, verifica el número de vehículos por rol y rechaza desacuerdos entre ambos campos. En las tres trazas archivadas, la fila 18 se identifica como tráfico por `0x4/0x12`. [Ensayo mixto](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/results.json) · [Tráfico, mandos y audio](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/motion-and-cleanup.log) · [Primera traza](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-race/first-failure.txt) · [Otros repartos](../local/net-ipx-pursuit-rush76/REPORT-PURSUIT-RUSH76-MIXED-INTERCEPTORS.md) · [Persecución](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-active-pursuit/report.md)

## Código incorporado

- La población y el registro de vehículos se validan antes de crear filas. La selección de formación usa el número de corredores. Las referencias de red de los interceptores se resuelven por el roster nativo. [Política](../experiments/netipx1/ipx_hot_pursuit_policy.h) · [Roster](../experiments/netipx1/ipx17a_race_roster.h) · [Parrilla](../experiments/netipx1/ipx18a_grid.h).
- El historial extendido en memoria conserva el formato original de las repeticiones. Sc32 y Sc64 dimensionan sus reservas y rechazan la primera alta fuera de capacidad antes de insertar. [Layout](../experiments/netipx1/ipx17d_traffic_layout.h) · [Historial](../experiments/netipx1/ipx17d_replay_history.h) · [Planificadores](../experiments/netipx1/server-1b/sc32_capacity.h).
- Los bancos, las locuciones y sus temporizadores por corredor se trasladan a reservas propias. El generador comprueba las instrucciones contra el PE antes de cambiar los operandos. [Audio](../experiments/netipx1/pursuit_audio.h) · [Temporizadores](../experiments/netipx1/pursuit_timing.h) · [Generador](../scripts/netipx_pursuit_audio_profile.py).
- Se excluyen las sondas temporales de ACK6, rutas de tráfico, bloques liberados y vigilancia de la entrada de audio. Las builds, recursos del juego, guardados y trazas siguen fuera de las fuentes.

## Compilar y abrir un lobby aislado

Define `NFS_EMSDK`, `NET_IPX_PROJECT_INPUTS`, `NET_IPX_CLIENT_REFERENCE` y `NET_IPX_NODE` con el SDK y los inputs locales verificados que usa la [receta de compilación](../tests/dedicated-ipx/build.sh). El directorio de input debe contener las traducciones de Modern, los recursos web y el núcleo HOST fijados. La referencia de cliente fija el paquete de datos.

```sh
export NET_IPX_PURSUIT_RUSH=1
bash tests/dedicated-ipx/build.sh host pursuit-rush-port-web-r2
bash tests/dedicated-ipx/build.sh client pursuit-rush-port-web-r2
env -u NET_IPX_17D_TRAFFIC bash tests/dedicated-ipx/serve.sh pursuit-rush-port-web-r2 off-smoke-r2 wide 8074
```

Abre `http://127.0.0.1:8074/nfs3hp.html` en Safari. El manifiesto servido debe publicar `trafficProfile=off` y `trafficPool=0`. En la comprobación de lobby, crea una sala por el diálogo nativo, comprueba la entrada del creador en la primera plaza y sal por Back. Para detener el entorno, usa Ctrl+C en su propia terminal. La build que sirve 8001 se conserva en `build/web-main-glide3-fullhd-ipx-dedicated-off-v1`. El lanzamiento experimental es independiente de esa ruta.

## Verificación del árbol integrado

HOST y cliente se compilaron desde `port-web` con el sufijo `pursuit-rush-port-web-r1`. Los dos módulos pasaron `WebAssembly.validate`. La comprobación del árbol integrado se limita al arranque y lobby. Las carreras corresponden a la candidata archivada. [Hashes](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/integrated-sha256.txt) · [Build HOST](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/build-host.log) · [Build cliente](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/build-client-resume.log)

Las pruebas del verificador de roles, de política y capacidad de Hot Pursuit y de aislamiento de salas pasaron. [Roles](../tests/dedicated-ipx/test_pursuit_roles.py) · [Política y capacidad](../tests/dedicated-ipx/test-hot-pursuit-policy.cpp) · [Salas](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/node-unit.log)

El cliente integrado `nfs3-glide3-fullhd-ipx-17b-pursuit-rush-port-web-r1-20261126T193240Z` arrancó en MEMFS, confirmó Off, creó la sala en el diálogo nativo y publicó al creador en la primera plaza. Se salió por Back sin Start. Tras el plazo de reconexión, el HOST cerró con cero conexiones y salió con código 0. Las primeras comprobaciones conservaron el error del arnés que buscó el diálogo HTML anterior y el nombre incompleto de una prueba de teclado. [Lobby verificado](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/evidence/lobby-off-confirmed/verified.json) · [Ciclo del relay](../local/net-ipx-pursuit-rush76/local/dedicated-ipx/evidence/pursuit-rush76-hometown-mixed-ea-roles/smoke-confirmed-relay.log)

## Promoción local de la revisión

La ruta principal sigue siendo `http://127.0.0.1:8001/nfs3hp.html`. El launcher persistente enlaza a `http://127.0.0.1:8074/nfs3hp.html`, donde el cliente y el HOST de salas salen de la misma revisión. El servicio de salas arranca en Off sin `NET_IPX_17D_TRAFFIC`. El acceso a las salas usa MEMFS y el launcher conserva `/nfs3-glide3-user`.

Para una promoción, compila el launcher con `NFS_GLIDE3_GAME_PREVIEW=ON`, `NFS_GLIDE3_IPX=ON`, `NFS_GLIDE3_PERSISTENT_STORAGE=ON`, `NFS_GLIDE3_DEDICATED_ENTRY=ON` y `NFS_WEB_FLAVOR=glide3-fullhd-ipx-main`. Compila su objetivo `nfs_core` con el perfil Release y úsalo como `NET_IPX_HOST_CORE` para la build HOST. El generador sigue verificando los inputs EA archivados. Genera el manifiesto de la principal con `scripts/stage-glide3-game-preview.py --main-manifest`, usando el directorio de la última build principal verificada como referencia de huellas.

La build anterior `build/web-main-glide3-fullhd-ipx-dedicated-off-v1` queda disponible para la reversión. Una vez detenidos solo los procesos identificados de la promoción, se puede volver a servir así.

```sh
python3 -B scripts/serve-web.py --directory build/web-modern-texture-clamp \
  --main-only --main-build build/web-main-glide3-fullhd-ipx-dedicated-off-v1
```

Si 8067 y 8068 están libres, `python3 -B local/dedicated-ipx/serve-services.py off` vuelve a levantar las dos salas anteriores con sus manifiestos históricos. Comprueba las rutas y las huellas del build-info servido. El cambio de build conserva el mismo origen de los guardados.
