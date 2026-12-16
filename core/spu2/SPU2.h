#ifndef RETROPS2_CORE_SPU2_SPU2_H
#define RETROPS2_CORE_SPU2_SPU2_H

#include <cstddef>
#include <cstdint>

namespace retrops2 {

class SPU2 {
public:
    SPU2();
    ~SPU2();

    // Initialize SPU2
    bool initialize();
    void shutdown();

    // Audio processing functions
    void processAudioBlock(const int16_t* input, int16_t* output, size_t frames);
    void setVolume(float volume);
    void setMute(bool mute);

    // DSP operations
    void setFrequency(uint32_t frequency);
    void setWaveform(uint8_t waveform);

private:
    bool initialized_;
    float volume_;
    bool muted_;
    uint32_t frequency_;
    uint8_t waveform_;
};

} // namespace retrops2

#endif // RETROPS2_CORE_SPU2_SPU2_H