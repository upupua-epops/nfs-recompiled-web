# Race Instruments

Race Instruments conserva la cuadrícula, los márgenes y las zonas táctiles
del layout anterior. La dirección usa el carril ovalado y el cursor redondo,
con el recorrido analógico original. Accelerator, Brake, Handbrake, Horn,
Police Lights y Spike Strip usan grafito azulado translúcido, cantos biselados
y una señal amarilla durante el contacto. Police Lights tiene una baliza azul
y otra roja que aumentan de brillo al tocar. El color indica la pulsación.

| Control | Acción |
|---|---|
| Accelerator y Brake | Acelerar y frenar. Brake conserva la marcha atrás del juego. |
| Handbrake | Aplicar el freno de mano mientras se mantiene pulsado. |
| Horn | Claxon del corredor. |
| Police Lights | Start Pursuit del interceptor. Comparte la ranura del claxon. |
| Spike Strip | Desplegar la banda de clavos cuando el juego ofrece esta acción. |
| R | Reset car cuando EA lo habilita. |
| Volumen y cámara | Cambiar el nivel del juego y alternar la vista. |
| Micrófono y escucha | Gestionar la voz de LiveKit en IPX por separado del volumen del juego. |

La transmisión manual muestra los mandos de subida y bajada de marcha.
El porcentaje de volumen sustituye temporalmente al icono en la misma ranura.

## Vista expandida

Pulsa **Expand game** en la barra inferior. Mientras el juego está expandido
la barra queda fuera de la superficie, y un arrastre táctil vertical hacia
abajo, desde una zona libre del borde superior, devuelve el juego a la
ventana. La presentación usa la API Fullscreen del navegador y conserva el
tamaño interno de renderizado. Los gestos sobre mandos y el arrastre
horizontal conservan su comportamiento.

## Compilación y validación

Los iconos aprobados están incluidos en la plantilla HTML de la build.
`./build.sh` los incorpora tanto al cliente One Player como al cliente IPX.
Usa las entradas y herramientas descritas en el [README](../README.md).

La preview aceptada pasó One Player y una prueba IPX N=2 en Hot Pursuit con
un Pursuit Countach en manual. Se verificaron controles nativos, retorno
a neutral, recuperación, selección de vista, volumen y voz. En Chromium
el gesto táctil vertical cerró la vista expandida en ambos modos. Queda
pendiente verificar el gesto en Safari móvil sobre hardware físico.
La comparación de geometría cubrió 15 combinaciones de tamaño, rol
y transmisión. En pantallas compactas el layout original puede rozar
el minimapa policial.
