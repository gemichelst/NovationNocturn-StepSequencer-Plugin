#pragma once

#include <JuceHeader.h>
#include <functional>
#include <vector>
#include <deque>
#include <atomic>
#include <thread>
#include "NocturnProtocol.h"
#include "../Sequencer/SequencerTypes.h"

namespace nocturn
{

/**
 * Unified hardware driver bridge for Novation Nocturn:
 * 1. Direct OS MIDI input/output (CoreMIDI / ALSA / WinMM) — auto-detects "autocrap" or "Nocturn" ports
 * 2. Paced MIDI OUT LED write queue (0..8 ms spacing so USB won't drop packets)
 * 3. OSC UDP sender/receiver (127.0.0.1:9900/9901/9902) for nocturn-osc configs
 * 4. Optional direct USB Interrupt driver via libusb-1.0 (VID 0x1235, PID 0x000A, EP 0x81 IN / 0x02 OUT)
 */
class NocturnDriverBridge : private juce::MidiInputCallback,
                            private juce::OSCReceiver::Listener<juce::OSCReceiver::MessageLoopCallback>,
                            private juce::Timer
{
public:
    using MidiCcCallback = std::function<void(int channelOneBased, int ccNum, int value, const juce::String& sourceName)>;
    using OscCallback    = std::function<void(const juce::String& address, float value)>;

    NocturnDriverBridge();
    ~NocturnDriverBridge() override;

    void setMidiCcCallback(MidiCcCallback cb) { onMidiCc_ = std::move(cb); }
    void setOscCallback(OscCallback cb) { onOsc_ = std::move(cb); }

    // MIDI Port discovery & connection
    juce::StringArray getMidiOutputNames() const;
    juce::StringArray getMidiInputNames() const;
    bool openPreferredPorts(juce::String& outStatusMessage);
    bool selectMidiOutputByIndex(int index);
    bool selectMidiInputByIndex(int index);
    int getSelectedOutputIndex() const noexcept { return selectedOutputIndex_; }
    juce::String getConnectedOutputName() const;
    bool hasMidiOutput() const noexcept { return midiOutput_ != nullptr; }

    // Direct MIDI CC sending (immediate or paced)
    void sendMidiCcNow(int channelOneBased, int ccNum, int value);
    void enqueuePacedMidiCc(const std::vector<std::pair<int, int>>& ccValuePairs,
                            int channelOneBased,
                            int paceMs);
    void clearLedQueue();

    // OSC UDP bridge
    bool connectOsc(const juce::String& hostIp, int outPort, int inPort);
    void disconnectOsc();
    void sendOscMessage(const juce::String& addr, float value);
    bool isOscConnected() const noexcept { return oscConnected_; }

    // Direct USB driver (built-in macOS IOKit on Apple, optional libusb-1.0 elsewhere)
    bool isUsbDriverCompiled() const noexcept;
    bool isUsingIoKit() const noexcept;
    bool isUsbDeviceConnected() const noexcept { return usbConnected_.load(); }
    juce::String getActiveTransportName() const;
    void setTransportBackend(TransportBackend backend);
    TransportBackend getTransportBackend() const noexcept { return backend_.load(); }
    bool startDirectUsb(uint16_t vid = protocol::kVendorId,
                        uint16_t pid = protocol::kProductId,
                        uint8_t inEp = protocol::kInEndpoint,
                        uint8_t outEp = protocol::kOutEndpoint);
    void stopDirectUsb();
    void sendRawUsbPacket(uint8_t ctrlNum, uint8_t value);
    void sendRingMode(uint8_t ctrlNum, LedRingMode mode);

private:
    // juce::MidiInputCallback
    void handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& msg) override;

    // juce::OSCReceiver::Listener
    void oscMessageReceived(const juce::OSCMessage& message) override;

    // juce::Timer (drives paced USB/MIDI LED write queue)
    void timerCallback() override;

    juce::Array<juce::MidiDeviceInfo> cachedOutputs_;
    juce::Array<juce::MidiDeviceInfo> cachedInputs_;
    std::unique_ptr<juce::MidiOutput> midiOutput_;
    std::unique_ptr<juce::MidiInput>  midiInput_;
    int selectedOutputIndex_ = -1;
    juce::String connectedOutputName_;

    struct PendingCc
    {
        int channel = 14;
        int ccNum = 0;
        int value = 0;
        int64_t fireTimeMs = 0;
    };

    juce::CriticalSection queueLock_;
    std::deque<PendingCc> ledQueue_;

    // OSC
    juce::OSCSender   oscSender_;
    juce::OSCReceiver oscReceiver_;
    bool              oscConnected_ = false;

    // Direct USB (IOKit on macOS / optional libusb-1.0 elsewhere)
    std::atomic<TransportBackend> backend_      { TransportBackend::Auto };
    std::atomic<bool>             usbRunning_   { false };
    std::atomic<bool>             usbConnected_ { false };
    std::thread                   usbThread_;
    void*                         usbHandle_    = nullptr; // libusb_device_handle* or IOUSBInterfaceInterface**
    uint8_t                       usbInPipe_    = 1;
    uint8_t                       usbOutPipe_   = 2;
    uint8_t                       usbOutEp_     = protocol::kOutEndpoint;

    MidiCcCallback onMidiCc_;
    OscCallback    onOsc_;
};

} // namespace nocturn
