# Coches nuevos opcionales de NFS III

Los reemplazos HD y las altas pueden convivir en `inputs/addons/`. La
build prepara una copia fresca de la ISO y Modern Patch. Con el directorio
opcional ausente o vacío se conserva cualquier registro previo de IDs.

La [política automática de premios](addon-rewards.md) sustituye la antigua
asignación del pack. La sección histórica de este documento conserva la
evidencia de r9 y sus requisitos anteriores.

## Instalación

```sh
python3 -B scripts/prepare-new-car-addons.py /ruta/a/Development/NFS_CARS_TO_ADD
./build.sh --preview
```

Usa las dos entradas de disco de la sección de compilación del README. El
preparador copia 49 paquetes revisados, informa qué variante escogió y conserva
las descargas. No ejecuta instaladores. Cada alta contiene un `CAR.VIV` BIGF
con `car.fce` FCE3, `car00.tga` BGRA32 sin comprimir (256×256 o 512×512),
`carp.txt` y `fedata.eng`. Pueden acompañarlo las localizaciones y los bancos
nativos admitidos por el importador. Las fuentes de edición, Extended Lights y
los demás archivos ajenos a la carga quedan fuera. Descriptor de ejemplo

```json
{"schema":1,"type":"new-car","id":"x042","serial":160}
```

- `id` es el ID solicitado, de cuatro letras ASCII minúsculas o dígitos.
  La build lo conserva si está libre y aplica la resolución de colisiones
  descrita a continuación.
- `serial` es el número fijo de CARP entre 50 y 255 y la identidad permanente
  del paquete en la colección. Debe ser único entre las altas instaladas.
  Mantén el mismo serial al actualizar y evita reutilizar el serial de
  un coche retirado para otro modelo.
- La build conserva el rol de FEDATA. La clase de un addon nuevo se estima
  frente a referencias de fábrica y se consolida por serial. La clase efectiva
  genera el requisito. Se aceptan los descriptores antiguos con `reward` para
  importar su contenido. [Clasificación y excepciones](car-performance-classification.md)
- El importador avisa si `Car Classification(1)` de `carp.txt` o del
  `carpsim.txt` opcional falta, es ambigua o discrepa de FEDATA. Para la build
  sincroniza la clase efectiva en las copias derivadas del VIV. Conversion
  requiere que la clase del catálogo coincida con la que EA obtiene del CARP.

Para quitar un coche de una build, retira únicamente su subdirectorio de
`inputs/addons/` y vuelve a compilar. El siguiente paquete no arrastra el
modelo antiguo. Si instalas de nuevo el mismo ID, el perfil conserva el
desbloqueo que ya obtuvo. Los autores y licencias originales están en cada
descarga en `NFS_CARS_TO_ADD`. El preparador deja esos archivos junto al
paquete de origen. Los paquetes HD anteriores mantienen sus propios créditos.
[Formato de los recursos NFS III](https://github.com/AndyGura/tailslab/blob/main/resources/NFS3.md)

## IDs efectivos y registro de la colección

`inputs/addon-identities.json` conserva la relación entre serial e ID efectivo.
La ruta, el nombre de la carpeta, el hash del VIV y las texturas pueden cambiar.
Los IDs asignados se conservan incluso cuando el paquete se retira. Al
reinstalarlo con su serial anterior recupera el ID, los requisitos por ID y el
progreso guardado. El registro cubre los seriales 50–255 durante la vida de la
colección. Se mantienen el límite de 80 altas simultáneas y la comprobación
independiente de seriales duplicados.

La build respeta en primer lugar los coches de EA, los IDs reservados de
recompensas publicadas y las asignaciones previas, incluidas las de coches
ausentes. Un coche publicado conserva su ID reservado. Entre dos altas con el
mismo ID solicitado libre y sin asignaciones previas, tiene prioridad el serial
menor. Se reservan todos los IDs solicitados disponibles antes de asignar IDs
automáticos de la serie `z000`–`z999`. Por ejemplo, si los seriales 210 y 246
solicitan `a110`, el primero conserva `a110` y el segundo recibe el primer ID
libre de esa serie. El manifiesto `vehicle-addons.json` conserva por coche
`package`, `declaredId`, `effectiveId`, `serial` y el campo compatible `id`
con el valor efectivo. FEDATA, GUID, recursos, IPX, Garage y guardados usan
el ID efectivo.

Para migrar una colección creada antes del registro, compila una vez con
el catálogo anterior o inicializa las asignaciones **antes de añadir o
cambiar paquetes que puedan colisionar**. Utiliza el manifiesto de una build
anterior que corresponda a los guardados de la colección.

```sh
python3 -B scripts/addon_identities.py --seed-manifest /ruta/a/paquete/assets/game/vehicle-addons.json
```

Puedes repetir el comando con manifiestos históricos de la misma colección
para restaurar las reservas de paquetes ausentes. Se rechazan asignaciones
incompatibles con el registro existente. Conserva una copia privada del
registro junto a la colección y llévala a otros entornos de build. Dos
instalaciones con el mismo catálogo y registro producen el mismo mapeo.
Historiales independientes pueden reservar IDs distintos. Si se pierde el
registro, el manifiesto de una build recupera sus coches activos.

`./build.sh` actualiza el registro local al preparar los recursos. La build
Docker devuelve al mismo registro los IDs activos de la imagen antes de
aplicar la etiqueta local final. Requiere Python 3.11+ en el equipo de
compilación. El registro completo no se incorpora al paquete servido.
`inputs/` está ignorado por Git. Incluye el JSON en las copias privadas de
`rebuild-inputs` y exclúyelo de las limpiezas de previews, builds y cachés.
El archivo `addon-identities.lock` coordina las escrituras. Conserva el lock
mientras haya procesos de compilación activos.

## Imagen de carga opcional

Coloca `loading.qfs` junto a `addon.json` y `CAR.VIV` en
`inputs/addons/<paquete>/`. Usa un QFS RefPack con encabezado `10 FB`,
un SHPI `GIMX` y una sola imagen `back` de 640 × 480 píxeles en RGB565
(tipo `0x78`), sin datos anexos. Recompila la preview para incorporarla.

La build registra `loadingSlide` en la entrada del coche de
`vehicle-addons.json` y empaqueta `fedata/art/slides/addon-<id>.qfs`.
El juego obtiene `<id>` del GUID estable del coche seleccionado. El
serial de CARP y la posición del selector son independientes. El QFS
se verifica en el manifiesto de recursos y puede variar entre clientes
sin cambiar la huella IPX de simulación.

Para adaptar un ZIP privado anterior, extráelo en su propio directorio y
copia su imagen aprobada a `<paquete>/loading.qfs`. Copia únicamente el
directorio del addon a `inputs/addons/`. Conserva `CAR.VIV` y el descriptor.
El juego usa el mapa del circuito cuando el addon carece de imagen o el
flujo nativo de la modalidad selecciona el mapa. Los coches de EA conservan
sus rutas de imagen originales.

## Fronteras que se revisaron

| Capa | Comportamiento |
| --- | --- |
| Catálogo EA | Lista ordenada de descriptores en `0x554f70`, recorrida por `0x438bd0`. La capacidad estática de 50 estaba en la caché de descriptores de `0x439a50`, no en esa lista. El perfil amplía y reinicia esa reserva a 96. |
| Selector | `0x439d90` publica tablas de etiquetas, habilitación y colores. Se trasladan a almacenamiento propio y se mantienen los terminadores. `0x43a580` y `0x43a6c7` construyen y leen las cuatro categorías con la misma capacidad. Los números de etiqueta antiguos 0x7bd–0x7ee comparten el espacio con otros textos. Los productores 0x43a3c2 y 0x43a451 cuelgan del mismo resolver nativo, con un rango nuevo. La resolución del nombre largo `0x439250` usa el mismo límite de 96. |
| Identidad IPX | Se conserva el descriptor original de 16 bytes. El HOST y el navegador calculan la huella de recursos montados, incluidos VIV y la lista de IDs. Se rechaza al cliente incompatible al abrir IPX, antes de Start. El orden visible del selector puede cambiar al instalar o quitar un coche. |
| Mundo, gráficos y plazas | `0x473a70` marca el tráfico con el bit 4 de la configuración. Los coches de catálogo y los modelos de tráfico pueden tener el mismo número en `config+0x14`. El adaptador usa el rol para las consultas de recursos de la carrera y conserva la tabla original de tráfico `0x55cfb0`. Se conservan las plazas IPX y la arena de vehículos simultáneos. El selector nuevo no reserva coches de carrera ni dimensiona texturas, tráfico, IA o policía. |
| Guardado EA | Las estadísticas `.spc` mantienen sus 50 registros y su formato. Se omite la escritura SPC para GUID adicionales. El desbloqueo adicional va en `fedata/save/addon-unlocks.txt` por ID. Se guarda con el mismo perfil del navegador y una cola de persistencia verificada. |

Los requisitos, historial y concesiones de la implementación nueva se
documentan en [premios automáticos](addon-rewards.md). Las reglas de clase y
rol de EA siguen aplicándose en IPX.

## Reparto histórico del pack r9

Las primeras Single Race dan un premio distinto en cada circuito de la
primera tanda. Las demás introducen Expert, sentido inverso y espejo, lo
que permite repartir 44 premios entre circuitos y variantes nativas
sin depender de las pistas que se añadan en el futuro. Cinco coches
especiales se asocian a cinco hitos de EA. Los dos interceptores de
esa tanda siguen las dos ramas de Hot Pursuit. Se mantiene la misma
asignación con una instalación parcial.

| ID | Coche | Requisito |
| --- | --- | --- |
| `a001` | Datsun 240Z | Hometown, Normal, sentido normal, sin espejo |
| `a002` | Honda S2000 | Redrock Ridge, Normal, sentido normal, sin espejo |
| `a003` | Toyota Supra RZ | Atlantica, Normal, sentido normal, sin espejo |
| `a004` | Porsche 911 Carrera S | Rocky Pass, Normal, sentido normal, sin espejo |
| `a005` | Lamborghini Murcielago | Country Woods, Normal, sentido normal, sin espejo |
| `a006` | Aston Martin DBS | Lost Canyons, Normal, sentido normal, sin espejo |
| `a007` | Ferrari 456M GT HD | Aquatica, Normal, sentido normal, sin espejo |
| `a008` | Italdesign Nazca C2 HD | Summit, Normal, sentido normal, sin espejo |
| `a009` | Ferrari F50 | Premio EA El Niño (Knockout Expert) |
| `a010` | McLaren F1 | Premio EA Mercedes CLK-GTR (Tournament Expert) |
| `a011` | Lotus Elise GT1 | Hometown, Expert, sentido normal, sin espejo |
| `a012` | Ford GT40 | Redrock Ridge, Expert, sentido normal, sin espejo |
| `a013` | Ferrari F40 | Premio EA Jaguar XJR-15 (Tournament) |
| `a014` | Jaguar XJ220 | Atlantica, Expert, sentido normal, sin espejo |
| `a015` | Bugatti EB110 SS | Rocky Pass, Expert, sentido normal, sin espejo |
| `a016` | Koenigsegg CCX | Country Woods, Expert, sentido normal, sin espejo |
| `a017` | 360 Modena | Lost Canyons, Expert, sentido normal, sin espejo |
| `a018` | Aston Martin V12 Vanquish | Aquatica, Expert, sentido normal, sin espejo |
| `a019` | De Tomaso Mangusta | Summit, Expert, sentido normal, sin espejo |
| `a020` | De Tomaso Pantera | Hometown, Normal, inverso, sin espejo |
| `a021` | Delorean DMC-12 | Redrock Ridge, Normal, inverso, sin espejo |
| `a022` | Dodge Charger (The Fast And The Furious) | Atlantica, Normal, inverso, sin espejo |
| `a023` | Dodge Viper SRT10 | Rocky Pass, Normal, inverso, sin espejo |
| `a024` | Ferrari Enzo | Country Woods, Normal, inverso, sin espejo |
| `a025` | Ferrari Testarossa | Lost Canyons, Normal, inverso, sin espejo |
| `a026` | Ford Falcon EL | Aquatica, Normal, inverso, sin espejo |
| `a027` | Ford Thunderbird '00 | Summit, Normal, inverso, sin espejo |
| `a028` | Ford Thunderbird Tombstone | Hometown, Expert, inverso, sin espejo |
| `a029` | Gemballa F355 | Redrock Ridge, Expert, inverso, sin espejo |
| `a030` | HSV VT GTS | Atlantica, Expert, inverso, sin espejo |
| `a031` | Hennessey Venom 650R | Rocky Pass, Expert, inverso, sin espejo |
| `a032` | Hummer H2 | Country Woods, Expert, inverso, sin espejo |
| `a033` | Jaguar X100 HD | Lost Canyons, Expert, inverso, sin espejo |
| `a034` | Lamborghini 400 GT Flying Star II Concept | Aquatica, Expert, inverso, sin espejo |
| `a035` | Lamborghini Espada 400 GTE | Summit, Expert, inverso, sin espejo |
| `a036` | Lamborghini Miura P400 SV | Hometown, Normal, sentido normal, con espejo |
| `a037` | Lister Storm HD | Redrock Ridge, Normal, sentido normal, con espejo |
| `a038` | Lotus Esprit V8 | Atlantica, Normal, sentido normal, con espejo |
| `a039` | Maserati Merak | Rocky Pass, Normal, sentido normal, con espejo |
| `a040` | Maserati Shamal | Country Woods, Normal, sentido normal, con espejo |
| `a041` | Mercury Cougar Eliminator | Lost Canyons, Normal, sentido normal, con espejo |
| `a042` | Mosler MT900 | Aquatica, Normal, sentido normal, con espejo |
| `a043` | Spectre R42 HD | Summit, Normal, sentido normal, con espejo |
| `a044` | AM DB7 pursuit HD | Premio EA Diablo interceptor (Hot Pursuit como policía) |
| `a045` | Dodge Charger pursuit | Hometown, Expert, sentido normal, con espejo |
| `a046` | Dodge Viper GTS pursuit | Premio EA El Niño interceptor (Hot Pursuit como corredor) |
| `a047` | HSV VT GTS (Pursuit) | Redrock Ridge, Expert, sentido normal, con espejo |
| `a048` | Lamborghini Countach pursuit | Atlantica, Expert, sentido normal, con espejo |
| `a049` | Porsche pursuit | Rocky Pass, Expert, sentido normal, con espejo |

## Comprobaciones sin distribuir assets

```sh
python3 -B -m unittest discover -s tests -p 'test_*addons.py'
em++ -std=c++17 -Itests/fixtures/car_catalogue -Iinclude \
  -sENVIRONMENT=node -sFORCE_FILESYSTEM=1 tests/car_catalogue_rewards.cpp \
  -o /tmp/nfs-car-catalogue-test.js
node /tmp/nfs-car-catalogue-test.js
```

El test WASM ejecuta el adaptador de premios con clasificaciones sintéticas.
Comprueba dos victorias distintas, las exclusiones de IPX, Quit y vueltas
incompletas, la lectura del progreso escrito y la resolución de dos roles
que comparten el número de modelo 50.

En dos perfiles web aislados se usaron los atajos nativos de prueba MERC y
JAG. EA habilitó el Mercedes CLK-GTR o el Jaguar XJR-15 respectivamente.
Cada perfil desbloqueó solo un coche adicional, McLaren F1 o Ferrari F40.
Se cerró la página únicamente tras confirmar el guardado nativo y se comprobó
la disponibilidad al reabrir. También se leyó un guardado de prueba ya premiado.
El ensayo con atajos comprueba las marcas de premio y su persistencia.
La finalización natural de una campaña completa queda fuera de esta prueba.

## Resultado de la preview r7

Se compiló y ejecutó en macOS 26.7.3 ARM64, con Chromium 141 en loopback.
La preview LAN usa HTTPS y el cliente IPX mantiene MEMFS. One Player tiene
una variante de prueba persistente en un origen separado.

| Prueba | Resultado |
| --- | --- |
| Biblioteca real | 49 altas, 38 reemplazos de coches y 6 de circuitos. EA enumeró 65 descriptores, incluido el registro interno de Knockout. |
| Límites 49, 50 y 51 | El selector y la caché de EA publicaron y recorrieron los tres tamaños en la prueba de navegador. Se ajustó únicamente el conjunto de altas montado en la copia de prueba. |
| Carpeta opcional ausente o vacía | La preparación produjo manifiestos idénticos en ambos casos. Se compiló el paquete completo con la carpeta ausente y One Player enumeró los 16 descriptores originales. |
| Identidad y pista | Dos clientes IPX seleccionaron y vieron el Mosler MT900 `a042` en la entrada 51. El invitado lo condujo en Hometown. Ambos clientes y el HOST resolvieron el mismo coche. |
| Tráfico | Traffic Off y Original llegaron a GO. Con Original, el HOST registró dos pilotos y ocho coches de tráfico. Los coches de tráfico pasaron a activos y avanzaron en ambos clientes. |
| Catálogos incompatibles | El navegador mostró el aviso de incoherencia antes de abrir IPX cuando faltaba la huella o era distinta. El relay respondió 409 para los dos casos de admisión incompatibles. |
| Perfil aislado | MERC conservó el Mercedes y solo habilitó el McLaren F1. JAG conservó el Jaguar y solo habilitó el Ferrari F40. Ambos perfiles mantuvieron su progreso al reabrir. Retirar y volver a instalar el McLaren conservó su premio sin transferirlo. |

El primer fallo observado en carrera fue la búsqueda de `traffic/a042/car.viv`
desde `0x42c950`. En la revisión anterior el selector ya resolvía el Mosler,
pero el cargador clasificaba por número. La corrección usa el rol de la
configuración de EA al seleccionar la ruta del recurso. El mismo número 50
con rol de tráfico sigue usando la entrada original de la tabla de tráfico.

### Artefactos verificados

- Cliente IPX WASM
  `1d12cff92a744ec6a4e59b881287cef3a633069c4a3bf702a022e68fd4b3a1c4`
- One Player WASM
  `773718ca656353a919e1ea3e3d8af652efbe5e39eacf972582a9ccef0b43b043`
- HOST WASM
  `412c63076b93c78b84d9371605be82a109096f3ea656ebfe53a1e8414cf341e9`
- Datos de navegador
  `4d64bad214ab74505ab130c1a5589d2088ddc755563361ea5cc12e056d01b161`
- Huella del catálogo montado
  `193c8fa3185a186fc641952beb46fa0777393927b712c90cced35a346a1223a5`

La carpeta del paquete es `build/disc-20261129163748-24724/nfs3-macos-arm64`.
Sus comandos son `./service verify`, `./service status` y `./service stop`
en esa misma carpeta. La evidencia experimental está en
`local/catalogue-evidence/`, con los resultados `ipx-r7/`,
`ipx-r7-original/`, `solo-final-r7-merc/` y `solo-final-r7-jag/`.
Los servicios estables conservaron sus artefactos según la comparación
HTTP anterior y posterior a los ensayos.

See [automatic vehicle LODs](reviewed-vehicle-lods.md) for Blender policy, cache reuse and validation of the original High mesh.
