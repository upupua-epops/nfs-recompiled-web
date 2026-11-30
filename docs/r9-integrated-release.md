# r9: catálogo, addons y tráfico

Integración en `port-web`, autorizada el 29 de noviembre de 2026. Las rutas
operativas son [One Player](http://127.0.0.1:8001/nfs3hp.html) e
[IPX dedicado](http://127.0.0.1:8074/nfs3hp.html). El `release.json` del paquete
operativo fija el commit y los hashes; cada `build-info.json` identifica su
MAIN o CLIENT. Los recursos de juego y las salidas de compilación quedan
fuera de Git.

## Contenido integrado

- Importación opcional de 49 coches `a001`–`a049`, con GUID, serial y premio
  estables; 38 reemplazos HD de IDs existentes. Las seis sustituciones de
  texturas de circuitos ya presentes en r9 se conservan, con geometría y datos
  de simulación EA originales. Véanse [coches nuevos](new-car-addons.md),
  [vehículos HD](vehicle-addons.md) y [circuitos HD](track-addons.md).
- Capacidad de catálogo de 96 entradas. El conjunto instalado enumera 65
  registros EA; `knoc`, posición 65, sigue siendo un registro interno.
  Cachés, categorías, etiquetas, audio y serialización distinguen coches de
  catálogo y tráfico por su rol. El índice negativo sigue el epílogo nativo
  de descriptor inválido sin acceder a `cache[-1]`.
- Premios de addons separados en `fedata/save/addon-unlocks.txt`, con
  validación estricta, escritor del adaptador y la cola IDBFS existente.
  El formato SPC de EA no cambia. En One Player se respetan desbloqueos;
  en IPX siguen vigentes clase, rol, pertenencia y Ready originales.
- Pools Off/Original/Medium/High/Rush Hour: 0/8/16/24/40. One Player puede
  elegirlos antes de Start game; Game setting conserva la preferencia EA.
  Single Race, Tournament, Knockout y Hot Pursuit reutilizan los constructores
  y despacho nativos. Multiplayer admite los cinco pools en las modalidades
  que ofrece su frontend; esto no añade Tournament/Knockout al menú IPX.
- Texturas de 512×512 y reservas necesarias para los recursos HD, sin
  reducir resolución, geometría o calidad para ocultar costes.
- HOST y CLIENT verifican la misma huella de recursos antes de admitir IPX.
  No se mezclan clientes stock y addons en una misma sala.

La integración conserva INPUT-LAG-2 y SIM-STUTTER-8. No modifica producción o
consumo de créditos, temporizadores, física, IA ni admisión VM/FIFO. El trabajo
pendiente ajeno de interfaz táctil/voz no forma parte de esta integración.

## Evidencia y límites

La campaña anterior de r9 completa One Player en los cuatro modos y Hot
Pursuit Original con cuatro Safari, incluyendo Restart y salida. Sus resultados
pertenecen a aquellas candidatas, no certifican automáticamente la nueva build.
La promoción exige compilar la integración, verificar manifiestos/hashes y
comprobar la carga inicial del paquete resultante en almacenamiento de prueba.

El último A/B usa dos Safari reales, sin bots, HOST dedicado sin piloto,
Hot Pursuit/Hometown, `a047` (posición64) y `a028` (54), FullHD/High/Full/Fog
Original. Dos ventanas de20s por condición, orden A/B/C/C/B/A:

| Condición | Simulación HOST | Swap p99 CLIENT1/2, bin ms | CPU total media |
| --- | ---: | ---: | ---: |
| r8 Off | 0,999795× | 21/22 | 49,63% |
| r9 Off | 0,999928× | 22/21 | 52,96% |
| r9 Original | 1,000025× | 22/22 | 53,50% |

Las tres mantienen unos32 créditos/s. Off no reinicia el temporizador local
en ninguna build. Original presenta4–5 reinicios por CLIENT y ventana y deuda
máxima de1010ms, sin reducir aquí el mundo de1×. La CPU Off cambia−1,00/+7,66
puntos entre parejas: no demuestra una regresión causal ni igualdad exacta de
consumo. Las48 liberaciones de tecla alcanzan neutral local/remoto; máximo
observado140,92ms. Los percentiles de entrada tienen muestras pequeñas.
La deuda absoluta del HOST es N/D porque no exporta SDL_GetTicks; su contador
de reinicios y cadencia sí se observaron. La incidencia anterior con cuatro
Safari no queda cerrada por esta prueba con dos. Evidencia local:
`local/traffic-ab-two-safari-r8-r9-20261129/REPORT.txt` y sus datos brutos.

## Tareas pendientes

1. **Déficit del temporizador EA bajo carga.** El síntoma ya aparece en r8
   en la campaña anterior2+2; no es exclusivo de r9. Investigar vencimiento
   `48ed30`, reinicio nativo `48ed8e..48eda2` y admisión frente al propietario
   `4f7fa0`, distinguiendo espera y ejecución. No sumar spans inclusivos ni
   inferir saturación global desde FPS. Separar el caso N4 de crédito reducido
   del déficit local con mundo1×. No compensarlo cambiando relojes o créditos.
2. **Premios por victoria real.** El adaptador tiene pruebas con resultados
   sintéticos y persistencia aislada de marcas EA mediante sus atajos nativos.
   Falta terminar una carrera normalmente, ganar con el piloto local y
   comprobar el premio correcto tras cerrar/reabrir y retirar/reinstalar el
   addon. Ni el test sintético ni los atajos acreditan esa aceptación.

## Conservación y reversión

One Player mantiene `/nfs3-glide3-user`; IPX mantiene MEMFS temporal. Las
pruebas usan exclusivamente `/nfs3-storage-test-*`: cambiar de URL no aísla
IndexedDB. No importar ni fabricar perfiles de usuario para la promoción.
LiveKit conserva versiones, código, configuración de puertos y su contrato
de voz; no se incorporan cambios experimentales de voz.

La copia independiente de reversión se conserva en
`local/r9-integration-20261129/rollback-819e626-operational`, con los archivos
de `release.json` cotejados por SHA256. El paquete operativo anterior también
se conserva íntegro. Para revertir, detener de forma controlada el servicio
de la nueva versión y arrancar el paquete anterior con sus ajustes originales;
no copiar archivos de build sobre él ni borrar perfiles del navegador. Las
previews protegidas, descargas y archivos ajenos permanecen fuera del relevo.
