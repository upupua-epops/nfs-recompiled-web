# Clasificación de prestaciones de los addons

La compilación evalúa los coches nuevos antes de crear el catálogo y las recompensas. Usa doce referencias civiles del disco original verificado, incluidas el Jaguar XK8 en C, el Corvette en B y el Diablo SV en A. Lee esas referencias antes de los reemplazos HD. Los interceptores se comparan con la misma escala física. La condición para desbloquearlos sigue usando el grupo policial.

## Cómo se asigna una clase

La política `nfs3-performance-v1` calcula cinco valores a partir de los parámetros numéricos de CARP y del CARPSIM opcional. Ambos modos físicos tienen el mismo peso cuando el paquete incluye los dos.

| Dimensión | Peso | Cálculo |
| --- | ---: | --- |
| Salida | 24 % | Aceleración estimada hasta 80 km/h a partir de masa, curva de par, relaciones, eficiencia y tracción. |
| Recuperación | 19 % | Aceleración estimada entre 80 y 145 km/h con las relaciones utilizables. |
| Velocidad sostenida | 20 % | Velocidad a la que aún queda empuje tras descontar una resistencia común. El límite de CARP actúa como techo. |
| Frenada | 17 % | Deceleración configurada dentro del rango físico admitido. |
| Curva | 20 % | Indicador relativo de agarre lateral con el reparto delantero y la carga aerodinámica. |

Para cada dimensión se utilizan los percentiles 20 y 80 de las referencias. Las puntuaciones normalizadas se acotan entre −1 y 2 para limitar el peso de un valor extremo. Los puntos medios entre las medianas de las tres clases delimitan las bandas. En el disco de referencia, el límite C→B es 0,132605 y el B→A es 0,671277, redondeados a seis decimales. El empate usa la categoría superior. `vehicle-addons.json` registra los valores, la puntuación, la distancia al umbral y la clase estimada. El estimador simplifica la resistencia, el cambio y el agarre. Sus cifras sirven para comparar y justificar la clase. Una vuelta, el tráfico, el piloto o el ajuste de la IA requieren pruebas nativas aparte.

El manifiesto expresa la salida, la recuperación y la frenada en m/s², la velocidad sostenida en m/s y la curva como índice relativo. La puntuación y su distancia al umbral son adimensionales. Una distancia pequeña indica que dos categorías están próximas con esta escala.

La asignación sincroniza los campos de clase de todas las variantes FEDATA y de CARP y CARPSIM en el VIV generado. La importación conserva el ID, el serial estable, el rol y los demás parámetros de conducción. En el descriptor sigue siendo suficiente declarar el ID y el serial.

Para iniciar Conversion, cada clase seleccionada necesita un interceptor compatible. Las referencias calibran la clase. La disponibilidad de un interceptor depende de los modelos instalados en la partida.

## Clases consolidadas y excepciones

`inputs/addon-identities.json` registra la clase aprobada junto al serial y al ID efectivo. Guarda una huella del contenido físico normalizado de CARP y CARPSIM y de las dimensiones de colisión de FCE. Los valores de clase y serial, el brazo de cámara, las pinturas, UV, texturas, normales y audio se excluyen de la huella. El orden de los paquetes y los cambios visuales que conservan las dimensiones de colisión mantienen la asignación.

`./build.sh --docker` usa una copia fija de este registro. Al terminar, devuelve al registro privado del equipo los IDs, categorías, huellas e historial antes de publicar la etiqueta local. Si otra compilación consolidó una clasificación distinta durante el proceso, el script detiene la publicación y conserva la decisión del registro.

El rol también queda vinculado a la identidad registrada. Publica un cambio de civil a policía o de policía a civil con un ID y un serial nuevos para mantener el historial de la variante anterior.

Si cambia la huella, el importador evalúa de nuevo el coche. Actualiza la huella aprobada cuando la evaluación sigue en la misma clase. Si propone una clase distinta, conserva la consolidada y marca `performanceAssessment.pending` en el manifiesto. El diagnóstico incluye la huella revisada. Verifica el coche en pista y, para aprobar la reclasificación, añade al descriptor privado un objeto con la clase, el motivo y la huella de esa evaluación. Sustituye el campo de ejemplo por `performanceAssessment.physics` del manifiesto de tu coche.

```json
{
  "classificationOverride": {
    "class": "B",
    "reason": "Los tiempos de frenada y vuelta revisados lo sitúan en B",
    "physicsSha256": "HUELLA_DE_LA_EVALUACION"
  }
}
```

Para un coche sin clase registrada puedes aplicar una excepción inicial con clase y motivo. Toda anulación que revise una clase consolidada o apruebe una huella física distinta exige la huella vigente. Una excepción inicial sin huella deja de aprobar cambios cuando se modifica la física. La clase aprobada permanece al retirar el descriptor de excepción y reinstalar el coche con el mismo serial. La huella física se vuelve a evaluar cuando cambia la preparación.

En una colección existente, consolida los datos del último manifiesto publicado antes de añadir coches o retocar la física. Utiliza el fichero `vehicle-addons.json` del paquete que corresponde a tus guardados.

```sh
python3 scripts/addon_identities.py --seed-manifest /ruta/al/vehicle-addons.json \
  --registry inputs/addon-identities.json --retain-classes
```

Para registros antiguos que solo conservan IDs, el primer uso conserva las clases de catálogo disponibles como punto de partida. Al migrar desde un manifiesto anterior que carece de huellas físicas, la primera compilación registra los parámetros presentes en ese momento. Los coches nuevos desde ese momento usan la estimación automática. Cada cambio de clase aprobado regenera solo el requisito de ese ID. Un desafío anterior con progreso previo continúa siendo elegible y Garage muestra ese crédito. Los desbloqueos, resultados nativos y concesiones obtenidas siguen registrados por ID.
