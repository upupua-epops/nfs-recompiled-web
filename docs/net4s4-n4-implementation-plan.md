# NET-4S4 — Plan de implementación para Sol Medium

Base fija `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e`. La primera entrega es un **componente de Finish7 N=4 todos activos**, con baseline observado y permisos candidatos separados por rol. Reutiliza un bootstrap N4 que ya existe. Finish7 se valida primero porque se ejecuta después de EarlyQuit32 y Results11 y es una precondición del componente Summary33. El plan no concede permiso para aplicar todas las etapas en una sola modificación.

Las tres referencias son el [inventario N=4](net4s4-n4-native-sync-audit.md), el [diseño exacto](net4s4-n4-admission-design.md) y la [matriz de pruebas](net4s4-n4-test-matrix.md).

## Etapa 0 — Fijar y reproducir la base de componente

**Entrada.** Identificar el PE y los manifiestos S2C y R, el binario y core enlazado, el perfil y la fixture. Usar directorios nuevos ignorados, almacenamiento temporal y el relay de test con puerto efímero. Conservar las negativas históricas de Ready, diferencias de hashes y las trazas de cada ejecución. E15 puede lanzar `sessions`, `readiness` y `loading` con N4, verificando el perfil fijado. El caso `transport` de E15 sigue limitado a tres endpoints.

**Salida para continuar.** N=4 Create/Join, 0/1/2/3 y enlaces reales identificados, ambos Ready1 completados sin cancelación, input5/6 y recurso Win32 de input creado por las funciones originales. Cada conexión debe estar ligada al mismo peer que identifica el callback. Reutilizar la base S2C actual para los tramos cubiertos y distinguir su identidad de los binarios E10 de regresión.

**Parada.** Si falla el bootstrap, conservar evidencia del punto Ready/frontend y aislar ese fallo. Si la fixture necesita falsificar el mundo, un return o un init guest, delimitar el tramo que no puede ejecutar. La prueba del componente puede declarar una entrada auditada de función nativa con sus argumentos y recursos preparados en lugar de un evento UI.

## Etapa 1 — Primer trabajo de implementación: Finish7 N=4

Partir de `scripts/net4e12r-finish-component.inc.cjs`, el runner R y los componentes S2C. Extender solo los escenarios/asserters del candidato para cardinalidad cuatro, testigos por peer y orden real. Preparar el teardown completo `4c5560` después de los input5/6 nativos. Mantener inalterada la rama N2/3 de R.

1. Con las admisiones nuevas desactivadas, probar H-first y C-first. Acreditar los tres streams y la retención por VM a cada lado que realmente la presente. Separar una falta de request7, callback, reply, publicación y consumo de ACK7.
2. Si se reproduce el bloqueo, añadir en el harness solo el scope `4c556e(120,7)` y las ramas HOST/CLIENT justificadas, con las guardas completas del diseño. Probar OFF, solo-H, solo-C y ambas; la necesidad se decide por la ruta real obtenida en cada orden. Probar también la ruta naturalmente satisfecha.
3. Exigir tres consumos originales en HOST, retornos de las cuatro instancias, cleanup nativo de input, orden correcto por stream, retirada gráfica y recuperación FIFO. N=2/3 deben conservar su comportamiento y N=8 no recibir concesiones.

**Parada.** Un fallo anterior al CALL, un peer no elegible en la ruta todos activos, guardas ambiguas, evidencia incompleta del store de consumo o una negativa explicada solo por timeout del test impiden promover esa rama. Si una rama completa con el baseline sin handoff en todos los órdenes relevantes, conservarla sin permiso nuevo y documentar lo observado.

## Etapa 2 — HOST10 y HOST11, dos cambios revisables

Adaptar las pruebas N desde `scripts/run-net4e12n-loading.cjs` y su fixture. Reutilizar el predicado escalar todos-activos de la etapa1 donde mantenga invariantes, con scopes de acción2 y acción3 separados, sin permisos C10/C11 nuevos. Capturar ESI antes de la llamada. Reproducir el HOST retenido con los tres replies originales; invertir orden de respuesta y comprobar el tercer ACK. Acción5 constituye control negativo. Mantener separados tag8/control11 y tag4/ACK11.

**Salida para continuar.** HOST10 retorna con los tres ACK10 y se acredita reinicialización5/6 si el componente la alcanza con precondiciones originales. HOST11 retorna con tres ACK11 y el siguiente Finish7 puede probarse con la preparación de etapa1. La fixture de argumento caller/acción de N demuestra la barrera; el resultado de menú completo aún requiere Safari.

**Parada.** Si el primer bloqueo depende de la coordinación anterior a la barrera, de un CS o del mundo, reportar esa dependencia. No ampliar CLIENT10/11 ni el resto de la función de menús por analogía.

## Etapa 3 — HOST32 y HOST33, antes y después de Finish7

Usar `scripts/run-net4s2-queue.cjs`, su fixture e inclusión de componente; mantener intacta la lógica N3 de S2. Para EarlyQuit32 usar el prefijo Win32 original `4cd6c0 → 4cd939` exclusivo, con cola y CS reales ya acreditadas en S2A. No reabrir esa auditoría salvo que falle esa precondición en N4. Empezar acción4 con `4c5720` y verificar `4c590c(20,32) → 42d800 → retorno acción4` antes de invocar el teardown explícito del componente. Para Summary33 preparar 5/6 y Finish7, y luego ejecutar `44e4c0` y los fragmentos C originales con request33 publicado. El helper tiene dos padres legítimos; el diseño no elimina ninguno. Cubrir el helper mediante sus condiciones reales, y verificar las dos entradas al frontend cuando haya reproducción legítima en Safari o en un componente. No fabricar el estado del frontend para hacer pasar un padre.

**Salida para continuar.** Por cada scope, demostrar fallo previo, tres ACK consumidos una vez, retorno, continuación comprobable y aislamiento de todos los otros casos. En particular earlyquit32→7 y finish7→33 son dos resultados distintos. Conservar cancelación, ramas y bytes del protocolo.

**Parada.** Si se requiere permiso nuevo a C32/C33, recurso no disponible, miembro retirado o acción distinta, abrir auditoría específica con el primer bloqueo. No portar el crédito de las retiradas N3.

## Etapa 4 — Integración opt-in y transporte de cuatro navegadores

Solo después de las pruebas causales y A/B de las operaciones que necesiten corrección. Elaborar un perfil N4 aislado con manifest de CALL/argumentos y precedencia revisable. Mantener las rutas originales de Ready/Loading y Runtime8/Continue ya aplicables. Comparar tanto el perfil habilitado como el deshabilitado con N2/3/8. Si alguna operación no pudo demostrarse headless, el alcance del perfil y su objetivo de prueba deben indicarlo.

Para el cuarto Safari hace falta autorización posterior para un **endpoint de servicio experimental separado** y una preview que apunte a él. El diseño propuesto configura capacidad exacta4, cuatro direcciones neutrales únicas, HOST único y tres CLIENTS, con origen explícito y rechazo del quinto endpoint. Reutilizar el protocolo byte-only y los controles de registro y crédito actuales. El overlay D1 proporciona el caso de test de capacidad y pool; no convertirlo en relay de producción ni tocar `8004`, los defaults 2/3 o los perfiles de URL/almacenamiento ya publicados. Acreditar roles automáticos y override diagnóstico, unicidad y reaprovechamiento legítimo de direcciones, separación de tres streams, entrada y cierre, rechazo de HOST duplicado y quinto socket. La capacidad es del relay y jamás fija `7a2276` ni un roster EA. Si hay un cuello medido de CPU/recursos o un fallo de transporte, tratarlo por separado.

**Salida para continuar.** Configuración explícita y reversible, paquete local temporal con DLL/recursos verificados, matriz N2/3/4/8, Ready/red, CPU/VM/ABI/FIFO/hilos, launcher/persistencia/descarga y GPU RGBA contra la base pertinente. Conservar los manifiestos y hashes existentes. Publicar una preview solo con autorización y si estas comprobaciones pasan. Esta auditoría no produce esa preview.

## Etapa 5 — Aceptación Safari y retirada como trabajo separado

Cuatro Safari, sesión limpia y logs completos por máquina. Probar primero todos activos: Create/Join/Ready, Loading, conducción, Pause/Continue, Restart, Results→lobby→nueva carrera y Main→nueva sesión. Comparar con el baseline de tres y uno de dos. Los probes y el harness no acreditan mundo, presentación o continuidad del roster después de la carrera.

Después, capturar abandonos de CLIENT por índice, fase y orden conforme a la matriz. Registrar el primer punto de divergencia, si lo hay, con `gate`, `status36`, `6fd514`, P/slot, ACK del superviviente, diagnóstico de VM y rol. Incluir pérdida de HOST y FIN inesperado como rutas separadas. Un modelo de crédito para uno o dos retirados requiere evidencia por operación y revisión posterior. También quedan separados acción5, 34/35, fallos de locks y escalado N8.

**Cierre.** Limitar cualquier PASS Safari a los escenarios y cardinalidad probados. Si aparece un bloqueo posterior al último ACK, documentar dirección y condición original esperada; una nueva cesión requiere auditar su causa.
