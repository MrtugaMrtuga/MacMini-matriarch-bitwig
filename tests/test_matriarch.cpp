// Keep asserts active even in Release builds
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "../src/matriarch_spec.hpp"
#include <clap/clap.h>

#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>

extern "C" const clap_plugin_entry_t clap_entry;

struct MockInEvents {
  clap_input_events_t iface{};
  std::vector<std::vector<uint8_t>> storage;

  static uint32_t size(const clap_input_events_t *list) {
    auto *self = static_cast<const MockInEvents *>(list->ctx);
    return static_cast<uint32_t>(self->storage.size());
  }
  static const clap_event_header_t *get(const clap_input_events_t *list, uint32_t idx) {
    auto *self = static_cast<const MockInEvents *>(list->ctx);
    return reinterpret_cast<const clap_event_header_t *>(self->storage[idx].data());
  }
  MockInEvents() {
    iface.ctx = this;
    iface.size = size;
    iface.get = get;
  }
  template <typename T>
  void push(const T &ev) {
    std::vector<uint8_t> bytes(sizeof(T));
    std::memcpy(bytes.data(), &ev, sizeof(T));
    storage.push_back(std::move(bytes));
  }
};

struct CapturedMidi {
  bool isSysEx = false;
  std::vector<uint8_t> bytes;
};

struct MockOutEvents {
  clap_output_events_t iface{};
  std::vector<CapturedMidi> events;

  static bool tryPush(const clap_output_events_t *list, const clap_event_header_t *ev) {
    auto *self = static_cast<MockOutEvents *>(list->ctx);
    if (ev->type == CLAP_EVENT_MIDI) {
      auto *m = reinterpret_cast<const clap_event_midi_t *>(ev);
      self->events.push_back({false, {m->data[0], m->data[1], m->data[2]}});
    } else if (ev->type == CLAP_EVENT_MIDI_SYSEX) {
      auto *s = reinterpret_cast<const clap_event_midi_sysex_t *>(ev);
      self->events.push_back({true, std::vector<uint8_t>(s->buffer, s->buffer + s->size)});
    }
    return true;
  }
  MockOutEvents() {
    iface.ctx = this;
    iface.try_push = tryPush;
  }
};

struct MemoryStream {
  std::vector<uint8_t> data;
  size_t readPos = 0;

  static int64_t write(const clap_ostream_t *s, const void *buf, uint64_t size) {
    auto *self = static_cast<MemoryStream *>(s->ctx);
    const auto *p = static_cast<const uint8_t *>(buf);
    self->data.insert(self->data.end(), p, p + size);
    return static_cast<int64_t>(size);
  }
  static int64_t read(const clap_istream_t *s, void *buf, uint64_t size) {
    auto *self = static_cast<MemoryStream *>(s->ctx);
    size_t avail = self->data.size() - self->readPos;
    size_t toRead = size < avail ? static_cast<size_t>(size) : avail;
    if (toRead > 0) {
      std::memcpy(buf, self->data.data() + self->readPos, toRead);
      self->readPos += toRead;
    }
    return static_cast<int64_t>(toRead);
  }
};

int main() {
  using namespace matriarch;

  // 1. Verify exact parameter count & CC/SysEx uniqueness
  assert(P_COUNT == 64);
  int ccCount = 0;
  int cc14Count = 0;
  int sysexCount = 0;
  std::set<uint8_t> seenCcs;
  std::set<uint8_t> seenSysEx;
  for (uint32_t i = 0; i < P_COUNT; ++i) {
    assert(kParams[i].id == i);
    if (isCcParam(kParams[i].kind)) {
      ++ccCount;
      if (kParams[i].kind == ParamKind::Cc14) ++cc14Count;
      assert(seenCcs.insert(kParams[i].ccOrSysExId).second && "Duplicate MIDI CC!");
    }
    if (isSysExParam(kParams[i].kind)) {
      ++sysexCount;
      assert(seenSysEx.insert(kParams[i].ccOrSysExId).second && "Duplicate SysEx ID!");
    }
  }
  assert(ccCount == 35);
  assert(cc14Count == 12);
  assert(sysexCount == 23);

  // 2. Verify 14-bit CC encoding
  {
    auto p = encodeCc14(0, 16, 8192);
    assert(p.first[0] == 0xB0 && p.first[1] == 16 && p.first[2] == 64);
    assert(p.second[0] == 0xB0 && p.second[1] == 48 && p.second[2] == 0);

    auto pMax = encodeCc14(3, 12, 16383);
    assert(pMax.first[0] == 0xB3 && pMax.first[1] == 12 && pMax.first[2] == 127);
    assert(pMax.second[0] == 0xB3 && pMax.second[1] == 44 && pMax.second[2] == 127);
  }

  // 3. Verify SysEx encoding (including value == 128 boundary)
  {
    auto s128 = encodeGlobalSysEx(58, 128, 0x7F);
    assert(s128.size() == 17);
    assert(s128[0] == 0xF0 && s128[1] == 0x04 && s128[2] == 0x17 && s128[3] == 0x23);
    assert(s128[4] == 58 && s128[5] == 1 && s128[6] == 0);
    assert(s128[15] == 0x7F && s128[16] == 0xF7);
    for (size_t b = 1; b < 16; ++b) {
      assert((s128[b] & 0x80u) == 0 && "SysEx data byte must be 7-bit!");
    }

    auto sUnit = encodeGlobalSysEx(56, 1, 5);
    assert(sUnit[4] == 56 && sUnit[5] == 0 && sUnit[6] == 1 && sUnit[15] == 5 && sUnit[16] == 0xF7);
  }

  // 4. Full CLAP Host Simulation
  assert(clap_entry.init(""));
  auto *factory = static_cast<const clap_plugin_factory_t *>(clap_entry.get_factory(CLAP_PLUGIN_FACTORY_ID));
  assert(factory && factory->get_plugin_count(factory) == 1);
  auto *desc = factory->get_plugin_descriptor(factory, 0);
  assert(desc && std::strcmp(desc->id, "org.evob.andre.matriarch-control") == 0);

  clap_host_t host{};
  host.clap_version = CLAP_VERSION_INIT;
  host.name = "Bitwig Test Host";
  const clap_plugin_t *plug = factory->create_plugin(factory, &host, desc->id);
  assert(plug && plug->init(plug));
  assert(plug->activate(plug, 48000.0, 64, 512));

  auto *extParams = static_cast<const clap_plugin_params_t *>(plug->get_extension(plug, CLAP_EXT_PARAMS));
  auto *extNotes = static_cast<const clap_plugin_note_ports_t *>(plug->get_extension(plug, CLAP_EXT_NOTE_PORTS));
  auto *extState = static_cast<const clap_plugin_state_t *>(plug->get_extension(plug, CLAP_EXT_STATE));
  auto *extRemote = static_cast<const clap_plugin_remote_controls_t *>(plug->get_extension(plug, CLAP_EXT_REMOTE_CONTROLS));
  assert(extParams && extNotes && extState && extRemote);
  assert(extParams->count(plug) == P_COUNT);
  assert(extNotes->count(plug, true) == 1 && extNotes->count(plug, false) == 1);
  assert(extRemote->count(plug) == 8);

  std::set<clap_id> mappedIds;
  for (uint32_t p = 0; p < 8; ++p) {
    clap_remote_controls_page_t page{};
    assert(extRemote->get(plug, p, &page));
    for (int s = 0; s < CLAP_REMOTE_CONTROLS_COUNT; ++s) {
      assert(page.param_ids[s] < P_COUNT);
      mappedIds.insert(page.param_ids[s]);
    }
  }
  assert(mappedIds.size() == 64);

  MockInEvents inEv;
  MockOutEvents outEv;

  clap_event_param_value_t pv1{};
  pv1.header = {sizeof(pv1), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
  pv1.param_id = P_PARAPHONY_MODE;
  pv1.value = 1.0;
  inEv.push(pv1);

  clap_event_param_value_t pv2{};
  pv2.header = {sizeof(pv2), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
  pv2.param_id = P_OSC2_FREQ;
  pv2.value = 0.75;
  inEv.push(pv2);

  clap_event_param_value_t pv3{};
  pv3.header = {sizeof(pv3), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_VALUE, 0};
  pv3.param_id = P_PARAPHONIC_UNISON;
  pv3.value = 1.0;
  inEv.push(pv3);

  clap_event_midi_t noteOn{};
  noteOn.header = {sizeof(noteOn), 10, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_MIDI, 0};
  noteOn.data[0] = 0x90; noteOn.data[1] = 60; noteOn.data[2] = 100;
  inEv.push(noteOn);

  clap_process_t proc{};
  proc.frames_count = 256;
  proc.in_events = &inEv.iface;
  proc.out_events = &outEv.iface;
  assert(plug->process(plug, &proc) == CLAP_PROCESS_CONTINUE);

  assert(outEv.events.size() == 5);
  assert(!outEv.events[0].isSysEx && outEv.events[0].bytes == (std::vector<uint8_t>{0xB0, 94, 64}));
  assert(!outEv.events[1].isSysEx && outEv.events[1].bytes[0] == 0xB0 && outEv.events[1].bytes[1] == 16);
  assert(!outEv.events[2].isSysEx && outEv.events[2].bytes[0] == 0xB0 && outEv.events[2].bytes[1] == 48);
  assert(outEv.events[3].isSysEx && outEv.events[3].bytes.size() == 17 && outEv.events[3].bytes[4] == 56 && outEv.events[3].bytes[6] == 1);
  assert(!outEv.events[4].isSysEx && outEv.events[4].bytes == (std::vector<uint8_t>{0x90, 60, 100}));

  // Verify Bitwig Modulator (CLAP_EVENT_PARAM_MOD) on Delay Time (CC 12 / LSB 44)
  {
    MockInEvents modIn;
    MockOutEvents modOut;
    clap_event_param_mod_t pm{};
    pm.header = {sizeof(pm), 0, CLAP_CORE_EVENT_SPACE_ID, CLAP_EVENT_PARAM_MOD, 0};
    pm.param_id = P_DELAY_TIME;
    pm.amount = 0.25; // default 0.5 + 0.25 = 0.75
    modIn.push(pm);
    clap_process_t p2{};
    p2.frames_count = 128;
    p2.in_events = &modIn.iface;
    p2.out_events = &modOut.iface;
    assert(plug->process(plug, &p2) == CLAP_PROCESS_CONTINUE);
    assert(modOut.events.size() == 2);
    assert(modOut.events[0].bytes[1] == 12 && modOut.events[1].bytes[1] == 44);
  }

  // Verify state save/load round-trip
  MemoryStream mem;
  clap_ostream_t os{&mem, MemoryStream::write};
  assert(extState->save(plug, &os));
  clap_istream_t is{&mem, MemoryStream::read};
  assert(extState->load(plug, &is));
  double recalled = 0.0;
  assert(extParams->get_value(plug, P_PARAPHONY_MODE, &recalled) && recalled == 1.0);
  assert(extParams->get_value(plug, P_PARAPHONIC_UNISON, &recalled) && recalled == 1.0);

  // Verify value_to_text formatting for every parameter
  char txt[64];
  for (uint32_t i = 0; i < P_COUNT; ++i) {
    assert(extParams->value_to_text(plug, i, kParams[i].defaultVal, txt, sizeof(txt)));
    assert(std::strlen(txt) > 0);
  }

  plug->deactivate(plug);
  plug->destroy(plug);
  clap_entry.deinit();

  std::printf("ALL MATRIARCH CLAP TESTS PASSED! (%d CCs [%d 14-bit], %d SysEx Globals, 8x8 = 64 Bitwig Remote Macros)\n",
              ccCount, cc14Count, sysexCount);
  return 0;
}
