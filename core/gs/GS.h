#ifndef RETROPS2_CORE_GS_GS_H
#define RETROPS2_CORE_GS_GS_H

#include <cstdint>
#include <cstddef>

// GS (Graphics Synthesizer) - PS2 GPU core
// Handles texture mapping, geometry processing, and rasterization

namespace retrops2 {

class GS {
public:
    GS();
    ~GS();

    // Initialize GS subsystems
    bool initialize();
    void shutdown();

    // Frame buffer operations
    void clearFrameBuffer();
    void presentFrame();

    // Render state management
    void setTexture(uint32_t textureId);
    void setBlendMode(uint32_t mode);

    // Get frame buffer dimensions
    uint32_t getWidth() const;
    uint32_t getHeight() const;

    // Get current frame status
    uint32_t getFrameStatus() const;

    // Reset GS state
    void reset();

private:
    uint32_t width_;
    uint32_t height_;
    bool initialized_;
    uint32_t frameBufferStatus_;
    uint32_t blendMode_;
};

} // namespace retrops2

#endif // RETROPS2_CORE_GS_GS_H
