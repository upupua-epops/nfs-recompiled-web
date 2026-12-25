# Estabilidad de las salas IPX y clasificación de carrera

La tabla de carrera conserva el líder y hasta siete filas alrededor del jugador local. Las dos rutas nativas de dibujo y sus regiones de selección comparten el mismo cálculo. EA conserva los resultados y puestos completos, incluidos los que quedan fuera de la ventana. La posición de la tabla sigue el comportamiento de Race Instruments.

## Cinco correcciones de IPX

| Corrección | Comportamiento |
| --- | --- |
| Buffers de entrada y salida | El puente usa áreas WASM independientes por sentido para conservar el datagrama que se está copiando. |
| Drenado diferido | La tarea de salida espera a que retorne la invocación WASM actual antes de adquirir el mutex de la cola. |
| Audio de Restart | EA procesa el Stop pendiente antes de extraer la preparación síncrona del flujo. Se conservan la apertura y el evento de finalización nativos. |
| Ready | El hilo del lobby del HOST ejecuta el reenvío del perfil. El receptor queda disponible para atender los datagramas y las confirmaciones de EA. |
| Roster de lobby | El HOST reintenta la última publicación pendiente por enlace. Start espera el ACK nativo de ese reenvío. Si EA retira el enlace, el pendiente caduca con su identidad. |

El caso original con el bot se reprodujo al completar una sala mientras ese participante estaba pausado. La quinta plaza se quedó en un roster de 15 jugadores porque el proveedor había agotado los intentos de enviar el roster final. Un Chromium pausado sufrió el mismo rechazo en una publicación intermedia. Selección, Ready, Start, Restart y retirada usan los flujos nativos.

## Alcance de la validación de 8306

En una sala con dos navegadores Chromium y catorce bots, se recuperó un Chromium pausado durante 14 segundos en la quinta plaza. El HOST observó el ACK del roster antes de autorizar Start. Ambos navegadores llegaron a GO con las 16 filas nativas y el HOST cerró con código 0. El ensayo equivalente con el bot volvió a GO tras Restart. En su cierre, el fixture del bot pausado necesitó terminarse desde el arnés después de recibir la fase nativa 12. El HOST retiró las 16 plazas y salió con código 0.

La retirada de un navegador con roster pendiente compactó una sala de 16 a 15 plazas y volvió a habilitar Start. La prueba con tres navegadores verificó que, tras cerrar uno, los dos restantes iniciaron la carrera y completaron Disconnect. También se verificaron las pausas al pulsar Start con ocho jugadores y antes de Ready y Restart con dos.

## Compilación y cobertura

La prueba de producción partió de un clon limpio de GitHub en `c1e34ab` con las correcciones de 8306. Los paquetes verifican los 51 addons, 38 reemplazos HD y seis reemplazos de circuitos. Los 50 requisitos anteriores coinciden byte a byte. Los coches Alpine A110 S y McLaren P1 mantienen sus IDs efectivos `a110` y `z000` y sus pantallas de carga.

La imagen privada Linux AMD64 se probó en un contenedor en Ubuntu 24.04 bajo Rosetta. Dos clientes confirmaron mensajes de Global Chat desde Game Setup, Create y Join nativos, ping, recepción de audio LiveKit por UDP y volumen y mute locales. Desde el mismo HTTPS se verificaron los selectores de música personalizada y la recuperación de `config.dat`, historial, preferencias de música y Garage con un perfil de prueba. El paquete se ejecutó con diagnósticos desactivados y un límite de tres archivos Docker de 8 MiB. La sesión de prueba quedó sin archivos de diagnóstico. [Despliegue Docker](docker-deployment.es.md)

Queda pendiente la validación con 16 navegadores completos. Los bots reutilizan el protocolo de cliente y su propio reloj, por lo que esta topología no permite extrapolar rendimiento ni comportamiento audiovisual a 16 navegadores.

## Campaña de arranque a plena capacidad

Con dos Chromium, catorce bots y un HOST dedicado, los 30 ensayos completos llegaron a GO con 16 filas nativas, volvieron a GO tras Restart y cerraron el HOST con estado 0. La mediana de Start a GO fue de 15.87 s y la de Restart a GO de 10.05 s. Un ensayo comprobó acelerador, giro, freno y regreso a neutral en los dos sentidos. En una sala con tres navegadores, la retirada de uno compactó las plazas y los dos restantes completaron Start, GO y Disconnect.

El registro conserva 3 intentos fuera del recuento. En uno, una prueba adicional de controles falló después de GO y se repitió desde pista con los dos clientes. En otro, el juego completó GO, Restart y cierre, y el script terminó con un error de shell. En el intento 16, el fixture del último bot cerró al recibir la fase de pausa un crédito antes de su objetivo. El HOST agotó la espera de la barrera de pausa antes de procesar Restart. El fixture de laboratorio conserva ahora la fase pendiente y espera el cursor nativo con los agregados recibidos. La prueba dirigida confirma que responde solo después de recibir el crédito que faltaba.

La instalación de prueba conservó, al alternar las dos imágenes con Compose, el origen HTTPS, los certificados, la configuración y la carpeta de música. El navegador recuperó los mismos bytes de configuración e historial y el desbloqueo visible en Garage al pasar de 51 a 50 addons y volver a 51.
