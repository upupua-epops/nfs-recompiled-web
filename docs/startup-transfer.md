# Descarga inicial y caché HTTP

La versión integra la candidata 8298 sobre `28fef99ac5a8`. Durante la compilación se divide `nfs3hp.data` en bloques de hasta 8 MiB mediante cortes determinados por el contenido. El SHA-256 del contenido define cada URL. Brotli y Gzip se generan al empaquetar. El servidor negocia la codificación mediante `Accept-Encoding` y publica `Vary` y un `ETag` por representación. El navegador comprueba la longitud y la integridad de cada bloque y vuelve a solicitarlo una vez si falla. El manifiesto vuelve a consultarse al abrir el juego. Los bloques correctos se reutilizan mediante la caché HTTP habitual.

La descarga inicial contiene todos los recursos. La transición desde los bloques de tamaño fijo de la referencia de ensayo requiere una descarga completa. Después, la caché reutiliza los bloques con el mismo contenido. Los navegadores pueden retener las versiones antiguas hasta que apliquen su propia política de espacio y expiración. El guardado de EA, el historial, Garage y las preferencias mantienen sus rutas y el mismo origen de navegador. El HOST conserva la lectura por rangos y la caché de páginas. Docker mantiene Brotli, Gzip y los datos originales.

| Ensayo de las previews 8126 y 8298 | 8126 | 8298 |
| --- | ---: | ---: |
| Chromium, carga en frío a 100 Mbit/s | 474,52 MB y 40,10 s | 467,80 MB y 38,84 s |
| Chromium, actualización tras insertar 3.168 bytes entre archivos | 218,95 MB, 55 bloques | 4,11 MB, 1 bloque |
| Chromium, espacio HTTP tras esa actualización | 712,37 MB | 491,74 MB |
| WKWebView aislado, espacio HTTP tras esa actualización | 1.028,10 MB | 830,91 MB |

En Chromium y Firefox se midieron 482,68 MB y 482,73 MB, respectivamente, tras cuatro revisiones del mismo tamaño. Safari reprodujo la reutilización de 112 de 113 bloques. La medición física completa corresponde a WKWebView, ya que macOS restringió el acceso a la caché de Safari.app. Los resultados dependen del navegador, la colección y los tipos de cambios entre versiones.

El ensayo Docker Linux AMD64 usó una VM Ubuntu con Rosetta. En entrega directa por loopback, la mediana Brotli subió 26 ms y la CPU 35 ms por descarga. Las muestras se solaparon. Gzip, la entrega sin compresión y la memoria anónima quedaron cerca de la referencia. Chromium llegó antes a Start en la prueba de arranque completa. El consumo del NUC físico queda pendiente de medición.

La carga diferida experimental bajó de 250 MB al entrar en Game Setup, con 14,82 s adicionales antes de la primera carrera a 25 Mbit/s. El prototipo Docker compacto ahorró 548 MB y mostró una penalización de entrega en el contenedor completo. Ambos quedaron fuera de la entrega.

Para actualizar Ubuntu en el mismo origen, conserva Compose, `.env`, `deployment/`, certificados, puertos y `music/`. La guía usa una etiqueta de reversión para recuperar la imagen anterior con el mismo directorio de instalación. [Despliegue y reversión](docker-deployment.es.md)
