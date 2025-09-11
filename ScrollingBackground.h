//--------------------------------------------------------------------------------------
// File: ScrollingBackground.h
//
// C++ version of the C# example on how to make a scrolling background with SpriteBatch
// http://msdn.microsoft.com/en-us/library/bb203868.aspx
//
// Copyright (c) Microsoft Corporation.
// Licensed under the MIT License.
//--------------------------------------------------------------------------------------

#pragma once

#include <exception>
#include <stdexcept>

#include "SpriteBatch.h"

#include <wrl/client.h>

class ScrollingBackground
{
    friend class LayeredScrollingBG;
public:
    ScrollingBackground() noexcept :
        mScreenHeight(0),
        mScreenWidth(0),
        mTextureWidth(0),
        mTextureHeight(0),
        mScreenPos{},
        mTextureSize{},
        mOrigin{},
        mModifier{},
        mMoving{}
    {
    }

    ScrollingBackground(ScrollingBackground&&) = default;
    ScrollingBackground& operator= (ScrollingBackground&&) = default;

    ScrollingBackground(ScrollingBackground const&) = default;
    ScrollingBackground& operator= (ScrollingBackground const&) = default;

    void Load(ID3D11ShaderResourceView* texture, float mod_ = 1.f, bool moving_ = false)
    {
        mTexture = texture;

        if (texture)
        {
            Microsoft::WRL::ComPtr<ID3D11Resource> resource;
            texture->GetResource(resource.GetAddressOf());

            D3D11_RESOURCE_DIMENSION dim;
            resource->GetType(&dim);

            if (dim != D3D11_RESOURCE_DIMENSION_TEXTURE2D)
                throw std::runtime_error("ScrollingBackground expects a Texture2D");

            Microsoft::WRL::ComPtr<ID3D11Texture2D> tex2D;
            resource.As(&tex2D);

            D3D11_TEXTURE2D_DESC desc;
            tex2D->GetDesc(&desc);

            mTextureWidth = int(desc.Width);
            mTextureHeight = int(desc.Height);

            mTextureSize.x = float(desc.Width);
            mTextureSize.y = float(desc.Height);

            mOrigin.x = 0.f;
            mOrigin.y = 0.f;

            SetModifier(mod_);
            SetMoving((moving_) ? 1 : 0);
        }
    }

    void SetModifier(float mod_)
    {
        mModifier = mod_;
    }

    void SetMoving(int moving_)
    {
        mMoving = moving_;
    }

    void SetWindow(int screenWidth, int screenHeight)
    {
        mScreenWidth = screenWidth;
        mScreenHeight = screenHeight;

        mScreenPos.x = 0.f;
        mScreenPos.y = 0.f;
    }

    void Update(float deltaX)
    {
        mScreenPos.x += deltaX * mModifier * mMoving;
        mScreenPos.x = fmodf(mScreenPos.x, float(mTextureWidth));
    }

    void Draw(DirectX::SpriteBatch* batch) const
    {
        using namespace DirectX;

        XMVECTOR screenPos = XMLoadFloat2(&mScreenPos);
        DirectX::XMFLOAT2 mscreenPos2 = { mScreenPos.x + mTextureWidth, mScreenPos.y };
        XMVECTOR screenPos2 = XMLoadFloat2(&mscreenPos2);

        XMVECTOR origin = XMLoadFloat2(&mOrigin);

        if (mScreenPos.x < float(mScreenWidth))
        {
            batch->Draw(mTexture.Get(), screenPos, nullptr,
                Colors::White, 0.f, origin, g_XMOne, SpriteEffects_None, 0.f);
            batch->Draw(mTexture.Get(), screenPos2, nullptr,
                Colors::White, 0.f, origin, g_XMOne, SpriteEffects_None, 0.f);
        }

        XMVECTOR textureSize = XMLoadFloat2(&mTextureSize);

        screenPos -= textureSize;

        batch->Draw(mTexture.Get(), screenPos, nullptr,
            Colors::White, 0.f, origin, g_XMOne, SpriteEffects_None, 0.f);

        int pixels = static_cast<int>(XMVectorGetY(screenPos)) + mTextureWidth;
        while (pixels < mScreenWidth)
        {
            screenPos += textureSize;
            pixels += mTextureWidth;

            batch->Draw(mTexture.Get(), screenPos, nullptr,
                Colors::White, 0.f, origin, g_XMOne, SpriteEffects_None, 0.f);
        }
    }

private:
    int                                                 mScreenHeight;
    int                                                 mScreenWidth;
    int                                                 mTextureWidth;
    int                                                 mTextureHeight;
    DirectX::XMFLOAT2                                   mScreenPos;
    DirectX::XMFLOAT2                                   mTextureSize;
    DirectX::XMFLOAT2                                   mOrigin;
    Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>    mTexture;
    float                                               mModifier;
    int                                                 mMoving;
};
