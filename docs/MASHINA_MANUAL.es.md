# MASHINA — Manual de usuario para FM1

MASHINA convierte el M-VAVE FM1 en un módulo de sonido de seis pistas para teclados, pads y controladores MIDI externos. Esta guía explica cómo configurarlo y tocar en vivo.

## 1. Controles y navegación

**HOME** vuelve a la pantalla principal; mantenelo presionado para abrir el menú de configuración. **GLO** abre el mezclador y los ajustes globales. **EDIT** edita el motor de sonido; **ENV**, **LFO** y **FX** controlan envolventes, modulación y efectos. **SAVE** administra sonidos y proyectos. **SEQ** — No se usa para secuenciar canciones ni mapear baterías. **PLAY** — Mantenelo presionado para abrir el monitor de interpretación. **REC** abre las macros MIDI. No hay secuenciador de canciones.

Girando **SELECT** se cambia de página; **ALGORITHM** selecciona una pista cuando no tiene una función específica. **K1–K4** modifican los valores visibles. **OCT−/OCT+** cambian la octava del teclado del FM1.

Para abrir el menú mantené **HOME**; sus páginas son **SCREEN**, **AUDIO**, **MIDI**, **USB**, **CONTROLS**, **RATE** y **SYSTEM**. En **AUDIO → TRACKS** elegís cuatro o seis pistas activas. **MIDI → LEARN** permite aprender controles; **LEARN CLEAR** borra asignaciones. **SYSTEM → ABOUT** presenta información del equipo.

### Referencia completa de controles

| Control | Función |
| --- | --- |
| HOME | Pantalla principal; mantenelo presionado para abrir el menú. |
| GLO | Mezclador, zonas MIDI, afinación, envíos, EQ y sistema. |
| EDIT | Edición del motor de sonido de la pista seleccionada. |
| ENV | Envolventes y destinos de modulación. |
| LFO | LFO, modulación y movimiento del sonido. |
| FX | Efectos por pista y buses de efectos globales. |
| SCL / ARP | Escalas, acordes y arpegiador. |
| SAVE | Sonidos, presets, proyectos y biblioteca. |
| SEQ | No se usa para secuenciar canciones ni mapear baterías. |
| PLAY | Mantenelo presionado para abrir el monitor de interpretación. |
| REC | Hasta 32 macros MIDI CC por proyecto. |
| ALGORITHM | Selección de pista, salvo en páginas con otra función. |
| SELECT | Recorrer páginas. |
| K1–K4 | Cambiar los cuatro parámetros mostrados en pantalla. |
| PRESETS | Seleccionar sonidos, salvo cuando otra página lo utiliza de otro modo. |
| OCT− / OCT+ | Cambiar la octava del teclado del FM1; presionados juntos reinician el desplazamiento. |

Generalmente una pulsación abre la sección, SELECT recorre sus páginas y la perilla K correspondiente cambia el parámetro. Los cambios se aplican de inmediato, pero **guardá el proyecto** para conservarlos.

### Menú de configuración de HOME

Mantené HOME y girá SELECT:

| Página | Opciones |
| --- | --- |
| SCREEN | Osciloscopio, suspensión de pantalla, **AUDIO OUT (STEREO / MONO)**, LEDs de escala |
| AUDIO | EQ de parlante, pistas activas 4/6, carga, **LEVELER** |
| MIDI | Salida MIDI, MIDI Learn, borrar controles aprendidos, **BPM LOCK** |
| USB | Audio USB y nivel USB |
| CONTROLS | Tiempo de pulsación larga, aceleración de perillas, FX latch, calibración |
| SYSTEM | Restaurar último estado, núcleos y frecuencia CPU, ABOUT |

Los botones activos o presionados brillan al máximo y los demás mantienen una iluminación tenue y estable. Se conservan las indicaciones de notas, escalas y mapas del teclado.

HOME sale del menú. **LEARN CLEAR** elimina asignaciones MIDI: confirmá solamente cuando quieras borrarlas.

**AUDIO OUT (K3 en SCREEN):** elegí **STEREO** para la salida estéreo normal o **MONO** para escuchar la mezcla de izquierda y derecha en ambos canales analógicos. El audio USB conserva su estéreo cuando está en ese modo. La selección se recuerda. Los controles activos tienen iluminación fija; ya no se ajusta el brillo LED.

**LEVELER (K4 en AUDIO):** OFF desactiva la compensación automática de ganancia y conserva la dinámica natural de notas y acordes. LITE aplica una compensación suave (aprox. −3 a +2 dB); FULL (predeterminado) mantiene el comportamiento original (aprox. −9 a +6 dB). El limitador de picos y la saturación suave siguen activos en todos los modos: los acordes muy fuertes aún pueden atenuarse. El cambio se aplica durante la interpretación. Salí con HOME para guardar el ajuste global, que se conserva al reiniciar y no depende del proyecto. **BPM LOCK** está ahora en K4 de MIDI.

RESTORE LAST ON recupera el último estado, incluso cambios sin guardar después del reposo. OFF carga el proyecto 01 si existe.


## 2. MIDI externo, mezclador y capas

Conectá un controlador USB o TRS MIDI compatible. Abrí **GLO → MIX → MIXER**. Elegí la pista T1–T6 con **ALGORITHM**.

| Control | Función |
| --- | --- |
| **K1** | Canal MIDI de recepción RX: **1–16** |
| **K2** | Volumen de la pista |
| **K3** | Panorama izquierdo/derecho |
| **PRESETS** | Filtro DJ maestro solo en MIXER |

En **GLO → SYSTEM → ROUTE**, elegí **1-4** para las primeras cuatro pistas, **1-6** para las seis o **SEL** para tocar solo la pista seleccionada. La cantidad de pistas activas se configura en AUDIO.

Para superponer dos instrumentos, asigná T1 y T2 al **mismo canal RX**. Para controlarlos por separado, usá canales distintos. Guardá el proyecto para conservar la configuración.

### MIXER: mandos y enrutamiento

| Control | Función |
| --- | --- |
| K1 | Canal MIDI RX de la pista, **1–16** |
| K2 | Volumen de la pista |
| K3 | Panorama |
| K4 | Sin asignar en MIXER |
| PRESETS | Filtro DJ maestro, solamente en MIXER |

Podés asignar los canales de T5/T6 aunque haya cuatro pistas activas. Para elegir cuatro o seis pistas: **HOME (mantener) → AUDIO → TRACKS**.

En **GLO → SYSTEM → ROUTE**, **1-4** usa las pistas 1–4 cuyos canales coincidan; **1-6** usa las pistas 1–6 según las activas; **SEL** dirige las notas solamente a la pista seleccionada. Por ejemplo, T1 y T2 con RX 1 y ROUTE 1-6 responden juntas a un teclado por el canal 1, cada una con su sonido y panorama.

### Los cuatro límites de ZONES

| Perilla | Valor | Rango |
| --- | --- | --- |
| K1 MIN | Nota MIDI más baja permitida | 0–127 |
| K2 MAX | Nota MIDI más alta permitida | 0–127 |
| K3 VMN | Velocidad mínima permitida | 1–127 |
| K4 VMX | Velocidad máxima permitida | 1–127 |

**Ambos extremos son inclusivos.** Con el mismo RX, T1 puede cubrir las notas bajas y T2 las altas (split), o cubrir notas superpuestas (capas). Si las dos usan el mismo rango de notas, pero T1 acepta velocidad **1–80** y T2 **81–127**, la fuerza de ejecución elige el timbre.

Las zonas se aplican al **MIDI externo**, no al mini-teclado del FM1, que toca la pista seleccionada. La zona se evalúa **antes de transponer**.

### TRN y FINE durante la interpretación

En **GLO → MIX → TUNING**, **K1 TRN** ajusta **−36 a +36 semitonos**; **K2 FINE**, **−50 a +50 cents**. **K3 DLY** añade de 0 a 50 ms a cualquier pista, incluidos todos los motores melódicos. **K4 VEL:** OFF o velocidad fija de 1 a 127. Para sonidos melódicos, Note On y Note Off se desplazan por el mismo tiempo y conservan la duración original de la nota. La asignación MIDI del pedal de sustain no cambia. TRN desplaza una capa; FINE puede engrosar dos sonidos al desafinarlos apenas.

**Velocidad fija:** en **GLO → MIX → TUNING**, elegí la pista con ALGORITHM y girá K4. OFF conserva la dinámica original; 1–127 hace que cada nota aceptada suene con esa velocidad. Los límites VMN/VMX de ZONES siguen usando la velocidad recibida. Por ejemplo, VMN 100 y VEL 80: solo los golpes de 100–127 disparan la pista, pero todos suenan con velocidad 80. Funciona con todos los motores melódicos y con el teclado del FM1, de forma independiente en las seis pistas. Guardá la sección del proyecto para conservarlo; los proyectos anteriores se abren con VEL OFF. Usá el firmware actual para restaurar proyectos o copias con velocidad fija.

Si cambiás TRN mientras suena una nota, **esa nota mantiene su altura original**; las siguientes usan el valor nuevo. Note Off y sustain siguen liberando las voces correctas.

### Controladores MIDI Bluetooth

Durante el encendido es normal ver **BLUETOOTH INIT**. Esperá a la pantalla principal. Activá el modo MIDI Bluetooth del controlador y abrí **GLO → SYSTEM → BLUETOOTH**. Girá K1 a la derecha para RADIO ON, K2 para buscar, K3 para elegir y K4 a la derecha para conectar. Al ver LINKED, tocá normalmente. Repetí para un segundo controlador. K2 a la izquierda detiene la búsqueda, K4 desconecta el seleccionado y K1 apaga Bluetooth. Se recuerdan el ajuste y los dispositivos; se reconectan automáticamente si RADIO está ON. Podés usar MIDI TRS al mismo tiempo. Si aparece RESTART FOR BT, reiniciá FM1.


## 3. Zonas de teclado y afinación

Abrí **GLO → MIX → ZONES**. Estos valores filtran las notas MIDI externas antes de la transposición:

| Perilla | Ajuste | Rango |
| --- | --- | --- |
| **K1 MIN** | Nota más baja | 0–127 |
| **K2 MAX** | Nota más alta | 0–127 |
| **K3 VMN** | Velocidad mínima | 1–127 |
| **K4 VMX** | Velocidad máxima | 1–127 |

Usá rangos de notas sin superposición para crear un **split**; rangos superpuestos para crear **capas**. Con el mismo rango de notas y distintas velocidades podés alternar sonidos suaves y fuertes. Las zonas corresponden al MIDI externo; el teclado integrado toca la pista seleccionada.

Abrí **GLO → MIX → TUNING**: **K1 TRN** transpone entre **−36 y +36 semitonos**; **K2 FINE** ajusta entre **−50 y +50 cents**.

### ATMOS, BRASS e INDUSTRIAL: parámetros

Elegí pista y sonido con PRESETS, abrí **EDIT** y recorré las páginas girando SELECT. K1–K4 modifican sus controles; ENV, LFO, FX, SCL y ARP permiten otros ajustes.

**ATMOS** genera pads armónicos en evolución. **BREATH** mueve la amplitud; **MOTION**, la velocidad de ese movimiento; **FLOW**, el timbre; **SPREAD**, la separación de los osciladores. Empezá desde un preset de pad e incrementá los movimientos gradualmente.

**BRASS:** **TYPE 0** se aproxima al saxofón; alrededor de **64**, a un híbrido; **127**, a la trompeta.

| BRASS | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| EDIT 1 | TYPE | PRESS | BUZZ | BREATH |
| EDIT 2 | BODY | FORMNT | GROWL | ATTACK |
| EDIT 3 | FAT | GRIND | METAL | CRUSH |

EDIT 3 introduce desafinación, distorsión y coloración digital. Dejá esos controles cerca de cero para un sonido de viento más limpio.

| INDUSTRIAL | K1 | K2 | K3 | K4 |
| --- | --- | --- | --- | --- |
| EDIT 1 | WAVE | FAT | GRIND | METAL |
| EDIT 2 | CRUSH | FEED | CUT | RES |
| EDIT 3 | WAVE2 | MIX | SUB | MODE |

WAVE/MIX mezclan osciladores; CUT/RES modelan el filtro; GRIND/METAL/CRUSH producen texturas más agresivas.

**Polifonía dinámica:** Todas las pistas comparten las voces disponibles. La cantidad depende de los sonidos, capas, efectos y tiempos de release. Incluso los presets de un mismo motor pueden tener distinta polifonía. POLY y UNISON también tienen límites de voces diferentes. Para capas densas usá la configuración de fábrica de dos núcleos a 320 MHz; reducí capas o release si se cortan notas.

### Sonidos de fábrica en v1.0

La biblioteca de fábrica contiene 96 sonidos de los diez motores melódicos. Muchos presets llevan nombres de filósofos y pensadores.


## 4. Motores de sonido

Elegí una pista y un motor, luego abrí **EDIT**. Girá **SELECT** para recorrer sus páginas y modificá los controles con K1–K4.

### Motores de sonido melódicos

Estos motores siguen disponibles junto a los nuevos. Elegí un preset para escuchar su carácter y ajustá sus parámetros desde EDIT.

| Motor | Sonido y controles principales |
| --- | --- |
| **ANALOG** | Síntesis sustractiva para bajos cálidos, leads, pulsos y pads; osciladores, desafinación, filtro y drive. |
| **PHASE** | Distorsión de fase para metales sintéticos, campanas, teclas y bajos expresivos; DCW y ENV transforman la forma de onda. |
| **LOFI** | Sonidos de chip, tablas de ondas, bytebeat y texturas de videojuegos; CHIP, WAVE, DUTY, SWEEP y reducción digital. |
| **VOICE** | Vocales cantadas, coros, voces robóticas y frases; VOWEL, VOWEL2 y TALK transforman los formantes. |
| **WHEEL** | Órgano de ruedas tonales con registros, percusión, clic de tecla, saturación y efecto rotatorio. |
| **NOISE** | Viento, lluvia, chasquidos, ruidos metálicos y registros de desplazamiento; MODE, COLOR, FREQ y PEAK. |
| **FM6** | FM de seis operadores: pianos eléctricos, campanas, bajos y timbres digitales; algoritmos y envolventes por operador. |


### Motores melódicos adicionales de MASHINA

**ATMOS — pads y texturas en movimiento.** Probá **KANT**, **BURKE** o **JEFFERSON**. **WAVE** selecciona la onda; **MORPH**, **DENSITY** y **DRIFT** transforman sus capas; **CUT/RES** controlan el filtro, y **TEXTURE/SHIMMER** agregan color. **BREATH** crea cambios de volumen, **MOTION** determina la velocidad, **FLOW** modifica el timbre en el tiempo y **SPREAD** separa los osciladores. Para acordes superpuestos, comenzá con movimientos sutiles.

**BRASS — saxofones y metales electrónicos.** No intenta reproducir perfectamente instrumentos acústicos: su sonido es deliberadamente sintético. **TYPE 0** da un carácter de saxo y **127** se acerca a la trompeta, con híbridos en medio. **PRESS** cambia la intensidad, **BUZZ** el borde áspero, **BREATH** el aire y **BODY/FORMNT** la resonancia. **GROWL** agrega rugosidad y **ATTACK** define el comienzo. En la tercera página, **FAT, GRIND, METAL, CRUSH** permiten sonidos exagerados. Probá **HUME**, **DIDEROT** o **HOLBACH**.

**INDUSTRIAL — bajos y leads melódicos agresivos.** **WAVE** elige la onda principal; **FAT** la engrosa; **GRIND, METAL, CRUSH y FEED** generan distorsión y aspereza; **CUT/RES** moldean el filtro. La tercera página ofrece **WAVE2, MIX, SUB y MODE** para el segundo oscilador y graves adicionales. Empezá con **PASCAL**, **NEWTON**, **CAVENDISH** o **LOCKE**.

### Monitor de interpretación

Mantené **PLAY** para abrir PERFORMANCE. Las seis pistas muestran el preset, motor, modo solicitado, voces mantenidas/activas (H/V) y carga de CPU. T5 y T6 muestran OFF con cuatro pistas activas. Girá **ALGORITHM** para seleccionar una pista habilitada (marca naranja) sin cambiar la pista que editabas. Soltá todas las notas y esperá a que se apague el sonido; con **K1** recorré **FULL** (44,1 kHz), **22K** (22,05 kHz) y **11K** (11,025 kHz). A la izquierda sube la calidad, a la derecha baja la frecuencia. Los diez motores melódicos admiten los tres modos. F/22/11 indica las voces activas a cada frecuencia real. Tocá PLAY u otra tecla de sección para salir.

FULL conserva el sonido original; 22K y 11K reducen el trabajo del motor, con posibles cambios en el timbre, los agudos y aliasing. El DAC, el reloj de control y los efectos compartidos mantienen su frecuencia. Si se cortan notas, reducí la frecuencia de las pistas más exigentes, luego la calidad de FX o apagá el EQ innecesario. La polifonía depende de sonidos, efectos, frecuencia y CPU; no es fija.

**Rate fallback (RATE FB):** mantené HOME, elegí la página RATE de SYSTEM con SELECT y usá K1.

| Opción | Comportamiento |
| --- | --- |
| **OFF** (predeterminada) | Respeta estrictamente la frecuencia elegida; se admite aliasing en notas altas o sonidos ricos en armónicos. |
| **22K** | Una voz a 11K puede subir a 22K si lo requiere la protección espectral del motor; nunca a FULL. |
| **FULL** | Una voz a 11K puede subir a 22K o FULL; una a 22K puede subir a FULL si lo requiere dicha protección. |

El aumento de frecuencia depende del tono efectivo y las protecciones del motor, no de la carga de CPU; no es automático para todos los motores. La fila muestra el modo solicitado y F/22/11 las frecuencias reales. SAVE PROJECT y LOAD/LIVE RECALL conservan los seis modos y RATE FB, y RESTORE LAST conserva los cambios sin guardar tras un período de reposo. SOLO momentáneo no se guarda.

MASHINA se centra en síntesis melódica. Para baterías y percusión usá [MASHINA DRUMS](https://github.com/MishaMashinaMM/mashina-drums-fw).

## 5. Macros MIDI y comandos CC

Abrí **REC**. Cada proyecto guarda hasta **32 macros**. Para crear una: presioná **OCT+**, enviá un CC desde el controlador, elegí la pista y el parámetro, girá su perilla y regresá a REC. Guardá el proyecto.

| Control | Acción |
| --- | --- |
| SELECT | Recorrer páginas. |
| **ALGORITHM** | Activar/desactivar |
| **K1** | **RNG** rango continuo o **TGL** conmutador |
| **K2 / K3** | Extremos A/B, **0–127** |
| **K4** | Invertir el sentido |
| **OCT−** | Borrar; confirmar con OCT+ |

**Y** significa activa, **N** desactivada, **S** suspendida si falta el motor. Para cambiar número/canal CC o destino, borrá y recreá la macro.

**CC88/89/90** seleccionan temporalmente RX 1 (**valor 64–127**) o RX 2 (**0–63**) para T1/T2/T3. **CC85** aleatoriza suavemente, **CC86** más intensamente y **CC87** recupera el sonido actual tal como estaba antes de aleatorizarlo. Para CC85–87 usá canales MIDI **13–15** (T1/T2/T3), valor **64–127** para ejecutar y **0–63** para rearmar. Funciona con el sonido actualmente cargado, sea un preset de fábrica, uno de usuario o un sonido de proyecto, sin necesidad de guardarlo antes. CC87 recupera sus parámetros originales sin cortar las notas. Cambiar de preset establece una referencia nueva. Compatible con todos los motores melódicos, incluidos ATMOS, BRASS, INDUSTRIAL y FM6. Los selectores de onda y de patch quedan protegidos.

### Crear y administrar macros REC

1. Abrí **REC**, pulsá **OCT+**.
2. Enviá un CC desde el controlador: quedan capturados el número y el canal.
3. Seleccioná la pista y el parámetro de destino.
4. Girá una vez la perilla K correspondiente.
5. Regresá a REC, ajustá valores y guardá el proyecto.

| Control REC | Acción |
| --- | --- |
| SELECT | Recorrer páginas. |
| ALGORITHM | Activar/desactivar |
| K1 | **RNG** (rango continuo) / **TGL** (dos valores) |
| K2/K3 | Límites mínimo/máximo o A/B, **0–127** |
| K4 | Invertir dirección |
| OCT− | Solicitar borrado: **OCT+** confirma, OCT− cancela |

**Y** indica activa; **N**, desactivada; **S**, suspendida temporalmente porque el motor de destino no está seleccionado. La macro vuelve a funcionar cuando regresa el motor. **Número de CC, canal y destino no se editan**: borrá y creá nuevamente. Varias macros pueden compartir CC/canal y controlar parámetros distintos.

### MIDI Learn es independiente de REC

**MIDI Learn** es una función **global** con **32 destinos aprendidos adicionales**. Abrí **HOME (mantener) → MIDI → LEARN**, elegí un parámetro y mové el controlador. Sus asignaciones no son las macros REC guardadas en proyectos.

### Atajos CC dedicados

| CC | Acción |
| --- | --- |
| CC88 / CC89 / CC90 | Cambiar temporalmente RX de T1 / T2 / T3 |
| CC85 | Aleatorización suave de parámetros melódicos |
| CC86 | Aleatorización intensa |
| CC87 | Restaurar parámetros del último sonido guardado |

Para **CC88–90**, el valor **0–63 selecciona RX 2** y **64–127 RX 1**, desde cualquier canal MIDI entrante. Cambia el RX en vivo, no la asignación de canal base. SAVE PROJECT guarda el cambio en vivo actual; LOAD y LIVE RECALL restauran el ruteo guardado.

Para **CC85–87**, utilizá **canal 13 para T1, 14 para T2, 15 para T3**. Un valor **64–127 ejecuta**, **0–63 rearma**. CC87 restaura parámetros sin cortar notas sostenidas si no cambió el motor.

## 6. Efectos, proyectos y actuación

Las barras verticales ecualizan **la mezcla final, incluidos los efectos**. K1 LOW, K2 MID y K3 HIGH (±15 dB); K4 ON/OFF. Guardá el proyecto.

En SAVE → PROJECT, elegí 01–27 con K1; K3 LOAD o K4 SAVE, confirmá con OCT+. Cada proyecto contiene los seis sonidos con sus cambios y los ajustes de interpretación (mixer, MIDI, zonas, afinación, macros, FX QUALITY, EQ y FULL/22K/11K). No hace falta guardar los sonidos en USER primero. Un asterisco indica un preset modificado; cambiar un preset no altera proyectos guardados. Cada proyecto guarda los seis modos FULL/22K/11K y RATE FB con los seis sonidos editados.

Mantené REC para entrar en Live Recall; pulsá una de las 27 teclas para cargar el proyecto 01–27. Mantené REC otra vez para tocar normalmente.

Para detener inmediatamente las notas y los efectos (**PANIC**), mantené **GLO** y presioná **OCT−**. No borra el proyecto.


### EQ global: bandas exactas

| Banda | Frecuencia | Ganancia |
| --- | --- | --- |
| LOW | **50 Hz** | −15 a +15 dB |
| MID | **700 Hz** | −15 a +15 dB |
| HIGH | **10 kHz** | −15 a +15 dB |
| ON | Activar / omitir EQ | — |

Las barras verticales ecualizan **la mezcla final, incluidos los efectos**. K1 LOW, K2 MID y K3 HIGH (±15 dB); K4 ON/OFF. Guardá el proyecto.

### FX QUALITY

En **GLO → MIX → FX QUALITY**, K1 DIST, K2 CHORUS, K3 DELAY y K4 REVERB seleccionan **OFF / LITE / FULL**. OFF desactiva el efecto globalmente, LITE aligera el sonido, FULL ofrece el efecto completo. Los niveles por pista siguen ajustables; chorus, delay y reverb retornan en mono, con panorama estéreo en las pistas. Cambiar calidad puede cortar colas. Guardá el proyecto.

### SAVE → LIBRARY → TOOLS

| Control | Acción |
| --- | --- |
| K1 | **INIT SOUND** — reiniciar el sonido |
| K2 | **CLEAR SLOT** — borrar definitivamente el slot seleccionado, previa confirmación |
| K3 | **NEW PROJECT** — crear proyecto |
| K4 | **CPU TEST** — prueba de CPU |

Cada proyecto guarda los seis modos FULL/22K/11K y RATE FB con los seis sonidos editados.

### Live Recall

Mantené REC para entrar en Live Recall; pulsá una de las 27 teclas para cargar el proyecto 01–27. Mantené REC otra vez para tocar normalmente.

### PANIC y respaldo

**Mantené GLO y pulsá OCT−** para detener todas las voces, los efectos, las notas retenidas y sustain. La pantalla indica PANIC MODE mientras sostenés GLO. **No borra el proyecto**.



## 7. Gestión de presets y biblioteca web

### 128 posiciones fijas de presets

USER 001–032 se puede editar y guardar; LIBRARY 033–128 contiene 96 sonidos de fábrica de solo lectura.

### Guardar un preset editado en FM1

Elegí una pista y editá el sonido. Abrí **SAVE → USER** (SOUND). K1 elige 001–032, K2 LOAD carga, K3 ERASE borra con confirmación y K4 SAVE guarda el sonido. Elegí la acción y pulsá OCT+; introducí el nombre y confirmá. Una posición ocupada pide confirmar la sustitución. Guardar asigna USER a la pista.

### 27 proyectos independientes (01–27)

En SAVE → PROJECT, elegí 01–27 con K1; K3 LOAD o K4 SAVE, confirmá con OCT+. Cada proyecto contiene los seis sonidos con sus cambios y los ajustes de interpretación (mixer, MIDI, zonas, afinación, macros, FX QUALITY, EQ y FULL/22K/11K). No hace falta guardar los sonidos en USER primero. Un asterisco indica un preset modificado; cambiar un preset no altera proyectos guardados. Cada proyecto guarda los seis modos FULL/22K/11K y RATE FB con los seis sonidos editados.

Mantené REC para entrar en Live Recall; pulsá una de las 27 teclas para cargar el proyecto 01–27. Mantené REC otra vez para tocar normalmente.

RESTORE LAST ON recupera el último estado, incluso cambios sin guardar después del reposo. OFF carga el proyecto 01 si existe.

### Biblioteca web y copias completas

Abrí Web Library en Chrome o Edge, conectá por USB MIDI y pulsá Connect FM1. En USER usá Add factory sounds / Add device sounds, elegí destino, encolá y pulsá Write USER changes. En PROJECTS importá JSON o Add device projects, elegí destino, encolá y pulsá Write PROJECT changes. Save collection exporta la colección. En BACKUP, Save 27-project backup exporta todos los proyectos y Save complete device backup incluye también los 32 USER, ajustes y estado sin guardar. Restore complete backup restaura los objetos uno a uno; no desconectes el USB.

### Guardar una copia completa en USB

Conectá una memoria FAT32 con la carpeta **MASHINA** en la raíz mediante un adaptador USB OTG alimentado. Desconectá la computadora, dejá de tocar y soltá todas las teclas.

1. Abrí **GLO → SYSTEM → USB STORAGE**, pulsá OCT+, girá **PRESETS** para elegir **SAVE BACKUP** y pulsá OCT+.
2. En NAME BACKUP el nombre predeterminado es **BACK**. Usá las teclas o K1 (cursor) y K2 (carácter): hasta ocho letras latinas mayúsculas, números, guiones o guiones bajos. OCT+ guarda; OCT− cancela.
3. Esperá el nombre del archivo seguido de **SAVED**. El .MFB se guarda en MASHINA. **Un archivo .MFB del mismo nombre se sustituye sin aviso.** Los de otros nombres se conservan.

Se incluyen los 27 proyectos, las 32 posiciones USER, los ajustes globales y los cambios en vivo sin guardar, pero no los sonidos de fábrica ni los emparejamientos Bluetooth. No cortes la alimentación ni desconectes la memoria durante el guardado. Necesitás espacio contiguo para la copia nueva completa y una entrada libre de directorio si el nombre es nuevo. Web Library abre .MFB y los convierte a JSON. Conservá otra copia por separado.

### Restaurar una copia completa desde USB

Si ya guardaste un .MFB desde el FM1 en la carpeta MASHINA, omití los pasos 1–2.

1. En **Web Library → BACKUP**, pulsá **Save complete device backup** o elegí una copia JSON completa con **Choose complete device backup**. Después pulsá **Export USB Backup (.MFB)**.
2. Usá una memoria USB formateada en FAT32. Creá la carpeta **MASHINA** en la raíz y copiá allí el archivo .MFB. Podés guardar varias copias con nombres distintos.
3. Desconectá la computadora, dejá de tocar y soltá todas las teclas. Conectá la memoria mediante un adaptador USB OTG alimentado. Abrí **GLO → SYSTEM → USB STORAGE**.
4. Pulsá **OCT+**, elegí **LOAD BACKUP** con PRESETS y confirmá con OCT+, girá **PRESETS** para elegir una, pulsá **OCT+** para cargar y otra vez **OCT+** para confirmar; **OCT−** cancela.
5. Esperá **BACKUP VERIFIED**. Podés tocar sin reiniciar ni usar SAVE. USB MIDI/audio no está disponible en modo host. Para volver al modo dispositivo, pulsá OCT− en USB STORAGE, desconectá el adaptador cuando se indique y pulsá OCT− de nuevo.

PRESETS cambia la selección; el borde naranja marca la opción o el archivo seleccionado. La pantalla de confirmación muestra su nombre.

La restauración sustituye los 27 proyectos, las 32 posiciones USER (también las vacías), los ajustes globales y la actuación sin guardar. No incluye los sonidos de fábrica ni los emparejamientos Bluetooth. Mantené la alimentación y la memoria conectada hasta finalizar. Conservá la copia JSON completa por separado; si falla una escritura, repetí la restauración con la copia original.

### Instalación inicial

La primera instalación desde el sistema antiguo A–D u otro firmware borra los datos incompatibles, incluidos USER, proyectos, ajustes y conexiones Bluetooth. Guardá una copia con la antigua biblioteca antes de instalar. Los respaldos completos y proyectos antiguos no se pueden restaurar directamente. Las actualizaciones compatibles conservan datos.

## 8. Ejemplos para tocar en vivo

**Capas:** T1 y T2 con RX 1 y zonas superpuestas, sonidos distintos y panorama separado.

**Split:** T1 y T2 con RX 1 y rangos MIN/MAX de ZONES que no se superponen.

**Cambio por velocidad:** T1 1–80 y T2 81–127 con el mismo RX y el mismo rango de notas.

**Un pedal para varios parámetros:** creá varias macros REC con el mismo CC y canal y distintos destinos.


---

MASHINA v1.0 · M-VAVE FM1
