//
// Game.cpp
//

#include "pch.h"
#include "Game.h"


extern void ExitGame() noexcept;

using namespace DirectX;
using namespace DirectX::SimpleMath;

using Microsoft::WRL::ComPtr;
namespace
{
    const XMVECTORF32 ROOM_BOUNDS = { 8.f, 6.f, 12.f, 0.f };
    constexpr float ROTATION_GAIN = 0.7f;

    constexpr float c_defaultPhi = XM_2PI / 6.0f;
    constexpr float c_defaultRadius = 3.3f;
    constexpr float c_minRadius = 0.1f;
    constexpr float c_maxRadius = 5.f;
}

Game::Game() noexcept(false)
{
    m_deviceResources = std::make_unique<DX::DeviceResources>();
    // TODO: Provide parameters for swapchain format, depth/stencil format, and backbuffer count.
    //   Add DX::DeviceResources::c_AllowTearing to opt-in to variable rate displays.
    //   Add DX::DeviceResources::c_EnableHDR for HDR10 display.
    m_deviceResources->RegisterDeviceNotify(this);
}

// Initialize the Direct3D resources required to run.
void Game::Initialize(IUnknown* window, int width, int height, DXGI_MODE_ROTATION rotation)
{
    m_deviceResources->SetWindow(window, width, height, rotation);

    m_deviceResources->CreateDeviceResources();
    CreateDeviceDependentResources();

    m_deviceResources->CreateWindowSizeDependentResources();
    CreateWindowSizeDependentResources();

    // TODO: Change the timer settings if you want something other than the default variable timestep mode.
    // e.g. for 60 FPS fixed timestep update logic, call:
    
    m_timer.SetFixedTimeStep(true);
    m_timer.SetTargetElapsedSeconds(1.0 / 60);
    
    m_gamePad = std::make_unique<GamePad>();

    // Create DirectXTK for Audio objects
    AUDIO_ENGINE_FLAGS eflags = AudioEngine_Default;
#ifdef _DEBUG
    eflags |= AudioEngine_Debug;
#endif

    m_audEngine = std::make_unique<AudioEngine>(eflags);

    m_audioEvent = 0;
    m_audioTimerAcc = 10.f;
    m_retryDefault = false;

    m_waveBank = std::make_unique<WaveBank>(m_audEngine.get(), L"adpcmdroid.xwb");
    m_soundEffect = std::make_unique<SoundEffect>(m_audEngine.get(), L"MusicMono_adpcm.wav");
    m_effect1 = m_soundEffect->CreateInstance();
    m_effect2 = m_waveBank->CreateInstance(10);

    m_effect1->Play(true);
    m_effect2->Play();


}

#pragma region Frame Update
// Executes the basic game loop.
void Game::Tick()
{
    m_timer.Tick([&]()
    {
        Update(m_timer);
    });

    // Only update audio engine once per frame
    if (!m_audEngine->IsCriticalError() && m_audEngine->Update())
    {
        // Setup a retry in 1 second
        m_audioTimerAcc = 1.f;
        m_retryDefault = true;
    }

    Render();
}

// Updates the world.
void Game::Update(DX::StepTimer const& timer)
{
  

    float elapsedTime = float(timer.GetElapsedSeconds());
    
    elapsedTime;

    // setup gamepad for movement and aiming
    auto pad = m_gamePad->GetState(0);
    if (pad.IsConnected())
    {
        m_buttons.Update(pad);

        if (pad.IsViewPressed())
        {
            ExitGame();
        }

        // Orbit Camera
        if (pad.IsLeftStickPressed())
        {
        
        }
        else
        {
          
        }

        m_gamePad->SetVibration(0, pad.triggers.left, pad.triggers.right);


        // FPS Controls
       /* if (pad.IsLeftStickPressed())
        {
            m_yaw = m_pitch = 0.f;
        }
        else
        {
            m_yaw += -pad.thumbSticks.leftX * ROTATION_GAIN * elapsedTime;
            m_pitch += pad.thumbSticks.leftY * ROTATION_GAIN * elapsedTime;
        }

        {
            float left = (pad.IsAPressed()) ? 1.f : 0;
            float right = (pad.IsBPressed()) ? 1.f : 0;

            m_gamePad->SetVibration(0, pad.triggers.left / 4.f, pad.triggers.right / 4.f);
        }*/
    }
    else
    {
        m_buttons.Reset();
    }


    // Orbit Controls

    // Limit to avoid looking directly up or down
   

   


    // A Button Handler
    if (m_buttons.a == GamePad::ButtonStateTracker::PRESSED) // happens once if held down
    {
    
    }

    // FPS Controls
    //// NOW, limit pitch to straight up or straight down
    //constexpr float limit = XM_PIDIV2 - 0.01f;
    //m_pitch = std::max(-limit, m_pitch);
    //m_pitch = std::min(+limit, m_pitch);

    //// keep longitude in sane range by wrapping
    //if (m_yaw > XM_PI)
    //{
    //    m_yaw -= XM_2PI;
    //}
    //else if (m_yaw < -XM_PI)
    //{
    //    m_yaw += XM_2PI;
    //}

    //float y = sinf(m_pitch);
    //float r = cosf(m_pitch);
    //float z = r * cosf(m_yaw);
    //float x = r * sinf(m_yaw);

    //XMVECTOR lookAt = m_cameraPos + Vector3(x, y, z);

    //m_view = XMMatrixLookAtRH(m_cameraPos, lookAt, Vector3::Up);

  
    // scrolling bg update
    m_stars->Update(elapsedTime * 500);

    // ship animation update
    m_ship->Update(elapsedTime);

    m_audioTimerAcc -= (float)timer.GetElapsedSeconds();
    if (m_audioTimerAcc < 0)
    {
        if (m_retryDefault)
        {
            m_retryDefault = false;
            if (m_audEngine->Reset())
            {
                // Restart looping audio
                m_effect1->Play(true);
            }
        }
        else
        {
            m_audioTimerAcc = 4.f;

            m_waveBank->Play(m_audioEvent++);

            if (m_audioEvent >= 11)
                m_audioEvent = 0;
        }
    }


}
#pragma endregion

#pragma region Frame Render
// Draws the scene.
void Game::Render()
{
    // Don't try to render anything before the first Update.
    if (m_timer.GetFrameCount() == 0)
    {
        return;
    }

    Clear();

    auto context = m_deviceResources->GetD3DDeviceContext();
    context;
  //  PIXBeginEvent(context, PIX_COLOR_DEFAULT, L"Render");

    // mesh
    //m_room->Draw(Matrix::Identity, m_view, m_proj,
    //    m_roomColor, m_roomTex.Get());


    

    // without pre-mult alpha
  /*  m_spriteBatch->Begin(SpriteSortMode_Deferred, m_states->NonPremultiplied());

    m_spriteBatch->Draw(m_texture.Get(), m_screenPos, nullptr,
        Colors::White, 0.f, m_origin);

    m_spriteBatch->End();*/


    // sprite  with pre-mult alpha
    // draw normal
    //m_spriteBatch->Begin();

    //m_spriteBatch->Draw(m_texture.Get(), m_screenPos, nullptr,
    //    Colors::White, 0.f, m_origin);

    //m_spriteBatch->End();

    // rotate
    //float time = float(m_timer.GetTotalSeconds());

   // m_spriteBatch->Begin();

    //m_spriteBatch->Draw(m_texture.Get(), m_screenPos, nullptr,
    //    Colors::White, cosf(time) * 4.f, m_origin);

    //m_spriteBatch->End();


    // Scaling Srptie
    /*float time = float(m_timer.GetTotalSeconds());

    m_spriteBatch->Begin();

    m_spriteBatch->Draw(m_texture.Get(), m_screenPos, nullptr,
        Colors::White, 0.f, m_origin,
        cosf(time) + 2.f);

    m_spriteBatch->End();*/

    // tinting sprite

    //m_spriteBatch->Begin();

    //m_spriteBatch->Draw(m_texture.Get(), m_screenPos, nullptr,
    //    Colors::Green, 0.f, m_origin);

    //m_spriteBatch->End();


    // TILING a sprite
    //m_spriteBatch->Begin(SpriteSortMode_Deferred, nullptr,
    //    m_states->LinearWrap());

    //m_spriteBatch->Draw(m_texture.Get(), m_screenPos, &m_tileRect,
    //    Colors::White, 0.f, m_origin);

    //m_spriteBatch->End();

    // Stretching a sprite
    //m_spriteBatch->Begin();

    //m_spriteBatch->Draw(m_texture.Get(), m_stretchRect, nullptr,
    //    Colors::White);

    //m_spriteBatch->End();


    // with background image

    


    m_spriteBatch->Begin();

    //scrolling bg
    m_stars->Draw(m_spriteBatch.get());
    
    // cat
    m_spriteBatch->Draw(m_texture.Get(), m_screenPos, nullptr,
        Colors::White, 0.f, m_origin);

    m_spriteBatch->End();


   // m_spriteBatch->Begin();
    // bg image
   // m_spriteBatch->Draw(m_background.Get(), m_fullscreenRect);
    //kitty
    //m_spriteBatch->Draw(m_texture.Get(), m_screenPos, nullptr,
     //   Colors::White, 0.f, m_origin);
    //m_spriteBatch->End();

     
     
     // ship


    m_spriteBatchShip->Begin();
    

    m_ship->Draw(m_spriteBatchShip.get(), m_shipPos);
    
    m_spriteBatchShip->End();

  /*  m_spriteBatchFont->Begin();

    const wchar_t* output = L"Press Start";

    Vector2 origin = m_font->MeasureString(output) / 2.f;

    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos, Colors::White, 0.f, origin);

    m_spriteBatchFont->End();*/

    // using wstrings with font text
    /*std::wstring output = std::wstring(L"Press") + std::wstring(L" Start");

    m_spriteBatchFont->Begin();

    Vector2 origin = m_font->MeasureString(output.c_str()) / 2.f;

    m_font->DrawString(m_spriteBatchFont.get(), output.c_str(),
        m_fontPos, Colors::White, 0.f, origin);

    m_spriteBatchFont->End();*/

    // ascii Text font
  /*  const char* ascii = "Hello World";
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    std::wstring output = converter.from_bytes(ascii);

    m_spriteBatchFont->Begin();

    Vector2 origin = m_font->MeasureString(output.c_str()) / 2.f;

    m_font->DrawString(m_spriteBatchFont.get(), output.c_str(),
        m_fontPos, Colors::White, 0.f, origin);

    m_spriteBatchFont->End();*/

    // Add Drop Shadow to text
  /*  m_spriteBatchFont->Begin();

    const wchar_t* output = L"Hello World";

    Vector2 origin = m_font->MeasureString(output) / 2.f;

    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos + Vector2(1.f, 1.f), Colors::Black, 0.f, origin);
    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos + Vector2(-1.f, 1.f), Colors::Black, 0.f, origin);

    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos, Colors::White, 0.f, origin);

    m_spriteBatchFont->End();*/

    //  OUTLINE TEXT
    m_spriteBatchFont->Begin();

    const wchar_t* output = L"Hello World";

    Vector2 origin = m_font->MeasureString(output) / 2.f;

    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos + Vector2(1.f, 1.f), Colors::Orange, 0.f, origin);
    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos + Vector2(-1.f, 1.f), Colors::Red, 0.f, origin);
    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos + Vector2(-1.f, -1.f), Colors::Purple, 0.f, origin);
    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos + Vector2(1.f, -1.f), Colors::Green, 0.f, origin);

    m_font->DrawString(m_spriteBatchFont.get(), output,
        m_fontPos, Colors::White, 0.f, origin);

    m_spriteBatchFont->End();

    // Show the new frame.
    m_deviceResources->Present();
    m_graphicsMemory->Commit();
}

// Helper method to clear the back buffers.
void Game::Clear()
{
    auto context = m_deviceResources->GetD3DDeviceContext();
  
    // Clear the views.
    auto renderTarget = m_deviceResources->GetRenderTargetView();
    auto depthStencil = m_deviceResources->GetDepthStencilView();

    context->ClearRenderTargetView(renderTarget, Colors::CornflowerBlue);
    context->ClearDepthStencilView(depthStencil, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
    context->OMSetRenderTargets(1, &renderTarget, depthStencil);

    // Set the viewport.
    const auto viewport = m_deviceResources->GetScreenViewport();
    context->RSSetViewports(1, &viewport);

   
 }
#pragma endregion

#pragma region Message Handlers
// Message handlers
void Game::OnActivated()
{
    m_gamePad->Resume();
    m_buttons.Reset();
}

void Game::OnDeactivated()
{
    m_gamePad->Suspend();
}

void Game::OnSuspending()
{
    m_audEngine->Suspend();

    auto context = m_deviceResources->GetD3DDeviceContext();
    context->ClearState();

    m_deviceResources->Trim();

    // TODO: Game is being power-suspended.
}

void Game::OnResuming()
{
    m_timer.ResetElapsedTime();

    m_gamePad->Resume();
    m_buttons.Reset();

    m_audEngine->Resume();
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

    // TODO: Game window is being resized.
}

void Game::ValidateDevice()
{
    m_deviceResources->ValidateDevice();
}


void Game::NewAudioDevice()
{
    if (m_audEngine && !m_audEngine->IsAudioDevicePresent())
    {
        // Setup a retry in 1 second
        m_audioTimerAcc = 1.f;
        m_retryDefault = true;
    }
}


// Properties
void Game::GetDefaultSize(int& width, int& height) const noexcept
{
    // TODO: Change to desired default window size (note minimum size is 320x200).
    width = 800;
    height = 600;
}
#pragma endregion

#pragma region Direct3D Resources
// These are the resources that depend on the device.
void Game::CreateDeviceDependentResources()
{
    auto device = m_deviceResources->GetD3DDevice();

    m_graphicsMemory = std::make_unique<GraphicsMemory>(device);

   

    auto context = m_deviceResources->GetD3DDeviceContext();
   
    // Sprite stuff
    m_spriteBatch = std::make_unique<SpriteBatch>(context);
    ComPtr<ID3D11Resource> resource;
    // create a DDS Texture instead of using WIC

    DX::ThrowIfFailed(
        CreateDDSTextureFromFile(device, L"cat.dds",
            resource.GetAddressOf(),
            m_texture.ReleaseAndGetAddressOf()));

   /* DX::ThrowIfFailed(
        CreateWICTextureFromFile(device, L"cat.png",
            resource.GetAddressOf(),
            m_texture.ReleaseAndGetAddressOf()));*/
    ComPtr<ID3D11Texture2D> cat;
    DX::ThrowIfFailed(resource.As(&cat));
    CD3D11_TEXTURE2D_DESC catDesc;
    cat->GetDesc(&catDesc);
    m_origin.x = 0.f;
    m_origin.y = 0.f;
    // tiling
    //m_tileRect.left = catDesc.Width * 2;
    //m_tileRect.right = catDesc.Width * 6;
    //m_tileRect.top = catDesc.Height * 2;
    //m_tileRect.bottom = catDesc.Height * 6;
    // Stretching
    // end of sprite stuff


    // Ship Sprite
    m_spriteBatchShip = std::make_unique<SpriteBatch>(context);

    DX::ThrowIfFailed(CreateWICTextureFromFile(device, L"shipanimated.png",
        nullptr, m_textureShip.ReleaseAndGetAddressOf()));

    m_ship = std::make_unique<AnimatedTexture>();
    m_ship->Load(m_textureShip.Get(), 4, 20);


    // bg image stuff
    DX::ThrowIfFailed(
        CreateWICTextureFromFile(device, L"sunset.jpg", nullptr,
            m_background.ReleaseAndGetAddressOf()));

  
    //scrolling bg
    DX::ThrowIfFailed(CreateWICTextureFromFile(device, L"starfield.png",
        nullptr, m_backgroundTex.ReleaseAndGetAddressOf()));

    m_stars = std::make_unique<ScrollingBackground>();
    m_stars->Load(m_backgroundTex.Get());


    m_font = std::make_unique<SpriteFont>(device, L"myfile.spritefont");


    // text
    m_spriteBatchFont = std::make_unique<SpriteBatch>(context);

    // BlendState
    m_states = std::make_unique<CommonStates>(device);



}

// Allocate all memory resources that change on a window SizeChanged event.
void Game::CreateWindowSizeDependentResources()
{
    auto size = m_deviceResources->GetOutputSize();

    //sprite setup and positioning
    m_spriteBatch->SetRotation(m_deviceResources->GetRotation());
    m_spriteBatch->SetViewport(m_deviceResources->GetScreenViewport());
    m_screenPos.x = 20.f;
    m_screenPos.y = 20.f;

    // ship position
    m_spriteBatchShip->SetRotation(m_deviceResources->GetRotation());
    m_shipPos.x = float(size.right / 2);
    m_shipPos.y = float((size.bottom / 2) + (size.bottom / 4));

    m_spriteBatchFont->SetRotation(m_deviceResources->GetRotation());
    m_fontPos.x = float(size.right) / 2.f;
    m_fontPos.y = float(size.bottom) / 2.f;

    // stretching sprite
    /*m_stretchRect.left = size.right / 4;
    m_stretchRect.top = size.bottom / 4;
    m_stretchRect.right = m_stretchRect.left + size.right / 2;
    m_stretchRect.bottom = m_stretchRect.top + size.bottom / 2;*/



    // bg image stuff
    m_fullscreenRect = m_deviceResources->GetOutputSize();



    //scrolling bg stuff
    m_stars->SetWindow(size.right, size.bottom);
}

void Game::OnDeviceLost()
{
    m_graphicsMemory.reset();

    m_states.reset();

    // sprite stuff
    m_spriteBatch.reset();
    m_texture.Reset();

    m_ship.reset();
    m_spriteBatchShip.reset();
    m_textureShip.Reset();

    m_stars.reset();
    m_backgroundTex.Reset();

    m_spriteBatch.reset();

    m_font.reset();
}

void Game::OnDeviceRestored()
{
    CreateDeviceDependentResources();

    CreateWindowSizeDependentResources();
}
#pragma endregion
