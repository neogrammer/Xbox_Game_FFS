#pragma once

#include "DeviceResources.h"
#include "StepTimer.h"
#include "AnimatedTexture.h"
#include "LayeredScrollingBG.h"
#include "Systems.h"  // << your new systems header
#include <memory>
#include <exception>
#include <stdexcept>
#include <wrl/client.h>

class Game final : public DX::IDeviceNotify
{
public:
    Game() noexcept(false);
    ~Game() = default;

    Game(Game&&) = default;
    Game& operator=(Game&&) = default;

    Game(Game const&) = delete;
    Game& operator=(Game const&) = delete;

    // Initialization and management
    void Initialize(IUnknown* window, int width, int height, DXGI_MODE_ROTATION rotation);

    // Basic game loop
    void Tick();

    // IDeviceNotify
    void OnDeviceLost() override;
    void OnDeviceRestored() override;

    // Messages
    void OnActivated();
    void OnDeactivated();
    void OnSuspending();
    void OnResuming();
    void OnDisplayChange();
    void OnWindowSizeChanged(int width, int height, DXGI_MODE_ROTATION rotation);
    void ValidateDevice();
    void NewAudioDevice(); // no-op hook (kept for parity)

    // Properties
    void GetDefaultSize(int& width, int& height) const noexcept;

private:
    void Update(DX::StepTimer const& timer);
    void Render();
    void Clear();

    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();

    // Device + timing
    std::unique_ptr<DX::DeviceResources> m_deviceResources;
    DX::StepTimer                        m_timer;

    // Systems
    std::unique_ptr<Engine::Assets>       m_assets;
    std::unique_ptr<Engine::Render2D>     m_renderer;
    std::unique_ptr<Engine::InputSystem>  m_input;
    std::unique_ptr<Engine::AudioSystem>  m_audio;
    std::unique_ptr<DirectX::GraphicsMemory> m_graphicsMemory;

    // World/state basics
    RECT m_worldRect{};          // window size in pixels
    RECT m_fullscreenRect{};     // for fullscreen draws if needed
    DirectX::SimpleMath::Vector2 m_fontPos{};   // UI text center
    DirectX::SimpleMath::Vector2 m_origin{};    // sprite origin
    DirectX::SimpleMath::Vector2 m_screenPos{ 20.f, 20.f }; // demo sprite pos

    // Content
    // Textures / fonts
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_catTex;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_backgroundTex;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_titleTex;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_logoTex;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_playerTex;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_enemyTex;

    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_textureShip;
    std::unique_ptr<DirectX::SpriteFont>             m_font;



    // Helpers you already had
    std::unique_ptr<ScrollingBackground> m_stars;

    std::unique_ptr<LayeredScrollingBG> m_layeredBG;

    std::vector<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>> m_bgTextures{};



    std::unique_ptr<AnimatedTexture>     m_ship;

    // Simple player stub (we’ll expand later)
    struct Player { DirectX::SimpleMath::Vector2 pos{ 100,100 }; float speed = 250.f; } m_player;

    // Audio demo counters
    uint32_t m_audioEvent = 0;
    float    m_audioTimerAcc = 0.f;
};