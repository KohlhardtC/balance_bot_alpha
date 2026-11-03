// Decides whether a TMC2209 passed its self-test, from what it read back over
// UART. Plain C++ so the laptop tests can run it; Motors does the reading
// (docs/design.md, Modes: Stand up).
#pragma once

#include <cstdint>

namespace drivercheck {

// The GCONF register Motors writes and expects back: SpreadCycle,
// pdn_disable, mstep_reg_select and the multistep filter on, I_scale_analog
// off, so the current comes from UART and the trim pot is ignored.
// Slice 0 read back exactly this (docs/facts.md).
constexpr uint32_t kGconf = 0x1C4;
constexpr uint8_t kTmc2209Version = 0x21;  // what a TMC2209 reports

struct Readback {
  bool answered;        // the UART connection test passed
  uint8_t version;
  uint32_t gconf;
  uint16_t microsteps;
  bool interpolation;
  uint16_t currentMa;   // RMS, as the driver reports it
  uint16_t stepCount[3];  // MSCNT at the start, after steps forward, after steps back
};

// True if the driver answered, holds the settings Motors wrote, and its step
// counter moved forward and came back. The open-load flags aren't checked:
// the datasheet warns they give false alarms at standstill (docs/facts.md).
// The current reads back in steps of about 1/32 of full scale (1,160 mA for
// 1,200), so anything within a tenth of the request counts as written.
inline bool passed(const Readback& r, uint16_t microsteps, uint16_t currentMa) {
  const int currentError = int(r.currentMa) - int(currentMa);
  const bool settings = r.version == kTmc2209Version && r.gconf == kGconf &&
                        r.microsteps == microsteps && r.interpolation &&
                        currentError * 10 <= currentMa && -currentError * 10 <= currentMa;
  const bool counted = r.stepCount[1] != r.stepCount[0] && r.stepCount[2] == r.stepCount[0];
  return r.answered && settings && counted;
}

}  // namespace drivercheck
