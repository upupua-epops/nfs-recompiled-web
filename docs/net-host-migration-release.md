# NET-HOST-MIGRATION: integración en port-web

Integración y promoción autorizadas el 30 de noviembre de 2026
(America/New_York). La implementación procede de la candidata final validada
descrita en [migración del creador](lobby-host-migration-preview.md). No se añade
otra corrección ni se repiten sus campañas de carreras durante la promoción.

## Alcance integrado

El HOST dedicado permanece como máquina EA 0. Tras una salida reconocida por
el roster nativo, los supervivientes conservan su orden, sus plazas se compactan
y la autoridad humana pasa a la plaza 0. Nodo IPX, máquina EA y plaza son
identificadores distintos. Se conservan los registros físicos y callbacks.
Cada cliente publica su propio perfil con el escritor EA; los perfiles en vuelo
que todavía apuntan a otra plaza se descartan en el dispatch del lobby.
El scope termina en Loading: no hay migración de una carrera en ejecución.

La misma promoción incluye los cambios ya consolidados en `0db56e4` y sus
antecesores `2f4f36f` y `0d2dda4`: preflight de Git, rutas portables de SDK/venv,
IPX temporal en la receta normal y preview, y separación del corte diagnóstico
de 22/85 segundos respecto del cierre nativo de salas gestionadas. El
[informe de reproducción desde GitHub](clean-clone-reproducibility-r9.md)
identifica los clones independientes, comandos y pruebas anteriores.

Se mantienen FullHD, 49 coches nuevos opcionales, 38 reemplazos HD, seis
reemplazos visuales de circuito, catálogo ampliado, addons, premios y
persistencia MAIN. Los cinco pools de tráfico siguen siendo 0/8/16/24/40.
El paquete conserva el digest de datos r9:
`4d64bad214ab74505ab130c1a5589d2088ddc755563361ea5cc12e056d01b161`.
INPUT-LAG-2, SIM-STUTTER-8, motor, física, IA, VM/FIFO, temporizadores y créditos
EA no reciben cambios en esta integración. LiveKit conserva su versión,
binarios y configuración de servicio; descargas y guardados reales se excluyen
de la limpieza y de las pruebas.

## Compilación y comprobación de la promoción

Se utiliza `./build.sh` desde el commit integrado, con las entradas y herramientas
documentadas en el [README](../README.md), para generar MAIN, CLIENT y HOST
nuevos, sin editar traducciones ni manifiestos generados. El paquete identifica
el commit exacto en `release.json`; los dos `build-info.json` fijan sus IDs y
hashes, y `./service verify` verifica el inventario completo. El test de
componente de migración y los tests de relay no ejecutan carreras.

La comprobación de carga inicial se limita al menú EA en Safari, HTTP,
COOP/COEP, WebGL2, dimensiones y ausencia de fallos de carga. MAIN utiliza
`storageTestRoot=/nfs3-storage-test-host-migration-release`; IPX usa MEMFS
temporal. No se mide rendimiento ni se revalida por herencia una campaña
completa de la build recién compilada. La cobertura funcional anterior se
identifica por separado en los informes de r9, reproducción y migración.

URLs operativas:

- One Player: <http://127.0.0.1:8001/nfs3hp.html>.
- Salas IPX: <http://127.0.0.1:8074/nfs3hp.html>.

Se deben recargar las pestañas de generaciones anteriores antes de crear salas.
El reinicio de los servicios de la promoción se realiza con las salas vacías;
si la carga o la verificación falla, se restaura el paquete anterior.

## Reversión, evidencias y limpieza

La versión operativa previa se conserva íntegra en
`local/r9-integration-20261129/release-r9-367b0e6c2342`, junto con su copia
independiente verificada `local/releases/r9-367b0e6-rollback`. No se modifica
ninguno de sus archivos de distribución. Sus logs previos se conservan.

`local/host-migration-promotion-20261130/` contiene el inventario previo,
la revisión de fuentes, los resultados de compilación, hashes, carga inicial,
promoción, preservación de cambios ajenos y el plan aplicado de limpieza.
Se conservan los snapshots, capturas y logs relevantes de
`local/lobby-host-migration-20261129/` y `local/lobby-disconnect-20261130/`.
Sólo se retiran outputs y paquetes de los laboratorios de migración que quedan
sustituidos por el paquete integrado, tras archivar fuentes, manifiestos y logs.
No se utiliza `git clean` ni se retiran previews ajenas, originales, herramientas
de build, sistema de bots, descargas o perfiles de navegador.

## Pendientes independientes

- Investigar la deuda preexistente del temporizador bajo carga, sin compensarla
  mediante cambios de reloj o créditos EA.
- Validar premios por una victoria real completada y su persistencia al reabrir.

Estos puntos siguen abiertos desde [r9](r9-integrated-release.md); esta promoción
no los declara resueltos.
