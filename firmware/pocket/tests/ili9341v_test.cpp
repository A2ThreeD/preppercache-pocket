// PrepperCache Pocket — Copyright (c) 2026 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#include "../src/ili9341v_init.h"
#include <cassert>
#include <cstddef>
#include <vector>
#include <initializer_list>

using namespace pocket;

struct TestPanel {
  enum Kind { Init, Begin, Command, Data, End, Wait, Rotation, Inversion };
  struct Event { Kind kind; unsigned value; };
  std::vector<Event> events;
  void init() { events.push_back({Init,0}); }
  void startWrite() { events.push_back({Begin,0}); }
  void writecommand(uint8_t cmd) { events.push_back({Command,cmd}); }
  void writedata(uint8_t data) { events.push_back({Data,data}); }
  void endWrite() { events.push_back({End,0}); }
  void setRotation(uint8_t rotation) { events.push_back({Rotation,rotation}); }
  void invertDisplay(bool enabled) { events.push_back({Inversion,enabled}); }
  void wait(unsigned ms) { events.push_back({Wait,ms}); }
};

void expect(const TestPanel& panel,std::size_t& index,TestPanel::Kind kind,unsigned value=0) {
  assert(index<panel.events.size());
  const auto& event=panel.events[index++];
  assert(event.kind==kind && event.value==value);
}

void expectProfile(const TestPanel& panel,std::size_t& index) {
  expect(panel,index,TestPanel::Begin);
  for (const auto& reg : ili9341vRegisters) {
    assert(reg.length<=sizeof(reg.data));
    expect(panel,index,TestPanel::Command,reg.command);
    for (uint8_t i=0;i<reg.length;++i) expect(panel,index,TestPanel::Data,reg.data[i]);
  }
  expect(panel,index,TestPanel::End);
}

void checkRegister(uint8_t command,std::initializer_list<uint8_t> data) {
  for (const auto& reg : ili9341vRegisters) {
    if (reg.command!=command) continue;
    assert(reg.length==data.size());
    std::size_t i=0;
    for (uint8_t byte : data) assert(reg.data[i++]==byte);
    return;
  }
  assert(false && "missing ILI9341V register");
}

int main() {
  // Check the exact vendor panel tuning, not generic TFT_eSPI defaults.
  checkRegister(0xC0,{0x13});
  checkRegister(0xC1,{0x13});
  checkRegister(0xC5,{0x22,0x35});
  checkRegister(0xC7,{0xBD});
  checkRegister(0x21,{});
  checkRegister(0x36,{0x08});
  checkRegister(0xB6,{0x08,0x82});
  checkRegister(0x3A,{0x55});
  checkRegister(0xF6,{0x01,0x30});
  checkRegister(0xB1,{0x00,0x1B});
  checkRegister(0xF2,{0x00});
  checkRegister(0x26,{0x01});
  checkRegister(0xE0,{0x0F,0x35,0x31,0x0B,0x0E,0x06,0x49,0xA7,0x33,0x07,0x0F,0x03,0x0C,0x0A,0x00});
  checkRegister(0xE1,{0x00,0x0A,0x0F,0x04,0x11,0x08,0x36,0x58,0x4D,0x07,0x10,0x0C,0x32,0x34,0x0F});

  TestPanel panel;
  auto wait=[&](uint32_t ms){ panel.wait(ms); };
  initIli9341v(panel,wait);
  std::size_t index=0;
  expect(panel,index,TestPanel::Init);
  expect(panel,index,TestPanel::Command,0x01);
  expect(panel,index,TestPanel::Wait,150);
  expectProfile(panel,index);
  expect(panel,index,TestPanel::Command,0x11);
  expect(panel,index,TestPanel::Wait,120);
  expect(panel,index,TestPanel::Rotation,0);
  expect(panel,index,TestPanel::Command,0x29);
  assert(index==panel.events.size());

  for (bool inverted : {false,true}) {
    for (uint32_t elapsed : {0u,119u,120u,10000u}) {
      panel.events.clear();
      wakeIli9341v(panel,wait,elapsed,inverted);
      index=0;
      if (elapsed<120) expect(panel,index,TestPanel::Wait,120-elapsed);
      expect(panel,index,TestPanel::Command,0x11);
      expect(panel,index,TestPanel::Wait,120);
      expectProfile(panel,index);
      expect(panel,index,TestPanel::Rotation,0);
      expect(panel,index,TestPanel::Inversion,!inverted);
      expect(panel,index,TestPanel::Command,0x29);
      assert(index==panel.events.size());
    }
  }
}
