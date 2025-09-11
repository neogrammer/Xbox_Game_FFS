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

#include "ScrollingBackground.h"
#include <vector>
class LayeredScrollingBG
{
    std::vector<ScrollingBackground> mLayers;
public:
    LayeredScrollingBG() noexcept :
        mLayers{}
    {
    }

    LayeredScrollingBG(LayeredScrollingBG&&) = default;
    LayeredScrollingBG& operator= (LayeredScrollingBG&&) = default;

    LayeredScrollingBG(LayeredScrollingBG const&) = default;
    LayeredScrollingBG& operator= (LayeredScrollingBG const&) = default;

    void Load(std::vector<Microsoft::WRL::ComPtr<ID3D11ShaderResourceView>>& textures, std::vector<float> mods_, std::vector<int> movings_)
    {

        for (int i = 0; i < textures.size(), i < mods_.size(), i < movings_.size(); i++)
        {
            mLayers.emplace_back(ScrollingBackground{});
            mLayers[i].Load(textures[i].Get(), mods_[i], ((movings_[i] == 1) ? true : false));
        }
    }

    void SetModifier(float mod_, int index_)
    {

        mLayers[index_].mModifier = mod_;
    }

    void SetMoving(bool moving_)
    {
        for (auto& layer : mLayers)
        {
            layer.SetMoving((moving_) ? 1 : 0);
        }
    }

    void SetWindow(int screenWidth, int screenHeight)
    {
        for (auto& layer : mLayers)
        {
            layer.SetWindow(screenWidth, screenHeight);
        }
    }

    void Update(float deltaX)
    {
        for (auto& layer : mLayers)
        {
            layer.Update(deltaX);
        }
    }

    void Draw(DirectX::SpriteBatch* batch) const
    {
        for (int i = 0; i < mLayers.size(); i++)
        {
            mLayers[i].Draw(batch);
        }
    }
   
};
