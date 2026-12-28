# Premios automáticos de coches adicionales

Coloca los paquetes compatibles en `inputs/addons/` y ejecuta `./build.sh`
o `./build.sh --preview`. Cada alta conserva su ID y serial permanentes.
El rol se toma de FEDATA y las altas se clasifican por prestaciones frente al
disco original. La receta genera `addon-rewards.tsv`
aunque no haya altas, para que One Player pueda registrar logros con el juego
base. Los descriptores antiguos se aceptan y reciben la política automática.

Los 49 IDs publicados toman sus condiciones del
[catálogo de referencia d1f8075](../scripts/policies/addon-rewards-d1f8075.json).
El empaquetador rechaza reutilizar esos IDs para otros modelos o renumerar
un modelo publicado. El ID de cuatro caracteres es permanente y se declara
en el manifiesto del addon. El importador conserva también el serial y el
GUID nativo. Una reclasificación física aprobada sustituye únicamente el
requisito de ese ID. El historial anterior se conserva y los perfiles que
habían avanzado pueden completar el desafío previo. La fecha y el orden
del catálogo no intervienen en la asignación.
[Clasificación y clases consolidadas](car-performance-classification.md)

Las altas que todavía no figuran en la referencia obtienen dos condiciones
por su ID, con objetivos apropiados para su categoría y rol. Dos máscaras
de circuitos y dos máscaras de variantes codifican cada ID sin depender
de los demás coches. Una de las máscaras incluye Hometown y la otra lo
excluye. Los ocho circuitos de la política nueva están disponibles en el
juego base.

La clase A exige dos circuitos distintos por cláusula. Cuando el sorteo
original solo ofrece uno, se añade exactamente un circuito del juego base:
Redrock Ridge junto a Hometown en la primera máscara, o el siguiente
circuito en la segunda (de Summit se vuelve a Redrock Ridge). Así el
circuito original sigue siendo obligatorio y los resultados que ya
constaban en el historial conservan su crédito. Solo cambian las
cláusulas inalcanzables y se mantienen los umbrales de A. Los premios
concedidos se conservan por ID, aunque dos coches compartan un requisito.
El empaquetador conserva el formato de manifiesto que entienden los
ejecutables anteriores.

El cambio histórico de la asignación manual de r9 a las
[plantillas dinámicas v1](../scripts/policies/addon-rewards-v1.json) sustituyó
los requisitos de los dos modelos aunque ambos conservaron sus IDs. r9
pedía Redrock Ridge para el Honda S2000 (`a002`) y Atlantica para el Toyota
Supra RZ (`a003`). En d1f8075, el Honda requiere terminar entre los cuatro
primeros en Hometown y el Supra requiere completar un Knockout. La
recompilación de d1f8075 con el mismo catálogo y en orden inverso reprodujo
el manifiesto publicado byte por byte.

En la política v1 histórica, las clases C y B tienen objetivos de posiciones, fases o cuotas.
Los A civiles piden tres podios Expert en circuitos diferentes y al
menos una victoria Expert. Sus tramos superiores incorporan variantes
o hitos de campaña. Los A policiales piden entre cinco y nueve cuotas.
Las pruebas de circuito nombradas se limitan a los ocho circuitos iniciales,
y las variantes de sentido/espejo se usan en Single Race. Top Cop y
Most Wanted incluyen el acceso nativo a Empire City vía Knockout.
El Pursuit Corvette original permite alcanzar las cuotas desde el inicio.

El observador lee la clasificación nativa después de `455c10`, verifica
identidad local y último cruce de meta, y reconoce las ramas de cuota, huida
y premio del ejecutable Modern. El evaluador cuenta circuitos distintos y
concede todos los IDs que satisfacen la misma condición. Los premios EA
siguen su flujo original. El cliente temporal de IPX conserva elegibilidad
por clase y rol y su perfil se mantiene en MEMFS.

El archivo auxiliar `fedata/save/addon-career.txt` reúne resultados,
concesiones permanentes y procedencia de los logros heredados de EA.
Al restaurar un perfil, se importan también los IDs de `addon-unlocks.txt`.
Se reevalúan todos los coches instalados, incluidos los añadidos a una
colección después de haber jugado. Las marcas de cuota antiguas carecen de
dificultad y variante. Las victorias antiguas sin historial no se deducen
de los récords. Los formatos y rutas de los guardados nativos de EA se
conservan. Se reutilizan las transacciones y la exclusión IDBFS existentes.

El [Garaje de One Player](addon-garage.md) muestra el requisito, el número
de circuitos distintos, las variantes de sentido y espejo admitidas, y el
progreso para cada coche adicional instalado. **Player Car** muestra primero los
coches elegibles y agrupa los deshabilitados al final. Cada grupo mantiene
el orden relativo de EA. Al volver al menú tras un premio, la lista usa
la elegibilidad recalculada por EA con los filtros activos de clase, rol
y modalidad. La fila visible se traduce al índice nativo al seleccionar.
IPX conserva el orden anterior. El aviso de concesión agrupa los coches
recién ganados y el estado de guardado existente confirma la transacción.

## Pruebas de generación y resultados de prueba

```sh
python3 -B -m unittest discover -s tests -p 'test_addon_rewards.py'
. .build-tools/emsdk/emsdk_env.sh
export EM_CACHE="$PWD/local/dedicated-ipx/emscripten-cache"
fixture_dir=$(mktemp -d)
em++ -std=c++17 -Itests/fixtures/car_catalogue -Iinclude \
  -sENVIRONMENT=node -sFORCE_FILESYSTEM=1 tests/addon_career.cpp \
  -o "$fixture_dir/addon-career-test.js"
node "$fixture_dir/addon-career-test.js"
node tests/addon_rewards_persistence.cjs
```

La matriz cubre 0, 1, 10, 49 y 80 altas y seis colecciones extremas de
80 coches, una por cada combinación de clase y rol. También compara
reordenación, retirada, reinstalación y requisitos compartidos.
La prueba exhaustiva recorre los 1.679.616 IDs sintácticos por categoría y
rol. Comprueba que cada cláusula tenga suficientes circuitos, que las
cláusulas previas alcanzables se conserven y que se mantenga la progresión
de C a A. El fixture de carrera cubre también el progreso y los premios
al pasar del manifiesto anterior al corregido, volver y reinstalar.
`./build.sh --preview` produjo los paquetes completos de **0, 1, 10, 49
y 80 altas**, con One Player persistente y cliente IPX temporal.
`service verify` comprobó los archivos de cada paquete. Los cinco
manifiestos se reprodujeron byte por byte y los coches compartidos
conservaron sus requisitos. Los conjuntos de 1 y 10 son subconjuntos de
la colección real de 49.

El test WASM usa una tabla de clasificación de prueba con el jugador en
una plaza distinta de su identidad de roster. Cubre vueltas incompletas,
Quit, IPX, parrilla pequeña, mejor posición, avance de Knockout y
concesión simultánea de `a003` y `a026`. También comprueba historial sin
coches, retirada, reinstalación, migración, retroactividad y deduplicación.
Los fixtures de Hot Pursuit comprobaron la cuota en un circuito concreto,
el conteo de circuitos distintos, la huida como corredor y dos trofeos
Expert de campaña con sus requisitos de clasificación. Las concesiones
se recuperaron del archivo auxiliar y los valores de las tres marcas
nativas de EA conservaron sus bytes. En el PE Modern, `0x44e397` exige
rol policial y cuota cumplida. `0x44e41b` exige rol de corredor, primer
puesto y ausencia del estado de arresto. Las ramas de trofeo escriben
las marcas de EA con sus condiciones originales.
El test de almacenamiento confirma la recuperación de ambas concesiones
al reabrir, el rechazo de un ID duplicado y los bytes originales de
`config.dat`. Los tests usan perfiles desechables y dobles de prueba.

En Chromium 141, los paquetes de una y diez altas llegaron al menú de
One Player. El catálogo nativo enumeró 17 y 26 descriptores y todas las
altas empezaron bloqueadas. Un perfil aislado con un desbloqueo legado
de `a001` y un resultado de Knockout de prueba restauró `a001` con una
alta. Al reabrir con diez altas, `a001` pasó de la posición 3 a la 4 y
siguió disponible. El historial concedió retroactivamente `a003` en la
posición 22. Al reabrir con cero altas se conservaron las dos concesiones
en el historial. Al restaurar el catálogo de diez, ambas volvieron a
estar habilitadas en el selector nativo. Este ensayo usó fixtures para
el resultado y la marca legada.

En dos ventanas de Safari unidas a la misma sala IPX aislada, el
selector nativo habilitó los 43 civiles en Single Race y los seis
interceptores en Hot Pursuit. Se seleccionaron `a047` y `a049` desde
ambas ventanas en Hot Pursuit. La comprobación terminó en el lobby.

## Conducción automática en pruebas

La auditoría del ejecutable de EA y el ejecutable Modern 1.6.1 encontró
dos rutas relevantes. La IA de los rivales usa un despachador y una
actualización del vehículo propios. La asistencia del jugador calcula
aceleración y frenado, mientras el giro sigue saliendo del mando. El port
mantiene el flujo normal de One Player y la build pública carece de un
interruptor de piloto automático.

| Dirección virtual | Comportamiento comprobado |
| --- | --- |
| `0x42c40f`, `0x42c46f`–`0x42c4ba` | EA instala `0x431430` en `coche+0x600` para el control local. Con el bit `0x02` de `coche+0x200` instala el control de IA `0x409c00` para rivales normales y otra rutina de actualización en `coche+0x608`. |
| `0x4ae4d5`–`0x4ae592` | Con el mismo bit activo, la actualización del jugador también deriva a `0x4088f0`. La ruta de conducción del jugador en marcha usa `0x4ad7a3`. El bit afecta a la simulación además del origen de los mandos. |
| `0x4a9d02`–`0x4a9d22`, `0x4a83d3` | La rama de asistencia usa la geometría del trazado y la velocidad para calcular acelerador y freno en `coche+0x508/+0x509`. El error angular suavizado de `coche+0x214` se usa para regular la velocidad. |
| `0x431486`, `0x4aa339`–`0x4aa3d1`, `0x4ad32a` | El mando local alimenta `coche+0x518`, que se convierte en el giro aplicado de `coche+0x51c`. La asistencia anterior conserva esta ruta. |
| `0x431438`–`0x43145c`, `0x405818`–`0x405830`, `0x4056e4` | El control del jugador llama a una máquina de estados de EA que puede activar el bit de IA durante una maniobra temporal y después retirarlo. La trayectoria y la salida de esa maniobra dependen de su estado nativo. |

Para repetir la auditoría, usar los PE de `original-data/nfs3.exe` y
`modern-data/nfs3.exe` que prepara `build.sh`. Identificar cada ejecutable
por SHA-256 y contrastar las direcciones por firma de bytes antes de
consultar el C++ traducido. Las firmas de entrada `53 51 52 55 89 e5 89 c2`
en `0x409c00` y `53 51 52 56 57 55 89 e5 81 ec 7c 00 00 00` en
`0x4a83d3`, además de la lectura `db 80 1c 05 00 00` del giro en
`0x4ad32a`, se comprobaron por separado en ambos PE.

Trasladar el piloto de un rival cambiaría la física aplicada al coche
local. Completar la asistencia del jugador exigiría añadir un controlador
de dirección. Para comprobar premios se sigue usando el flujo nativo de
menús y controles en un perfil de prueba `/nfs3-storage-test-*`. La
evidencia debe incluir la clasificación final de EA, el aviso de
concesión y la transacción de guardado confirmada. La reapertura debe
restaurar el mismo perfil y permitir seleccionar el coche concedido.

En Safari, una carrera nativa de dos vueltas en Hometown con el Diablo SV
original registró la quinta posición de ocho y `4:32.00`. La transacción de
revisión 9 guardó `addon-career.txt`. Tras cerrar la pestaña y reabrir el
mismo perfil temporal con 0, 80 y 49 coches adicionales, los tres
catálogos restauraron el mismo registro `F 0 0 0 0 5` y mantuvieron
bloqueados los coches adicionales instalados. El ensayo cubre la
persistencia del historial y la condición de posición.

## Aceptación manual en Safari

El 30 de noviembre de 2026, el usuario confirmó que terminó **6.º** en
una carrera real de **One Player → Knockout** en la preview de 49 altas.
La ronda completó el logro compartido por **Toyota Supra RZ** (`a003`)
y **Ford Falcon GT** (`a026`). El usuario confirmó que ambos coches
siguieron disponibles después de cerrar y reabrir Safari con el mismo
perfil de prueba. El umbral de la primera ronda es **7.º de ocho**.

En el PE Modern verificado, `0x455140` selecciona al último participante
que sigue en competición y `0x455189` lo marca eliminado. Para una ronda
anterior a Empire City, el resumen de EA distingue ese estado en
`0x44ea09`. El observador lee la tabla nativa después de esa resolución y
exige posición anterior a la última, vueltas completas, cruce de meta y
estado de finalización nativo. El fixture prueba también que una fila
marcada como eliminada queda excluida aunque figure séptima.

## Verificación del selector en la preview final

El perfil limpio llevó los nueve coches habilitados de Single Race a las
primeras filas. En el perfil que restauró el logro compartido, el Ford
Falcon GT y el Toyota Supra RZ subieron al grupo disponible. Seleccionar
sus filas devolvió los índices EA 21 y 54, respectivamente. Las filas
bloqueadas conservaron su estado. El fixture WASM comprobó la
actualización en memoria al cambiar la elegibilidad nativa, la traducción
en ambos sentidos de las 96 filas y el caso sin ordenación en IPX.
Knockout aplicó la restricción Class B y actualizó la lista al pasar a
Class C. Hot Pursuit permitió seleccionar el Pursuit Corvette original
y mantuvo bloqueados los interceptores sin premio.

Dos ventanas de Safari crearon y se unieron a una sala de la preview
dedicada. Los 65 registros mantuvieron índice, ID, GUID, rol y
elegibilidad respecto a la preview anterior en Single Race y Hot Pursuit.
Las ventanas permitieron seleccionar `a047` y `a049` en sus posiciones
nativas. Las comprobaciones del selector terminaron en el menú.

`./build.sh --preview` completó la compilación de One Player e IPX y
`service verify` confirmó los 1106 archivos del paquete. Los manifiestos
de recursos, vehículos, catálogo y requisitos coinciden byte por byte
con la preview que recibió la aceptación manual. El paquete incluye 49
altas y 38 reemplazos HD. La preview final usa su propio origen para el
perfil de prueba. El perfil manual sigue en el origen de la prueba
anterior. El relay IPX de esta preview de menú funciona con la voz
desactivada. El paquete conserva los componentes de LiveKit.

## Integración en port-web

La receta normal `./build.sh` genera One Player, el cliente IPX y el HOST
dedicado desde el mismo árbol de recursos. Ejecuta `./service verify` en
el directorio del paquete para comprobar los hashes de la distribución.
El despliegue conserva el origen y el perfil persistente de One Player,
así como el servicio de voz LiveKit de las salas IPX.

La aceptación real corresponde al avance en Knockout. Las ramas de
victoria Expert, títulos y Hot Pursuit se cubrieron con fixtures.
La deuda de temporización permanece como investigación independiente.

[One Player](http://127.0.0.1:8001/nfs3hp.html) ·
[IPX con LiveKit](http://127.0.0.1:8074/nfs3hp.html)
