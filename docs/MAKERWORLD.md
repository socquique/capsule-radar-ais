# MakerWorld listing — Capsule Radar · Marine

Paste-ready copy for the MakerWorld model page. English first, Spanish below.
Cover images: use the built-device photos (tilt stand + glowing scope) and a slicer
screenshot of the plate.

---

## English

**Title:** Capsule Radar — Marine · Live AIS Ship Radar (ESP32-S3 Round AMOLED)

**Summary:** A glowing round desk radar on a tilt stand that plots real ships around you from a live AIS feed — magnetic snap-on back, built-in alert speaker, flashed from your browser in a minute. No AMS; assembles with 6 magnets + 3 tiny screws.

### 🚢 Capsule Radar — Marine

A polished desk gadget that turns the **Waveshare ESP32-S3-Touch-AMOLED-1.75** (round 466×466 AMOLED, capacitive touch) into a **live AIS ship radar**. It pulls nearby vessels over WiFi and plots them on a glowing radar scope centred on your home, harbour, or a spot by a navigable river — useful by the coast *and* inland. Marine sibling of **Capsule Radar** (the aircraft version).

#### ✨ Features
- **Live vessel traffic** on an animated radar scope with a rotating sweep + coastline map.
- **Ship glyphs rotated by course (COG)**, fading trails; anchored/moored vessels as quiet dots.
- **Tap a vessel** → name, distance, speed (SOG), course, heading, nav status, destination.
- **Swipe** between Radar / List / Stats; on-screen range button (2 / 5 / 10 / 20 / 40 nm); themes.
- **Adjustable tilt stand** to angle the scope just right.
- **Magnetic snap-on back** — fast, tool-light assembly.
- **Built-in speaker** for zone / proximity alert pings (e.g. a vessel entering the harbour).

#### 🖨️ Printing — no AMS / no multi-material needed
Each part prints in a **single colour**, so any printer works (I used a black case + orange stand).
- Parts: **front case/bezel**, **magnetic back cover (+ speaker holder)**, **tilt stand**.
- Material: **PLA or PETG** · Layer height: **0.2 mm** · Walls: **3** · Infill: **15%**
- Supports: **minimal — only on the bezel ring that holds the screen**.
- Total print time: **~2 hours**.

#### 🧰 What you need
- **Waveshare ESP32-S3-Touch-AMOLED-1.75** board — buy it **without the plastic case** (this enclosure replaces it).
- **USB-C data cable** (power + flashing); optional 3.7 V LiPo (MX1.25) for cordless use.
- **6× ⌀6 × 2 mm neodymium disc magnets** (press-fit — 3 in the case, 3 in the back cover).
- **3× M2 × 6 mm screws** to fasten the screen/board to the bezel ring.
- The Waveshare **speaker** (MX1.25) for alert sounds (optional).
- The tilt pivot uses **printed pins** — no hardware there.
- **Ship data:** your own AIS receiver (RTL-SDR or dAISy + [AIS-catcher](https://docs.aiscatcher.org/)) for the best coverage. Without one the radar uses **[Open Waters AIS](https://openwaters.io/ais/)** online, no key needed: good in Norway, Finland and near its volunteer receivers, sparse elsewhere. **Check your area on [openwaters.io/ais](https://openwaters.io/ais/) first.**

#### 🔩 Assembly (easy — no tools)
1. Press-fit the **6 magnets** into the case and back cover.
2. **Screw the screen to the bezel ring with the 3× M2×6 screws.**
3. Plug the speaker into the **SPK** connector and tuck it into the back.
4. Snap the **magnetic back** on.
5. Clip the case into the **tilt stand** with the **printed pins**; angle to taste.
6. **Flash & set up** (next).

#### ⚡ Flash & set up — no toolchain
1. Open the **browser web-flasher** (Chrome/Edge), plug the board in, click **Install**:
   👉 **https://socquique.github.io/capsule-radar-ais/**
2. Join the **`CapsuleMarine-Setup`** WiFi from your phone and enter your WiFi and, if you have one, your receiver's address.
3. Set your home location and fine-tune anything at `http://capsule-marine.local/`.

> 📡 **No receiver?** The radar uses Open Waters, no account or key. Where it has no coverage the scope stays empty: a receiver of your own fixes that.

#### 🔁 Same screen? Build my other gadgets too
This runs on the **Waveshare ESP32-S3-Touch-AMOLED-1.75**. If you already have that screen, you can print + flash these too — one board, three desk toys:

| Project | What it is | Link |
|---|---|---|
| **Capsule Radar** | Live ADS-B **aircraft** radar (the original) | https://makerworld.com/en/models/2907695-capsule-radar-live-flight-radar-desk-gadget |
| **TamaPoke** | A Poké Ball **Tamagotchi** virtual pet | https://makerworld.com/en/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi |

#### 🛠️ Open source
MIT-licensed firmware: **https://github.com/socquique/capsule-radar-ais** — PRs, themes & remixes welcome. Built with PlatformIO + LVGL + arduinoWebSockets.

#### 📝 Notes
Educational / **non-commercial** project. AIS data from your own RTL-SDR / dAISy receiver (fully local), or from **Open Waters AIS** (free for personal use, credited on screen). Coverage is best near coasts, ports and busy waterways.

**Tags:** `ESP32` `ESP32-S3` `AIS` `radar` `marine` `boat` `ship-tracker` `AMOLED` `Waveshare` `desk-gadget` `LVGL` `nautical` `no-AMS`

---

## Español

**Título:** Capsule Radar — Marine · Radar de barcos AIS en vivo (ESP32-S3 AMOLED redonda)

**Resumen:** Un radar redondo de sobremesa sobre soporte basculante que dibuja los barcos reales a tu alrededor desde un feed AIS en vivo — trasera magnética, altavoz de avisos integrado, y se flashea desde el navegador en un minuto. Sin AMS; se monta con 6 imanes + 3 tornillos pequeños.

### 🚢 Capsule Radar — Marine

Un gadget de sobremesa que convierte la placa **Waveshare ESP32-S3-Touch-AMOLED-1.75** (AMOLED redonda 466×466, táctil capacitiva) en un **radar de barcos AIS en vivo**. Trae por WiFi los buques cercanos y los dibuja en un scope de radar centrado en tu casa, puerto o un punto junto a un río/canal navegable — útil en la costa *y* en interior. Hermano marino de **Capsule Radar** (la versión de aviones).

#### ✨ Características
- **Tráfico de buques en vivo** sobre un scope animado con barrido giratorio + mapa de costa.
- **Glifos de barco rotados por rumbo (COG)**, estelas que se desvanecen; fondeados/amarrados como puntos.
- **Toca un barco** → nombre, distancia, velocidad (SOG), rumbo, heading, estado de navegación, destino.
- **Desliza** entre Radar / Lista / Stats; botón de rango en pantalla (2 / 5 / 10 / 20 / 40 nm); temas.
- **Soporte basculante** para inclinar la pantalla a tu gusto.
- **Trasera magnética** — montaje rápido y casi sin herramientas.
- **Altavoz integrado** para avisos de zona / proximidad (p. ej. un barco entrando al puerto).

#### 🖨️ Impresión — sin AMS / sin multimaterial
Cada pieza se imprime a **un solo color**, así que vale cualquier impresora (yo usé carcasa negra + soporte naranja).
- Piezas: **carcasa/bisel frontal**, **tapa trasera magnética (+ alojamiento del altavoz)**, **soporte basculante**.
- Material: **PLA o PETG** · Altura de capa: **0,2 mm** · Perímetros: **3** · Relleno: **15%**
- Soportes: **mínimos — solo en el aro que sujeta la pantalla**.
- Tiempo total de impresión: **~2 horas**.

#### 🧰 Qué necesitas
- Placa **Waveshare ESP32-S3-Touch-AMOLED-1.75** — cómprala **sin la carcasa de plástico** (esta caja la sustituye).
- **Cable USB-C de datos** (alimentación + flasheo); LiPo 3,7 V (MX1.25) opcional para usarlo sin cable.
- **6 imanes de neodimio ⌀6 × 2 mm** (a presión — 3 en la carcasa, 3 en la tapa).
- **3 tornillos M2 × 6 mm** para fijar la pantalla/placa al aro del bisel.
- El **altavoz** Waveshare (MX1.25) para los avisos (opcional).
- El pivote del soporte usa **pasadores impresos** — ahí no hay tornillería.
- **Datos de barcos:** tu propio receptor AIS (RTL-SDR o dAISy + [AIS-catcher](https://docs.aiscatcher.org/)) para la mejor cobertura. Sin él, el radar usa **[Open Waters AIS](https://openwaters.io/ais/)** por internet, sin clave: buena en Noruega, Finlandia y cerca de sus receptores voluntarios, escasa en otros sitios. **Mira tu zona en [openwaters.io/ais](https://openwaters.io/ais/) antes.**

#### 🔩 Montaje (fácil — sin herramientas)
1. Mete a presión los **6 imanes** en la carcasa y la tapa.
2. **Atornilla la pantalla al aro del bisel con los 3 tornillos M2×6.**
3. Conecta el altavoz al conector **SPK** y acomódalo en la trasera.
4. Encaja la **tapa magnética**.
5. Monta la carcasa en el **soporte basculante** con los **pasadores impresos**; inclínala a gusto.
6. **Flashea y configura** (abajo).

#### ⚡ Flasheo y configuración — sin toolchain
1. Abre el **flasher web** (Chrome/Edge), enchufa la placa y pulsa **Install**:
   👉 **https://socquique.github.io/capsule-radar-ais/**
2. Únete al WiFi **`CapsuleMarine-Setup`** desde el móvil e introduce tu WiFi y, si tienes, la dirección de tu receptor.
3. Pon tu ubicación y ajusta lo demás en `http://capsule-marine.local/`.

> 📡 **¿Sin receptor?** El radar usa Open Waters, sin cuenta ni clave. Donde no tiene cobertura el radar se queda vacío: un receptor propio lo arregla.

#### 🔁 ¿Misma pantalla? Monta también mis otros gadgets
Funciona sobre la **Waveshare ESP32-S3-Touch-AMOLED-1.75**. Si ya tienes esa pantalla, puedes imprimir + flashear estos también — una placa, tres juguetes de escritorio:

| Proyecto | Qué es | Enlace |
|---|---|---|
| **Capsule Radar** | Radar de **aviones** ADS-B en vivo (el original) | https://makerworld.com/es/models/2907695-capsule-radar-live-flight-radar-desk-gadget |
| **TamaPoke** | Un **Tamagotchi** Pokéball (mascota virtual) | https://makerworld.com/es/models/2937822-tamapoke-a-pokemon-pokeball-tamagotchi |

#### 🛠️ Open source
Firmware con licencia MIT: **https://github.com/socquique/capsule-radar-ais** — PRs, temas y remixes bienvenidos. Hecho con PlatformIO + LVGL + arduinoWebSockets.

#### 📝 Notas
Proyecto educativo / **no comercial**. Datos AIS de tu propio receptor RTL-SDR / dAISy (totalmente local), o de **Open Waters AIS** (gratis para uso personal, citado en pantalla). La cobertura es mejor cerca de costas, puertos y vías navegables concurridas.

**Etiquetas:** `ESP32` `ESP32-S3` `AIS` `radar` `marine` `barcos` `AMOLED` `Waveshare` `gadget` `LVGL` `nautico` `sin-AMS`
