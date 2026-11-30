# Coches nuevos opcionales de NFS III

Los reemplazos HD y las altas pueden convivir en `inputs/addons/`. En este
experimento la base de código es `fc50cf649e6b354e12ae5e18f7c4bd8e21821ce7`
de `port-web`. Los cambios viven en un checkout separado. La receta siempre
prepara una copia fresca de la ISO y Modern Patch. Con el directorio opcional
ausente o vacío no se activa el perfil de catálogo ampliado.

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
los demás archivos ajenos a la carga quedan fuera. Los tres campos adicionales
del descriptor `{"schema":1,"type":"new-car","id":"x042","serial":160,"reward":"win:0:0:0:0"}`
son obligatorios.

- `id` son cuatro letras ASCII minúsculas o dígitos. Debe ser único y distinto
  de un ID de EA. El importador lo incorpora a la ruta, a FEDATA y al GUID de
  16 bytes que usa EA. El GUID es `NFS3WEBADDON` seguido del ID.
- `serial` es el número fijo de CARP en el rango 50–255. El preparador de
  esta colección asigna 64–112 en una tabla explícita. Se comprueba que las
  altas instaladas no se repiten. Quitar un coche no altera los demás.
- `reward` admite `win:pista:nivel:sentido:espejo` y
  `ea:1`, `ea:2`, `ea:4`, `ea:8`, `ea:16`. El primer formato exige una
  victoria de One Player Single Race. Nivel 0 es Normal y 1 Expert. Sentido
  0 es normal y 1 inverso. Espejo 0 está desactivado y 1 activado. Los índices
  0–7 son Hometown, Redrock Ridge, Atlantica, Rocky Pass, Country Woods,
  Lost Canyons, Aquatica y Summit. El segundo formato observa uno de los
  cinco premios originales de coche.

Para quitar un coche de una build, retira únicamente su subdirectorio de
`inputs/addons/` y vuelve a compilar. El siguiente paquete no arrastra el
modelo antiguo. Si instalas de nuevo el mismo ID, el perfil conserva el
desbloqueo que ya obtuvo. Los autores y licencias originales están en cada
descarga en `NFS_CARS_TO_ADD`. El preparador deja esos archivos junto al
paquete de origen. Los paquetes HD anteriores mantienen sus propios créditos.
[Formato de los recursos NFS III](https://github.com/AndyGura/tailslab/blob/main/resources/NFS3.md)

## Fronteras que se revisaron

| Capa | Comportamiento |
| --- | --- |
| Catálogo EA | Lista ordenada de descriptores en `0x554f70`, recorrida por `0x438bd0`. La capacidad estática de 50 estaba en la caché de descriptores de `0x439a50`, no en esa lista. El perfil amplía y reinicia esa reserva a 96. |
| Selector | `0x439d90` publica tablas de etiquetas, habilitación y colores. Se trasladan a almacenamiento propio y se mantienen los terminadores. `0x43a580` y `0x43a6c7` construyen y leen las cuatro categorías con la misma capacidad. Los números de etiqueta antiguos 0x7bd–0x7ee comparten el espacio con otros textos. Los productores 0x43a3c2 y 0x43a451 cuelgan del mismo resolver nativo, con un rango nuevo. La resolución del nombre largo `0x439250` usa el mismo límite de 96. |
| Identidad IPX | Se conserva el descriptor original de 16 bytes. El HOST y el navegador calculan la huella de recursos montados, incluidos VIV y la lista de IDs. Se rechaza al cliente incompatible al abrir IPX, antes de Start. El orden visible del selector puede cambiar al instalar o quitar un coche. |
| Mundo, gráficos y plazas | `0x473a70` marca el tráfico con el bit 4 de la configuración. Los coches de catálogo y los modelos de tráfico pueden tener el mismo número en `config+0x14`. El adaptador usa el rol para las consultas de recursos de la carrera y conserva la tabla original de tráfico `0x55cfb0`. Se conservan las plazas IPX y la arena de vehículos simultáneos. El selector nuevo no reserva coches de carrera ni dimensiona texturas, tráfico, IA o policía. |
| Guardado EA | Las estadísticas `.spc` mantienen sus 50 registros y su formato. Se omite la escritura SPC para GUID adicionales. El desbloqueo adicional va en `fedata/save/addon-unlocks.txt` por ID. Se guarda con el mismo perfil del navegador y una cola de persistencia verificada. |

En One Player, un perfil nuevo ve las altas bloqueadas. Tras clasificar una
Single Race original, el adaptador toma el primer resultado de EA justo
después de `0x455c10` en `0x44e1ca`, comprueba
que corresponde al jugador local, que se registraron la última vuelta y
el tick de llegada, y que la carrera terminó normalmente. Entonces escribe
el premio de esa variante. Los premios de carrera obtenidos antes
de instalar el add-on solo se heredan si EA conservó la marca de premio
`ea:` correspondiente. Las victorias antiguas no se infieren de los récords
de vuelta. Una marca de premio puede proceder de la campaña EA o de uno de
sus propios atajos.

En el lobby IPX, los coches extras instalados se pueden elegir sin un
desbloqueo de One Player. Se siguen aplicando clase y rol. Elegirlos en IPX
no guarda ningún ID como premio.

## Reparto del pack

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
