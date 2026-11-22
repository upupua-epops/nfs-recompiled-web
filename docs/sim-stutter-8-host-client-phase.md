# SIM-STUTTER-8 — Fase del crédito HOST y cadencia de CLIENT

**APTO PARA VALIDACIÓN MANUAL.** El aumento reproducible de la espera en CLIENT corresponde a una llegada más temprana al punto de espera dentro del ciclo. El HOST encoló el crédito antes y la entrega y el consumo continuaron en tiempos comparables. C conserva el ahorro de escena del HOST y recupera los percentiles habituales del CLIENT en N=2. En la muestra N=3/N=4 mejora la cadencia del HOST, con p99 de los CLIENTS igual o dentro de un bin de la referencia en N=4 y menor en N=3. Se conserva la versión principal.

## Referencia y experimento

A reproduce la lógica de la ruta promovida con almacenamiento temporal. B usa la candidata archivada de SIM-STUTTER-6 con adquisición bloqueante del mismo mutex. Se reutilizaron los binarios diagnósticos A2 y B2 de SIM-STUTTER-7 y, para el control sin esa sonda, sus referencias MEMFS anteriores. Se cotejaron el manifiesto, el paquete de datos, el driver y el perfil IPX antes de empezar. Las sesiones N=2 conservan FullHD, circuito, vehículos y opciones de la interfaz original, con HOST en primer plano y los coches en el tramo inicial. A/A y B/B alternan el orden. Los cruces A/B y B/A aíslan experimentalmente la build de cada rol sin cambiar código ni protocolo. [Base promovida](net-integration-3-main-promotion.md) · [Experimentos de mutex](sim-stutter-5-smoothness-fix.md) · [Diff de B y resultado anterior](sim-stutter-6-client-regression.md) · [Identidad y sondas A2/B2](sim-stutter-7-client-preswap-root-cause.md)

## Relojes y precisión

La calibración nueva está en el controlador. Antes y después de cada ventana detallada, CLIENT y HOST intercambian 48 mensajes por un `BroadcastChannel` con nombre propio de la captura. El canal permanece cerrado durante toda la ventana medida. Para cada intercambio, CLIENT mide envío `c₀` y retorno `c₃`, mientras HOST mide recepción `h₁` y respuesta `h₂`. La cota de HOST − CLIENT proviene de `[h₂−c₃, h₁−c₀]`, por causalidad en ambas direcciones. Se intersectan los intercambios de cada extremo y se toma la envolvente de inicio y fin. Se reserva 0,20 ms por extremo para la precisión de Safari. El getter de `timeOrigin` varió hasta 0,08 ms dentro del mismo documento. La sonda WASM se cotejó con una lectura JS inmediatamente antes y después, con una desviación fuera de ese intervalo de hasta 0,02 ms. Emscripten implementa el reloj observado con `performance.timeOrigin + performance.now()`. La cota resultante en las ocho sesiones es como máximo ±0,28 ms. [Calibración](../local/sim-stutter-8/calibrate.py) · [Extremos y cota por sesión](../local/sim-stutter-8/cycles-complete.txt)

La envolvente se aplica a dos instancias locales de Safari que comparten el reloj del sistema. Los paquetes EA de ambos sentidos proporcionan un control causal de orden durante la propia ventana, con su identidad y sus dos marcas. Los intervalos locales y las identidades por crédito no requieren corrección entre relojes. El análisis de fase entre ventanas y tránsito incluye el margen medido. Los bins entre swaps, las sumas de VM y el tiempo del productor se calculan en el reloj local de cada instancia.

Para las pulsaciones sin canal auxiliar, la cota de orden se obtiene de los datagramas reales H→C y C→H. Se identifican por los nodos del relay y su secuencia única de payloads completos. Un solo payload confundió tramos de control neutro de N=3. Siete fueron suficientes en N=2 y N=3, pero dieron un offset causalmente incompatible para una pulsación de la referencia N=4. Quedó registrada esa discrepancia y se analizaron los mismos datos con secuencias más largas. Se usa la longitud de 17 para la comparación N=4, con comprobaciones de sensibilidad a 11, 25 y 33. [Control temporal de las liberaciones](../local/sim-stutter-8/releases.py) · [Emparejamiento descartado N=4](../local/sim-stutter-8/n4-initial-wire-match.log) · [Referencia N=4 con 17 payloads](../local/sim-stutter-8/n4-a-wire-17.log)

## Qué se compara por ciclo

El contador periódico `0x42dc60` incrementa `0x5efdf8` a 64 Hz nominales y señaliza al worker de entrada cada dos semiseñales. El ADD del HOST en `0x4c695b` es la **generación local**. La salida IPX encolada y su extracción para WebSocket son bordes posteriores. En CLIENT se mide disponibilidad al encolar, extracción, y ADD original en `0x4c663b`. El cursor par de `0x4c52cc` solo progresa con el crédito correspondiente. El impar anterior puede usar el crédito previo y la semiseñal local. El testigo mide la primera comparación que rechaza el par, la primera elegible, la entrada en `sub_4c48d0` y ambos bordes de `grBufferSwap`. La escena se mide por ámbito `0x41cdc0`. Su entrada exacta se cita cuando coincide con un testigo retenido del propietario, y en las otras muestras solo se usa el total de pared. [Registro del callback y consumidor original](net4e2a-native-runtime8-bootstrap.md) · [Acoplamiento nativo](sim-stutter-2-frame-pacing.md) · [Propiedad y escena](sim-stutter-3-vm-owner.md)

Por ciclo se enlaza el mismo crédito por contador original, FS, huella y cabecera del mismo payload y orden en el único enlace. Para asociar el impulso del worker se exige un único incremento par de HOST entre generaciones y dos semiseñales de avance entre los impulsos identificados. No se atribuye la marca de `TimerEntered` de `0x48ed30` al worker emisor por cercanía. Las trazas los identifican en hilos distintos. Los intervalos con otra fase, adelanto acumulado, bordes ambiguos o filas ausentes quedan fuera de la descomposición. Se conservan en los histogramas de cadencia general.

La descomposición de la espera real desde el primer rechazo hasta el ADD remoto es exacta por fila. Desde la semiseñal par anterior de HOST se suma el periodo hasta la siguiente, generación del crédito, encolado, salida, tránsito, cola de recepción y callback hasta el ADD. En ese mismo eje de tiempo se resta la fase de la semiseñal impar del CLIENT, su progreso hasta terminar el swap previo y el trabajo desde ese swap hasta el rechazo. Para la espera desde el swap se omite esta última resta. Las medias por sesión sirven para expresar las contribuciones de forma aditiva. Los percentiles se reportan por separado. VM, escena y proxy pueden estar dentro de esos intervalos y no se suman como etapas nuevas. [Ciclos y verificación de la identidad temporal](../local/sim-stutter-8/cycles.py)

## Una espera completa

En B/B, primera sesión, crédito **1327**, tick de mundo **2655** en CLIENT. Se fija el origen al fin del swap impar anterior. Los tiempos de HOST llevan el margen de calibración de esa sesión. La marca IPX de salida es la extracción para WebSocket, el borde observable previo a enviarlo.

| Borde | Tiempo relativo (ms) |
|---|---:|
| Semiseñal par anterior HOST / semiseñal impar CLIENT | −16,78 / −1,46 |
| Fin de swap impar CLIENT | 0,00 |
| Tramo de escena retenido de `0x41cdc0` | 4,44 a 7,88 |
| Primer poll / comparación rechazada | 9,46 / 10,44 |
| Siguiente semiseñal par HOST / generación local | 15,44 / 15,56 |
| Encolado IPX HOST / extracción para WebSocket | 24,10 / 24,14 |
| Disponible en cola CLIENT / extracción | 24,58 / 24,58 |
| ADD original en CLIENT / comparación elegible | 24,88 / 24,88 |
| Inicio de actualización | 24,88 |
| Entrada / retorno de `grBufferSwap` | 25,24 / 25,48 |

La espera desde el rechazo fue de **14,44 ms**. El tramo identificado de escena ocurrió antes del primer poll. La actualización posterior arrancó al recibir la autorización y el swap tardó 0,24 ms. La sonda de propietario aporta ese tramo de escena concreto. Las duraciones inclusivas de otras operaciones no permiten situar todos sus subtramos con esa precisión. [Eventos, operandos y escena de la sesión B/B](../local/sim-stutter-8/cycles.txt)

## Origen de la cola de CLIENT

Las dos parejas A/A–B/B reprodujeron el aumento del p99 entre swaps de CLIENT, de **21 a 25 ms** y **22 a 26 ms**, con la misma carga por imagen. Se comparó también el 5 % superior **de los ciclos pares completamente cotejados**, con 35/40 muestras en la primera pareja y 40/30 en la segunda. Los resultados describen esas colas y no usan cada ciclo como una repetición independiente de la build.

| Contribución media en los ciclos largos | Δ B−A r1 (ms) | Δ B−A r2 (ms) |
|---|---:|---:|
| Periodo de semiseñal par HOST | +0,49 | +0,68 |
| Semiseñal HOST a generación | −0,05 | −0,02 |
| Generación HOST a encolado | −3,16 | −3,28 |
| Encolado HOST hasta ADD CLIENT, tránsito incluido | −0,05 | +0,02 |
| Fase de semiseñal impar CLIENT respecto al impulso HOST previo | −6,12 | −6,75 |
| Semiseñal CLIENT a fin del swap impar | −0,18 | −0,24 |
| Fin de swap impar a primer rechazo par | −2,05 | −2,38 |
| **Fin de swap impar a ADD CLIENT** | **+3,53** | **+4,39** |
| **Primer rechazo a ADD CLIENT** | **+5,58** | **+6,77** |
| Comparación elegible a fin de swap | +0,12 | 0,00 |
| **Hueco total entre swaps** | **+3,65** | **+4,40** |

La regresión medida corresponde a que **CLIENT llega antes al crédito**. En los ciclos largos, la semiseñal que habilita el impar anterior se adelantó unos 6–7 ms respecto al impulso previo de HOST. El trabajo desde el swap anterior hasta el rechazo también se acortó. HOST generó con un coste similar tras su impulso y encoló unos 3 ms antes dentro de su ciclo. Ese adelanto mitigó el aumento de espera de CLIENT. Las diferencias de tránsito entre variantes quedan por debajo de la incertidumbre de reloj, y los datos no muestran un incremento de varios ms en entrega o consumo. El mismo resultado se mantiene si se restringe la comparación a periodos de HOST de 30,25–32,25 ms. En el 5 % superior de esa cohorte los huecos aumentaron 3,56 y 3,61 ms. [Colas y descomposición por etapa](../local/sim-stutter-8/tails.txt)

El resultado distingue fase de latencia. En particular, la media desde swap a crédito en la cohorte de periodo comparable **bajó** de 19,22 a 18,25 ms en la segunda pareja, a la vez que empeoró la cola. Las medianas de fase por tercios permanecieron en 22,60–22,84 ms durante A/A r1 y en 15,82–16,08 ms durante B/B r1. En la segunda pareja variaron entre 22,76–23,32 ms y 21,59–21,91 ms, respectivamente. Las ocho sesiones aportaron 584–799 ciclos completos por sesión. La observación muestra el borde que cambia dentro de cada ciclo, con variación de fase entre sesiones. La causa de esa variación entre arranques aún no se puede atribuir a una única operación del planificador. [Comparación por sesión y variabilidad](../local/sim-stutter-8/cycles-complete.txt)

## Controles de fase y de instrumentación

Los cruces usan la misma sonda y comparan dos parejas en orden alterno. Con B solo en CLIENT, el p95/p99 de CLIENT subió de 20/21 a 22/23 ms y de 21/22 a 22/23 ms. Con B solo en HOST, quedó en 19/22 y 21/22 ms, dentro de un bin de A. El coste medio de la escena en HOST cayó de 2,991/3,058 a 2,131/2,113 ms en esos dos cruces. El patrón de CLIENT se asocia al binario del CLIENT. La diferencia técnica entre roles es que HOST genera el crédito y CLIENT necesita el ADD remoto para continuar sus ciclos pares. El resultado de las builds cruzadas tiene variabilidad de fase propia de cada sesión.

Con los dos binarios anteriores, sin la sonda de preswap ni el canal auxiliar, el CLIENT pasó de p95/p99 20/21 a 20/22 ms y su máximo pasó de 26,50 a 30,56 ms. Cambia la magnitud respecto a la pareja detallada y al control de SIM-STUTTER-7. Se mantuvieron los agregados de cadencia, la observación de VM y la trazabilidad de entrada en las dos variantes para poder medir. La instrumentación detallada y el arranque de sesión pueden afectar la magnitud. [Cruces](../local/sim-stutter-8/safari-cross.log) · [Capturas Safari](../local/sim-stutter-8/safari.log)

En las dos parejas con periodo de HOST comparable, el CLIENT pasó de 10,60 a 8,42 ms y de 10,59 a 7,30 ms desde swap previo hasta primer rechazo. Desde extracción de salida HOST hasta disponibilidad, las medias calibradas fueron 0,43→0,44 y 0,36→0,42 ms. Desde disponibilidad hasta ADD, sumando cola y callback, 0,29→0,29 y 0,33→0,32 ms. ADD hasta primera autorización promedió aproximadamente 0,01 ms en los cuatro casos. Las centésimas entre dos sesiones quedan bajo la resolución de la comparación entre relojes. [Ciclos agregados](../local/sim-stutter-8/cycles.txt)

## Intervención sometida a prueba

C se compiló como perfil MEMFS propio, con una opción de CMake desactivada por defecto y restringida a la preview IPX con contadores. En `grDrawTriangle`, solo la validación agrupada de tres rangos puede solicitar el muestreo de B. La condición se vuelve a leer durante el dibujo. Exige carrera activa, CPU no terminada, IPX, topología Client-Server, fase de sesión 3, rol HOST, máquina local 0, sesión de 2 a 8 máquinas, modo de carrera en red, entrada activa y ausencia de cierre/cancelación. Los operandos de sesión son `0x55e71c`, `0x7a22e4`, `0x7a22e0`, `0x7a22da`, `0x7a2278`, `0x7a2276`, `0x6fd3b0`, `0x560100`, `0x7a22dc` y `0x7a2296`. Se usa la condición de carrera del observador existente y los campos nativos leídos bajo la VM del dibujo. La traza agregada emite `hostRangeTiming` para verificar el selector a ritmo de publicación.

La validación de rangos conserva el mismo mutex y consulta de mappings. El camino muestreado omite las dos lecturas de reloj del mutex de recursos cuando no hay una captura de coste activa. Una captura activa sigue viendo el tiempo real de ese mutex. ExecutionContext sigue su camino habitual y conserva la admisión FIFO. El propósito de la prueba es comprobar que limitar el muestreo al rol que obtiene un beneficio útil mantiene la cadencia del CLIENT con el mismo binario en ambos extremos. Las sesiones C desactivan la sonda de preswap. Comparan cadencia, costes, avances y aplicación de controles. La descomposición por crédito sigue siendo la de los experimentos A/B detallados.

## Métricas por participante

Los percentiles indican el borde inferior del bin de 1 ms. Las capturas de cada navegador conservan de 20 a 25 segundos completos de publicaciones activas dentro de cada ventana de 31 segundos. Las retenciones máximas se refieren al subconjunto del testigo con entrada principal `0x4f7fa0`. Un guion en la columna de espera del timer indica que el testigo no retuvo una espera larga utilizable. La escena es tiempo de pared por invocación de `0x41cdc0`. Las primitivas por imagen proceden de triángulos y líneas de las ventanas gráficas. [Métricas completas de cadencia, VM, timer y compositor](../local/sim-stutter-8/pacing.txt) · [Resumen compacto](../local/sim-stutter-8/participant-metrics.txt)

| Sesión y máquina | Swap p50/p95/p99 (ms) | Máximo (ms) | Imágenes con ≥2 updates / N | Simulación (×) | Escena media (ms) | VM principal máx. (ms) | Timer por VM máx. (ms) | Primitivas/imagen |
|---|---:|---:|---:|---:|---:|---:|---:|---:|
| n1-aa-off-r1 host | 15/18/19 | 20.48 | 0/1602 | 0.999917 | 2.366 | 14.26 | — | 6215 |
| n1-cc-off-r2 host | 15/17/17 | 18.74 | 0/1601 | 1.000039 | 2.354 | — | — | 6218 |
| n2-aa-off-r3 client | 14/20/21 | 26.50 | 0/1281 | 1.000212 | 2.862 | 16.06 | 12.46 | 6399 |
| n2-aa-off-r3 host | 15/17/18 | 19.22 | 0/1282 | 0.999828 | 3.052 | 17.12 | 15.48 | 6707 |
| n2-aa-off-r4 client | 15/21/22 | 28.40 | 0/1602 | 1.000092 | 2.813 | 19.66 | 16.56 | 6393 |
| n2-aa-off-r4 host | 15/17/18 | 21.44 | 0/1601 | 1.000172 | 3.067 | 19.38 | 15.20 | 6703 |
| n2-aa-on-r1 client | 14/20/21 | 29.54 | 0/1601 | 1.000137 | 2.813 | 19.10 | 17.62 | 6386 |
| n2-aa-on-r1 host | 15/17/17 | 18.44 | 0/1281 | 1.000257 | 2.991 | 18.74 | 12.86 | 6707 |
| n2-aa-on-r2 client | 14/21/22 | 27.68 | 0/1601 | 1.000314 | 2.819 | 19.42 | 19.48 | 6387 |
| n2-aa-on-r2 host | 15/17/18 | 19.08 | 0/1280 | 0.999729 | 3.058 | 19.20 | 12.54 | 6706 |
| n2-ab-on-r1 client | 12/22/23 | 31.96 | 0/1601 | 1.000131 | 2.058 | 18.12 | 13.02 | 6387 |
| n2-ab-on-r1 host | 15/18/18 | 19.54 | 0/1282 | 0.999802 | 2.921 | 18.08 | 10.60 | 6707 |
| n2-ab-on-r2 client | 15/22/23 | 28.36 | 0/1281 | 0.999873 | 2.091 | 17.54 | 17.48 | 6400 |
| n2-ab-on-r2 host | 15/17/18 | 19.80 | 0/1601 | 1.000049 | 2.917 | 17.92 | 12.58 | 6712 |
| n2-ba-on-r1 client | 15/19/22 | 29.46 | 0/1600 | 0.999119 | 2.598 | 23.46 | 22.42 | 6381 |
| n2-ba-on-r1 host | 15/18/18 | 21.74 | 0/1601 | 0.999912 | 2.131 | 15.46 | 16.36 | 6708 |
| n2-ba-on-r2 client | 13/21/22 | 24.66 | 0/1601 | 0.999738 | 2.660 | 19.46 | 13.36 | 6393 |
| n2-ba-on-r2 host | 15/17/17 | 18.92 | 0/1281 | 1.000256 | 2.113 | 11.20 | — | 6707 |
| n2-bb-off-r3 client | 15/20/22 | 30.56 | 0/1281 | 0.999908 | 1.857 | 12.14 | 9.16 | 6396 |
| n2-bb-off-r3 host | 15/18/19 | 20.42 | 0/1280 | 1.000075 | 2.001 | 10.98 | — | 6714 |
| n2-bb-on-r1 client | 13/24/25 | 34.12 | 0/1601 | 0.999608 | 2.045 | 17.34 | 13.34 | 6381 |
| n2-bb-on-r1 host | 15/17/18 | 19.44 | 0/1601 | 1.000046 | 2.134 | 15.96 | 11.20 | 6705 |
| n2-bb-on-r2 client | 15/25/26 | 30.94 | 0/1281 | 1.000167 | 1.890 | 18.78 | 9.92 | 6389 |
| n2-bb-on-r2 host | 15/18/19 | 19.88 | 0/1601 | 0.999959 | 1.983 | 15.92 | 10.60 | 6705 |
| n2-cc-off-r1 client | 14/20/22 | 25.22 | 0/1281 | 1.000232 | 2.695 | 19.82 | 12.68 | 6387 |
| n2-cc-off-r1 host | 15/18/18 | 25.70 | 0/1601 | 1.000018 | 2.165 | 17.50 | 9.78 | 6706 |
| n2-cc-off-r2 client | 13/21/22 | 35.62 | 0/1280 | 1.000281 | 2.663 | 34.14 | 32.92 | 6394 |
| n2-cc-off-r2 host | 15/17/17 | 21.44 | 0/1601 | 1.000121 | 2.128 | 19.94 | 12.86 | 6709 |
| n3-aa-off-r1 client | 15/19/21 | 33.46 | 29/1246 | 0.999330 | 3.290 | 25.98 | 19.90 | 6938 |
| n3-aa-off-r1 client2 | 15/19/22 | 28.80 | 23/1252 | 1.000442 | 3.401 | 25.20 | 24.32 | 6941 |
| n3-aa-off-r1 host | 16/19/22 | 36.56 | 42/1233 | 0.999352 | 3.407 | 23.98 | 21.36 | 7206 |
| n3-cc-off-r1 client | 15/18/20 | 31.26 | 3/1277 | 0.999900 | 3.217 | 24.54 | 18.98 | 6935 |
| n3-cc-off-r1 client2 | 15/18/20 | 33.30 | 7/1594 | 0.999976 | 3.385 | 21.94 | 19.68 | 6944 |
| n3-cc-off-r1 host | 15/17/18 | 25.04 | 0/1601 | 0.999787 | 2.591 | 19.72 | 17.80 | 7201 |
| n4-aa-off-r1 client | 18/23/27 | 34.30 | 228/1350 | 0.999373 | 3.456 | 23.20 | 21.76 | 7420 |
| n4-aa-off-r1 client2 | 18/23/26 | 31.58 | 241/1333 | 0.999763 | 3.708 | 22.04 | 22.00 | 7459 |
| n4-aa-off-r1 client3 | 19/24/27 | 34.96 | 291/1282 | 1.000178 | 3.706 | 24.38 | 22.12 | 8123 |
| n4-aa-off-r1 host | 21/27/32 | 52.00 | 335/926 | 1.001304 | 3.725 | 23.48 | 23.08 | 7707 |
| n4-cc-off-r1 client | 18/22/26 | 29.96 | 222/1361 | 0.999939 | 3.408 | 26.46 | 26.32 | 7438 |
| n4-cc-off-r1 client2 | 18/23/27 | 34.68 | 243/1332 | 1.000055 | 3.653 | 28.68 | 28.24 | 7462 |
| n4-cc-off-r1 client3 | 19/24/27 | 32.52 | 315/1265 | 1.000412 | 3.740 | 28.84 | 27.18 | 8135 |
| n4-cc-off-r1 host | 16/22/26 | 33.40 | 88/1191 | 1.000380 | 2.647 | 23.06 | 22.96 | 7715 |

### Etapa N=2

C/A/C completó Create/Join, Ready, Loading y carrera. Cada HOST publicó y consumió 12 ACK nativos, con la misma secuencia por peer. El selector `hostRangeTiming` fue verdadero en todas las muestras activas de HOST C y falso en todas las de CLIENT C. La escena del HOST bajó aproximadamente 29–31 % frente a A. El p99 del CLIENT quedó en el bin de 22 ms en las dos carreras C, frente a 21/22 ms en A. Así se conserva el ahorro de escena y no reaparece la subida reproducible de varios bins de B/B. El segundo C tuvo un máximo de 35,62 ms en CLIENT, frente a máximos de 26,50 y 28,40 ms en A. El pico medido dedicó 34,92 ms al tramo anterior a la llamada de swap y 0,70 ms a la llamada. Queda un hueco ocasional fuera del objetivo demostrado. El testigo de mayor retención de esa ventana observó 24,70 ms en `glideRelease` dentro de una retención de 34,14 ms, a otro timestamp. Las trazas no permiten identificar ambos eventos como el mismo hueco. [Safari A/C](../local/sim-stutter-8/c-safari-n2.log) · [Análisis de VM y proxy](../local/sim-stutter-8/owner-windows.txt)

El control neutro se aplicó en HOST para aceleración, freno y giro de CLIENT. En la carrera C medida el intervalo de `keyup` hasta aplicación estuvo entre 75,42 y 101,30 ms. La A intercalada dio 68,90–89,78 ms y la A instrumentada dio 73,58–79,26 ms. Todas las pulsaciones se mantuvieron neutras durante al menos otros 2,15 s de observación. En HOST, el máximo de edad en cola fue 10,18/12,08 ms en ambas C y 11,80/14,54 ms en ambas A sin preswap. Son muestras pequeñas de entrada y no prueban reducción de su latencia. Sí preservan la liberación nativa y quedan lejos de la acumulación de 0,82–1,64 s de INPUT-LAG-1. [Trazas de liberación y copia nativa](../local/sim-stutter-8/releases-final.txt) · [Edad de la cola HOST](../local/sim-stutter-8/drain-final.txt)

### Etapa N=3

La referencia es A2 con el testigo de preswap apagado. Con C, HOST pasó de 19/22 a 17/18 ms de p95/p99 y la escena de 3,407 a 2,591 ms, con diferencia de cinco primitivas por imagen. Los dos CLIENTS pasaron de p99 21/22 a 20/20 ms. El segundo CLIENT tuvo un máximo aislado de 33,30 ms frente a 28,80 ms en A. El reloj de los tres mundos se mantuvo alrededor de 1,000×. Se observó la misma secuencia de 14 ACK originales por cada remoto. El HOST aplicó las seis liberaciones en 41,04–107,18 ms frente a 50,94–121,90 ms en A, sin reactivación en la muestra. La edad máxima de las extracciones de HOST fue 22,42 ms frente a 22,28 ms. Se verificó el selector en los tres participantes. [Safari C N=3](../local/sim-stutter-8/c-safari-n3.log) · [Liberaciones](../local/sim-stutter-8/releases-final.txt)

### Etapa N=4

HOST pasó de 27/32 a 22/26 ms de p95/p99, con 7.707→7.715 primitivas por imagen y tiempo de escena 3,725→2,647 ms. Los intervalos con actualizaciones agrupadas bajaron del 36,2 % al 7,4 % en HOST. Los p99 de CLIENT pasaron de 27/26/27 a 26/27/27 ms. CLIENT 3 registró agrupación en 291/1.282 frente a 315/1.265 intervalos. El mayor hueco bajó en CLIENT 1 y CLIENT 3, mientras en CLIENT 2 subió de 31,58 a 34,68 ms. Es una pareja A/C, con la misma configuración, mismos vehículos y el mismo orden de Join/Ready.

Las cuatro máquinas mantuvieron el avance original del mundo en torno a 1,000×. El HOST publicó y consumió 48 ACK originales, con la misma secuencia de 16 para cada peer. Se aplicaron las nueve liberaciones de C en 56,28–128,82 ms frente a 71,54–126,60 ms en A. Los comandos permanecieron neutros al menos 2,25 s tras soltarlos. La edad máxima de extracción en HOST fue de 37,12 ms en A, sobre 2.911 datagramas, y 33,42 ms en C, sobre 2.899. Los cuatro contextos Safari y sus cuatro nodos fueron distintos. [Safari A/C N=4](../local/sim-stutter-8/c-safari-n4.log) · [Latencias C con 17 payloads](../local/sim-stutter-8/n4-c-wire-17.log)

### Etapa single-player

En C, el selector registró falso en todas las muestras activas. Con aproximadamente 1.600 intervalos por variante, p95/p99 pasó de 18/19 a 17/17 ms y el coste medio de escena quedó en 2,366→2,354 ms. Las tres acciones se aplicaron y volvieron a neutro en ambas builds. El intervalo `keyup` a neutro de EA fue de 20,18–21,06 ms en A y 5,86–9,34 ms en C. Ambos perfiles usan el mismo camino de rangos en modo individual y esta pareja no permite atribuir a C esas diferencias. El primer intento con C se interrumpió antes de medir por bloqueo de macOS. Se conservó y se completó C en una sesión nueva tras el desbloqueo. [Primer intento](../local/sim-stutter-8/c-safari-single.log) · [Captura completada](../local/sim-stutter-8/c-safari-single-retry.log) · [Prueba de las liberaciones](../local/sim-stutter-8/single-releases-final.txt)

## Regresiones automatizadas

| Prueba | Resultado |
|---|---|
| Compilación WASM del juego de referencia y C | PASS. C configurada con `NFS_GLIDE3_HOST_RANGE_TIMING=ON`, `NFS_GLIDE3_IPX=ON`, `NFS_GLIDE3_PERSISTENT_STORAGE=OFF` y `NFS_WEB_PERFORMANCE=ON`. |
| Rangos, configuración, IPX guest, admisión VM/FIFO, entrada/pausa y ownership de hilos Glide3 | PASS 6/6 en la referencia y 6/6 en C. El test de rangos comprueba la máscara en el camino muestreado y que una captura activa sigue incluyendo la espera del mutex de recursos. |
| Reloj EA y auxiliares | PASS de compilación y ejecución del test de reloj en CPU local. Perfil IPX 7/7, parser de trazas 5/5, relay 23/23, launcher 5/5. |
| Siete probes WebGL2 en Safari | PASS 7/7 para la referencia y 7/7 enlazados con el core de C. Incluyen contratos, driver, fixture, patrón, modos de vídeo, estado serializado y contrato de muestreo. |
| Equivalencia RGBA | PASS. 1.228.800 bytes a 640×480 idénticos al fixture de referencia, SHA-256 `84f89076eb1533f61dd6f071f82844166893357e53e957ba7f0de3179ca52cd0`. El fixture técnico no entra en una carrera HOST. |

[Construcción C](../local/sim-stutter-8/c-build.log) · [Regresiones de referencia](../local/sim-stutter-8/regressions.log) · [Regresiones de C](../local/sim-stutter-8/c-regressions.log) · [Probes de C](../local/sim-stutter-8/c-tests/gpu-run.log) · [Comparación RGBA de C](../local/sim-stutter-8/c-tests/rgba-comparison.json) · [ACK originales por sesión](../local/sim-stutter-8/acks-final.txt)

## Preview experimental e integridad

[Preview C FullHD + IPX, MEMFS, relay 8016](http://127.0.0.1:8001/glide3-game-preview/nfs3-glide3-fullhd-ipx-host-range-phase-20261122T011211Z/nfs3hp.html). Para reproducir la captura de cadencia y de controles en la preview se usó `?stutterAudit=1&inputAudit=1&vmOwnerAudit=1`. El paquete de datos, driver `drivers/nglide/voodoo2a.dll`, manifiesto de driver y perfil IPX coinciden con el contenido protegido. Se cotejaron HTML, JS, WASM, símbolos y data por HTTP con COOP/COEP y hashes del manifiesto. La portada sigue redirigiendo al ID `nfs3-glide3-fullhd-ipx-main-20261121T220745Z`. El almacenamiento se mantuvo en MEMFS temporal en todas las carreras de la campaña. [Verificación HTTP](../local/sim-stutter-8/http-final-c.log) · [Ruta principal](http://127.0.0.1:8001/nfs3hp.html)

El diff de C comprende el perfil en `CMakeLists.txt` y `cmake/Web.cmake`, el selector en `experiments/modern-glide3/draw_api_impl.h`, `race_clock_bridge.h` y `race_clock_observer.h`, el muestreo de rangos y mutex en `include/lib/{memmap,mutex,webperformance}.h` y `src/lib/{memmap,mutex,webperformance}.cpp`, y el control en `tests/web_range_validation.cpp`. Se compiló con Emscripten en el directorio de trabajo ignorado `build/web-input-lag-1-v1` y se empaquetó mediante `scripts/stage-glide3-game-preview.py` en un directorio nuevo. C queda como preview y parche experimental reversible. Se restauraron las 12 fuentes de C a sus bytes iniciales. [Diff exacto reversible de C](../local/sim-stutter-8/host-range-candidate.diff)

La auditoría final cotejó los 1.741 archivos preexistentes visibles a Git, los ocho archivos ajenos, 107 archivos registrados de 18 builds, nueve artefactos retenidos y 18 archivos originales EA. Coinciden con los hashes iniciales. En `port-web`, HEAD sigue en `6bf3e3217aa344cb968ab1cf6cfa1de6970a7a8e` y el índice conserva su hash. El único archivo nuevo visible a Git es este informe. [Inventario inicial](../local/sim-stutter-8/before.json) · [Cotejo final](../local/sim-stutter-8/integrity-final.log)

## Decisión y límites

C se puede someter a validación manual. La campaña completó 19 sesiones independientes, con dos C en N=2 y una pareja A/C en cada etapa N=3, N=4 y single-player. El límite principal son ventanas cortas en un único Mac, con HOST enfocado y el recorrido inicial comparable. La cola reproducible de B en CLIENT N=2 queda acotada por las dos C. Persisten huecos aislados, variabilidad entre arranques y una diferencia de un bin en el segundo CLIENT N=4. Tampoco queda medida la fase por crédito de C, que usó las sondas agregadas. Para decidir una promoción, corresponde verificar la conducción sostenida y cargas de escena distintas en la preview manual y conservar los logs de todos los participantes. Las finalizaciones naturales quedaron fuera de la campaña.
