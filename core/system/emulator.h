#ifndef RETROPS2_SYSTEM_EMULATOR_H
#define RETROPS2_SYSTEM_EMULATOR_H

#include <string>
#include <cstdint>

namespace retrops2::system {

enum class EmulatorState {
    Uninitialized,
    Ready,
    BiosLoaded,
    GameLoaded,
    Running,
    Paused,
    Error
};

struct EmulatorStatus {
    EmulatorState state = EmulatorState::Uninitialized;
    std::string lastError;
    std::string biosPath;
    std::string gamePath;
    float fps = 0.0f;
    float speedPercent = 0.0f;
};

// Central emulator facade. This owns subsystem lifecycle.
// IMPORTANT: This is an early skeleton. It does not execute PS2 code yet.
class Emulator {
public:
    Emulator();
    ~Emulator();

    bool init();
    void shutdown();

    bool loadBios(const std::string& path);
    bool loadGame(const std::string& isoPath);

    bool start();   // returns false until core execution is implemented
    void pause();
    void resume();
    void reset();
    void stop();

    EmulatorStatus status() const;

private:
    EmulatorStatus status_;
};

} // namespace retrops2::system

#endif