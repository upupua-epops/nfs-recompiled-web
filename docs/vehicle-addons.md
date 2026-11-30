# Reemplazos de vehículos de la colección Update_models

La colección incorpora **38 IDs existentes**. El ID es la ruta bajo `gamedata/carmodel/`. Los números de tráfico y policía pertenecen a espacios distintos. El selector sigue leyendo los mismos IDs, roles, clases y requisitos de desbloqueo de EA. El modo determina cuáles muestra.

Cada fila de esta tabla aporta `CAR.VIV`. La receta conserva el `car00.tga` de **512×512**, la geometría FCE3 completa con sus niveles de detalle y colisión, los colores, `carp.txt` y los bancos suministrados. El manifiesto generado `assets/game/vehicle-addons.json` enumera los miembros y recursos preparados por ID.

| ID | Vehículo | Paquete o variante |
| --- | --- | --- |
| `amd7` | Aston Martin DB7 | AM DB7 HD |
| `corv` | Chevrolet Corvette C5 | Chevrolet Corvette C5 HD, `CORV` |
| `vcop` | Corvette C5 interceptor | Chevrolet Corvette C5 HD, `VCOP` |
| `elni` | El Niño | El Niño HD, `ELNI` |
| `peln` | El Niño interceptor | El Niño HD, `PELN` |
| `f355` | Ferrari 355 F1 Spider | Ferrari 355 F1 Spider HD |
| `fm50` | Ferrari 550 Maranello | Ferrari 550 Maranello HD, archivo instalado `CAR.VIV` |
| `scig` | Italdesign Scighera | Italdesign Scighera HD, archivo instalado `CAR.VIV` |
| `jxjr` | Jaguar XJR-15 | Jaguar XJR-15 HD |
| `jxk8` | Jaguar XK8 | Jaguar XK8 HD, archivo instalado `CAR.VIV` |
| `cout` | Lamborghini Countach 25th | Lamborghini Countach HD |
| `diab` | Lamborghini Diablo SV | Lamborghini Diablo SV HD, `DIAB` |
| `lcop` | Lamborghini Diablo SV interceptor | Lamborghini Diablo SV HD, `LCOP` |
| `merc` | Mercedes-Benz CLK-GTR | Mercedes-Benz CLK-GTR HD, `Standard` |
| `sl60` | Mercedes-Benz SL600 | Mercedes-Benz SL600 HD |

| ID | Vehículo del HD Traffic Pack | ID | Vehículo del HD Traffic Pack |
| --- | --- | --- | --- |
| `traffic/0000` | Mercedes-Benz Unimog | `traffic/0009` | Mazda Miata |
| `traffic/0001` | Audi 100 | `traffic/0010` | Ford Mustang |
| `traffic/0002` | BMW 540i | `traffic/0011` | Peugeot Boxer |
| `traffic/0003` | Jeep Grand Cherokee | `traffic/0012` | Land Rover Discovery |
| `traffic/0004` | Plymouth Hemi ’Cuda | `traffic/0013` | GMC B-Series Bus |
| `traffic/0005` | Chevrolet G30 Cutaway | `traffic/0014` | Chevrolet Caprice |
| `traffic/0006` | Ford F-150 | `traffic/0015` | Chevrolet K-10 |
| `traffic/0007` | Toyota Land Cruiser FJ55 | `traffic/0016` | Volvo 850 |
| `traffic/0008` | Mercedes-Benz SL500 | | |

| ID | Vehículo del HQ Police Pack |
| --- | --- |
| `traffic/pursuit/0000` | Ford Crown Victoria |
| `traffic/pursuit/0001` | Lamborghini Diablo SV |
| `traffic/pursuit/0002` | Eagle Talon |
| `traffic/pursuit/0003` | Ford Falcon EL |
| `traffic/pursuit/0004` | Land Rover Discovery |
| `traffic/pursuit/0005` | Chevrolet Corvette C5 |

## Complementos y alternativas

- Se aplican las dos imágenes de carga de El Niño y la imagen de carga y las trece imágenes de Showcase de Scighera. `SCIG/faildash.qfs` es un salpicadero alternativo. El que se instala es `dash.qfs`, dentro de `CAR.VIV`.
- `CAR2.VIV` en Ferrari 550, Jaguar XK8, Scighera y patrulla `0003` es una alternativa que el `switch.bat` intercambia con el archivo instalado. Se seleccionó `CAR.VIV` en los cuatro casos. Conserva los archivos originales de descarga para poder elegir otra variante al preparar el paquete.
- `Standard` de CLK-GTR aparece dos veces con bytes idénticos. La variante `Race`, sus dos árboles y sus QFS alternativos corresponden a la librea adicional. Se conserva la versión `Standard` de la colección. [Ficha de CLK-GTR](https://www.nfsaddons.com/downloads/nfshp/cars/mercedes-benz/6767/mercedes-benz-mercedes-benz-clk-gtr.html)
- HQ Police Pack aporta la población de patrullas. El `TRAFFIC/PURSUIT/0001/CAR.VIV` de Diablo es idéntico al `0001` del pack. Las carpetas `Extra` de Diablo y Corvette reemplazan las mismas plazas con otras libreas. `Legacy` contiene una revisión anterior del pack y sus propios bancos para algunas variantes. Cada ruta excluida se imprime al preparar los inputs. [HQ Police Pack](https://www.nfsaddons.com/downloads/nfshp/cars/pursuitcars/8059/pursuitcars-hq-police-pack-replacement.html)
- El Corvette `WALM` es un pace car adicional cuyo ID no existe en el catálogo de la ISO verificada. Sus `CAR.VIV`, bancos `.BNK` y locuciones `IPSPCH*.VIV` quedan fuera con un diagnóstico. En un paquete manual se admiten junto al VIV los bancos de daños externos `cardese.bnk`, `cardess.bnk`, `mandese.bnk`, `mandess.bnk` y las locuciones `ipspch{e,s,f,g,i}.viv` para IDs existentes.
- `fedata.<idioma>` conserva la cabecera de identidad de EA y los nombres de marca y modelo. Incorpora las valoraciones, ficha y nombres de colores de la variante. El archivo de respaldo `bfedata.spa` de Jaguar XJR-15 y `traffic/0015/fedata.spa` sin entrada original quedan identificados en el manifiesto. [Campos del FEDATA v9](https://github.com/AndyGura/tailslab/blob/main/resources/NFS3.md#nfs3carfedata)
- Los archivos `carm.fce`, `carpsim.txt`, `cargar.tga` y demás miembros jugables aportados se conservan incluso cuando el ejecutable probado no usa ese nombre para la ruta ensayada. `cargar.tga` es la variante de compatibilidad de 256×256. La textura de carrera se toma de `car00.tga`.
- La colección no incluye el parche Extended Lights ni sus posibles fuentes de edición en la build. El motor y su ruta de luces siguen siendo los de la base. En caso de aportar otra variante del mismo ID, retira primero el paquete anterior. Los duplicados con ambos presentes detienen la build.

El servicio dedicado coteja la huella de los recursos de vehículos montados en ambos procesos antes de IPX. La huella incluye los VIV completos, los bancos de cada ID y el `nfs3.ini` preparado. Dos participantes deben usar el mismo conjunto aunque solo difiera una textura. La configuración de addons activa `AllowHugeTextures` y aumenta `OwnHeapLimitMb` de 32 a 64 porque la carga nativa de 48 vehículos agotó sus reservas a 32 en el registro número 37. El perfil WASM con addons reserva 96 MiB de mappings dinámicos para conservar los 32 MiB de margen del port además del heap de EA. Sin addons se usan el heap y la arena originales.
