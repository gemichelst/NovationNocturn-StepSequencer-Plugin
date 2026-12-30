#pragma once

#include <cstdint>

namespace nocturn::protocol
{
// Hardware USB identifiers (Novation DMS Ltd — Nocturn)
constexpr uint16_t kVendorId     = 4661;  // 0x1235
constexpr uint16_t kProductId    = 10;    // 0x000A
constexpr uint8_t  kInEndpoint   = 1;     // Interrupt IN  0x81 (128 + 1)
constexpr uint8_t  kOutEndpoint  = 2;     // Interrupt OUT 0x02

// Hardware autocrap MIDI map constants (from nocturn-midi.json)
// Rust autocrap configs use 0-indexed "channel": 13 (0xB0 | 13 = 0xBD = MIDI Ch 14).
constexpr int kDefaultChannelZeroIdx = 13;
constexpr int kDefaultChannelOneIdx  = 14;

constexpr int kKnobInBase        = 64;   // CC 64..71
constexpr int kKnobOutBase       = 64;   // CC 64..71 (LED rings)
constexpr int kKnobTouchBase     = 95;   // CC 95..102 (nocturn-midi.json)
constexpr int kKnobTouchOscBase  = 96;   // CC 96..103 (nocturn-osc.json fallback)
constexpr int kButtonInBase      = 112;  // CC 112..127
constexpr int kButtonOutBase     = 112;  // CC 112..127 (Button LEDs)
constexpr int kSpeedDialIn       = 74;
constexpr int kSpeedDialOut      = 80;   // LED ring
constexpr int kSpeedDialButtonIn = 81;
constexpr int kSpeedDialTouchIn  = 82;
constexpr int kXfaderCoarseIn    = 72;
constexpr int kXfaderFineIn      = 73;
constexpr int kXfaderTouchIn     = 83;

constexpr int kNumTracks       = 8;
constexpr int kNumButtons      = 16;
constexpr int kMaxSteps        = 64;
constexpr int kStepsPerPage    = 16;
constexpr int kMaxPages        = 4;
constexpr int kDefaultVelocity = 96;
constexpr int kMinVelocity     = 12;
constexpr int kMaxVelocity     = 127;
constexpr int kShiftTapMaxMs   = 260;
constexpr int kDoubleTapBankMs = 350;
constexpr int kBankToggleBtn   = 4;    // SHIFT + B5 toggles Bank 1 / Bank 2

// Nocturn USB LED Ring Mode prefixes (EP 0x02 direct USB)
constexpr uint8_t kUsbRingModeMinMax     = 0x00; // fill left-to-right (VOL/FLT/etc.)
constexpr uint8_t kUsbRingModeCenterZero = 0x20; // bipolar center-zero (PCH/PAN)
constexpr uint8_t kUsbRingModeSingleDot  = 0x30; // single dot (stepped Speed Dial)

// Default OSC UDP ports matching nocturn-osc.json / nocturn-osc-raw.json
constexpr const char* kOscHostIp   = "127.0.0.1";
constexpr int         kOscHostPort = 9900;
constexpr int         kOscOutPort  = 9901;
constexpr int         kOscInPort   = 9902;

inline int clampMidi7(int v) noexcept
{
    return v < 0 ? 0 : (v > 127 ? 127 : v);
}

inline int clampMidi8(int v) noexcept
{
    return v < 0 ? 0 : (v > 255 ? 255 : v);
}

inline int clampChannel(int chOneBased) noexcept
{
    return chOneBased < 1 ? 1 : (chOneBased > 16 ? 16 : chOneBased);
}

inline uint8_t midiCcStatus(int chOneBased) noexcept
{
    return static_cast<uint8_t>(0xB0 | ((clampChannel(chOneBased) - 1) & 0x0F));
}

} // namespace nocturn::protocol
