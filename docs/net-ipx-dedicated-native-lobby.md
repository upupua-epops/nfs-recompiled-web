# Menús nativos de las salas IPX dedicadas

La ruta principal de Glide3 conserva el perfil persistente y enlaza con
las salas dedicadas MEMFS en `http://127.0.0.1:8074/nfs3hp.html`. El
manifiesto de este último perfil activa Traffic, Restart y Join Game.

- **Traffic** reutiliza la fila Driving Assist y el campo de valor nativo.
  Una sala nace en Off. El orden del selector es Off (0), Original (8),
  Medium (16), High (24), Rush Hour (40). El HOST autentica al creador por
  su nodo IPX vivo. Los invitados ven el valor confirmado con la fila
  deshabilitada. El relay publica el valor confirmado a la sala, incluido
  al invitado que entra después, antes de dejar pasar Start. El cupo
  mantiene las restricciones por circuito y modo del perfil de tráfico.
- **Restart** reutiliza el botón y el diálogo de pausa del juego. La
  petición del creador llega al HOST, que comprueba identidad, estado de
  pausa y roster íntegro. EA coordina la barrera 10 y vuelve a inicializar
  el progreso con los mismos participantes y configuración. El sorteo
  de carrera normal se arma al aceptar Start. Hot Pursuit conserva la
  asignación y geometría nativas de cada rol.
- **Join Game** usa Games Available y la fila activa de EA. Escape permite
  salir de la lista. Crear partida sigue usando el diálogo nativo y el
  creador entra automáticamente por el nodo que le asigna el relay.

## Comprobación de una revisión nueva

1. Compilar principal, cliente dedicado y HOST desde el mismo commit.
   El cliente dedicado se compila para 8074. El servidor de pruebas puede
   servir esos mismos artefactos en 8078, cambiando únicamente el URL de
   loopback del manifiesto servido. La principal se prueba en un origen
   aislado con almacenamiento temporal o su espacio de pruebas.
2. Abrir One Player en la principal de prueba. En dos Safari MEMFS, crear
   la sala con nombre, unir al invitado desde la lista, comprobar el valor
   Off y seleccionar Rush Hour desde el creador. Elegir Hot Pursuit en
   Hometown, con un corredor y un interceptor. El invitado debe ver Rush
   Hour sin poder modificarlo.
3. Confirmar Ready/Start y comprobar GO en ambos Safari. Registrar coches,
   roles y posiciones iniciales en las tres instancias. Pausar desde
   el creador, comprobar la ausencia de Restart en el menú del invitado y
   confirmar Restart una vez desde el menú del creador. Comprobar la nueva
   cuenta atrás, el segundo GO y el mismo reparto con un cupo de 40.
4. Usar Terminar para todos antes del final natural. Ambos Safari deben
   volver a Game Setup y el HOST debe cerrar sin señal, con código 0.

Las tres pruebas Node de sala y puente se ejecutan juntas.

```sh
node --test tests/test_netipx17a_room_frames.cjs \
  tests/test_netipx17d_named_rooms.cjs tests/test_netipx18a_room_controls.cjs
```

Las comprobaciones previas a la integración se realizaron en loopback.
8075 verificó los cinco niveles en el lobby y una carrera de Hot Pursuit
con Rush Hour. 8076 verificó Restart con nueve pilotos, carrera normal y
tráfico Off. 8077 verificó Create, cancelación de la lista y Join con dos
Safari. El ensayo combinado usa su propia evidencia de la revisión
compilada.
