# Checkpoint previo a NET-SERVER-1

## Ruta principal y fuentes

La entrada `http://127.0.0.1:8001/nfs3hp.html` selecciona Glide3 FullHD + IPX. El destino operativo es la build `nfs3-glide3-fullhd-ipx-main-20261122T024250Z`. El alias `?profile=glide2` conserva Glide2. TCP sigue disponible como perfil técnico y queda fuera del menú Connect Players de la build principal. El relay operativo IPX escucha en loopback en el puerto 8016. El HOST EA y la simulación viven en el navegador. El relay encamina datagramas y carece de simulación autoritativa. [Integración y despliegue](net-integration-3-main-promotion.md)

El checkpoint conserva el drenaje de entrada remota INPUT-LAG-2 y el muestreo acotado de la candidata C de SIM-STUTTER-8. Las 320 huellas del manifiesto principal coinciden con sus respectivos archivos locales. El commit contiene las fuentes del repositorio. Los datos originales, dependencias y derivados de compilación permanecen locales. El WASM principal tiene SHA-256 `13f1a65cda5fa6743a080b062fa0004947757f6e53849083bda1eb7fb199685e`. [INPUT-LAG-2](input-lag-2-ipx-host-drain.md) · [Promoción de C](sim-stutter-8-main-promotion.md)

La receta [Glide3FullHdIpxMain.cmake](../cmake/Glide3FullHdIpxMain.cmake) reproduce byte a byte el include de CMake usado en la promoción. Para reproducir el perfil de compilación, se emplean las entradas de generación, datos y driver documentadas en NET-INTEGRATION-3, un directorio de build nuevo y esta opción adicional:

```sh
-DCMAKE_PROJECT_INCLUDE="$PWD/cmake/Glide3FullHdIpxMain.cmake"
```

El include requiere Emscripten, Glide3 FullHD + IPX con persistencia y contadores de rendimiento, y `NFS_WEB_FLAVOR=glide3-fullhd-ipx-main`. La opción normal `NFS_GLIDE3_HOST_RANGE_TIMING` sigue reservada a previews MEMFS. El espacio de guardados principal sigue siendo `/nfs3-glide3-user`. [Configuración y procedimiento de reversión](sim-stutter-8-main-promotion.md)

## Validación y límites

| Etapa | Evidencia |
|---|---|
| SIM-STUTTER-8 C | El usuario confirmó la conducción fluida de HOST y CLIENTS en la preview C. La promoción de C a la principal verificó compilación, artefactos y carga inicial aislada. [Preview C](sim-stutter-8-host-client-phase.md) · [Promoción](sim-stutter-8-main-promotion.md) |
| NET-IPX-7 | Safari N=2 en una máquina, dos carreras activas por perfil ensayado y liberación remota comprobada. Tras caída del relay hubo que recargar ambas páginas MEMFS para abrir otra sesión. [Campaña](net-ipx7-safari-robustness.md) |
| NET-ROOMS-AUDIT | Dos partidas simultáneas de dos jugadores sobre un relay de loopback. EA mantuvo los rosters, controles y transiciones separados. El relay compartió descubrimiento y no impuso pertenencia a cada partida. [Auditoría](net-rooms-audit.md) |

Queda pendiente la prueba entre redes distintas, incluida la opción de Tailscale. El alcance de Safari es local y por escenarios. Las referencias a capturas bajo `local/` identifican evidencia archivada fuera de Git. El checkpoint conserva las herramientas reproducibles y los informes sin incorporar sus capturas, logs, builds, guardados o recursos originales de EA.
