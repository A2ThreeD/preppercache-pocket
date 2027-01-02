// PrepperCache Pocket — Copyright (c) 2027 Aaron Morris / A2ThreeD.
// SPDX-License-Identifier: MIT
#pragma once
#include <Arduino.h>
#include <LittleFS.h>
#include <esp_flash.h>
#include <esp_partition.h>

namespace pocket {
// Keep this geometry in sync with partitions-16mb.csv. The label, subtype
// and geometry must all match before we mount or provision this partition.
class InternalContent {
  static constexpr uint32_t expectedFlash=0x1000000;
  static constexpr uint32_t address=0x810000, bytes=0x600000;
  static constexpr const char* label="content";
  static bool erased(const esp_partition_t* partition) {
    uint8_t block[1024];
    for(size_t offset=0;offset<partition->size;offset+=sizeof(block)) {
      size_t count=partition->size-offset;
      if(count>sizeof(block)) count=sizeof(block);
      if(esp_partition_read(partition,offset,block,count)!=ESP_OK) return false;
      for(size_t i=0;i<count;++i) if(block[i]!=0xff) return false;
      if((offset&0xffff)==0) delay(1);
    }
    return true;
  }
public:
  enum class State { NotChecked, WrongFlash, MissingPartition, MountFailed, Ready };
  State state=State::NotChecked;
  uint32_t flashBytes=0;
  bool ready() const { return state==State::Ready; }
  void begin() {
    if(ready()) return;
    if(esp_flash_get_physical_size(esp_flash_default_chip,&flashBytes)!=ESP_OK || flashBytes<expectedFlash) {
      state=State::WrongFlash;
      return;
    }
    const auto* partition=esp_partition_find_first(ESP_PARTITION_TYPE_DATA,
                                                  ESP_PARTITION_SUBTYPE_DATA_SPIFFS,label);
    if(!partition || partition->address!=address || partition->size!=bytes) {
      state=State::MissingPartition;
      return;
    }
    // Existing data is never erased automatically. A completely erased
    // partition can be provisioned once; corrupt or foreign data requires
    // a separate deliberate recovery workflow.
    if(!LittleFS.begin(false,"/internal",4,label)) {
      if(!erased(partition) || !LittleFS.format() || !LittleFS.begin(false,"/internal",4,label)) {
        state=State::MountFailed;
        return;
      }
    }
    state=State::Ready;
  }
  size_t total() const { return ready()?LittleFS.totalBytes():0; }
  size_t used() const { return ready()?LittleFS.usedBytes():0; }
  const char* status() const {
    switch(state) {
      case State::WrongFlash: return "Check flash size";
      case State::MissingPartition: return "Partition unavailable";
      case State::MountFailed: return "Mount failed";
      case State::Ready: return "Ready";
      default: return "Not initialized";
    }
  }
};
}
