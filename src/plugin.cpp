#include "matriarch_spec.hpp"

#include <clap/clap.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

using namespace matriarch;

namespace {

constexpr uint32_t kStateMagic = 0x3152544Du; // "MTR1"
constexpr uint32_t kStateVersion = 1;

struct MatriarchPlugin {
  clap_plugin_t plugin{};
  const clap_host_t *host = nullptr;

  double sampleRate = 48000.0;

  std::array<std::atomic<double>, P_COUNT> params{};
  std::array<double, P_COUNT> modOffsets{};
  std::array<int32_t, P_COUNT> lastSent{};
  std::array<bool, P_COUNT> pendingSend{};

  uint64_t samplesSinceLastSysEx = 1000000;
  uint64_t sysExMinIntervalSamples = 960; // ~20ms at 48kHz
  bool bulkCcSyncActive = false;
  uint32_t bulkCcCursor = 0;
  bool bulkSysExSyncActive = false;
  uint32_t bulkSysExCursor = 0;

  static constexpr size_t kMaxSysExPerBlock = 8;
  std::array<std::array<uint8_t, 17>, kMaxSysExPerBlock> sysExScratch{};
  size_t sysExScratchCount = 0;

  void resetDefaults() {
    for (size_t i = 0; i < P_COUNT; ++i) {
      params[i].store(kParams[i].defaultVal, std::memory_order_relaxed);
      modOffsets[i] = 0.0;
      lastSent[i] = -1;
      pendingSend[i] = false;
    }
    bulkCcSyncActive = false;
    bulkCcCursor = 0;
    bulkSysExSyncActive = false;
    bulkSysExCursor = 0;
  }

  uint8_t getMidiChannel0() const {
    int ch = static_cast<int>(std::lround(params[P_MIDI_CHANNEL].load(std::memory_order_relaxed)));
    if (ch < 1) ch = 1;
    if (ch > 16) ch = 16;
    return static_cast<uint8_t>(ch - 1);
  }

  bool use14Bit() const {
    return params[P_USE_14BIT_CC].load(std::memory_order_relaxed) >= 0.5;
  }

  bool sysExEnabled() const {
    return params[P_ENABLE_SYSEX].load(std::memory_order_relaxed) >= 0.5;
  }

  uint8_t getUnitIdByte() const {
    int u = static_cast<int>(std::lround(params[P_SYSEX_UNIT_ID].load(std::memory_order_relaxed)));
    if (u >= 0 && u <= 15) return static_cast<uint8_t>(u);
    return 0x7Fu;
  }

  void pushMidi3(const clap_output_events_t *out, uint32_t sampleOffset, const std::array<uint8_t, 3> &msg) {
    if (!out || !out->try_push) return;
    clap_event_midi_t ev{};
    ev.header.size = sizeof(ev);
    ev.header.time = sampleOffset;
    ev.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
    ev.header.type = CLAP_EVENT_MIDI;
    ev.header.flags = 0;
    ev.port_index = 0;
    ev.data[0] = msg[0];
    ev.data[1] = msg[1];
    ev.data[2] = msg[2];
    out->try_push(out, &ev.header);
  }

  bool pushSysEx17(const clap_output_events_t *out, uint32_t sampleOffset, const std::array<uint8_t, 17> &msg) {
    if (!out || !out->try_push) return false;
    if (sysExScratchCount >= kMaxSysExPerBlock) return false;
    sysExScratch[sysExScratchCount] = msg;
    const uint8_t *ptr = sysExScratch[sysExScratchCount].data();
    ++sysExScratchCount;

    clap_event_midi_sysex_t ev{};
    ev.header.size = sizeof(ev);
    ev.header.time = sampleOffset;
    ev.header.space_id = CLAP_CORE_EVENT_SPACE_ID;
    ev.header.type = CLAP_EVENT_MIDI_SYSEX;
    ev.header.flags = 0;
    ev.port_index = 0;
    ev.buffer = ptr;
    ev.size = static_cast<uint32_t>(msg.size());
    return out->try_push(out, &ev.header);
  }

  void emitParam(uint32_t id, const clap_output_events_t *out, uint32_t sampleOffset, bool force) {
    if (id >= P_COUNT) return;
    const auto &d = kParams[id];
    double base = params[id].load(std::memory_order_relaxed);
    double eff = clampParam(d, base + (d.modulatable ? modOffsets[id] : 0.0));
    bool hiRes = use14Bit();
    uint16_t payload = quantizePayload(d, eff, hiRes);

    if (!force && lastSent[id] == static_cast<int32_t>(payload)) {
      return;
    }

    if (isCcParam(d.kind)) {
      uint8_t ch = getMidiChannel0();
      if (d.kind == ParamKind::Cc14 && hiRes) {
        auto pair = encodeCc14(ch, d.ccOrSysExId, payload);
        pushMidi3(out, sampleOffset, pair.first);
        pushMidi3(out, sampleOffset, pair.second);
      } else {
        pushMidi3(out, sampleOffset, encodeCc7(ch, d.ccOrSysExId, static_cast<uint8_t>(payload & 0x7Fu)));
      }
      lastSent[id] = static_cast<int32_t>(payload);
      pendingSend[id] = false;
    } else if (isSysExParam(d.kind)) {
      if (!sysExEnabled()) {
        pendingSend[id] = false;
        return;
      }
      if (samplesSinceLastSysEx >= sysExMinIntervalSamples) {
        auto msg = encodeGlobalSysEx(d.ccOrSysExId, payload, getUnitIdByte());
        if (pushSysEx17(out, sampleOffset, msg)) {
          lastSent[id] = static_cast<int32_t>(payload);
          pendingSend[id] = false;
          samplesSinceLastSysEx = 0;
        }
      } else {
        pendingSend[id] = true;
      }
    }
  }

  void handleEvent(const clap_event_header_t *hdr, const clap_output_events_t *out) {
    if (!hdr) return;
    if (hdr->space_id != CLAP_CORE_EVENT_SPACE_ID) return;

    switch (hdr->type) {
      case CLAP_EVENT_PARAM_VALUE: {
        auto *ev = reinterpret_cast<const clap_event_param_value_t *>(hdr);
        if (ev->param_id < P_COUNT) {
          const auto &d = kParams[ev->param_id];
          double clamped = clampParam(d, ev->value);
          double prev = params[ev->param_id].exchange(clamped, std::memory_order_relaxed);
          if (ev->param_id == P_SYNC_ALL_CCS) {
            if (clamped >= 0.5 && prev < 0.5) {
              bulkCcSyncActive = true;
              bulkCcCursor = 0;
            }
          } else if (ev->param_id == P_SYNC_ALL_SYSEX) {
            if (clamped >= 0.5 && prev < 0.5) {
              bulkSysExSyncActive = true;
              bulkSysExCursor = 0;
            }
          } else if (isCcParam(d.kind) || isSysExParam(d.kind)) {
            emitParam(ev->param_id, out, ev->header.time, false);
          }
        }
        break;
      }
      case CLAP_EVENT_PARAM_MOD: {
        auto *ev = reinterpret_cast<const clap_event_param_mod_t *>(hdr);
        if (ev->param_id < P_COUNT && kParams[ev->param_id].modulatable) {
          modOffsets[ev->param_id] = ev->amount;
          emitParam(ev->param_id, out, ev->header.time, false);
        }
        break;
      }
      case CLAP_EVENT_MIDI:
      case CLAP_EVENT_MIDI_SYSEX:
      case CLAP_EVENT_NOTE_ON:
      case CLAP_EVENT_NOTE_OFF:
      case CLAP_EVENT_NOTE_CHOKE:
      case CLAP_EVENT_NOTE_EXPRESSION: {
        if (out && out->try_push) {
          out->try_push(out, hdr);
        }
        break;
      }
      default:
        break;
    }
  }
};

uint32_t paramsCount(const clap_plugin_t *) { return P_COUNT; }

bool paramsGetInfo(const clap_plugin_t *, uint32_t index, clap_param_info_t *info) {
  if (index >= P_COUNT || !info) return false;
  const auto &d = kParams[index];
  std::memset(info, 0, sizeof(*info));
  info->id = d.id;
  info->flags = CLAP_PARAM_IS_AUTOMATABLE;
  if (d.stepped) info->flags |= CLAP_PARAM_IS_STEPPED;
  if (d.modulatable) info->flags |= CLAP_PARAM_IS_MODULATABLE;
  info->cookie = nullptr;
  std::snprintf(info->name, sizeof(info->name), "%s", d.name);
  std::snprintf(info->module, sizeof(info->module), "%s", d.module);
  info->min_value = d.minVal;
  info->max_value = d.maxVal;
  info->default_value = d.defaultVal;
  return true;
}

bool paramsGetValue(const clap_plugin_t *plugin, clap_id paramId, double *outValue) {
  if (!plugin || !outValue || paramId >= P_COUNT) return false;
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  *outValue = self->params[paramId].load(std::memory_order_relaxed);
  return true;
}

bool paramsValueToText(const clap_plugin_t *, clap_id paramId, double value, char *outBuf, uint32_t outCap) {
  return formatParamValue(paramId, value, outBuf, outCap);
}

bool paramsTextToValue(const clap_plugin_t *, clap_id paramId, const char *text, double *outValue) {
  if (paramId >= P_COUNT || !text || !outValue) return false;
  const auto &d = kParams[paramId];
  char *end = nullptr;
  double parsed = std::strtod(text, &end);
  if (end != text) {
    if (d.kind == ParamKind::Cc14 && parsed > 1.0 && parsed <= 100.0) {
      parsed /= 100.0;
    }
    *outValue = clampParam(d, parsed);
    return true;
  }
  return false;
}

void paramsFlush(const clap_plugin_t *plugin, const clap_input_events_t *in, const clap_output_events_t *out) {
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  self->sysExScratchCount = 0;
  if (!in || !in->size || !in->get) return;
  uint32_t count = in->size(in);
  for (uint32_t i = 0; i < count; ++i) {
    self->handleEvent(in->get(in, i), out);
  }
}

static const clap_plugin_params_t kExtParams = {
  paramsCount,
  paramsGetInfo,
  paramsGetValue,
  paramsValueToText,
  paramsTextToValue,
  paramsFlush
};

uint32_t notePortsCount(const clap_plugin_t *, bool) { return 1; }

bool notePortsGet(const clap_plugin_t *, uint32_t index, bool isInput, clap_note_port_info_t *info) {
  if (index != 0 || !info) return false;
  std::memset(info, 0, sizeof(*info));
  info->id = isInput ? 0 : 1;
  info->supported_dialects = CLAP_NOTE_DIALECT_MIDI | CLAP_NOTE_DIALECT_CLAP;
  info->preferred_dialect = CLAP_NOTE_DIALECT_MIDI;
  std::snprintf(info->name, sizeof(info->name), "%s", isInput ? "MIDI In" : "Matriarch MIDI Out");
  return true;
}

static const clap_plugin_note_ports_t kExtNotePorts = {
  notePortsCount,
  notePortsGet
};

uint32_t remoteControlsCount(const clap_plugin_t *) {
  return static_cast<uint32_t>(kRemotePages.size());
}

bool remoteControlsGet(const clap_plugin_t *, uint32_t pageIndex, clap_remote_controls_page_t *page) {
  if (pageIndex >= kRemotePages.size() || !page) return false;
  const auto &rp = kRemotePages[pageIndex];
  std::memset(page, 0, sizeof(*page));
  std::snprintf(page->section_name, sizeof(page->section_name), "%s", rp.sectionName);
  page->page_id = rp.pageId;
  std::snprintf(page->page_name, sizeof(page->page_name), "%s", rp.pageName);
  for (size_t i = 0; i < CLAP_REMOTE_CONTROLS_COUNT; ++i) {
    page->param_ids[i] = rp.paramIds[i];
  }
  page->is_for_preset = false;
  return true;
}

static const clap_plugin_remote_controls_t kExtRemoteControls = {
  remoteControlsCount,
  remoteControlsGet
};

bool writeAll(const clap_ostream_t *stream, const void *buf, size_t bytes) {
  const uint8_t *p = static_cast<const uint8_t *>(buf);
  size_t remaining = bytes;
  while (remaining > 0) {
    int64_t written = stream->write(stream, p, remaining);
    if (written <= 0) return false;
    p += written;
    remaining -= static_cast<size_t>(written);
  }
  return true;
}

bool readAll(const clap_istream_t *stream, void *buf, size_t bytes) {
  uint8_t *p = static_cast<uint8_t *>(buf);
  size_t remaining = bytes;
  while (remaining > 0) {
    int64_t n = stream->read(stream, p, remaining);
    if (n <= 0) return false;
    p += n;
    remaining -= static_cast<size_t>(n);
  }
  return true;
}

bool stateSave(const clap_plugin_t *plugin, const clap_ostream_t *stream) {
  if (!plugin || !stream) return false;
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  uint32_t header[3] = {kStateMagic, kStateVersion, P_COUNT};
  if (!writeAll(stream, header, sizeof(header))) return false;
  for (uint32_t i = 0; i < P_COUNT; ++i) {
    double v = self->params[i].load(std::memory_order_relaxed);
    if (kParams[i].kind == ParamKind::UtilTrigger) v = 0.0;
    if (!writeAll(stream, &i, sizeof(i))) return false;
    if (!writeAll(stream, &v, sizeof(v))) return false;
  }
  return true;
}

bool stateLoad(const clap_plugin_t *plugin, const clap_istream_t *stream) {
  if (!plugin || !stream) return false;
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  uint32_t header[3] = {0, 0, 0};
  if (!readAll(stream, header, sizeof(header))) return false;
  if (header[0] != kStateMagic || header[1] != kStateVersion || header[2] > 1024) return false;
  self->resetDefaults();
  for (uint32_t n = 0; n < header[2]; ++n) {
    uint32_t id = 0;
    double v = 0.0;
    if (!readAll(stream, &id, sizeof(id))) return false;
    if (!readAll(stream, &v, sizeof(v))) return false;
    if (id < P_COUNT && kParams[id].kind != ParamKind::UtilTrigger) {
      self->params[id].store(clampParam(kParams[id], v), std::memory_order_relaxed);
    }
  }
  return true;
}

static const clap_plugin_state_t kExtState = {
  stateSave,
  stateLoad
};

bool pluginInit(const clap_plugin_t *plugin) {
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  self->resetDefaults();
  return true;
}

void pluginDestroy(const clap_plugin_t *plugin) {
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  delete self;
}

bool pluginActivate(const clap_plugin_t *plugin, double sampleRate, uint32_t, uint32_t) {
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  self->sampleRate = sampleRate > 0.0 ? sampleRate : 48000.0;
  self->sysExMinIntervalSamples = static_cast<uint64_t>(std::llround(self->sampleRate * 0.020));
  self->samplesSinceLastSysEx = self->sysExMinIntervalSamples;
  return true;
}

void pluginDeactivate(const clap_plugin_t *) {}
bool pluginStartProcessing(const clap_plugin_t *) { return true; }
void pluginStopProcessing(const clap_plugin_t *) {}
void pluginReset(const clap_plugin_t *) {}

clap_process_status pluginProcess(const clap_plugin_t *plugin, const clap_process_t *process) {
  auto *self = static_cast<MatriarchPlugin *>(plugin->plugin_data);
  self->sysExScratchCount = 0;
  self->samplesSinceLastSysEx += process->frames_count;

  const clap_input_events_t *in = process->in_events;
  const clap_output_events_t *out = process->out_events;

  if (in && in->size && in->get) {
    uint32_t n = in->size(in);
    for (uint32_t i = 0; i < n; ++i) {
      self->handleEvent(in->get(in, i), out);
    }
  }

  if (self->samplesSinceLastSysEx >= self->sysExMinIntervalSamples) {
    for (uint32_t i = 0; i < P_COUNT; ++i) {
      if (self->pendingSend[i]) {
        self->emitParam(i, out, 0, false);
        break;
      }
    }
  }

  if (self->bulkCcSyncActive) {
    int sent = 0;
    while (self->bulkCcCursor < P_COUNT && sent < 6) {
      uint32_t id = self->bulkCcCursor++;
      if (isCcParam(kParams[id].kind)) {
        self->emitParam(id, out, 0, true);
        ++sent;
      }
    }
    if (self->bulkCcCursor >= P_COUNT) {
      self->bulkCcSyncActive = false;
    }
  }

  if (self->bulkSysExSyncActive && self->samplesSinceLastSysEx >= self->sysExMinIntervalSamples) {
    while (self->bulkSysExCursor < P_COUNT) {
      uint32_t id = self->bulkSysExCursor++;
      if (isSysExParam(kParams[id].kind)) {
        self->emitParam(id, out, 0, true);
        break;
      }
    }
    if (self->bulkSysExCursor >= P_COUNT) {
      self->bulkSysExSyncActive = false;
    }
  }

  return CLAP_PROCESS_CONTINUE;
}

const void *pluginGetExtension(const clap_plugin_t *, const char *id) {
  if (!id) return nullptr;
  if (std::strcmp(id, CLAP_EXT_PARAMS) == 0) return &kExtParams;
  if (std::strcmp(id, CLAP_EXT_NOTE_PORTS) == 0) return &kExtNotePorts;
  if (std::strcmp(id, CLAP_EXT_STATE) == 0) return &kExtState;
  if (std::strcmp(id, CLAP_EXT_REMOTE_CONTROLS) == 0 ||
      std::strcmp(id, CLAP_EXT_REMOTE_CONTROLS_COMPAT) == 0) {
    return &kExtRemoteControls;
  }
  return nullptr;
}

void pluginOnMainThread(const clap_plugin_t *) {}

static const char *const kFeatures[] = {
  CLAP_PLUGIN_FEATURE_NOTE_EFFECT,
  CLAP_PLUGIN_FEATURE_UTILITY,
  nullptr
};

static const clap_plugin_descriptor_t kDescriptor = {
  CLAP_VERSION_INIT,
  "org.evob.andre.matriarch-control",
  "Matriarch Control",
  "Projeto Matriarch",
  "https://github.com/MrtugaMrtuga/MacMini-matriarch-bitwig",
  "https://github.com/MrtugaMrtuga/MacMini-matriarch-bitwig",
  "https://github.com/MrtugaMrtuga/MacMini-matriarch-bitwig",
  "1.0.0",
  "Native CLAP MIDI CC (14-bit) & Global Settings SysEx controller for Moog Matriarch in Bitwig Studio with 8x8 Remote Control Macro pages.",
  kFeatures
};

uint32_t factoryGetPluginCount(const clap_plugin_factory_t *) { return 1; }

const clap_plugin_descriptor_t *factoryGetPluginDescriptor(const clap_plugin_factory_t *, uint32_t index) {
  return index == 0 ? &kDescriptor : nullptr;
}

const clap_plugin_t *factoryCreatePlugin(const clap_plugin_factory_t *, const clap_host_t *host, const char *pluginId) {
  if (!host || !pluginId || std::strcmp(pluginId, kDescriptor.id) != 0) return nullptr;
  auto *self = new MatriarchPlugin();
  self->host = host;
  self->plugin.desc = &kDescriptor;
  self->plugin.plugin_data = self;
  self->plugin.init = pluginInit;
  self->plugin.destroy = pluginDestroy;
  self->plugin.activate = pluginActivate;
  self->plugin.deactivate = pluginDeactivate;
  self->plugin.start_processing = pluginStartProcessing;
  self->plugin.stop_processing = pluginStopProcessing;
  self->plugin.reset = pluginReset;
  self->plugin.process = pluginProcess;
  self->plugin.get_extension = pluginGetExtension;
  self->plugin.on_main_thread = pluginOnMainThread;
  return &self->plugin;
}

static const clap_plugin_factory_t kFactory = {
  factoryGetPluginCount,
  factoryGetPluginDescriptor,
  factoryCreatePlugin
};

bool entryInit(const char *) { return true; }
void entryDeinit(void) {}
const void *entryGetFactory(const char *factoryId) {
  if (factoryId && std::strcmp(factoryId, CLAP_PLUGIN_FACTORY_ID) == 0) {
    return &kFactory;
  }
  return nullptr;
}

} // namespace

extern "C" {
CLAP_EXPORT const clap_plugin_entry_t clap_entry = {
  CLAP_VERSION_INIT,
  entryInit,
  entryDeinit,
  entryGetFactory
};
}
