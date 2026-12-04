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

#include "gk3/GK3/Layers/LayerManager.h"

#include <sstream>

#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Util/StringUtil.h"

namespace GK3 {

LayerManager gLayerManager;

LayerManager::LayerManager() :
    mGlobalLayer("GlobalLayer")
{
    PushLayer(&mGlobalLayer);
}

void LayerManager::PushLayer(Layer* layer)
{
    // Exit layer on "top" of stack.
    Layer* fromLayer = nullptr;
    if(mLayerStack.size() > 0)
    {
        fromLayer = mLayerStack.back();
        fromLayer->Exit(layer);
    }

    // Add new layer to top, enter it.
    mLayerStack.push_back(layer);
    mLayerStack.back()->Pushed();
    mLayerStack.back()->Enter(fromLayer);
}

void LayerManager::PopLayer(Layer* expectedLayer)
{
    // Can't pop an empty stack. We also don't allow popping the bottom/global layer.
    if(mLayerStack.size() <= 1)
    {
        LOG_WARNING("Attempting to pop layer, but stack is empty!");
        return;
    }

    // Caller can provide an "expected layer", kind of as a way to assert that they are popping what they think they're popping.
    if(expectedLayer != nullptr && !IsTopLayer(expectedLayer))
    {
        LOG_WARNING("Expected to pop %s, but top layer is actually %s.", expectedLayer->GetName().c_str(), mLayerStack.back()->GetName().c_str());
        return;
    }

    // Figure out layer being popped and layer entering.
    Layer* fromLayer = mLayerStack.back();
    Layer* toLayer = mLayerStack.size() > 1 ? mLayerStack[mLayerStack.size() - 2] : nullptr;

    // Exit from layer and pop off stack.
    fromLayer->Exit(toLayer);
    mLayerStack.pop_back();
    fromLayer->Popped();

    // New top of stack is now entered.
    if(toLayer != nullptr)
    {
        toLayer->Enter(fromLayer);
    }
}

void LayerManager::RemoveLayer(const Layer& layer)
{
    auto it = std::find(mLayerStack.begin(), mLayerStack.end(), &layer);
    if(it != mLayerStack.end())
    {
        mLayerStack.erase(it);
    }
    else
    {
        LOG_WARNING("Layer %s did not exist in the layer stack.", layer.GetName().c_str());
    }
}

bool LayerManager::IsTopLayer(const Layer* layer) const
{
    return !mLayerStack.empty() && mLayerStack.back() == layer;
}

bool LayerManager::IsTopLayer(const std::string& name) const
{
    return !mLayerStack.empty() && StringUtil::EqualsIgnoreCase(name, mLayerStack.back()->GetName());
}

bool LayerManager::IsLayerInStack(const Layer* layer) const
{
    return std::find(mLayerStack.begin(), mLayerStack.end(), layer) != mLayerStack.end();
}

bool LayerManager::IsLayerInStack(const std::string& name) const
{
    for(auto& layer : mLayerStack)
    {
        if(StringUtil::EqualsIgnoreCase(layer->GetName(), name))
        {
            return true;
        }
    }
    return false;
}

void LayerManager::DumpLayerStack()
{
    std::stringstream ss;
    ss << "Dumping layer info...";

    // Output layer stack from top to bottom.
    // Since top is end of vector, we have to iterate backwards.
    for(int i = mLayerStack.size() - 1; i >= 0; --i)
    {
        ss << std::endl;
        ss << StringUtil::Format("Layer %0i (%s): ambient='%s' rect=%s", mLayerStack.size() - 1 - i, mLayerStack[i]->GetName().c_str(), "do not save", "{0, 0, 1024, 768}");
    }

    // Log to dump stream.
    gReportManager.Log("Dump", ss.str());
}

} // namespace GK3
