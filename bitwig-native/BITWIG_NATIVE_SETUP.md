# Guia 100% Nativo Bitwig Studio para Moog Matriarch

Se quiseres controlar o **Moog Matriarch** usando **apenas dispositivos nativos do Bitwig Studio** (sem instalar qualquer plugin externo), ou combinar o plugin **Matriarch Control.clap** com os dispositivos nativos do Bitwig, segue este guia passo a passo.

---

## Opção A (Recomendada): `Matriarch Control.clap` + Bitwig `HW Instrument`

Esta é a combinação mais rápida e completa: usa o formato nativo do Bitwig (**CLAP**) + o dispositivo nativo **HW Instrument** do Bitwig para áudio e latência.

1. Cria uma **Instrument Track** no Bitwig Studio.
2. Insere **`Matriarch Control`** (encontras em *Note FX / Utility* ou procurando `Matriarch`).
3. Logo a seguir na mesma cadeia, insere o dispositivo nativo do Bitwig **`HW Instrument`**:
   - **MIDI Out**: seleciona `Moog Matriarch` (USB-MIDI ou porta DIN da tua interface), **Channel 1** (ou o canal configurado na Página 8 do plugin).
   - **Audio In**: seleciona o par estéreo onde ligaste as saídas Main Out L/R do Matriarch.
   - Clica em **Auto-detect Latency** no `HW Instrument` para compensação automática de latência.
4. No cabeçalho do **`Matriarch Control`**, abre o ícone de **Remote Controls** (os 8 knobs do Bitwig):
   - Vais ver imediatamente **8 páginas pré-mapeadas de 8 macros cada (64 macros)** criadas automaticamente via extensão nativa `CLAP_EXT_REMOTE_CONTROLS`!
5. **Podes modular qualquer parâmetro contínuo do Matriarch com os Modulators do Bitwig** (LFO, Steps, Segments, Curves, Random, Audio Sidechain, Macro-8):
   - Clica no botão **+** dos Modulators no dispositivo `Matriarch Control`, escolhe por exemplo um **LFO** ou **Segments**, e liga-o diretamente a *Osc 2/3/4 Frequency*, *Delay Time*, *Delay Spacing*, *Mod Rate*, *Noise Filter Cutoff*, *Glide Time* ou *Arp Gate Length* — tudo em alta resolução **14-bit**!
6. Guarda a cadeia completa como um preset do Bitwig (clica com o botão direito no cabeçalho da cadeia -> *Save Preset to Library* como `Moog Matriarch Rig.bwpreset`).

---

## Opção B: 100% Dispositivos Nativos do Bitwig (Zero Plugins Externos)

Se quiseres montar um rack usando exclusivamente dispositivos incluídos de fábrica no Bitwig Studio:

1. Cria uma **Instrument Track** e insere um **`Chain`** (ou **`Instrument Layer`**).
2. Dentro da cadeia, coloca **3 ou 4 instâncias do dispositivo nativo `MIDI CC`** do Bitwig (cada dispositivo `MIDI CC` tem 8 knobs) seguidas de um **`HW Instrument`** apontado ao Moog Matriarch.
3. Configura os knobs de cada dispositivo `MIDI CC` com os CCs verificados abaixo:

### `MIDI CC #1` — Osciladores & Vozes
| Knob | Nome | MIDI CC | Valores no Matriarch |
|---|---|---|---|
| 1 | Paraphony Mode (1/2/4 Vozes) | **CC 94** | 0–42 Mono, 43–84 Duo, 85–127 Quad |
| 2 | Osc 1 Octave | **CC 74** | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| 3 | Osc 2 Octave | **CC 75** | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| 4 | Osc 3 Octave | **CC 76** | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| 5 | Osc 4 Octave | **CC 77** | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| 6 | Osc 2 Frequency (Pitch) | **CC 16** | 64 = afinado (±7 semitons) |
| 7 | Osc 3 Frequency (Pitch) | **CC 17** | 64 = afinado (±7 semitons) |
| 8 | Osc 4 Frequency (Pitch) | **CC 18** | 64 = afinado (±7 semitons) |

### `MIDI CC #2` — Sync, Glide & Performance
| Knob | Nome | MIDI CC | Valores |
|---|---|---|---|
| 1 | Hard Sync Enable | **CC 80** | 0–63 Off, 64–127 On |
| 2 | Osc 2 Hard Sync | **CC 81** | 0–63 Off, 64–127 On |
| 3 | Osc 3 Hard Sync | **CC 82** | 0–63 Off, 64–127 On |
| 4 | Osc 4 Hard Sync | **CC 83** | 0–63 Off, 64–127 On |
| 5 | Mod Wheel | **CC 1** | 0–127 |
| 6 | Modulation Rate | **CC 3** | 0–127 |
| 7 | Glide On/Off | **CC 65** | 0–63 Off, 64–127 On |
| 8 | Glide Time | **CC 5** | 0–127 |

### `MIDI CC #3` — Stereo Analog Delay & Arp/Seq
| Knob | Nome | MIDI CC | Valores |
|---|---|---|---|
| 1 | Delay Time | **CC 12** | 0–127 |
| 2 | Delay Spacing | **CC 13** | 0–127 |
| 3 | Delay Ping Pong | **CC 88** | 0–63 Off, 64–127 On |
| 4 | Delay Sync | **CC 89** | 0–63 Off, 64–127 On |
| 5 | Arp/Seq Play | **CC 73** | 0–63 Off, 64–127 On |
| 6 | Arp/Seq Rate | **CC 8** | 0–127 |
| 7 | Arp/Seq Swing | **CC 14** | 64 = 50% (sem swing) |
| 8 | Arp/Seq Gate Length | **CC 15** | 0–127 |

> **Nota:** Os dispositivos `MIDI CC` nativos do Bitwig enviam MIDI CC de 7-bit e **não enviam SysEx**. O plugin `Matriarch Control.clap` acrescenta **resolução 14-bit**, **23 Global Settings via SysEx** (Unison, Pitch Variance, Velocity Curves, Delay Brightness, Osc Freq Range, etc.) e **64 macros organizadas em 8 páginas Remote Controls** prontas a usar.

---

## Opção C: Controlar Parâmetros 100% Analógicos (Volume, Cutoff, Pitch Osc 1) com Bitwig `HW CV Out`

O Moog Matriarch é um sintetizador **analógico semi-modular**: alguns potenciómetros do painel frontal (como o **volume individual de cada oscilador no Mixer** e o **Cutoff/Resonance dos Filtros 1 e 2**) são **circuitos puramente analógicos** sem controlo por MIDI CC nem SysEx.

O Bitwig Studio tem uma arma secreta nativa para isto: **`HW CV Out`** (requer uma interface de áudio com saídas **DC-coupled**, como MOTU, RME, Universal Audio Apollo, Expert Sleepers ES-8/ES-9, etc.).

### Receitas de Patch Bitwig `HW CV Out` -> Moog Matriarch
1. **Controlar o Volume / VCA a partir de uma Macro ou Envelope do Bitwig:**
   - Insere `HW CV Out` na tua track no Bitwig -> envia para a saída DC-coupled (ex: Out 3).
   - Liga um cabo patch TS 3.5 mm (via adaptador 6.35 mm -> 3.5 mm) da saída da interface para **`VCA CV IN`** no painel do Matriarch.
   - Agora podes controlar o volume com um knob Macro do Bitwig, automação de volume, ou um modulador **Audio Sidechain** / **Segments** do Bitwig!
2. **Automatizar o Filter Cutoff 1 e 2 (Stereo Ladder Filter) no Bitwig:**
   - Insere dois `HW CV Out` (ou um estéreo) -> liga às entradas **`CUTOFF 1 IN`** e **`CUTOFF 2 IN`** do Matriarch.
   - Mapeia ambos a uma Macro do Bitwig (ou modula-os com LFO/Curves do Bitwig em estéreo!).
3. **Automatizar o Pitch de Osciladores Individuais (incluindo Osc 1):**
   - Insere `HW CV Out` (ou `HW CV Instrument` calibrado em 1V/Oct) -> liga a **`PITCH IN`** do Osc 1, 2, 3 ou 4 na secção Oscillators do Matriarch.
4. **Controlar Volume Individual de um Oscilador (ex: Osc 2 só entrar no refrão):**
   - Passa a saída **`WAVE OUT`** desse oscilador por um dos **Attenuverters** ou por um VCA externo controlado por `HW CV Out` antes de entrar no Mixer (`OSC IN`).
