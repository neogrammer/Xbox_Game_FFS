//
// Game.h
//

#pragma once

#include "DeviceResources.h"
#include "StepTimer.h"
#include "AnimatedTexture.h"
#include "ScrollingBackground.h"

#include <memory>


// A basic game implementation that creates a D3D11 device and
// provides a game loop.
class Game final : public DX::IDeviceNotify
{
public:

    Game() noexcept(false);
    ~Game() = default;

    Game(Game&&) = default;
    Game& operator= (Game&&) = default;

    Game(Game const&) = delete;
    Game& operator= (Game const&) = delete;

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
    void NewAudioDevice();

    // Properties
    void GetDefaultSize( int& width, int& height ) const noexcept;

private:

    void Update(DX::StepTimer const& timer);
    void Render();

    void Clear();

    void CreateDeviceDependentResources();
    void CreateWindowSizeDependentResources();

    // Device resources.
    std::unique_ptr<DX::DeviceResources>    m_deviceResources;

    // Rendering loop timer.
    DX::StepTimer                           m_timer;
    
    // directxtk stuff
    std::unique_ptr<DirectX::GraphicsMemory> m_graphicsMemory;
    std::unique_ptr<DirectX::GamePad> m_gamePad;
    DirectX::GamePad::ButtonStateTracker m_buttons;

    struct Player {
        DirectX::SimpleMath::Vector2 pos{ 100,100 };
        float speed = 250.f; // px/sec
    };
    Player m_player;
    RECT m_worldRect{};

    // 2D Sprite Image
    // texture
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_texture;
    // properties
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatch;  // encapsulates all the vertex buffer and all that dx jank
    DirectX::SimpleMath::Vector2 m_screenPos;
    DirectX::SimpleMath::Vector2 m_origin;

    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatchShip;
    std::unique_ptr<AnimatedTexture> m_ship;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_textureShip;
    DirectX::SimpleMath::Vector2 m_shipPos;

    // for tiling a sprite
//    RECT m_tileRect;

    // for strecthing a sprite
   // RECT m_stretchRect;



    // background image stuff
    RECT m_fullscreenRect;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_background;

    // scrolling background
    std::unique_ptr<ScrollingBackground> m_stars;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> m_backgroundTex;

    // Blend state stuff
    std::unique_ptr<DirectX::CommonStates> m_states;

    std::unique_ptr<DirectX::SpriteFont> m_font;


    // text stuff
    DirectX::SimpleMath::Vector2 m_fontPos;
    std::unique_ptr<DirectX::SpriteBatch> m_spriteBatchFont;


    // Sound stuff
    std::unique_ptr<DirectX::AudioEngine>                                   m_audEngine;
    std::unique_ptr<DirectX::WaveBank>                                      m_waveBank;
    std::unique_ptr<DirectX::SoundEffect>                                   m_soundEffect;
    std::unique_ptr<DirectX::SoundEffectInstance>                           m_effect1;
    std::unique_ptr<DirectX::SoundEffectInstance>                           m_effect2;


    uint32_t                                                                m_audioEvent;
    float                                                                   m_audioTimerAcc;
    bool                                                                    m_retryDefault;


};
