# Web Controls

**Options → Controls → Web Controls** usa los recursos de Function Keys de
EA. La página es de consulta. Las pantallas originales de configuración y
teclas mantienen sus asignaciones.

| Tecla | Acción verificada en el código | Contexto |
| --- | --- | --- |
| N | Mute / unmute microphone | LiveKit en carrera IPX con voz disponible |
| O | Mute / unmute voice playback | LiveKit en carrera IPX con audio de voz disponible |
| V | Cycle game volume | Audio del juego en carrera, en el ciclo 0, 20, 40, 60, 80, 100% |
| Up / Down, Tab / Shift+Tab | Move through room choices | Selector web de opciones IPX abierto |
| Home / End | First / last choice | Selector web de opciones IPX abierto |
| Enter / Space, Esc | Select, cancel | Selector web de opciones IPX abierto |
| Up / Down | Scroll one row | Lista de jugadores IPX con foco |
| Page Up / Down, Home / End | Scroll eight rows in the selected direction | Lista de jugadores IPX con foco |

Los tres atajos de carrera se publican desde `web/race-audio-shortcuts.json`.
La preparación genera las etiquetas nativas y la compilación carga el mismo
archivo para el controlador de teclado. El estado nativo conserva la
prioridad de ambos jugadores. Si una asignación de EA usa una de esas teclas,
el adaptador deja pasar la entrada al juego. El controlador descarta
repeticiones, eventos sintéticos y pulsaciones mientras se escribe.

Los botones de voz de la sala permiten activar la voz, silenciar el
micrófono, controlar la escucha y el nivel de reproducción. La interacción
de teclado del deslizador pertenece al control estándar del navegador. El
volumen de **V** pertenece a la mezcla del juego. El reproductor de LiveKit
mantiene su ajuste independiente.

La interfaz táctil reutiliza las entradas de EA para conducción, cámara,
pausa, bocina, persecución, cambio y recuperación en los modos compatibles.
Las listas nativas de coches ofrecen rueda y arrastre. El campo de nombre
web usa Enter y Escape para confirmar o cancelar. Inicio, pantalla completa,
foco y descarga de diagnóstico usan los botones del navegador. Escape
conserva su recorrido nativo al entrar y salir de pantalla completa.

La prueba `node --test tests/test_web_controls_shortcuts.cjs` ejecuta el
controlador de teclado del port con un doble de voz y volumen. Comprueba
las tres acciones, la prioridad de EA, el modo de carrera, las repeticiones,
el foco de edición y la secuencia de volumen.
