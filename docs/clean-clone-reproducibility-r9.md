# Reproducción de r9 desde GitHub y conservación del entorno

Validación del 29 de noviembre de 2026 (America/New_York); los tags de build usan UTC y por eso comienzan por `20261130`. Se validó macOS 26.7.3 ARM64, Safari, CMake 4.4.4, Ninja 1.13.2 y 7-Zip 26.05. La prueba actual no repite Linux: su ensayo anterior se conserva en [build desde el disco](build-from-disc-validation.md).

## Procedimiento reproducido

Se hicieron tres clones HTTPS independientes de `origin/port-web`, sin alternates ni referencias al repositorio de desarrollo:

- Stock: commit `367b0e6c234288a186092d9495ba8d0f1f7a5787`, sin `inputs/addons`, con `./build.sh --preview`.
- Primer completo: commit `2f4f36ff1beb9e148aee1566e977c44ad7523385`, con `./build.sh` normal. Compiló y llegó a GO, pero el HOST alcanzó un corte diagnóstico a los 85 segundos. Esa prueba no acredita una carrera completa.
- Completo corregido: commit `0d2dda498bb284c07d781e1882cdb994b1cc66f1`, con `./build.sh` normal y un tercer SDK/venv/cachés nuevos. Se reimportaron las colecciones originales de 49 coches nuevos, 38 reemplazos HD y seis reemplazos visuales de circuito.

Cada clon descargó su propio Emscripten 6.0.13 y creó su propia venv con Capstone 5.0.7. SDL3 3.4.2, syslibs y runtimes se prepararon dentro de ese clon, con cachés de compilación inicialmente vacías. El segundo y el tercer pip usaron `--no-cache-dir`; el primero pudo usar la caché pública de pip. No se copiaron traducciones, assets fusionados, paquetes, SDK ni objetos del entorno de desarrollo. Sólo se copiaron la ISO y el archivo Modern Patch originales, y los importadores leyeron las tres colecciones descargadas. Se usaron las herramientas de sistema documentadas; un Git ya instalado y funcional sustituyó al lanzador Apple bloqueado por licencia pendiente.

Los comandos completos para instalar las herramientas, preparar `inputs/`, importar cada colección y compilar están en el [README](../README.md). Las entradas verificadas fueron:

| Entrada | SHA-256 |
| --- | --- |
| `inputs/NFS3.iso` | `7737a864a4f5859daac2dff03867644d3e33cd7236cc70c4b8f49e44e672e7e6` |
| `inputs/nfs3_modern_patch_v1.6.1.7z` | `c023058bde17d1430d874c29dae71b61cf998a66e8a1b6994dae401205b444b3` |

La build completa generó MAIN, CLIENT IPX y HOST dedicado y verificó los 1.105 archivos del paquete con `./service verify`. `sourceModified` fue `false`. Los 187 comandos CMake de MAIN apuntan exclusivamente al clon y a su SDK; no contienen la ruta del checkout de desarrollo. La reproducción es funcional: los identificadores y metadatos de build llevan fecha y no se exige igualdad binaria entre dos compilaciones.

A partir de los mismos outputs se ejecutó el comando documentado de `package-dedicated-voice.py --preview`. Se copió ese paquete fuera del clon, conservando sus enlaces internos pero sin enlaces con el original, y se verificó y ejecutó la copia en 8016/8081, con LiveKit de preview en 7934/7936. No se editó ningún manifiesto generado ni se promovió la copia al operativo.

## Identidad y cobertura

| Elemento | Resultado |
| --- | --- |
| Stock | 1.030 archivos verificados; menú EA, One Player, Corvette original, GO, conducción y Restart en Safari. |
| MAIN completo | `nfs3-glide3-fullhd-ipx-main-20261130T024124Z`; WASM `84e90f91d42866870b0888128c5e0c4f09fb84e654ed05f76216eda7ed697de1`. |
| CLIENT completo | `nfs3-glide3-fullhd-ipx-17b-disc-20261130023931-77976-20261130T024434Z`; WASM `f23c150ed302dd0f81a0740d8874c318a2b08ef9d747ff4f8930ba46766822d2`. |
| Datos compartidos | 801.251.721 bytes; SHA-256 `4d64bad214ab74505ab130c1a5589d2088ddc755563361ea5cc12e056d01b161`, igual que r9 operativa. |
| Addons | 49 nuevos, 38 reemplazos HD, seis circuitos; digest de vehículos `193c8fa3185a186fc641952beb46fa0777393927b712c90cced35a346a1223a5`, igual que r9. EA enumera 65 registros, incluido el interno `knoc`. |
| One Player completo | Mercedes SL600 HD (`sl60`, posición 49, índice 48), Single Race/Hometown, Tráfico Original (ocho vehículos, 16 actores totales), GO, controles, neutral tras keyup y regreso al menú. Perfil nuevo `/nfs3-storage-test-repro-verified`; sin desbloqueos fabricados. |
| IPX completo | Dos Safari reales, sin bots; HOST dedicado y dos jugadores. Hot Pursuit/Hometown, `a047` Pursuit VT GTS (posición 64, índice 63) y `a028` Thunderbird Tombstone (posición 54, índice 53). Tráfico Original: ocho vehículos de tráfico, diez actores totales, cero rivales IA. Create/Join, Ready, Start y GO observados. Controles, frenado en avance, neutral tras keyup, Restart y otros 101,9 segundos observados por cliente (ticks 538→7.056 y 541→7.059). Ambos regresaron al menú; el HOST salió por sí solo con código 0, sin señal ni `headless-blocked`. |
| Pruebas focalizadas | 11 tests de importadores, tres de preflight, 15 de paquete/ratón/touch; 32 casos de límite frío/caché con índice negativo; 40 casos de modalidad/población de tráfico. Prueba de lotes retirados y launcher temporal con traducción/SDK recién generados. |

Se conservaron los timeouts del arnés: una sala anunciada aún no estaba seleccionada, se esperaba un valor de sesión incorrecto y se intentó editar tráfico después de marcar Ready. Se completaron los pasos por los menús EA, retirando Ready antes de editar. Estos intentos no son PASS y no requirieron cambios de motor, estados, participantes ni protocolos. También se conservan la pulsación de Restart antes de que su menú estuviera presentado, End sin la pausa previa exigida por la interfaz y las aserciones del campo de freno durante marcha atrás automática. Se verificó el frenado con movimiento hacia delante, sin cambiar EA. Los JSON de captura de Restart comparten nombre con su primera lectura; se usan como imágenes/logs, y el reinicio se demuestra con la caída del tick respecto a `pre-restart-state.json` y las muestras de `soak.json`. El resumen final se deriva de `controlled-*`, `brake-forward-*`, `after-105s-state-*`, `menu-after-end-confirmed-state-*` y el evento de salida del HOST.

## Correcciones de portabilidad

`build.sh` comprueba Git antes de descargar/preparar datos y mantiene IPX temporal tanto en la receta normal como en preview, como documenta y usa r9 operativa. El lanzador dedicado valida ese ajuste y usa por defecto la venv documentada. Se eliminaron defaults que suponían el volumen privado del desarrollador, un SDK hermano o una traducción `stable-*` implícita en herramientas y tests auxiliares. Los paths históricos de informes son procedencia, no dependencias de la build; se conservaron.

El fixture Node del launcher temporal no expandía los nuevos placeholders de presentación. Se actualizaron sus dobles explícitos y el drenaje de promesas, manteniendo las aserciones de persistencia y descarga sin acceso guest.

El fallo de 85 segundos venía de `observeActiveWorld`: terminaba la observación con `stopDedicatedRacePrefix` incluso en sesiones con cierre de sala gestionado. La política ahora mantiene los cortes de 22/85 segundos para probes acotados y permite que las salas con `expireRaceVacancy` terminen por su cierre nativo. Se prueban ambos casos en `tests/host_observation_policy.cpp`. Los otros guardas de contratos desconocidos permanecen activos. El `localRow=-1` del log indica que el HOST dedicado no conduce un coche; no es una consulta negativa al catálogo ni está relacionado con su corrección de límites.

No se modificaron física, IA, sincronización, créditos EA, VM/FIFO ni temporizadores EA. La deuda preexistente del temporizador y la validación de premios mediante victoria real siguen pendientes, conforme al [informe r9](r9-integrated-release.md).

## Evidencias y limpieza

La evidencia local está en `local/repro-cleanup-20261129/`: logs de instalación/build, manifiestos de entradas y paquetes, controles, capturas Safari y planes de limpieza. La orquestación Safari adapta helpers de pruebas existentes y añade observadores de sólo lectura; no proporciona insumos a la compilación. La prueba acredita los escenarios indicados, no una campaña completa, paridad Windows, audio evaluado de oído ni una nueva comparación de rendimiento.

La limpieza se aplicó después de demostrar esa ejecución. Se retiraron 921 árboles de CMake, traducciones, staging, paquetes de previews y cachés, además de las dos preparaciones duplicadas `example-absent-work` y `example-empty-work`. El plan principal inventarió 331.010 archivos; los manifiestos locales enumeran cada ruta retirada. También se retiraron los dos primeros clones temporales y el paquete que había fallado a los 85 segundos, conservando sus logs completos y manifiestos. No se usó `git clean`, borrado global por extensión ni eliminación de checkouts con cambios pendientes.

Los contadores de espacio disponible registraron **190.42 GiB adicionales en el volumen de desarrollo** y **21.32 GiB en el disco interno** durante esos bloques. Son diferencias de espacio disponible, no la suma aparente de tamaños con enlaces o copias APFS. No incluyen el pequeño checkout temporal de edición que se retira al terminar.

Se conservaron:

- El código, tests, documentación, todas las fuentes pendientes del checkout principal y de los laboratorios; el índice no incorpora esos cambios ajenos. Antes de integrar las rutas autorizadas, los 1.912 archivos de fuente/evidencia iniciales mantuvieron sus hashes.
- El sistema existente de bots, incluido `tests/netipx8d_client.cjs`, su perfil local `light-pursuit.cjs` y el adaptador del A/B; las tres huellas se cotejaron. No se desarrolló otro sistema ni se utilizaron bots en esta prueba.
- Los originales EA, las colecciones descargadas (639 archivos cotejados), los SDK y herramientas necesarios, los recursos de referencia y fixtures de regresión. Se revisaron 24 bundles residuales y se conservaron por su papel como fixtures, referencias v51 o rollback preexistente.
- Las evidencias de INPUT-LAG-2, SIM-STUTTER-8 y el A/B de temporización, los guardados y perfiles reales, descargas y LiveKit operativo. No se limpió IndexedDB ni el navegador del usuario.
- La r9 operativa en `local/r9-integration-20261129/release-r9-367b0e6c2342`, su copia independiente de reversión en `local/releases/r9-367b0e6-rollback` y el rollback 819 preexistente. Los dos paquetes r9 verifican el mismo inventario de 1.105 hashes y no comparten inodos entre sí.
- El último clon de reproducción con su SDK nuevo y el paquete comprobado fuera del clon, para inspección y repetición. Las sesiones y servicios de prueba quedaron apagados. Las previews activas ajenas de mobile-touch y vacancy se conservaron con sus recursos.

Los procesos operativos de MAIN 8001, IPX 8074 y LiveKit permanecieron en 52005, 52007 y 52006. Sus URL e identificadores no cambiaron. Las correcciones se consolidan en `port-web`; esta tarea no promociona otra build ni sustituye el operativo.

`cleanup-applied.json`, `cleanup-owned-applied.json` y `cleanup-residual-preparations-applied.json` contienen el detalle de eliminación y espacio. `retired-*-sources-and-manifests.tar.gz`, `retired-residual-sources-and-logs.tar.gz` y los inventarios asociados conservan scripts, manifiestos y trazas de los árboles retirados. `failed-85s-runtime.tar.gz` conserva la ejecución fallida. `verified-browser/result.json`, `verified-host-exit.json` y `verified-result.json` identifican la validación final. Estos datos privados y artefactos se conservan localmente y no se incluyen en Git.
