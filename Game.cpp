#include "pch.h"
#include "Game.h"

using namespace DirectX;
using namespace DirectX::SimpleMath;
using Microsoft::WRL::ComPtr;

extern void ExitGame() noexcept;

Game::Game() noexcept(false)
{
    m_deviceResources = std::make_unique<DX::DeviceResources>();
    m_deviceResources->RegisterDeviceNotify(this);
}

void Game::Initialize(IUnknown* window, int width, int height, DXGI_MODE_ROTATION rotation)
{
    m_deviceResources->SetWindow(window, width, height, rotation);

    m_deviceResources->CreateDeviceResources();
    CreateDeviceDependentResources();

    // --- Create systems ONCE here ---
    m_input = std::make_unique<Engine::InputSystem>();
    m_audio = std::make_unique<Engine::AudioSystem>();
    m_renderer = std::make_unique<Engine::Render2D>();
    m_assets = std::make_unique<Engine::Assets>();

    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

 
    m_deviceResources->CreateWindowSizeDependentResources();
    CreateWindowSizeDependentResources();

    // Fixed 60 FPS
    m_timer.SetFixedTimeStep(true);
    m_timer.SetTargetElapsedSeconds(1.0 / 60.0);

    // Audio
    m_audio->Initialize();
    m_audio->LoadBasic(L"Assets\\adpcmdroid.xwb", L"Assets\\MusicMono_adpcm.wav");
    m_audioTimerAcc = 4.f;

    // Renderer + asset registry
    m_assets->Init(device, context);
    m_renderer->Init(context, m_assets->States());

    // Viewport/rotation handed off in CreateWindowSizeDependentResources()
}

#pragma region Frame Update
void Game::Tick()
{
    m_timer.Tick([&]()
        {
            Update(m_timer);
        });

    Render();
}

void Game::Update(DX::StepTimer const& timer)
{
    float dt = float(timer.GetElapsedSeconds());
    if (dt < 0.f) dt = 0.f;
    m_audio->TickDt(dt);

    // --- Input ---
    Engine::InputState in{};
    m_input->Update(in);

    if (in.connected)
    {
        if (in.viewPressed) { ExitGame(); return; }

        // movement
        m_player.pos += in.leftStick * m_player.speed * dt;

        // clamp to screen (assuming ~64x64 sprite, top-left origin)
        Vector2 tl{ 0.f, 0.f };
        Vector2 br{ float(m_worldRect.right - 64.f), float(m_worldRect.bottom - 64.f) };
        m_player.pos.Clamp(tl, br);

        // rumble while A is held
        if (in.aHeld) m_input->SetVibration(0.5f, 0.5f);
    }

    // --- World updates ---
    //m_stars->Update(dt * 500.f);
    m_layeredBG->Update(dt * -300.f); // 500.f is map speed.. each layer knows how much to throttle

    m_ship->Update(dt);

    // --- Audio maintenance/demo ---
    m_audioTimerAcc -= dt;
    if (m_audioTimerAcc < 0.f) {
        m_audioTimerAcc = 4.f;
        m_audio->PlaySfxFromBank((m_audioEvent++) % 11);
    }
    m_audio->Update();
}
#pragma endregion

#pragma region Frame Render
void Game::Render()
{
    if (m_timer.GetFrameCount() == 0)
        return;

    Clear();

    // World layer (identity view for now; camera comes later)
    m_renderer->BeginWorld();

    // Scrolling background
   // m_stars->Draw(m_renderer->World());
    m_layeredBG->Draw(m_renderer->World());


    // Static sprite demo
    m_renderer->World()->Draw(m_catTex.Get(), m_screenPos, nullptr, Colors::White, 0.f, m_origin);

    // Animated sprite at player position
    m_ship->Draw(m_renderer->World(), m_player.pos);

    m_renderer->EndWorld();

    // UI layer
    m_renderer->BeginUI();
    const wchar_t* output = L"Hello World";
    Vector2 origin = m_font->MeasureString(output) / 2.f;
    m_font->DrawString(m_renderer->UI(), output, m_fontPos, Colors::White, 0.f, origin);
    m_renderer->EndUI();

    m_deviceResources->Present();
    m_graphicsMemory->Commit();
}

void Game::Clear()
{
    auto context = m_deviceResources->GetD3DDeviceContext();
    auto renderTarget = m_deviceResources->GetRenderTargetView();
    auto depthStencil = m_deviceResources->GetDepthStencilView();

    context->ClearRenderTargetView(renderTarget, Colors::CornflowerBlue);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);

    const auto viewport = m_deviceResources->GetScreenViewport();
    context->RSSetViewports(1, &viewport);
}
#pragma endregion

#pragma region Message Handlers
void Game::OnActivated() { if (m_input) m_input->Resume(); }
void Game::OnDeactivated() { if (m_input) m_input->Suspend(); }

void Game::OnSuspending()
{
    if (m_audio) m_audio->Suspend();

    auto context = m_deviceResources->GetD3DDeviceContext();
    context->ClearState();

    m_deviceResources->Trim();
}

void Game::OnResuming()
{
    m_timer.ResetElapsedTime();
    if (m_audio) m_audio->Resume();
    if (m_input) m_input->Resume();
}

void Game::OnDisplayChange()
{
    m_deviceResources->UpdateColorSpace();
}

void Game::OnWindowSizeChanged(int width, int height, DXGI_MODE_ROTATION rotation)
{
    if (!m_deviceResources->WindowSizeChanged(width, height, rotation))
        return;

    CreateWindowSizeDependentResources();
}

void Game::ValidateDevice()
{
    m_deviceResources->ValidateDevice();
}

void Game::NewAudioDevice()
{
    // no-op: AudioSystem handles reset internally
}

void Game::GetDefaultSize(int& width, int& height) const noexcept
{
    width = 1600;
    height = 900;
}
#pragma endregion

#pragma region Direct3D Resources
void Game::CreateDeviceDependentResources()
{
    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();
    context;
    m_graphicsMemory = std::make_unique<GraphicsMemory>(device);

    // --- Load textures ---
    Microsoft::WRL::ComPtr<ID3D11Resource> res;


    m_bgTextures.clear();
    m_bgTextures.reserve(5);


    m_bgTextures.emplace_back(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>());
    m_bgTextures.emplace_back(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>());
    m_bgTextures.emplace_back(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>());
    m_bgTextures.emplace_back(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>());
    m_bgTextures.emplace_back(Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>());


    // Cat (premultiplied alpha recommended)
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\cat.dds",
            res.GetAddressOf(),
            m_catTex.ReleaseAndGetAddressOf())
    );

    // Starfield background
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\starfield.dds",
            nullptr,
            m_backgroundTex.ReleaseAndGetAddressOf())
    );

    // Animated strip (width = frames * frameWidth)
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\shipanimated.dds",
            nullptr,
            m_textureShip.ReleaseAndGetAddressOf())
    );


    // baackground layer 1
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\bgLayer1_2.dds",
            nullptr,
            m_bgTextures[0].ReleaseAndGetAddressOf())
    );

    //  baackground layer 2
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\bgLayer2_2.dds",
            nullptr,
            m_bgTextures[1].ReleaseAndGetAddressOf())
    );

    //  baackground layer 3
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\bgLayer3_2.dds",
            nullptr,
            m_bgTextures[2].ReleaseAndGetAddressOf())
    );

    //  baackground layer 4
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\bgLayer4_2.dds",
            nullptr,
            m_bgTextures[3].ReleaseAndGetAddressOf())
    );

    // baackground layer 5
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\bgLayer5_2.dds",
            nullptr,
            m_bgTextures[4].ReleaseAndGetAddressOf())
    );

    // player sheet
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\WarriorBig3_229x132_2.dds",
            nullptr,
            m_playerTex.ReleaseAndGetAddressOf())
    );

    //  baackground layer 4
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\goblinAtlas300x300.dds",
            nullptr,
            m_enemyTex.ReleaseAndGetAddressOf())
    );

    // baackground layer 5
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\logoImg.dds",
            nullptr,
            m_logoTex.ReleaseAndGetAddressOf())
    );

    // player sheet
    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"Assets\\titleBG.dds",
            nullptr,
            m_titleTex.ReleaseAndGetAddressOf())
    );


    // Background scroller
    m_stars = std::make_unique<ScrollingBackground>();

    std::vector<int> movings{};
    movings.resize(5, 1);
    
    std::vector<float> modifiers{};
    modifiers.resize(5);
    modifiers[0] = 0.2f;
    modifiers[1] = 0.35f;
    modifiers[2] = 0.7f;
    modifiers[3] = 1.f;
    modifiers[4] = 1.1f;

    m_stars->Load(m_backgroundTex.Get());


    m_layeredBG = std::make_unique<LayeredScrollingBG>();
    m_layeredBG->Load(m_bgTextures, modifiers, movings);


    // Animated sprite
    m_ship = std::make_unique<AnimatedTexture>();
    m_ship->Load(m_textureShip.Get(), 4, 20); // frames, fps

    // Font (DDS/png doesn’t matter here)
    m_font = std::make_unique<SpriteFont>(device, L"Assets\\myfile.spritefont");
}

void Game::CreateWindowSizeDependentResources()
{


    auto size = m_deviceResources->GetOutputSize();
    m_worldRect = size;
    m_fullscreenRect = size;

    // Renderer needs viewport + rotation
    auto vp = m_deviceResources->GetScreenViewport();
    if (m_renderer)
    {
        m_renderer->SetViewport(vp);
        m_renderer->SetRotation(m_deviceResources->GetRotation());
    }

    // Resize background and UI anchors
    if (m_stars) m_stars->SetWindow(size.right, size.bottom);
    // Resize background and UI anchors
    

    if (m_layeredBG) m_layeredBG->SetWindow(size.right, size.bottom);

    // UI text center
    m_fontPos = { float(size.right) / 2.f, float(size.bottom) / 2.f };

    // demo sprite origin stays top-left for now
    m_origin = { 0.f, 0.f };
}

void Game::OnDeviceLost()
{
    // GPU resources
    m_catTex.Reset();
    m_backgroundTex.Reset();
    for (auto& t : m_bgTextures)
    {
       t.Reset();
    }


    m_textureShip.Reset();
    m_titleTex.Reset();
    m_logoTex.Reset();
    m_playerTex.Reset();
    m_enemyTex.Reset();
    m_ship.reset();
    m_stars.reset();
    m_layeredBG.reset();

    m_font.reset();

    m_graphicsMemory.reset();

    // Recreate SpriteBatch containers with device context later
    m_renderer.reset();
    m_assets.reset();
}

void Game::OnDeviceRestored()
{
    // Recreate renderer/asset seams then reload resources
    if (!m_assets)   m_assets = std::make_unique<Engine::Assets>();
    if (!m_renderer) m_renderer = std::make_unique<Engine::Render2D>();

    auto device = m_deviceResources->GetD3DDevice();
    auto context = m_deviceResources->GetD3DDeviceContext();

    m_assets->Init(device, context);
    m_renderer->Init(context, m_assets->States());

    CreateDeviceDependentResources();
    CreateWindowSizeDependentResources();
}
#pragma endregion