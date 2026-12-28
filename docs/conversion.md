# Conversion

Abre **Game Setup → Custom Event... → Conversion** para jugar localmente. En IPX, selecciona **Conversion** en el lobby y confirma el circuito y las vueltas con **Apply Event...**. IPX admite de dos a dieciséis pilotos. Si eliges **Automatic**, son dos vueltas hasta cuatro participantes, tres hasta ocho y cuatro para parrillas mayores.

El primer policía inicia la persecución. La primera multa válida convierte al corredor en interceptor y conserva su identidad y plaza. Cruzar la meta como corredor lo registra como escapado y cierra la posibilidad de convertirlo. El resumen distingue escapes, conversiones y victoria policial, y admite resultados mixtos.

Antes de cargar se comprueba que cada coche y su interceptor coincidan en categoría tanto en el catálogo como en el CARP que lee EA. Se incluyen los interceptores compatibles originales y adicionales. Dentro de cada clase, el sorteo favorece a los modelos menos asignados y admite coincidencias cuando se agota la variedad. El HOST IPX comunica las asignaciones a todos los clientes. **Restart** reutiliza el reparto y el policía inicial. Un nuevo **Start** realiza otro sorteo.

El modo se ejecuta como evento personalizado. Conserva la progresión original de EA y utiliza el almacenamiento temporal de resultados del evento. La build pública incluye el modo de juego. Las herramientas de multas artificiales requieren una compilación específica de laboratorio con diagnósticos.

Se verificaron un escape mediante vuelta natural con dos navegadores, un resultado mixto con dos navegadores y tres bots y cadenas de conversiones con 8 y 16 plazas con bots de prueba. Las pruebas de modelos incluyeron categorías mezcladas y repetición del reparto tras Restart. La validación de 16 plazas corresponde a esa topología mixta. [Clasificación de addons](car-performance-classification.md) · [Circuitos y Custom Event](custom-tracks.md)
