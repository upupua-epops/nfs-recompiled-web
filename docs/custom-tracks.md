# Importación de circuitos adicionales

El catálogo reserva nueve posiciones para las pistas de EA y admite 55 paquetes adicionales activos. Los reemplazos visuales de los originales se siguen instalando en `inputs/addons/`. Cada pista nueva se instala en una carpeta independiente dentro de `inputs/tracks/`. Estas rutas están ignoradas por Git. El paquete resultante contiene recursos privados y se mantiene en un despliegue autorizado.

## Estructura del paquete

```text
inputs/
  tracks/
    coastal-road/
      track.json
      selection.fce
      selection.tga
      loading.qfs
      world/
        tr06.frd
        tr06.col
        tr06.ccm
        tr060.qfs
        3tr06.hrz
        sky.fsh
        simhts.dat
        speedsf.bin
```

`selection.fce` y `selection.tga` forman el modelo y la textura opcionales de la pantalla Location. Deben suministrarse juntos. El importador los empaqueta con los nombres nativos que corresponden al perfil elegido. Usa una textura TGA de 32 bits de 256 o 512 píxeles de lado. `loading.qfs` contiene la diapositiva de carga opcional. Cuando faltan estos recursos opcionales, EA usa el modelo o la diapositiva del perfil de referencia. La carrera carga los archivos del mundo del circuito seleccionado.

`world/` admite los nombres de recurso de NFS III, con mayúsculas o minúsculas, para el número hexadecimal declarado en `sourceSlot`. El importador genera los nombres que espera el perfil EA elegido. Los paquetes declaran los recursos y variantes preparados por su autor. La compatibilidad con el simulador se verifica conduciendo cada variante.

Ejemplo de manifiesto para una pista de día y en sentido normal.

```json
{
  "schema": 1,
  "source": "example-author:coastal-road",
  "id": "coastal-road",
  "name": "Coastal Road",
  "author": "Example Author",
  "license": "Private testing",
  "sourceSlot": 6,
  "engineProfile": 6,
  "variants": []
}
```

- Conserva `source` al cambiar el nombre de la carpeta, el nombre visible o los recursos. Es una identidad del paquete compuesta por un espacio de nombres y una clave estable del autor.
- `id` solicita el ID efectivo inicial. Cuando dos paquetes lo solicitan, el importador resuelve el conflicto de forma determinista. `inputs/track-identities.json` conserva asignaciones y reservas al retirar o reinstalar pistas. Guarda ese archivo junto a la colección privada.
- `sourceSlot` es el número original usado para nombrar los recursos, expresado en decimal en JSON. Por ejemplo, el número 63 usa nombres como `TR3F.FRD`. `engineProfile` identifica el perfil nativo de referencia (0–7). Comprueba que el perfil sea adecuado para el mundo, la IA y los ajustes de la pista antes de publicar una preview.
- Los valores admisibles de `variants` son `reverse`, `mirror`, `night`, `weather`, `traffic` y `pursuit`. El importador exige archivos de velocidad y tutor para `reverse`, el QFS correspondiente para `mirror` y los horizontes requeridos para noche y lluvia. La lista admite además las versiones de 8 bits, cámaras y datos de salida de la pista.
- Mantén modelos, texturas, variantes y demás recursos en el paquete privado. Usa archivos de NFS III convertidos cuando corresponda y conserva la información de autoría y licencia.

## Compilación aislada

Con los originales y las dependencias del [README](../README.es.md), selecciona una configuración de puertos de prueba y compila desde el checkout de la rama de trabajo.

```sh
NFS_PORTS_FILE=/ruta/a/preview-ports.json ./build.sh --preview --diagnostics
```

El compilador crea un directorio nuevo y verifica el paquete. `assets/tracks/catalogue.json` identifica los circuitos por ID y revisión, y `assets/tracks/objects/` guarda los recursos por SHA-256. El cliente descarga la pista seleccionada por separado del paquete de arranque. Usa los comandos `./service verify`, `./service start` y `./service stop` desde el directorio de la preview. Para pruebas de persistencia, utiliza un perfil de navegador desechable y un `storageTestRoot` del espacio de pruebas.

Para IPX, el importador comprueba el FRD y los QFS normal y espejo para cada variante. El HOST requiere una revisión válida y verifica de nuevo los hashes de sus archivos antes de participar en el Start nativo. La inspección enumera las ranuras ausentes que ningún polígono referencia y conserva el rechazo de materiales inválidos usados por la geometría. El examen de recursos no sustituye una prueba multijugador.

## Seleccionar circuitos y ordenar rondas

**Conversion** usa un circuito y un número de vueltas. En IPX el creador lo elige en el selector de modalidades de la sala y aplica la configuración antes de Ready. [Reglas de Conversion](conversion.md)

1. Para jugarlos localmente, abre **Custom Event...** desde **Game Setup**, elige el modo y abre **Track...**. Cambia de página con **Tracks 1–10** y selecciona el circuito en la lista nativa. **One Player...** conserva los modos y circuitos de la progresión original.
2. En **Tournament**, elige de dos a ocho rondas con **Number of Rounds**. En **Knockout** local, el selector ofrece las siete rondas de la modalidad. Para fijar el orden, elige cada número en **Round** y asigna su **Track**. La selección de cada ronda queda guardada al cambiar de número.
3. Para una carrera individual IPX, crea la sala en **Connect Players...**, elige el modo nativo y selecciona el circuito en **Location...**. **More Tracks...** recorre las páginas del catálogo IPX. Para una serie, el creador abre **Custom Event...** desde el selector de modalidades de la sala, asigna los circuitos por ronda y publica el orden con **Apply Event**. El encabezado y el selector muestran la modalidad publicada. **Location** muestra el circuito de la ronda activa y el total de rondas. Volver a abrir el editor recupera el plan publicado y **Back** descarta los cambios del borrador. Un creador solo puede aplicar un Tournament y empezar cuando haya al menos dos pilotos preparados. En **Knockout** se elige una ronda menos que el número de pilotos.
4. Cada cliente prepara la revisión exacta del circuito antes de arrancar. Los pilotos confirman **Ready to Race** y el creador usa **Start Race**. Para la ronda siguiente, el lobby recibe el siguiente circuito del mismo plan. En **Knockout**, el piloto eliminado sale con **Back** y los clasificados confirman **Ready to Race** de nuevo.

El HOST dedicado admite hasta siete pilotos en una serie personalizada y hasta 16 en una carrera individual IPX. El paquete privado de producción contiene los nueve originales y seis reemplazos HD. Los circuitos de control, las variantes privadas de validación y las pistas sintéticas no forman parte del paquete. En la preview aislada 8640, Return manual conservó un roster de 16 y permitió seleccionar otro circuito y llegar a un segundo GO con dos navegadores reales y 14 bots existentes. La finalización natural de varias rondas se ha verificado con tres pilotos reales en Knockout y dos en Tournament; con más participantes sigue pendiente. Los bots no acreditan clasificación natural. Tournament usa los ocho puestos de la tabla original de EA; los puestos 9–16 reciben cero puntos en el plan personalizado actual, por lo que la puntuación de una serie con más de ocho pilotos requiere una decisión y validación específicas antes de considerarse equilibrada.

Los récords, fantasmas, repeticiones y partidas de un evento personalizado se escriben en un perfil temporal separado. Las carreras IPX con un addon aíslan sus resultados. Las preferencias de IPX conservan su ruta habitual. Los archivos temporales no forman parte de los guardados persistentes del jugador.

El estado de cobertura de cada modo se registra en el [informe técnico](track-catalogue-64-audit.md) y en las evidencias de la preview. Una importación correcta confirma que el paquete se ha identificado y preparado. La prueba de carrera comprueba su compatibilidad con EA.
