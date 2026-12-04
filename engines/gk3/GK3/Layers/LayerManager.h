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

// The manager keeps track of the current game state, as well as a state history in a stack.
//
// Layers can be pushed/popped on/off a stack, with the top layer being the active one.
// Any layer that is not the top layer is paused/suspended and can't be interacted with.
//
// Examples of layers: the 3D scene, title screen, movie player, inventory screen, help overlay, etc.
//
#ifndef GK3_GK3_LAYERS_LAYERMANAGER_H
#define GK3_GK3_LAYERS_LAYERMANAGER_H

#include <string>
#include <vector>

#include "gk3/GK3/Layers/Layer.h"

namespace GK3 {

class LayerManager
{
public:
    LayerManager();

    // Push/pop from top of stack.
    void PushLayer(Layer* layer);
    void PopLayer(Layer* expectedLayer = nullptr);

    // Remove from middle of stack.
    void RemoveLayer(const Layer& layer);

    // Query layer state.
    bool IsTopLayer(const Layer* layer) const;
    bool IsTopLayer(const std::string& name) const;
    bool IsLayerInStack(const Layer* layer) const;
    bool IsLayerInStack(const std::string& name) const;

    // Query current state.
    const std::string& GetTopLayerName() const { return mLayerStack.back()->GetName(); }
    const std::string& GetBottomLayerName() const { return mLayerStack.front()->GetName(); }

    // Debug output.
    void DumpLayerStack();

private:
    // Current layer stack, higher indexes are "on top".
    // Active layer is the one on top of the stack.
    std::vector<Layer*> mLayerStack;

    // The "global" layer - always exists at the bottom of the layer stack.
    Layer mGlobalLayer;
};

extern LayerManager gLayerManager;

} // namespace GK3

#endif
