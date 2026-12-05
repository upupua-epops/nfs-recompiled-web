# Creación de salas IPX en producción

El creador confirma el nombre desde el menú de EA. El relay reserva una sala
y arranca un proceso HOST exclusivo, con recursos comprobados y MEMFS privado.
El HOST se crea bajo demanda y se libera mediante el cierre nativo. En reposo
solo quedan supervisor, relay y LiveKit.

## Registro y apertura de salas

El enlazado del HOST dedicado convierte las 7.884 llamadas iniciales en una
tabla constante de direcciones, nombres y funciones. El constructor recorre
la tabla con el mismo `registerMethod` y orden original. La transformación se
aplica a la unidad que realmente se compila, incluida la derivada para el
audio Pursuit. En el A/B, el mayor cuerpo WASM pasó de 1.098.706 a 79.402 bytes.
El constructor anterior necesitaba unos 2,85 GiB de memoria temporal de
compilación en V8 Liftoff. Se conserva la configuración normal de V8.

Tras el éxito de Create de EA, el HOST comprueba alta en línea, puertos IPX
virtuales de servicio y juego y la población nativa vacía. Envía un aviso
privado al relay. Este comprueba que el HOST autenticado corresponde a esa
reserva y entrega al creador el permiso existente para hacer Join. La
publicación a otros jugadores sigue esperando la admisión nativa del creador.
Se conserva el anuncio SAP como respaldo. El acceso a sala, los paquetes IPX
de EA y la migración de autoridad en el lobby mantienen su secuencia nativa.

Las dos optimizaciones forman parte de la compilación del HOST en producción,
también en la receta Docker Linux AMD64. `--diagnostics` conserva captura,
descarga y trazas para desarrollo. Una sesión de producción sana carece de
logs de diagnóstico. Los errores excepcionales se registran con límites.

## Medición A/B

| Medida | Preview aprobada | Ambas optimizaciones |
| --- | ---: | ---: |
| Primer Create hasta roster visible | 4,409 s | 2,265 s |
| Mediana caliente hasta roster visible | 4,205 s | 2,227 s |
| Mediana caliente hasta admitir Join | 3,965 s | 1,835 s |
| Pico RSS observado por HOST | 4.105 MiB | 1.067 MiB |
| CPU del HOST durante Create, mediana caliente | 3,90 s | 2,12 s |
| HOST activos en reposo | 0 | 0 |

Cada fila de tiempo corresponde a Chromium en macOS ARM64, con cinco
creaciones por variante, contextos de navegador nuevos y las mismas entradas
y recursos. «Primer Create» usa el servicio recién iniciado con la caché del
sistema operativo disponible. La mediana caliente usa las cuatro muestras
siguientes. El pico durante Create equivale aproximadamente a **4,0 frente a
1,05 GiB por sala**. Relay y LiveKit son compartidos y quedan fuera de esa
medición. Se observaron 0,10 s y 0,06 s de CPU total de los servicios
respectivamente, durante ventanas de unos 35 s sin jugadores. Estos tiempos
y valores de RSS dependen del hardware y del entorno de ejecución.

En la preview se comprobaron Create, Join, Ready y GO con dos clientes
Chromium. Se verificaron voz RTP con micrófono simulado, aislamiento entre
dos salas y traspaso de autoridad al cerrar la pestaña del creador. Tras Back
y el período de reserva original, se crearon tres salas consecutivas en la
misma pestaña. Un aviso tardío de creación al terminar el HOST anterior
también apareció en el control A/B. La prueba Docker Linux AMD64 en Ubuntu
con Rosetta llegó a GO con dos clientes y LiveKit. La validación física en
Linux x86-64 y los ensayos de 16 navegadores completos siguen pendientes.

[Producción y diagnóstico](production-build.md) ·
[Voz y directorio](dedicated-ipx-livekit.md) ·
[Despliegue Docker](docker-deployment.es.md)
