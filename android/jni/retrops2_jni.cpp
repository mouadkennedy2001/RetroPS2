#include <jni.h>
#include <string>
#include <vector>
#include <fstream>
#include <cstdint>
#include <cstring>
#include <sstream>
#include <android/log.h>

#define LOG_TAG "RetroPS2-JNI"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

static std::string g_activeRenderer = "none";
static bool g_running = false;
static std::string g_loadedIso;
static std::string g_lastError;

static jclass findClass(JNIEnv* env, const char* name) {
    jclass local = env->FindClass(name);
    if (!local) return nullptr;
    return (jclass)env->NewGlobalRef(local);
}

extern "C" {

JNIEXPORT jboolean JNICALL
Java_com_retrops2_NativeBridge_nativeInit(JNIEnv*, jobject) {
    LOGI("nativeInit called");
    g_running = false;
    g_lastError.clear();
    // Core subsystems are stubs at this stage; initialization is real but minimal.
    return JNI_TRUE;
}

JNIEXPORT void JNICALL
Java_com_retrops2_NativeBridge_nativeShutdown(JNIEnv*, jobject) {
    LOGI("nativeShutdown called");
    g_running = false;
    g_loadedIso.clear();
}

JNIEXPORT jstring JNICALL
Java_com_retrops2_NativeBridge_nativeGetVersion(JNIEnv* env, jobject) {
    return env->NewStringUTF("0.1.0-alpha (core stubs)");
}

static std::string detectRegionFromBuffer(const uint8_t* buf, size_t len) {
    // Heuristic: look for ASCII markers in the BIOS header area.
    std::string s(reinterpret_cast<const char*>(buf), len);
    // Normalize to lowercase for search
    std::string lower = s;
    for (auto& c : lower) if (c >= 'A' && c <= 'Z') c = c - 'A' + 'a';
    if (lower.find("europe") != std::string::npos) return "Europe";
    if (lower.find("america") != std::string::npos || lower.find("usa") != std::string::npos) return "USA";
    if (lower.find("japan") != std::string::npos) return "Japan";
    return "Unknown";
}

static std::string detectVersionFromBuffer(const uint8_t* buf, size_t len) {
    // Look for common version-like patterns e.g. "ver 01.00"
    std::string s(reinterpret_cast<const char*>(buf), len);
    for (size_t i = 0; i + 8 < s.size(); ++i) {
        if ((s[i] == 'v' || s[i] == 'V') && s[i+1] == 'e' && s[i+2] == 'r') {
            // extract a small window
            size_t end = std::min(s.size(), i + 24);
            std::string v = s.substr(i, end - i);
            // trim non-printable
            std::string out;
            for (char c : v) {
                if (c >= 32 && c < 127) out.push_back(c);
                else break;
            }
            if (!out.empty()) return out;
        }
    }
    return "Unknown";
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeValidateBios(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);

    bool valid = false;
    std::string region = "Unknown";
    std::string version = "Unknown";
    std::string error;

    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) {
        error = "Cannot open file";
    } else {
        std::streamsize size = f.tellg();
        f.seekg(0, std::ios::beg);
        const std::streamsize k512 = 512 * 1024;
        const std::streamsize k1m = 1024 * 1024;
        const std::streamsize k2m = 2 * 1024 * 1024;
        const std::streamsize k4m = 4 * 1024 * 1024;
        bool sizeOk = (size == k512 || size == k1m || size == k2m || size == k4m);
        if (!sizeOk) {
            error = "Invalid BIOS size. Expected 512KB, 1MB, 2MB, or 4MB.";
        } else {
            // Read header for heuristics
            std::vector<uint8_t> buf((size_t)std::min<std::streamsize>(size, 256 * 1024));
            if (f.read(reinterpret_cast<char*>(buf.data()), buf.size())) {
                region = detectRegionFromBuffer(buf.data(), buf.size());
                version = detectVersionFromBuffer(buf.data(), buf.size());
                // Basic sanity: check for non-zero data
                bool allZero = true;
                for (size_t i = 0; i < buf.size(); i += 16) { if (buf[i] != 0) { allZero = false; break; } }
                if (allZero) {
                    error = "File appears empty/zeroed.";
                } else {
                    valid = true; // size + non-zero passes basic validation
                }
            } else {
                error = "Failed to read BIOS file.";
            }
        }
    }

    jclass cls = env->FindClass("com/retrops2/BiosValidationResult");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(ZLjava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
    jstring jRegion = env->NewStringUTF(region.c_str());
    jstring jVersion = env->NewStringUTF(version.c_str());
    jstring jError = env->NewStringUTF(error.c_str());
    return env->NewObject(cls, ctor, valid ? JNI_TRUE : JNI_FALSE, jRegion, jVersion, jError);
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeGetBiosInfo(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);

    std::string filename = path.substr(path.find_last_of("/\\") + 1);
    std::string region = "Unknown";
    std::string version = "Unknown";
    long size = 0;
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (f) {
        size = (long)f.tellg();
        f.seekg(0);
        std::vector<uint8_t> buf((size_t)std::min<long>(size, 256 * 1024));
        if (f.read(reinterpret_cast<char*>(buf.data()), buf.size())) {
            region = detectRegionFromBuffer(buf.data(), buf.size());
            version = detectVersionFromBuffer(buf.data(), buf.size());
        }
    }
    jclass cls = env->FindClass("com/retrops2/BiosInfo");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;J)V");
    return env->NewObject(cls, ctor,
        env->NewStringUTF(filename.c_str()),
        env->NewStringUTF(region.c_str()),
        env->NewStringUTF(version.c_str()),
        (jlong)size);
}

struct IsoParseResult { std::string title; std::string serial; std::string region; long size; };

static std::string regionFromSerial(const std::string& serial) {
    if (serial.rfind("SCUS",0)==0 || serial.rfind("SLUS",0)==0) return "USA";
    if (serial.rfind("SCES",0)==0 || serial.rfind("SLES",0)==0) return "Europe";
    if (serial.rfind("SCPS",0)==0 || serial.rfind("SLPS",0)==0 || serial.rfind("SCPM",0)==0) return "Japan";
    return "Unknown";
}

static IsoParseResult parseIsoBasic(const std::string& path) {
    IsoParseResult r{"", "Unknown", "Unknown", 0};
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f) return r;
    r.size = (long)f.tellg();
    f.seekg(0);
    // Read first 2MB to find SYSTEM.CNF reference / serial pattern
    size_t toRead = (size_t)std::min<long>(r.size, 2 * 1024 * 1024);
    std::vector<char> buf(toRead);
    if (!f.read(buf.data(), buf.size())) return r;
    std::string s(buf.data(), buf.size());
    // Find serial like SLUS_203.12
    for (size_t i = 0; i + 11 <= s.size(); ++i) {
        if (std::isupper((unsigned char)s[i]) && std::isupper((unsigned char)s[i+1]) &&
            std::isupper((unsigned char)s[i+2]) && std::isupper((unsigned char)s[i+3]) &&
            s[i+4] == '_' && std::isdigit((unsigned char)s[i+5]) && std::isdigit((unsigned char)s[i+6]) &&
            std::isdigit((unsigned char)s[i+7]) && s[i+8] == '.' &&
            std::isdigit((unsigned char)s[i+9]) && std::isdigit((unsigned char)s[i+10])) {
            r.serial = s.substr(i, 11);
            r.region = regionFromSerial(r.serial);
            break;
        }
    }
    // Title fallback: filename
    auto slash = path.find_last_of("/\\");
    r.title = (slash == std::string::npos) ? path : path.substr(slash + 1);
    // strip extension
    auto dot = r.title.rfind('.');
    if (dot != std::string::npos) r.title = r.title.substr(0, dot);
    return r;
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeLoadIso(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);

    // Real check: file must exist and be readable
    std::ifstream f(path, std::ios::binary);
    if (!f) {
        jclass cls = env->FindClass("com/retrops2/LoadResult");
        jmethodID ctor = env->GetMethodID(cls, "<init>", "(ZLjava/lang/String;)V");
        return env->NewObject(cls, ctor, JNI_FALSE, env->NewStringUTF("Cannot open ISO file."));
    }
    f.close();

    // Parse ISO header (basic) - real work
    IsoParseResult info = parseIsoBasic(path);
    g_loadedIso = path;

    // Core emulation is NOT implemented yet. Be honest.
    // We report failure to boot because EE/GS/SPU2 etc. are stubs.
    g_lastError = "ISO parsed (serial=" + info.serial + ", region=" + info.region +
                  "). Emulation core is not implemented yet (EE/IOP/GS/SPU2 are stubs). "
                  "Cannot boot game.";
    LOGI("LoadIso: %s -> %s", path.c_str(), g_lastError.c_str());

    jclass cls = env->FindClass("com/retrops2/LoadResult");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(ZLjava/lang/String;)V");
    return env->NewObject(cls, ctor, JNI_FALSE, env->NewStringUTF(g_lastError.c_str()));
}

JNIEXPORT jobject JNICALL
Java_com_retrops2_NativeBridge_nativeGetIsoInfo(JNIEnv* env, jobject, jstring pathJ) {
    const char* pathC = env->GetStringUTFChars(pathJ, nullptr);
    std::string path(pathC);
    env->ReleaseStringUTFChars(pathJ, pathC);
    IsoParseResult info = parseIsoBasic(path);
    jclass cls = env->FindClass("com/retrops2/IsoInfo");
    jmethodID ctor = env->GetMethodID(cls, "<init>", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;J)V");
    return env->NewObject(cls, ctor,
        env->NewStringUTF(info.title.c_str()),
        env->NewStringUTF(info.serial.c_str()),
        env->NewStringUTF(info.region.c_str()),
        (jlong)info.size);
}

JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeStart(JNIEnv*, jobject) {
    // Cannot start: core not implemented
    g_lastError = "Cannot start: emulation core not implemented.";
    return JNI_FALSE;
}
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativePause(JNIEnv*, jobject) { g_running = false; }
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeResume(JNIEnv*, jobject) { /* no-op until core exists */ }
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeReset(JNIEnv*, jobject) { g_running = false; }
JNIEXPORT void JNICALL Java_com_retrops2_NativeBridge_nativeStop(JNIEnv*, jobject) { g_running = false; g_loadedIso.clear(); }
JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeIsRunning(JNIEnv*, jobject) { return g_running ? JNI_TRUE : JNI_FALSE; }

JNIEXPORT jfloat JNICALL Java_com_retrops2_NativeBridge_nativeGetFps(JNIEnv*, jobject) { return 0.0f; }
JNIEXPORT jfloat JNICALL Java_com_retrops2_NativeBridge_nativeGetSpeedPercent(JNIEnv*, jobject) { return 0.0f; }
JNIEXPORT jfloat JNICALL Java_com_retrops2_NativeBridge_nativeGetFrameTimeMs(JNIEnv*, jobject) { return 0.0f; }
JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetActiveRenderer(JNIEnv* env, jobject) {
    return env->NewStringUTF(g_activeRenderer.c_str());
}

JNIEXPORT jboolean JNICALL Java_com_retrops2_NativeBridge_nativeSetRenderer(JNIEnv*, jobject, jint renderer) {
    // Record selection; actual renderer init will be wired when backends exist.
    switch (renderer) {
        case 0: g_activeRenderer = "auto (no backend initialized)"; break;
        case 1: g_activeRenderer = "software (stub)"; break;
        case 2: g_activeRenderer = "opengles2 (stub)"; break;
        case 3: g_activeRenderer = "opengles3 (stub)"; break;
        default: return JNI_FALSE;
    }
    return JNI_TRUE;
}

JNIEXPORT jstring JNICALL Java_com_retrops2_NativeBridge_nativeGetRendererCapabilities(JNIEnv* env, jobject) {
    // Honest static report; runtime GL probing will be added with renderer backend.
    return env->NewStringUTF(
        "Build target: Android ARMv7/ARM64. "
        "Software renderer: stub. "
        "GLES2: stub (not initialized). "
        "GLES3: stub (not initialized). "
        "Vulkan: not used. "
        "Runtime capability probing: not yet implemented.");
}

} // extern "C"