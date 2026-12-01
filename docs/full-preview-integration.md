# Integración de Garage, controles web, Xbox y voz automática

La base `2b29f4a` ya contiene la política de recompensas por ID para 0–80
altas, la migración y el historial independiente de partidas. Esta integración
incorpora el Garaje y sus avisos nativos, las asignaciones web, el mando Xbox y
la conexión automática de voz. Las configuraciones, los índices del catálogo
de EA, la elegibilidad en IPX y el almacenamiento nativo siguen sus rutas
existentes. IPX dedicado conserva su perfil temporal.

- [Premios y aceptación manual de Knockout](addon-rewards.md#aceptación-manual-en-safari)
- [Garage y avisos](addon-garage.md)
- [Atajos web](web-controls.md)
- [Mando Xbox y prueba física](xbox-controller.md)
- [LiveKit en salas IPX](dedicated-ipx-livekit.md)

## Fallo heredado de la suite

En `2b29f4a`, `test_netipx_livekit_room-lifecycle.cjs` falla después de
que un jugador salga de la primera sala e intente incorporarse a la segunda.
La traza base contiene `room-join-response` con secuencia 1, solicitada 7 y
`matched: false`. El fixture envía después el valor 2 del estado nativo al
invitado. El relay lo interpreta como anuncio del nuevo creador, publica
`room-owner-migrated` y la aserción acaba leyendo `matched` de ese evento,
que carece de ese campo. El fixture usa ahora el valor 1 para el invitado,
tanto antes como después de aceptar su Join. Se mantienen la prueba de
secuencia, la separación de salas y la comprobación de la pertenencia de voz.
La corrección del fixture no cambia el relay operativo.

## Reproducción y alcance

La receta del [README](../README.md) prepara One Player y el cliente y HOST
IPX a partir de los originales del usuario. `./service verify` comprueba el
inventario del paquete. Para comprobar la carga de One Player en el origen
operativo sin abrir un perfil real, usa el parámetro ya documentado
`storageTestRoot=/nfs3-storage-test-integrated-preview`. IPX usa MEMFS.

La aceptación de premios por avance en Knockout y persistencia en Safari
corresponde a la comprobación manual ya registrada. La prueba con un mando
físico sigue pendiente. Las pruebas Xbox usan Gamepad API simulada y la
prueba de voz usa un dispositivo de captura simulado. La deuda del reloj
de simulación queda como investigación independiente. Un aborto intermitente
durante una carga de la preview Xbox no se reprodujo en las repeticiones
registradas. [Reloj de simulación](modern-glide3-clock-deficit.md) ·
[Validación Xbox](xbox-controller.md#automated-validation).
