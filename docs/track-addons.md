# Circuitos HD de NFS_TRACKS_UPDATE

La colección contiene seis reemplazos para IDs de EA. El modo, las reglas de desbloqueo y los nombres vienen del catálogo original.

| ID | Circuito | Recursos aplicados | Tamaño máximo en el paquete |
| --- | --- | --- | --- |
| `trk000` | Hometown | `tr000.qfs`, `tr001.qfs`, `sky.fsh` | 512×512 en terreno y objetos, 256×256 en cielo |
| `trk001` | Redrock Ridge | `tr010.qfs`, `tr011.qfs`, `sky.fsh` | 256×256 |
| `trk002` | Atlantica | `tr020.qfs`, `tr021.qfs`, `sky.fsh` | 256×256 |
| `trk005` | Lost Canyons | `tr050.qfs`, `tr051.qfs`, `sky.fsh` | 256×256 |
| `trk007` | Summit | `tr070.qfs`, `tr071.qfs`, `sky.fsh` | 256×256 |
| `trk008` | Empire City | `tr080.qfs`, `tr081.qfs`, `sky.fsh` | 256×256 |

El QFS terminado en `0` es la variante normal y el terminado en `1` la variante espejo. Algunas variantes espejo cambian el orden de la tabla SHPI. El importador conserva el orden de EA y selecciona cada imagen por su nombre de cuatro bytes. En Summit hay cuatro nombres repetidos en las dos variantes y se aceptan porque sus posiciones coinciden con las originales. Se mantienen los píxeles y las dimensiones que aporta el mod. Los cinco ports de Rider66 incluyen texturas ya reducidas a 256×256 por el conversor. La receta usa los archivos convertidos a NFS III que se han aportado localmente. [Conversión de Atlantica](https://www.nfsaddons.com/downloads/nfshp/tracks/8438/atlantica-hd-texture-pack.html) · [Formato SHPI](https://github.com/AndyGura/nfs-resources-converter/blob/main/resources/NFS3.md)

## Material excluido

- **Hometown.** El `tr00.frd` del mod cambia vértices, particiones y objetos. Se conserva el FRD original íntegro. Cada QFS de 16 bits conserva las 176 entradas de EA. Las entradas adicionales `0176` y `0177` se excluyen porque el FRD original no las referencia. Las variantes `tr000_8.qfs` y `tr001_8.qfs` corresponden a la ruta de 8 bits y conservan la versión original instalada. Se excluye `tr00.frd.settings.t3ed`. Las variantes de `3tr00*.hrz`, `tr00.col`, `tr00.ccm`, `simhts.dat`, `speeds*.bin`, `tut00*.bin` y `tr000*.can` suministradas eran idénticas a los originales preparados y se dejan en su sitio. [Hometown HD, de 3DSchuminator](https://www.nfsaddons.com/downloads/nfshp/tracks/9643/hometown-hd-textures-some-geometry-fix.html)
- **Redrock Ridge, Atlantica, Lost Canyons, Summit y Empire City.** Texturas originales de edwardgeo, conversión a NFS III de Rider66. Los README de High Stakes describen la instalación de sus ediciones para NFS IV. Esta receta solo monta los archivos de las conversiones a NFS III y usa Modern Patch 1.6.1. No modifica ajustes globales de juego ni instala un parche de NFS IV. [Paquetes y créditos](https://www.nfsaddons.com/downloads/nfshp/tracks/)
- **Altas.** Para crear una entrada nueva, usa un paquete en [`inputs/tracks/`](custom-tracks.md). Los reemplazos instalados en `inputs/addons/` mantienen el ID, el índice de EA y su historial. No ocupan plazas adicionales. Dos reemplazos para el mismo ID detienen la preparación.

## Instalación y retirada

Desde el checkout que ya contiene el importador de vehículos, ejecuta
`python3 -B scripts/prepare-track-addons.py /ruta/a/Development/NFS_TRACKS_UPDATE`
y `./build.sh --preview`. El preparador conserva las carpetas de vehículos que
ya estén en `inputs/addons/`. Para retirar un circuito, saca su carpeta
`inputs/addons/track-trkNNN/` y recompila. Cada ejecución prepara un árbol
nuevo desde la ISO y el Modern Patch.

Para preparar manualmente un reemplazo de Hometown, usa esta estructura.

```text
inputs/addons/track-trk000/
  addon.json
  tr000.qfs
  tr001.qfs
  sky.fsh
```

Contenido completo de `addon.json`.

```json
{
  "schema": 1,
  "type": "replace-track",
  "target": "trk000"
}
```

Usa el ID de EA del circuito que quieres actualizar en `target`. Los QFS y FSH compatibles van junto al manifiesto. Basta con suministrar el archivo visual que quieras sustituir. Copia el mismo árbol privado `inputs/addons/` al clon de macOS o al clon que ejecutará `./build.sh --docker`. El importador deja una copia de las texturas originales para el catálogo de simulación y el HOST dedicado. Los clientes muestran el reemplazo HD y la revisión IPX del circuito original conserva sus hashes de recursos EA.

Actualizar los archivos visuales no cambia el ID, los récords ni las condiciones originales de desbloqueo. Si un archivo cambia la geometría, instálalo como circuito adicional independiente.
