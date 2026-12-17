# MASHINA — Manual de usuario para FM1

MASHINA convierte el M-VAVE FM1 en un módulo de sonido de seis pistas para teclados, pads y controladores MIDI externos. Esta guía explica cómo configurarlo y tocar en vivo.

## 1. Controles y navegación

**HOME** vuelve a la pantalla principal; mantenelo presionado para abrir el menú de configuración. **GLO** abre el mezclador y los ajustes globales. **EDIT** edita el motor de sonido; **ENV**, **LFO** y **FX** controlan envolventes, modulación y efectos. **SAVE** administra sonidos y proyectos. **SEQ** — No se usa para secuenciar canciones ni mapear baterías. **PLAY** — Mantenelo presionado para abrir el monitor de interpretación. **REC** abre las macros MIDI. No hay secuenciador de canciones.

Girando **SELECT** se cambia de página; **ALGORITHM** selecciona una pista cuando no tiene una función específica. **K1–K4** modifican los valores visibles. **OCT−/OCT+** cambian la octava del teclado del FM1.

Para abrir el menú mantené **HOME**; sus páginas son **SCREEN**, **AUDIO**, **MIDI**, **USB**, **CONTROLS** y **SYSTEM**. En **AUDIO → TRACKS** elegís cuatro o seis pistas activas. **MIDI → LEARN** permite aprender controles; **LEARN CLEAR** borra asignaciones. **SYSTEM → ABOUT** presenta información del equipo.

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

**RESTORE LAST (SYSTEM):** al activarlo, el FM1 recuerda la última configuración de interpretación que puede guardar, incluidos mezclador, EQ, FX QUALITY, TRACKS (4/6), mutes persistentes, ruteo MIDI, modos FULL/22K por pista, afinación, tiempos y macros, cuando dejás de tocar y el equipo queda en reposo. Dale tiempo para guardar antes de apagarlo. Guardá los sonidos editados en USER y los proyectos importantes de forma explícita. No sustituye una copia completa.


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

Mantené **PLAY** para abrir el monitor de interpretación. Se ven las seis pistas con su preset, motor, calidad, voces mantenidas/activas (H/V) y carga de CPU. Las pistas 5 y 6 muestran OFF si solo hay cuatro habilitadas. Girá **ALGORITHM** para elegir una pista habilitada; la marca naranja indica la selección. No cambia la pista que estabas editando antes de abrir el monitor. Girá **K1** a la izquierda para **FULL**, a la derecha para **22K**. Los diez motores admiten ambos modos, incluso VOICE con WORDS. FULL conserva el sonido original. Algunos sonidos o notas pueden pasar automáticamente a FULL cuando sea necesario. Soltá todas las notas y esperá a que se apague el sonido antes de cambiar. 22K facilita las capas densas, con menos detalle en los agudos o un carácter sonoro distinto. Si se cortan notas, probá 22K en las pistas más exigentes y luego reducí la calidad de efectos en GLO > FX QUALITY o desactivá los efectos y el EQ que no necesites. La polifonía disponible depende de los sonidos y ajustes; no es una cifra fija. El ajuste es independiente por pista. SAVE PROJECT guarda los seis modos junto con FX QUALITY, EQ, TRACKS (4/6), silencios, niveles, panorámica y enrutamiento MIDI (incluido el enrutamiento en vivo CC88–90) para la sección A–D elegida. LOAD y LIVE RECALL restauran estos ajustes juntos. RESTORE LAST también los recuerda. Las secciones antiguas sin modos guardados se cargan en FULL y mantienen la cantidad de pistas actual. El SOLO momentáneo no se guarda. Pulsá PLAY u otro botón de sección para salir.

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

En **SAVE** guardá sonidos y proyectos. Cada sección A–D conserva referencias a presets, mezcla, MIDI, zonas, afinación, tiempos, macros, FX QUALITY, EQ, ajustes de GLO → MAP y modos FULL/22K por pista. **SAVE → LIBRARY → TOOLS** ofrece: **K1 INIT SOUND**, **K2 CLEAR SLOT** (borra permanentemente después de confirmar), **K3 NEW PROJECT** y **K4 CPU TEST**.

Para **Live Recall**, mantené presionado **REC**. Después tocá **FX, SEL, ENV o LFO** para cargar los proyectos **A, B, C o D**. Mantené REC otra vez para salir.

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

Cada sección guarda referencias a presets, mezcla, MIDI, zonas, afinación, tiempos, macros, FX QUALITY, EQ, ajustes de GLO → MAP y modos FULL/22K por pista. Al cargar otro proyecto sin guardar podés perder cambios.

### Live Recall

Mantené pulsado **REC** para entrar. Luego tocá **FX / SEL / ENV / LFO** para cargar slots **A / B / C / D**. Mantené REC otra vez para salir. Las notas anteriores se detienen al cambiar de proyecto, aunque las colas de delay/reverb pueden terminar naturalmente.

### PANIC y respaldo

**Mantené GLO y pulsá OCT−** para detener todas las voces, los efectos, las notas retenidas y sustain. La pantalla indica PANIC MODE mientras sostenés GLO. **No borra el proyecto**.



## 7. Gestión de presets y biblioteca web

### 128 posiciones fijas de presets

**USER 001–032** (Program Change 0–31): sonidos editables que se guardan en FM1. **LIBRARY 033–128** (PC 32–127): 96 sonidos de fábrica reemplazables desde la biblioteca web; se pueden restablecer. Abrí **SAVE → PRESETS**; K4 elige BANK: ALL / USER / LIB, K1 y el encoder PRESETS recorren posiciones, K2 selecciona el motor; K3 marca o desmarca el favorito. Las posiciones USER vacías conservan su número. Guardá cualquier sonido editado primero en USER. El catálogo offline contiene 96 sonidos melódicos, incluidas voces FM6.

### Guardar un preset editado en FM1

Elegí una pista y editá el sonido. Abrí **SAVE → USER** (SOUND). K1 elige 001–032, K2 LOAD carga, K3 ERASE borra con confirmación y K4 SAVE guarda el sonido. Elegí la acción y pulsá OCT+; introducí el nombre y confirmá. Una posición ocupada pide confirmar la sustitución. Guardar asigna USER a la pista. **T1: ASSIGN PRESET** pide cargar un preset numerado; **T1: SAVE PRESET** pide guardar primero el sonido editado. El número identifica la pista.

### Ocho proyectos con secciones A–D

Al guardar un proyecto, Tn: SAVE SOUND! indica cambios de sonido sin guardar en la pista n. Guardá el sonido primero; SAVE TO USER SLOT indica que el sonido LIBRARY editado debe guardarse en USER. Usá posiciones distintas para sonidos diferentes en cada proyecto. El mezclador, ruteo y otros ajustes del proyecto se guardan directamente.


Cada proyecto tiene cuatro secciones, hasta seis referencias a presets numerados y ajustes independientes: niveles y panorama, TRACKS (4/6), mutes persistentes y enrutamiento MIDI (GLO → MAP, incluidos los cambios en vivo CC88–90), zonas de notas y velocidad, velocidad fija, transposición, afinación fina, retardo de notas, macros CC, los cuatro ajustes FX QUALITY (OFF / LITE / FULL), las tres ganancias de EQ y EQ ON/OFF, y el modo FULL/22K de cada pista. LOAD y LIVE RECALL restauran estos ajustes juntos. El SOLO momentáneo no se guarda. Los sonidos no se duplican en los proyectos: reemplazar un preset modifica todos los proyectos que lo referencian. Para conservar variantes, guardalas en posiciones USER distintas. No se guardan cambios de sonido sin guardar primero el preset. **REC (mantener) + FX / SEL / ENV / LFO** llama A / B / C / D del proyecto elegido. No se permite borrar USER si deja una referencia sin sonido.

### Biblioteca web y copias completas

[MASHINA Web Library](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/) — Chrome / Edge, USB MIDI.

En BACKUP pulsá **Connect FM1**. El diálogo muestra la lectura y verificación automáticas. Esperá a que termine. No se descarga ningún archivo salvo que pulses **Save complete backup**. Después de escribir, los datos se actualizan automáticamente. Usá **Refresh device data** si modificaste el FM1 fuera del navegador.

Usá **Add factory sounds** o **Add device sounds** para añadir sonidos a Available presets. **Import JSON** combina colecciones y **Open collection** reemplaza la lista. Quitá con × o **Remove selected**. **Save collection** pide un nombre y guarda toda la lista restante. Una colección de sonidos sirve tanto en USER como en LIBRARY. Doble clic sobre un nombre permite editarlo directamente; Enter o clic fuera guarda, Escape cancela. Nombres de 1–12 caracteres ASCII imprimibles. Las ediciones del dispositivo se preparan hasta **Write USER changes**, **Write LIBRARY changes** o **Write PROJECT changes**; las offline son inmediatas. Cambiar el nombre del proyecto renombra las secciones A–D ocupadas.

En USER/LIBRARY importá JSON, buscá y filtrá fuentes o elegí sonidos de fábrica/del dispositivo. Arrastrá a una posición para reemplazarla o entre posiciones para mover/intercambiar. Ctrl-clic selecciona elementos, Shift-clic un rango, Ctrl+A todos los resultados del filtro (también otras páginas) o posiciones ocupadas, Escape limpia la selección. Arrastrá un grupo a posiciones consecutivas: si no entra entero, no se prepara ningún cambio. Los elementos desplazados van a las posiciones liberadas. Arrastrá elementos del dispositivo a la colección derecha y usá **Save collection** para guardar miles de sonidos o proyectos en JSON. Revisá la cola y referencias antes de Write; los sonidos activos se recargan al reemplazarlos.

En PROJECTS arrastrá proyectos A–D completos o una sección por su chip. Las referencias siguen siendo numéricas; instalá los sonidos necesarios. En BACKUP, **Save complete performance** guarda USER, LIBRARY, ocho proyectos, estado actual y ajustes, incluso cambios pendientes; se puede abrir y ordenar offline y restaurar después en FM1 con **Write complete backup**. Sólo Write escribe. Una colección de presets o proyectos no es una copia completa. Consultá la [guía](https://mishamashinamm.github.io/mashina-fm1-fw/web-library/guide.html). El puerto USB se llama **MASHINA**; volvé a seleccionarlo en el DAW si es necesario.

### Instalación inicial

Usá el [instalador](https://mishamashinamm.github.io/mashina-fm1-fw/webapp/installer/) y mantené el FM1 encendido hasta que arranque. Instalar v1.0 desde otro firmware o una versión anterior incompatible (incluida v0.14) borra automáticamente presets, proyectos y ajustes. Guardá lo que quieras conservar primero. Las actualizaciones compatibles conservan datos. No hace falta inicializar por separado.

Hacé una copia antes de actualizar. Los sonidos de batería antiguos ya no se reproducen; los proyectos que usan posiciones LIBRARY reemplazadas pueden sonar distinto. Restaurá sonidos melódicos compatibles y revisá tus proyectos.

## 8. Ejemplos para tocar en vivo

**Capas:** T1 y T2 con RX 1 y zonas superpuestas, sonidos distintos y panorama separado.

**Split:** T1 y T2 con RX 1 y rangos MIN/MAX de ZONES que no se superponen.

**Cambio por velocidad:** T1 1–80 y T2 81–127 con el mismo RX y el mismo rango de notas.

**Un pedal para varios parámetros:** creá varias macros REC con el mismo CC y canal y distintos destinos.


---

MASHINA v1.0 · M-VAVE FM1
