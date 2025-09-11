#pragma once
#define NOMINMAX
#include <memory>
#include <SpriteBatch.h>
#include <SpriteFont.h>
#include <CommonStates.h>
#include <GamePad.h>
#include <Audio.h>
#include <wrl/client.h>
#include <SimpleMath.h>
#include <map>

namespace Engine {

using Microsoft::WRL::ComPtr;

struct InputState {
    bool connected = false;
    DirectX::SimpleMath::Vector2 leftStick = {};
    bool aHeld = false;
    bool viewPressed = false;
};

class InputSystem {
public:
    InputSystem() : m_pad(std::make_unique<DirectX::GamePad>()) {}
    void Resume() { m_pad->Resume(); m_buttons.Reset(); }
    void Suspend() { m_pad->Suspend(); }
    void Update(InputState& out, float deadzone = 0.01f) {
        auto s = m_pad->GetState(0, DirectX::GamePad::DEAD_ZONE_INDEPENDENT_AXES);
        m_buttons.Update(s);
        out.connected   = s.IsConnected();
        out.viewPressed = s.IsViewPressed();
        out.aHeld       = s.IsAPressed();

        DirectX::SimpleMath::Vector2 ls(s.thumbSticks.leftX, -s.thumbSticks.leftY);
        if (ls.LengthSquared() < deadzone*deadzone) ls = {};
        out.leftStick = ls;

        // caller decides what vibration should be this frame; we just apply last requested
        m_pad->SetVibration(0, m_vibLeft, m_vibRight);
        // reset request so caller explicitly sets it each frame
        m_vibLeft = m_vibRight = 0.f;
    }
    void SetVibration(float left, float right) { m_vibLeft = left; m_vibRight = right; }
    void ResetButtons() { m_buttons.Reset(); }

private:
    std::unique_ptr<DirectX::GamePad> m_pad;
    DirectX::GamePad::ButtonStateTracker m_buttons;
    float m_vibLeft = 0.f, m_vibRight = 0.f;
};

class AudioSystem {
public:
    void Initialize() {
        using namespace DirectX;
        AUDIO_ENGINE_FLAGS flags = AudioEngine_Default;
    #ifdef _DEBUG
        flags |= AudioEngine_Debug;
    #endif
        m_engine = std::make_unique<AudioEngine>(flags);
    }
    void Update() {
        if (!m_engine) return;
        if (!m_engine->IsCriticalError() && m_engine->Update()) {
            // device changed; schedule retry
            m_retry = true; m_retryTimer = 1.f;
        }
        if (m_retry) {
            m_retryTimer -= m_dt;
            if (m_retryTimer <= 0.f) {
                m_retry = false;
                if (m_engine->Reset()) {
                    // restart loops if you have any
                    if (m_loop) m_loop->Play(true);
                }
            }
        }
    }
    void TickDt(float dt) { m_dt = dt; }
    void Suspend() { if (m_engine) m_engine->Suspend(); }
    void Resume()  { if (m_engine) m_engine->Resume(); }
    DirectX::AudioEngine* Engine() const { return m_engine.get(); }

    void LoadBasic(const wchar_t* waveBank, const wchar_t* music) {
        using namespace DirectX;
        m_waveBank = std::make_unique<WaveBank>(m_engine.get(), waveBank);
        m_music = std::make_unique<SoundEffect>(m_engine.get(), music);
        m_loop = m_music->CreateInstance();
        m_loop->Play(true);
    }
    void PlaySfxFromBank(int index) {
        if (m_waveBank) m_waveBank->Play(index);
    }

private:
    std::unique_ptr<DirectX::AudioEngine> m_engine;
    std::unique_ptr<DirectX::WaveBank> m_waveBank;
    std::unique_ptr<DirectX::SoundEffect> m_music;
    std::unique_ptr<DirectX::SoundEffectInstance> m_loop;
    bool  m_retry = false; float m_retryTimer = 0.f; float m_dt = 0.f;
};

class Assets {
public:
    void Init(ID3D11Device* device, ID3D11DeviceContext* context) {
        m_device = device; m_context = context;
        m_states = std::make_unique<DirectX::CommonStates>(device);
    }
    DirectX::CommonStates* States() const { return m_states.get(); }

    // raw SRV getters you can fill via your existing loaders
    void SetTexture(const wchar_t* name, ComPtr<ID3D11ShaderResourceView> srv) { m_tex[name] = srv; }
    ID3D11ShaderResourceView* GetTexture(const wchar_t* name) const {
        auto it = m_tex.find(name); return (it==m_tex.end()) ? nullptr : it->second.Get();
    }
    void SetFont(const wchar_t* name, std::unique_ptr<DirectX::SpriteFont>&& f) { m_fonts[name] = std::move(f); }
    DirectX::SpriteFont* GetFont(const wchar_t* name) const {
        auto it = m_fonts.find(name); return (it==m_fonts.end()) ? nullptr : it->second.get();
    }

private:
    ID3D11Device* m_device = nullptr;
    ID3D11DeviceContext* m_context = nullptr;
    std::unique_ptr<DirectX::CommonStates> m_states;
    std::map<std::wstring, ComPtr<ID3D11ShaderResourceView>> m_tex;
    std::map<std::wstring, std::unique_ptr<DirectX::SpriteFont>> m_fonts;
};

class Render2D {
public:
    void Init(ID3D11DeviceContext* ctx, DirectX::CommonStates* states) {
        m_context = ctx;
        m_world = std::make_unique<DirectX::SpriteBatch>(ctx);
        m_ui    = std::make_unique<DirectX::SpriteBatch>(ctx);
        m_states = states;
    }
    void SetViewport(const D3D11_VIEWPORT& vp) { m_viewport = vp; }
    void SetRotation(DXGI_MODE_ROTATION rot) { m_rotation = rot; }

    void BeginWorld(DirectX::FXMMATRIX view = DirectX::XMMatrixIdentity()) {
        m_world->SetRotation(m_rotation);
        m_world->SetViewport(m_viewport);
        m_world->Begin(DirectX::SpriteSortMode_Deferred, nullptr, nullptr, nullptr, nullptr, nullptr, view);
    }
    void EndWorld() { m_world->End(); }

    void BeginUI() {
        m_ui->SetRotation(m_rotation);
        m_ui->SetViewport(m_viewport);
        m_ui->Begin(DirectX::SpriteSortMode_Deferred, nullptr, m_states? m_states->PointClamp():nullptr);
    }
    void EndUI() { m_ui->End(); }

    DirectX::SpriteBatch* World() { return m_world.get(); }
    DirectX::SpriteBatch* UI()    { return m_ui.get(); }

private:
    ID3D11DeviceContext* m_context = nullptr;
    DXGI_MODE_ROTATION m_rotation = DXGI_MODE_ROTATION_IDENTITY;
    D3D11_VIEWPORT m_viewport{};
    DirectX::CommonStates* m_states = nullptr;
    std::unique_ptr<DirectX::SpriteBatch> m_world, m_ui;
};

} // namespace Engine