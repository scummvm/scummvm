/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, version 3 of the License.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

/*
 * Based on G-Engine (https://github.com/kromenak/gengine),
 * Copyright (C) Clark Kromenaker and the G-Engine contributors.
 */

// A "layer" in GK3 can be thought of as a game state.
// In conjunction with LayerManager, layers help track the active game state and remember the state history.
//
#ifndef GK3_GK3_LAYERS_LAYER_H
#define GK3_GK3_LAYERS_LAYER_H

#include <string>

#include "gk3/Engine/Audio/AudioManager.h"

namespace GK3 {

class Layer
{
public:
    Layer(const std::string& name);
    virtual ~Layer() = default;

    const std::string& GetName() const { return mName; }

    void OverrideAudioState(bool override);
    void OverrideAudioState(bool overrideSFX, bool overrideVO, bool overrideAmbient);

protected:
    virtual void OnEnter(Layer* fromLayer) { }
    virtual void OnExit(Layer* toLayer) { }

private:
    friend class LayerManager; // Let LayerManager access Enter/Exit functions.

    // Name of the layer.
    std::string mName;

    // If any are true, this layer will pause the previous layer's audio when it is pushed onto the layer stack.
    // The previous layer's audio will resume when this layer is popped off the layer stack.
    bool mOverrideSfxAudioState = false;
    bool mOverrideVoAudioState = false;
    bool mOverrideAmbientAudioState = false;

    // Saved audio state.
    AudioSaveState mAudioSaveState;

    void Enter(Layer* fromLayer);
    void Exit(Layer* toLayer);

    void Pushed();
    void Popped();
};

} // namespace GK3

#endif
