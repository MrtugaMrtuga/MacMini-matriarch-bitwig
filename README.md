# Projeto Matriarch — Controlador Nativo CLAP & Kit Bitwig Studio

Controlador completo para o sintetizador analógico **Moog Matriarch** dentro do **Bitwig Studio**, construído no formato nativo do próprio Bitwig (**CLAP**) com **64 macros pré-mapeadas em 8 páginas de Remote Controls (8×8)**, **MIDI CC de 14-bit**, **Global Settings via SysEx** e **Kit 100% Nativo Bitwig** (`HW Instrument`, `MIDI CC`, Modulators e `HW CV Out`).

---

## O que está incluído

1. **Plugin Nativo `Matriarch Control.clap` (macOS Universal `arm64` + `x86_64`)**
   - Formato **CLAP 1.2** (criado pela própria Bitwig em conjunto com a u-he) — suporta nativamente MIDI CC, 14-bit CC, **SysEx** e **Remote Controls** diretamente no painel do Bitwig!
   - **35 MIDI CCs verificados** do Moog Matriarch (12 contínuos em **14-bit** + 23 switches/seletores).
   - **23 Global Settings via SysEx** (firmware v1.2.3 / v1.3.0+), com proteção anti-flood (throttling de 20 ms entre mensagens SysEx).
   - **8 páginas × 8 macros = 64 Remote Control Macros** que aparecem automaticamente nos 8 knobs nativos do Bitwig Studio (`CLAP_EXT_REMOTE_CONTROLS`).
   - **Compatível com todos os Modulators do Bitwig** (LFO, Segments, Steps, Curves, Audio Sidechain, Random) nos 12 parâmetros contínuos em 14-bit!
   - Pass-through sample-accurate de notas MIDI, Pitch Bend e Aftertouch direto para o `HW Instrument` do Bitwig.
2. **Kit 100% Nativo Bitwig (`bitwig-native/`)**
   - Guia passo a passo para usar **apenas dispositivos nativos do Bitwig** (`HW Instrument` + `MIDI CC` + `Remote Controls` + `HW CV Out`).
   - Mapa completo em JSON (`bitwig-native/matriarch-cc-map.json`).
3. **Documentação Técnica Verificada (`docs/MIDI_SYSEX_REFERENCE.md`)**
   - Referência completa de todos os MIDI CCs, mensagens SysEx e transparência total sobre o que é analógico vs MIDI.

---

## Instalação Rápida no Bitwig Studio (macOS)

1. Vai a **[Releases](../../releases)** e descarrega **`MatriarchControl-macOS-Universal-v1.zip`**.
2. Faz duplo clique no `.zip` e copia **`Matriarch Control.clap`** para a pasta de plugins CLAP do teu Mac:
   ```
   ~/Library/Audio/Plug-Ins/CLAP/
   ```
   *(No Finder: `Cmd + Shift + G`, cola `~/Library/Audio/Plug-Ins/CLAP/` e larga lá o ficheiro `Matriarch Control.clap`.)*
3. Abre o **Bitwig Studio**, cria uma **Instrument Track** e coloca em série:
   ```
   [ Matriarch Control (CLAP) ]  --->  [ HW Instrument (nativo Bitwig) ]  --->  Moog Matriarch (USB-MIDI)
   ```
4. No `HW Instrument`:
   - **MIDI Out**: `Moog Matriarch` (Canal 1).
   - **Audio In**: entradas de áudio da tua placa onde o Matriarch está ligado.
5. Clica no ícone de **Remote Controls** no `Matriarch Control` — as **8 páginas de 8 macros** já estão todas mapeadas!

*(Dica macOS: se o macOS mostrar aviso de segurança por ser um plugin compilado localmente sem notarização Apple, corre no Terminal: `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/CLAP/"Matriarch Control.clap"`.)*

---

## As 8 Páginas de Macros (64 Remote Controls no Bitwig)

| Página Bitwig | 8 Macros Pré-Mapeadas |
|---|---|
| **1. Osc & Voices** | Paraphony Mode (1/2/4 Vozes), Osc 1–4 Octave (16'/8'/4'/2'), Osc 2–4 Frequency (14-bit) |
| **2. Sync & Tuning** | Hard Sync Enable, Osc 2–4 Hard Sync, Paraphonic Unison *(SysEx)*, Pitch Variance / Drift *(SysEx)*, KB Octave Transpose *(SysEx)*, Pitch Bend Range *(SysEx)* |
| **3. Perf & Glide** | Mod Wheel (14-bit), Modulation Rate (14-bit), Glide On/Off, Glide Time (14-bit), Glide Type (LCR/LCT/EXP), Gated Glide, Legato Glide, Multi Trig |
| **4. Stereo Delay** | Delay Time (14-bit), Delay Spacing (14-bit), Delay Ping Pong, Delay Sync, Delay Brightness *(SysEx)*, Delay CV Sync-Bend *(SysEx)*, Noise Filter Cutoff (14-bit), Mod Square Polarity |
| **5. Arp & Seq** | Arp/Seq Play, Hold (Latch), Mode (Arp/Seq/Rec), Pattern (Order/FW-BW/Random), Range (1–3 Oct), Rate (14-bit), Swing (14-bit), Gate Length (14-bit) |
| **6. Voice & Expr** | Note Priority *(SysEx)*, Round-Robin Mode *(SysEx)*, Restore Stolen Voices *(SysEx)*, Update Unison Note-Off *(SysEx)*, MIDI Velocity Curve *(SysEx)*, Sustain Pedal, Arp Random Repeats *(SysEx)*, Arp FW/BW Repeats *(SysEx)* |
| **7. Range & Clock** | Osc 2–4 Freq Range 0–24 st *(SysEx)*, Tuning Scale *(SysEx)*, Follow MIDI Clock *(SysEx)*, Follow MIDI Start/Stop *(SysEx)*, Send MIDI Clock *(SysEx)*, Clock In PPQN *(SysEx)* |
| **8. MIDI & Sync** | MIDI Channel (1–16), 14-bit CC Mode, Send SysEx Globals, **Sync All CCs Now**, **Sync Globals (SysEx)**, Local Control Keys *(SysEx)*, Local Control Panel *(SysEx)*, SysEx Unit ID |

---

## Transparência Total: O que é MIDI vs o que é 100% Analógico no Matriarch

O **Moog Matriarch** é um sintetizador analógico semi-modular. É importante saber exatamente o que o hardware aceita por USB-MIDI e o que só existe no domínio analógico:

| O que pediste / Controlo | Funciona por USB-MIDI? | Como controlar no Bitwig |
|---|---|---|
| **Número de osciladores / vozes** (Mono 1V / Duo 2V / Quad 4V + Unison) | **SIM** (CC 94 + SysEx 56) | Página 1 (**Paraphony Mode**) & Página 2 (**Paraphonic Unison**) |
| **Pitch / Oitava dos osciladores** (Osc 1–4 Octave + Osc 2–4 Freq 14-bit + Hard Sync + Range + Drift) | **SIM** (CC 74–77, CC 16–18 14-bit, CC 80–83, SysEx 43–45, 58) | Páginas 1, 2 e 7 |
| **Volume individual dos osciladores (Mixer Osc 1–4)** | **NÃO** (potenciómetros 100% analógicos sem MIDI) | Usar **Bitwig `HW CV Out`** -> `VCA CV IN` (volume geral) ou Attenuverter/VCA externo (ver guia CV) |
| **Filter Cutoff 1/2 & Resonance** | **NÃO** (circuitos analógicos puros sem MIDI) | Usar **Bitwig `HW CV Out`** -> `CUTOFF 1 IN` / `CUTOFF 2 IN` (1V/Oct) |
| **Stereo Analog Delay (Time, Spacing, Ping-Pong, Sync, Brightness)** | **SIM** (CC 12–13 14-bit, CC 88–89, SysEx 52–53) | Página 4 (**Stereo Delay**) |
| **Arpeggiator, Sequencer, Glide, Mod Wheel/Rate, Noise Filter** | **SIM** (CCs 14-bit + switches) | Páginas 3, 4 e 5 |

Ver receitas completas de patch CV em [`bitwig-native/BITWIG_NATIVE_SETUP.md`](bitwig-native/BITWIG_NATIVE_SETUP.md).

---

## Inspirações & Referências Verificadas

- **Ableton Live / Max for Live:** *Moog Matriarch MIDI Controller* (8ACE, maxforlive.com #6335 — organização por bancos de macros, 14-bit CC e proteção anti-flood SysEx).
- **Open-Source SysEx Editor:** `mreid/matriarch-editor` (76 Global Settings SysEx verificados para firmware v1.2.3–v1.3.0).
- **Especificação Oficial:** Moog Matriarch Firmware V1.2.0 / V1.2.3 / V1.3.0 Release Notes & `pencilresearch/midi`.

---

## Compilar a partir do Código Fonte (macOS / Linux / Windows)

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build --output-on-failure
```

Para Universal Binary no macOS (`arm64` + `x86_64`):
```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build build --config Release
```
