// Opens the installed Audio Unit the way a DAW does, first as stereo and then as
// multi-output, and checks what Logic reads from it. Uses only Apple's own API.
#include <AudioToolbox/AudioToolbox.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace
{
constexpr UInt32 kBlock = 512;
constexpr UInt32 kOutputs = 5;
const char* const kNames[kOutputs] { "Main", "Pulse", "Backbeat", "Hands", "Colour" };
int failures = 0;

bool check(bool ok, const std::string& what)
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl;
    failures += ok ? 0 : 1;
    return ok;
}

bool works(OSStatus status, const std::string& what)
{
    return check(status == noErr, what + (status == noErr ? "" : ", error " + std::to_string(status)));
}

AudioUnit open(AudioComponent component)
{
    AudioUnit unit = nullptr;
    works(AudioComponentInstanceNew(component, &unit), "opens");
    return unit;
}

// Renders one output and returns its loudest sample, or a negative number.
float render(AudioUnit unit, UInt32 output, double time)
{
    std::vector<float> left(kBlock, 1.0f), right(kBlock, 1.0f);
    struct { AudioBufferList list; AudioBuffer second; } buffers;
    buffers.list.mNumberBuffers = 2;
    buffers.list.mBuffers[0] = { 1, kBlock * 4, left.data() };
    buffers.list.mBuffers[1] = { 1, kBlock * 4, right.data() };

    AudioUnitRenderActionFlags flags = 0;
    AudioTimeStamp stamp {};
    stamp.mFlags = kAudioTimeStampSampleTimeValid;
    stamp.mSampleTime = time;
    if (const auto status = AudioUnitRender(unit, &flags, &stamp, output, kBlock, &buffers.list); status != noErr)
    {
        std::cout << "        render error " << status << " on output " << output << std::endl;
        return -1.0f;
    }

    auto loudest = 0.0f;
    for (UInt32 channel = 0; channel < 2; ++channel)
        for (UInt32 i = 0; i < kBlock; ++i)
            loudest = std::max(loudest, std::abs(static_cast<const float*>(buffers.list.mBuffers[channel].mData)[i]));
    return loudest;
}

void setStereo(AudioUnit unit, UInt32 output)
{
    AudioStreamBasicDescription format {};
    format.mSampleRate = 48000.0;
    format.mFormatID = kAudioFormatLinearPCM;
    format.mFormatFlags = AudioFormatFlags { kAudioFormatFlagsNativeFloatPacked } | AudioFormatFlags { kAudioFormatFlagIsNonInterleaved };
    format.mBytesPerPacket = format.mBytesPerFrame = 4;
    format.mFramesPerPacket = 1;
    format.mChannelsPerFrame = 2;
    format.mBitsPerChannel = 32;
    works(AudioUnitSetProperty(unit, kAudioUnitProperty_StreamFormat, kAudioUnitScope_Output, output, &format, sizeof(format)),
          std::string("stereo on ") + kNames[output]);
}

void play(AudioUnit unit, UInt32 outputs)
{
    UInt32 frames = kBlock;
    works(AudioUnitSetProperty(unit, kAudioUnitProperty_MaximumFramesPerSlice, kAudioUnitScope_Global, 0, &frames, sizeof(frames)), "takes the block size");
    if (! works(AudioUnitInitialize(unit), "starts"))
        return;
    auto silent = true;
    for (int block = 0; block < 4; ++block)
        for (UInt32 output = 0; output < outputs; ++output)
            silent = render(unit, output, block * static_cast<double>(kBlock)) == 0.0f && silent;
    check(silent, "renders silence on " + std::to_string(outputs) + (outputs == 1 ? " output" : " outputs"));
    AudioUnitUninitialize(unit);
}
} // namespace

int main()
{
    AudioComponentDescription wanted {};
    wanted.componentType = kAudioUnitType_MusicDevice;
    wanted.componentSubType = 'Prkk';
    wanted.componentManufacturer = 'Perk';
    const auto component = AudioComponentFindNext(nullptr, &wanted);
    if (! check(component != nullptr, "aumu Prkk Perk is installed"))
        return 1;

    std::cout << "What Logic reads" << std::endl;
    if (auto* unit = open(component))
    {
        UInt32 count = 0, size = sizeof(count);
        works(AudioUnitGetProperty(unit, kAudioUnitProperty_ElementCount, kAudioUnitScope_Output, 0, &count, &size), "tells how many outputs it has");
        check(count == kOutputs, std::to_string(count) + " outputs");
        for (UInt32 i = 0; i < count && i < kOutputs; ++i)
        {
            CFStringRef name = nullptr;
            size = sizeof(name);
            char text[64] {};
            if (AudioUnitGetProperty(unit, kAudioUnitProperty_ElementName, kAudioUnitScope_Output, i, &name, &size) == noErr && name != nullptr)
            {
                CFStringGetCString(name, text, sizeof(text), kCFStringEncodingUTF8);
                CFRelease(name);
            }
            check(std::string(text) == kNames[i], "output " + std::to_string(i + 1) + " is called \"" + text + "\"");
        }
        Float64 latency = -1.0;
        size = sizeof(latency);
        AudioUnitGetProperty(unit, kAudioUnitProperty_Latency, kAudioUnitScope_Global, 0, &latency, &size);
        check(latency == 0.0, "no latency");
        AudioComponentInstanceDispose(unit);
    }

    std::cout << "Stereo" << std::endl;
    if (auto* unit = open(component))
    {
        setStereo(unit, 0);
        play(unit, 1);
        AudioComponentInstanceDispose(unit);
    }

    std::cout << "Multi-output" << std::endl;
    if (auto* unit = open(component))
    {
        for (UInt32 i = 0; i < kOutputs; ++i)
            setStereo(unit, i);
        play(unit, kOutputs);
        AudioComponentInstanceDispose(unit);
    }

    std::cout << (failures == 0 ? "all passed" : std::to_string(failures) + " failed") << std::endl;
    return failures == 0 ? 0 : 1;
}
