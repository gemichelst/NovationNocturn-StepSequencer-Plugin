#include "NocturnDriverBridge.h"

#if defined(__APPLE__) && NOCTURN_HAS_IOKIT
#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <IOKit/IOCFPlugIn.h>
#include <IOKit/usb/IOUSBLib.h>
#endif

#if NOCTURN_HAS_LIBUSB
#include <libusb.h>
#endif

namespace nocturn
{

NocturnDriverBridge::NocturnDriverBridge()
{
    cachedOutputs_ = juce::MidiOutput::getAvailableDevices();
    cachedInputs_ = juce::MidiInput::getAvailableDevices();
    oscReceiver_.addListener(this);
    startTimer(1);
}

NocturnDriverBridge::~NocturnDriverBridge()
{
    stopTimer();
    stopDirectUsb();
    disconnectOsc();
    oscReceiver_.removeListener(this);
    if (midiInput_)
        midiInput_->stop();
    midiInput_.reset();
    midiOutput_.reset();
}

juce::StringArray NocturnDriverBridge::getMidiOutputNames() const
{
    juce::StringArray names;
    for (const auto& d : cachedOutputs_)
        names.add(d.name);
    return names;
}

juce::StringArray NocturnDriverBridge::getMidiInputNames() const
{
    juce::StringArray names;
    for (const auto& d : cachedInputs_)
        names.add(d.name);
    return names;
}

juce::String NocturnDriverBridge::getConnectedOutputName() const
{
    return connectedOutputName_.isNotEmpty() ? connectedOutputName_ : "no MIDI port";
}

bool NocturnDriverBridge::openPreferredPorts(juce::String& outStatusMessage)
{
    cachedOutputs_ = juce::MidiOutput::getAvailableDevices();
    cachedInputs_ = juce::MidiInput::getAvailableDevices();

    int preferredOut = -1;
    for (int i = 0; i < cachedOutputs_.size(); ++i)
    {
        const auto name = cachedOutputs_[i].name.toLowerCase();
        if (name.contains("autocrap") || name.contains("nocturn"))
        {
            preferredOut = i;
            break;
        }
    }
    if (preferredOut < 0 && !cachedOutputs_.isEmpty())
        preferredOut = 0;

    int preferredIn = -1;
    for (int i = 0; i < cachedInputs_.size(); ++i)
    {
        const auto name = cachedInputs_[i].name.toLowerCase();
        if (name.contains("autocrap") || name.contains("nocturn"))
        {
            preferredIn = i;
            break;
        }
    }
    if (preferredIn < 0 && !cachedInputs_.isEmpty())
        preferredIn = 0;

    bool anyOpened = false;
    if (preferredOut >= 0)
        anyOpened |= selectMidiOutputByIndex(preferredOut);
    if (preferredIn >= 0)
        anyOpened |= selectMidiInputByIndex(preferredIn);

    if (anyOpened)
    {
        outStatusMessage = "Connected MIDI port: " + getConnectedOutputName();
    }
    else
    {
        outStatusMessage = "No hardware or virtual MIDI output ports detected. Start autocrap first to expose the virtual \"autocrap\" port.";
    }
    return anyOpened;
}

bool NocturnDriverBridge::selectMidiOutputByIndex(int index)
{
    if (index < 0 || index >= cachedOutputs_.size()) return false;
    const auto info = cachedOutputs_[index];
    auto opened = juce::MidiOutput::openDevice(info.identifier);
    if (!opened) return false;
    midiOutput_ = std::move(opened);
    selectedOutputIndex_ = index;
    connectedOutputName_ = info.name;
    return true;
}

bool NocturnDriverBridge::selectMidiInputByIndex(int index)
{
    if (index < 0 || index >= cachedInputs_.size()) return false;
    if (midiInput_)
    {
        midiInput_->stop();
        midiInput_.reset();
    }
    const auto info = cachedInputs_[index];
    auto opened = juce::MidiInput::openDevice(info.identifier, this);
    if (!opened) return false;
    midiInput_ = std::move(opened);
    midiInput_->start();
    return true;
}

void NocturnDriverBridge::sendMidiCcNow(int channelOneBased, int ccNum, int value)
{
    const int ch = protocol::clampChannel(channelOneBased);
    const int cc = protocol::clampMidi7(ccNum);
    const int val = protocol::clampMidi7(value);

    if (midiOutput_)
        midiOutput_->sendMessageNow(juce::MidiMessage::controllerEvent(ch, cc, val));

    if (usbConnected_.load())
        sendRawUsbPacket(static_cast<uint8_t>(cc), static_cast<uint8_t>(val));
}

void NocturnDriverBridge::enqueuePacedMidiCc(const std::vector<std::pair<int, int>>& ccValuePairs,
                                             int channelOneBased,
                                             int paceMs)
{
    if (paceMs <= 0)
    {
        for (const auto& [cc, val] : ccValuePairs)
            sendMidiCcNow(channelOneBased, cc, val);
        return;
    }

    const int64_t now = juce::Time::currentTimeMillis();
    const juce::ScopedLock sl(queueLock_);
    for (size_t i = 0; i < ccValuePairs.size(); ++i)
    {
        ledQueue_.push_back({
            protocol::clampChannel(channelOneBased),
            protocol::clampMidi7(ccValuePairs[i].first),
            protocol::clampMidi7(ccValuePairs[i].second),
            now + static_cast<int64_t>(i) * paceMs
        });
    }
}

void NocturnDriverBridge::clearLedQueue()
{
    const juce::ScopedLock sl(queueLock_);
    ledQueue_.clear();
}

void NocturnDriverBridge::timerCallback()
{
    std::vector<PendingCc> ready;
    {
        const int64_t now = juce::Time::currentTimeMillis();
        const juce::ScopedLock sl(queueLock_);
        while (!ledQueue_.empty() && ledQueue_.front().fireTimeMs <= now)
        {
            ready.push_back(ledQueue_.front());
            ledQueue_.pop_front();
        }
    }
    for (const auto& item : ready)
        sendMidiCcNow(item.channel, item.ccNum, item.value);
}

void NocturnDriverBridge::handleIncomingMidiMessage(juce::MidiInput* source, const juce::MidiMessage& msg)
{
    if (!msg.isController() || !onMidiCc_) return;
    const int ch = msg.getChannel(); // 1..16
    const int cc = msg.getControllerNumber();
    const int val = msg.getControllerValue();
    const juce::String srcName = source ? source->getName() : "MIDI";
    juce::MessageManager::callAsync([this, ch, cc, val, srcName]()
    {
        if (onMidiCc_)
            onMidiCc_(ch, cc, val, srcName);
    });
}

bool NocturnDriverBridge::connectOsc(const juce::String& hostIp, int outPort, int inPort)
{
    disconnectOsc();
    const bool sOk = oscSender_.connect(hostIp, outPort);
    const bool rOk = oscReceiver_.connect(inPort);
    oscConnected_ = sOk && rOk;
    return oscConnected_;
}

void NocturnDriverBridge::disconnectOsc()
{
    oscSender_.disconnect();
    oscReceiver_.disconnect();
    oscConnected_ = false;
}

void NocturnDriverBridge::sendOscMessage(const juce::String& addr, float value)
{
    if (!oscConnected_) return;
    oscSender_.send(juce::OSCAddressPattern(addr), value);
}

void NocturnDriverBridge::oscMessageReceived(const juce::OSCMessage& message)
{
    if (!onOsc_) return;
    float val = 0.0f;
    if (message.size() > 0)
    {
        if (message[0].isFloat32()) val = message[0].getFloat32();
        else if (message[0].isInt32()) val = static_cast<float>(message[0].getInt32());
    }
    onOsc_(message.getAddressPattern().toString(), val);
}

bool NocturnDriverBridge::isUsbDriverCompiled() const noexcept
{
#if (defined(__APPLE__) && NOCTURN_HAS_IOKIT) || NOCTURN_HAS_LIBUSB
    return true;
#else
    return false;
#endif
}

bool NocturnDriverBridge::isUsingIoKit() const noexcept
{
#if defined(__APPLE__) && NOCTURN_HAS_IOKIT
    return true;
#else
    return false;
#endif
}

juce::String NocturnDriverBridge::getActiveTransportName() const
{
    if (usbConnected_.load())
        return isUsingIoKit() ? "Direct USB (IOKit)" : "Direct USB (libusb)";
    if (midiOutput_)
        return "MIDI (" + connectedOutputName_ + ")";
    if (oscConnected_)
        return "OSC (UDP)";
    return "Disconnected";
}

void NocturnDriverBridge::setTransportBackend(TransportBackend backend)
{
    backend_.store(backend);
    if (backend == TransportBackend::DirectUsb || backend == TransportBackend::Auto)
    {
        if (!usbConnected_.load() && isUsbDriverCompiled())
            startDirectUsb();
    }
    else if (usbConnected_.load())
    {
        stopDirectUsb();
    }
}

bool NocturnDriverBridge::startDirectUsb(uint16_t vid, uint16_t pid, uint8_t inEp, uint8_t outEp)
{
    stopDirectUsb();

#if defined(__APPLE__) && NOCTURN_HAS_IOKIT
    juce::ignoreUnused(inEp, outEp);
    CFMutableDictionaryRef matching = IOServiceMatching(kIOUSBDeviceClassName);
    if (!matching) return false;

    const SInt32 v = static_cast<SInt32>(vid);
    const SInt32 p = static_cast<SInt32>(pid);
    CFNumberRef vidRef = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &v);
    CFNumberRef pidRef = CFNumberCreate(kCFAllocatorDefault, kCFNumberSInt32Type, &p);
    CFDictionarySetValue(matching, CFSTR(kUSBVendorID), vidRef);
    CFDictionarySetValue(matching, CFSTR(kUSBProductID), pidRef);
    CFRelease(vidRef);
    CFRelease(pidRef);

    io_service_t usbDevice = IOServiceGetMatchingService(kIOMasterPortDefault, matching);
    if (!usbDevice) return false;

    IOCFPlugInInterface** plugInInterface = nullptr;
    SInt32 score = 0;
    kern_return_t kr = IOCreatePlugInInterfaceForService(
        usbDevice, kIOUSBDeviceUserClientTypeID, kIOCFPlugInInterfaceID, &plugInInterface, &score);
    IOObjectRelease(usbDevice);
    if (kr != KERN_SUCCESS || !plugInInterface) return false;

    IOUSBDeviceInterface** dev = nullptr;
    HRESULT hr = (*plugInInterface)->QueryInterface(
        plugInInterface, CFUUIDGetUUIDBytes(kIOUSBDeviceInterfaceID), reinterpret_cast<LPVOID*>(&dev));
    (*plugInInterface)->Release(plugInInterface);
    if (hr != S_OK || !dev) return false;

    if ((*dev)->USBDeviceOpen(dev) != kIOReturnSuccess)
    {
        (*dev)->Release(dev);
        return false;
    }

    // Enumerate first USB interface (Novation Nocturn exposes Interrupt IN 0x81 & OUT 0x02 on Interface 0)
    IOUSBFindInterfaceRequest req;
    req.bInterfaceClass    = kIOUSBFindInterfaceDontCare;
    req.bInterfaceSubClass = kIOUSBFindInterfaceDontCare;
    req.bInterfaceProtocol = kIOUSBFindInterfaceDontCare;
    req.bAlternateSetting  = kIOUSBFindInterfaceDontCare;

    io_iterator_t it = 0;
    kr = (*dev)->CreateInterfaceIterator(dev, &req, &it);
    if (kr != kIOReturnSuccess || !it)
    {
        (*dev)->USBDeviceClose(dev);
        (*dev)->Release(dev);
        return false;
    }

    io_service_t usbInterface = IOIteratorNext(it);
    IOObjectRelease(it);
    if (!usbInterface)
    {
        (*dev)->USBDeviceClose(dev);
        (*dev)->Release(dev);
        return false;
    }

    IOCFPlugInInterface** ifPlugIn = nullptr;
    kr = IOCreatePlugInInterfaceForService(
        usbInterface, kIOUSBInterfaceUserClientTypeID, kIOCFPlugInInterfaceID, &ifPlugIn, &score);
    IOObjectRelease(usbInterface);
    if (kr != KERN_SUCCESS || !ifPlugIn)
    {
        (*dev)->USBDeviceClose(dev);
        (*dev)->Release(dev);
        return false;
    }

    IOUSBInterfaceInterface** intf = nullptr;
    hr = (*ifPlugIn)->QueryInterface(
        ifPlugIn, CFUUIDGetUUIDBytes(kIOUSBInterfaceInterfaceID), reinterpret_cast<LPVOID*>(&intf));
    (*ifPlugIn)->Release(ifPlugIn);
    if (hr != S_OK || !intf)
    {
        (*dev)->USBDeviceClose(dev);
        (*dev)->Release(dev);
        return false;
    }

    if ((*intf)->USBInterfaceOpen(intf) != kIOReturnSuccess)
    {
        (*intf)->Release(intf);
        (*dev)->USBDeviceClose(dev);
        (*dev)->Release(dev);
        return false;
    }

    UInt8 numEndpoints = 0;
    (*intf)->GetNumEndpoints(intf, &numEndpoints);
    uint8_t inPipe = 0, outPipe = 0;
    for (UInt8 i = 1; i <= numEndpoints; ++i)
    {
        UInt8 dir = 0, num = 0, xferType = 0, interval = 0;
        UInt16 maxPkt = 0;
        if ((*intf)->GetPipeProperties(intf, i, &dir, &num, &xferType, &maxPkt, &interval) == kIOReturnSuccess)
        {
            if (xferType == kUSBInterrupt && dir == kUSBIn && inPipe == 0) inPipe = i;
            if (xferType == kUSBInterrupt && dir == kUSBOut && outPipe == 0) outPipe = i;
        }
    }
    if (inPipe == 0 || outPipe == 0)
    {
        (*intf)->USBInterfaceClose(intf);
        (*intf)->Release(intf);
        (*dev)->USBDeviceClose(dev);
        (*dev)->Release(dev);
        return false;
    }

    usbHandle_ = intf;
    usbInPipe_ = inPipe;
    usbOutPipe_ = outPipe;
    usbRunning_.store(true);
    usbConnected_.store(true);

    usbThread_ = std::thread([this, dev, intf, inPipe]()
    {
        uint8_t buf[8] {};
        while (usbRunning_.load())
        {
            UInt32 size = sizeof(buf);
            IOReturn r = (*intf)->ReadPipe(intf, inPipe, buf, &size);
            if (r == kIOReturnSuccess && size >= 3 && onMidiCc_)
            {
                const int cc = buf[1] & 0x7F;
                const int val = buf[2] & 0x7F;
                juce::MessageManager::callAsync([this, cc, val]()
                {
                    if (onMidiCc_)
                        onMidiCc_(protocol::kDefaultChannelOneIdx, cc, val, "Nocturn IOKit USB");
                });
            }
            else if (r == kIOReturnAborted || r == kIOReturnNoDevice)
            {
                break;
            }
            else
            {
                std::this_thread::sleep_for(std::chrono::milliseconds(4));
            }
        }
        (*intf)->USBInterfaceClose(intf);
        (*intf)->Release(intf);
        (*dev)->USBDeviceClose(dev);
        (*dev)->Release(dev);
        usbHandle_ = nullptr;
        usbConnected_.store(false);
    });
    return true;

#elif NOCTURN_HAS_LIBUSB
    libusb_context* ctx = nullptr;
    if (libusb_init(&ctx) != 0) return false;
    libusb_device_handle* handle = libusb_open_device_with_vid_pid(ctx, vid, pid);
    if (!handle)
    {
        libusb_exit(ctx);
        return false;
    }
    libusb_claim_interface(handle, 0);
    usbHandle_ = handle;
    usbOutEp_ = outEp;
    usbRunning_.store(true);
    usbConnected_.store(true);

    usbThread_ = std::thread([this, ctx, handle, inEp]()
    {
        uint8_t buf[8] {};
        int transferred = 0;
        const uint8_t epAddr = static_cast<uint8_t>(0x80 | (inEp & 0x0F));
        while (usbRunning_.load())
        {
            const int r = libusb_interrupt_transfer(handle, epAddr, buf, sizeof(buf), &transferred, 50);
            if (r == 0 && transferred >= 3 && onMidiCc_)
            {
                const int cc = buf[1] & 0x7F;
                const int val = buf[2] & 0x7F;
                juce::MessageManager::callAsync([this, cc, val]()
                {
                    if (onMidiCc_)
                        onMidiCc_(protocol::kDefaultChannelOneIdx, cc, val, "Nocturn USB");
                });
            }
        }
        libusb_release_interface(handle, 0);
        libusb_close(handle);
        libusb_exit(ctx);
        usbConnected_.store(false);
    });
    return true;
#else
    juce::ignoreUnused(vid, pid, inEp, outEp);
    return false;
#endif
}

void NocturnDriverBridge::stopDirectUsb()
{
    usbRunning_.store(false);
#if defined(__APPLE__) && NOCTURN_HAS_IOKIT
    if (usbHandle_ != nullptr)
    {
        auto** intf = static_cast<IOUSBInterfaceInterface**>(usbHandle_);
        (*intf)->AbortPipe(intf, usbInPipe_);
    }
#endif
    if (usbThread_.joinable())
        usbThread_.join();
    usbHandle_ = nullptr;
    usbConnected_.store(false);
}

void NocturnDriverBridge::sendRawUsbPacket(uint8_t ctrlNum, uint8_t value)
{
#if defined(__APPLE__) && NOCTURN_HAS_IOKIT
    if (!usbConnected_.load() || usbHandle_ == nullptr) return;
    auto** intf = static_cast<IOUSBInterfaceInterface**>(usbHandle_);
    uint8_t pkt[3] = { 0xB0, ctrlNum, value };
    (*intf)->WritePipe(intf, usbOutPipe_, pkt, sizeof(pkt));
#elif NOCTURN_HAS_LIBUSB
    if (!usbConnected_.load() || usbHandle_ == nullptr) return;
    uint8_t pkt[3] = { 0xB0, ctrlNum, value };
    int transferred = 0;
    libusb_interrupt_transfer(static_cast<libusb_device_handle*>(usbHandle_),
                              usbOutEp_, pkt, sizeof(pkt), &transferred, 20);
#else
    juce::ignoreUnused(ctrlNum, value);
#endif
}

void NocturnDriverBridge::sendRingMode(uint8_t ctrlNum, LedRingMode mode)
{
    uint8_t modeByte = protocol::kUsbRingModeMinMax;
    switch (mode)
    {
        case LedRingMode::MinMax:     modeByte = protocol::kUsbRingModeMinMax; break;
        case LedRingMode::CenterZero: modeByte = protocol::kUsbRingModeCenterZero; break;
        case LedRingMode::SingleDot:  modeByte = protocol::kUsbRingModeSingleDot; break;
    }

    // Nocturn hardware ring mode packet: [0xB0, ctrlNum + 0x08 (style reg), modeByte]
    if (usbConnected_.load())
    {
#if defined(__APPLE__) && NOCTURN_HAS_IOKIT
        if (usbHandle_ != nullptr)
        {
            auto** intf = static_cast<IOUSBInterfaceInterface**>(usbHandle_);
            uint8_t pkt[3] = { 0xB0, static_cast<uint8_t>(ctrlNum + 8), modeByte };
            (*intf)->WritePipe(intf, usbOutPipe_, pkt, sizeof(pkt));
        }
#elif NOCTURN_HAS_LIBUSB
        if (usbHandle_ != nullptr)
        {
            uint8_t pkt[3] = { 0xB0, static_cast<uint8_t>(ctrlNum + 8), modeByte };
            int transferred = 0;
            libusb_interrupt_transfer(static_cast<libusb_device_handle*>(usbHandle_),
                                      usbOutEp_, pkt, sizeof(pkt), &transferred, 20);
        }
#endif
    }
    else
    {
        juce::ignoreUnused(ctrlNum, modeByte);
    }
}

} // namespace nocturn
