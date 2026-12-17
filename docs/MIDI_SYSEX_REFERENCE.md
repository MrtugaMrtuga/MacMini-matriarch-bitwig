# Moog Matriarch — Referência Verificada de MIDI CC & SysEx

Documentação técnica verificada com base nas **Moog Matriarch V1.2.0 / V1.2.3 / V1.3.0 Firmware Release Notes**, `pencilresearch/midi` e `mreid/matriarch-editor`.

> Todos os valores abaixo são verificados e implementados no plugin `Matriarch Control.clap`. Nenhum CC ou byte SysEx foi inventado.

---

## 1. MIDI CCs Contínuos (14-bit: MSB + LSB = MSB + 32)

O Matriarch suporta resolução de **14-bit (0–16383)** em todos os CCs entre 1 e 31 enviando o CC MSB seguido do CC LSB (`CC + 32`).

| Parâmetro | CC MSB | CC LSB | Alcance | Notas |
|---|---:|---:|---|---|
| Mod Wheel | 1 | 33 | 0–16383 | Min -> Max |
| Modulation Rate | 3 | 35 | 0–16383 | Velocidade do LFO/Mod Osc |
| Glide Time | 5 | 37 | 0–16383 | Tempo de portamento |
| Arp/Seq Rate | 8 | 40 | 0–16383 | Velocidade interna do Arp/Seq |
| Noise Filter Cutoff | 9 | 41 | 0–16383 | Escuro -> Brilhante |
| Delay Time | 12 | 44 | 0–16383 | Tempo do Analog Delay |
| Delay Spacing | 13 | 45 | 0–16383 | Offset estéreo L/R do Delay |
| Arp/Seq Swing | 14 | 46 | 0–16383 | Centro 8192 = 50% (sem swing) |
| Arp/Seq Gate Length | 15 | 47 | 0–16383 | Duração da nota (0%–100%) |
| Oscillator 2 Frequency | 16 | 48 | 0–16383 | Centro 8192 = 0 st (±7 st default; alcance configurável via SysEx ID 43) |
| Oscillator 3 Frequency | 17 | 49 | 0–16383 | Centro 8192 = 0 st (±7 st default; alcance configurável via SysEx ID 44) |
| Oscillator 4 Frequency | 18 | 50 | 0–16383 | Centro 8192 = 0 st (±7 st default; alcance configurável via SysEx ID 45) |

---

## 2. MIDI CCs Discretos & Switches (7-bit)

| Parâmetro | CC | Mapeamento de Valores |
|---|---:|---|
| Sustain Pedal | 64 | 0–63 Off, 64–127 On |
| Glide On/Off | 65 | 0–63 Off, 64–127 On |
| Arp/Seq Hold (Latch) | 69 | 0–63 Off, 64–127 On |
| Arp/Seq Play | 73 | 0–63 Off, 64–127 On |
| Oscillator 1 Octave | 74 | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| Oscillator 2 Octave | 75 | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| Oscillator 3 Octave | 76 | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| Oscillator 4 Octave | 77 | 0–31 = 16', 32–63 = 8', 64–95 = 4', 96–127 = 2' |
| Hard Sync Enable | 80 | 0–63 Off, 64–127 On |
| Osc 2 Hard Sync | 81 | 0–63 Off, 64–127 On |
| Osc 3 Hard Sync | 82 | 0–63 Off, 64–127 On |
| Osc 4 Hard Sync | 83 | 0–63 Off, 64–127 On |
| Glide Type | 85 | 0–42 LCR, 43–84 LCT, 85–127 EXP |
| Gated Glide | 86 | 0–63 Off, 64–127 On |
| Legato Glide | 87 | 0–63 Off, 64–127 On |
| Delay Ping Pong | 88 | 0–63 Off, 64–127 On |
| Delay Sync | 89 | 0–63 Off, 64–127 On |
| Mod Square Polarity | 90 | 0–63 Unipolar, 64–127 Bipolar |
| Arp Mode | 91 | 0–42 Arp, 43–84 Seq, 85–127 Rec |
| Arp Pattern | 92 | 0–42 Order, 43–84 FW/BW, 85–127 Random |
| Arp Range / Bank | 93 | 0–42 1 Oct, 43–84 2 Oct, 85–127 3 Oct |
| Paraphony Mode | 94 | 0–42 Mono (1V), 43–84 Duo (2V), 85–127 Quad (4V) |
| Multi Trig | 95 | 0–63 Off, 64–127 On |

---

> **Nota sobre o CC 94 (Paraphony Mode):** a tabela das Firmware Notes V1.2.0 da Moog escreve "85-127 = 3 Voice", mas o Matriarch é parafónico de **4 vozes** e o parâmetro Global SysEx equivalente (ID 55) usa os valores **Mono / Duo / Quad**. O plugin rotula a terceira posição como "4 Voices (Quad)".

> **Nota sobre o CC 64 (Sustain):** não aparece na tabela de CCs das Firmware Notes V1.2.0 da Moog; provém da base de dados aberta `pencilresearch/midi` (`Moog/Matriarch.csv`).

> **Botões "Sync All CCs Now" / "Sync Globals (SysEx)":** disparam na transição de 0 para 1. Para voltar a enviar todos os parâmetros, passa o botão para 0 e novamente para 1.

---

## 3. Global Settings via SysEx (Firmware v1.2.3 / v1.3.0+)

Formato verificado de escrita de parâmetro global (17 bytes):

```
F0 04 17 23 <param_id> <msb_7bit> <lsb_7bit> 00 00 00 00 00 00 00 00 <unit_id> F7
```

- `0x04`: Manufacturer ID (Moog Music Inc.)
- `0x17`: Product ID (Matriarch)
- `0x23`: Global Parameter Write (`0x3E` para Read Request)
- `msb_7bit = (value >> 7) & 0x7F`, `lsb_7bit = value & 0x7F`
- `unit_id`: `0x00..0x0F` (Unit 0–15) ou `0x7F` (Broadcast / qualquer Matriarch)

### Parâmetros SysEx integrados diretamente nas 64 Macros do Plugin

| ID | Parâmetro | Valores |
|---:|---|---|
| 1 | Tuning Scale | 0–31 (0 = 12-TET) |
| 3 | Note Priority | 0 = Low, 1 = High, 2 = Last |
| 16 | Local Control: Keys | 0 = Off, 1 = On |
| 18 | Local Control: Panel | 0 = Off, 1 = On |
| 22 | Arp FW/BW End Repeats | 0 = No, 1 = Repeat end notes |
| 30 | Send MIDI Clock | 0 = Off, 1 = Only When Playing |
| 32 | Follow MIDI Clock | 0 = Off, 1 = On |
| 33 | Follow MIDI Start/Stop | 0 = Off, 1 = On |
| 35 | Clock Input PPQN | 0–13 (1..12, 24, 48 PPQN; default 3 = 4 PPQN) |
| 37 | Pitch Bend Range | 0–12 semitones (default 2) |
| 38 | Keyboard Octave Transpose | 0..4 (-2, -1, 0, +1, +2 octaves) |
| 43 | Osc 2 Freq Knob Range | 0–24 semitones (default 7) |
| 44 | Osc 3 Freq Knob Range | 0–24 semitones (default 7) |
| 45 | Osc 4 Freq Knob Range | 0–24 semitones (default 7) |
| 52 | Delay Filter Brightness | 0 = Dark, 1 = Bright |
| 53 | Delay CV Sync-Bend | 0 = Off, 1 = On |
| 56 | Paraphonic Unison | 0 = Off, 1 = On |
| 58 | Pitch Variance (Analog Drift) | 0–400 (±0.0 a ±40.0 cents) |
| 67 | Round-Robin Mode | 0 = Off, 1 = First-Note Reset, 2 = On |
| 68 | Restore Stolen Voices | 0 = Off, 1 = On |
| 69 | Update Unison on Note-Off | 0 = Off, 1 = On |
| 72 | Arp/Seq Random Repeats | 0 = No Repeats, 1 = Allow Repeats |
| 75 | MIDI Velocity Curve (fw 1.3.0+) | 0 = Base, 1 = Linear, 2 = Stretched, 3 = Compressed |

---

## 4. Limitação Real do Hardware Analógico (Sem MIDI)

No Moog Matriarch, os seguintes controlos são **potenciómetros/interruptores puramente analógicos** sem circuito digital nem MIDI CC:
- **Mixer** (Volume individual dos Osciladores 1–4 e Noise)
- **Formas de onda** (Osc 1–4 Waveforms)
- **Stereo Ladder Filter** (Cutoff 1, Cutoff 2, Resonance 1/2, Filter Mode, Spacing)
- **Envelopes** (Filter ADSR e Amp ADSR)
- **Delay Mix e Feedback**

Para controlar Volume (VCA), Cutoff 1/2 ou Pitch de Osc 1 no Bitwig Studio, usa o dispositivo nativo **`HW CV Out`** do Bitwig ligado às entradas CV do painel do Matriarch (ver `bitwig-native/BITWIG_NATIVE_SETUP.md`).
