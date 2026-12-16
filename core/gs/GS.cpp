#include "core/gs/GS.h"
#include <cstring>

namespace retrops2 {

GS::GS() : width_(640), height_(480), initialized_(false), frameBufferStatus_(0), blendMode_(0) {}

GS::~GS() {
    shutdown();
}

bool GS::initialize() {
    initialized_ = true;
    return true;
}

void GS::shutdown() {
    initialized_ = false;
}

void GS::clearFrameBuffer() {
    if (initialized_) {
        // Clear the frame buffer - pixel data will be handled later
    }
}

void GS::presentFrame() {
    if (initialized_) {
        // Swap buffers and present - hardware interface
    }
}

void GS::setTexture(uint32_t textureId) {
    if (initialized_) {
        // Load texture into GS - hardware register interface
        (void)textureId;
    }
}

void GS::setBlendMode(uint32_t mode) {
    if (initialized_) {
        blendMode_ = mode;
    }
}

uint32_t GS::getWidth() const {
    return width_;
}

uint32_t GS::getHeight() const {
    return height_;
}

uint32_t GS::getFrameStatus() const {
    return frameBufferStatus_;
}

void GS::reset() {
    initialized_ = false;
    width_ = 640;
    height_ = 480;
    frameBufferStatus_ = 0;
    blendMode_ = 0;
}

} // namespace retrops2