// Modular interfaces for a future AI Presentation Assistant (disabled by default, explicit consent required).
// Guarantees zero background capture, zero silent screenshots, and independent disablement from core teleprompter.
#pragma once
#include <windows.h>
#include <cstdint>
#include <string>
#include <vector>

namespace assistant {

enum class ModelBackend {
    Disabled = 0,
    LocalOnDevice = 1,
    CloudExplicitConsent = 2
};

struct CaptureConsent {
    bool enabled = false;                   // Master AI module toggle (OFF by default)
    bool userSelectedWindowOnly = true;     // Never capture full screen or arbitrary windows silently
    HWND consentedTargetHwnd = nullptr;     // Explicit HWND chosen by the presenter
    bool allowMicrophone = false;           // Explicit mic consent separate from teleprompter meter
    bool allowCloudNetwork = false;         // Strictly OFF unless user explicitly opts into cloud inference
    bool retainContextInMemoryOnly = true;  // Zero disk persistence of captured frames or transcripts
};

struct ModelConfig {
    ModelBackend backend = ModelBackend::Disabled;
    std::wstring modelId;                   // e.g. local model path or user-configured endpoint ID
    uint32_t maxContextTokens = 2048;
    uint32_t captureIntervalMs = 0;         // 0 = on-demand / slide-change only (no polling screenshots)
};

struct SlideContext {
    int slideIndex = 0;
    std::wstring slideTitle;
    std::wstring speakerNotes;
    std::wstring ocrText;
    std::wstring recentUtterance;
};

struct AssistantResponse {
    bool ok = false;
    std::wstring answerText;
    std::string errorCode;
};

class IAssistantCapture {
public:
    virtual ~IAssistantCapture() = default;
    virtual bool canCaptureTarget(HWND target, const CaptureConsent& consent) const = 0;
    virtual bool captureFrameRgba(HWND target, const CaptureConsent& consent, std::vector<uint8_t>& outPixels, uint32_t& outW, uint32_t& outH) = 0;
};

class IOcrProvider {
public:
    virtual ~IOcrProvider() = default;
    virtual bool extractText(const uint8_t* rgba, uint32_t width, uint32_t height, std::wstring& outText) = 0;
};

class IContextManager {
public:
    virtual ~IContextManager() = default;
    virtual void onSlideChanged(int slideIndex, const std::wstring& title, const std::wstring& speakerNotes) = 0;
    virtual void onTranscriptSegment(const std::wstring& text) = 0;
    virtual SlideContext snapshot() const = 0;
    virtual void clear() = 0;
};

class IAssistantProvider {
public:
    virtual ~IAssistantProvider() = default;
    virtual AssistantResponse query(const SlideContext& ctx, const std::wstring& prompt, const ModelConfig& cfg) = 0;
};

// Safe default controller: enforces explicit consent and isolates core teleprompter from AI faults.
struct AssistantModule {
    CaptureConsent consent{};
    ModelConfig config{};

    bool isActive() const {
        return consent.enabled && config.backend != ModelBackend::Disabled;
    }

    bool canUseCloud() const {
        return isActive() && config.backend == ModelBackend::CloudExplicitConsent && consent.allowCloudNetwork;
    }

    bool canCapture(HWND target) const {
        if (!isActive() || !target || !IsWindow(target)) return false;
        if (consent.userSelectedWindowOnly && target != consent.consentedTargetHwnd) return false;
        return true;
    }
};

} // namespace assistant
