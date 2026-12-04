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

#include "gk3/Engine/Tools/AssetsTool.h"

#include <imgui.h>

#include "gk3/Engine/Assets/Asset.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Tools/InspectorUtil.h"

#include "gk3/GK3/Animation/Animation.h"
#include "gk3/Engine/Audio/Audio.h"
#include "gk3/Engine/Rendering/BSP.h"
#include "gk3/Engine/Rendering/BSPLightmap.h"
#include "gk3/GK3/Config.h"
#include "gk3/Engine/UI/Cursor.h"
#include "gk3/Engine/UI/Font.h"
#include "gk3/GK3/Animation/GAS.h"
#include "gk3/Engine/Rendering/Model.h"
#include "gk3/GK3/Actions/NVC.h"
#include "gk3/GK3/Scene/SceneAsset.h"
#include "gk3/GK3/Scene/SceneInitFile.h"
#include "gk3/GK3/Animation/Sequence.h"
#include "gk3/Engine/Rendering/Shader.h"
#include "gk3/Engine/Sheep/SheepScript.h"
#include "gk3/GK3/Audio/Soundtrack.h"
#include "gk3/Engine/Assets/TextAsset.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/GK3/Animation/VertexAnimation.h"

namespace GK3 {

void AssetsTool::Render(bool& toolActive)
{
    if(!toolActive) { return; }

    // Sets the default size of the hierarchy window on first open.
    ImGui::SetNextWindowSize(ImVec2(430, 450), ImGuiCond_FirstUseEver);

    // Begin the hierarchy window. Early out if collapsed.
    if(!ImGui::Begin("Assets", &toolActive))
    {
        ImGui::End();
        return;
    }

    // Adds some extra padding around the edges.
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, ImVec2(2, 2));

    // Figure out half size of window, since we will put assets on left and properties on right (for now).
    ImGuiStyle& style = ImGui::GetStyle();
    float panelWidth = (ImGui::GetContentRegionAvail().x - 4 * style.ItemSpacing.x) / 2;
    if(panelWidth < 1.0f)
    {
        panelWidth = 1.0f;
    }

    // Left panel: assets view.
    ImGui::BeginGroup();
    {
        const bool assetsAvailable = ImGui::BeginChild(ImGui::GetID("Hierarchy"), ImVec2(panelWidth, ImGui::GetContentRegionAvail().y), true, 0);
        if(assetsAvailable)
        {
            AddAssetList<Animation>();
            AddAssetList<Audio>();
            AddAssetList<BSP>();
            AddAssetList<BSPLightmap>();
            AddAssetList<Config>();
            AddAssetList<Cursor>();
            AddAssetList<Font>();
            AddAssetList<GAS>();
            AddAssetList<Model>();
            AddAssetList<Animation>("MOM");
            AddAssetList<NVC>();
            AddAssetList<SceneAsset>();
            AddAssetList<SceneInitFile>();
            AddAssetList<Sequence>();
            AddAssetList<Shader>();
            AddAssetList<SheepScript>();
            AddAssetList<Soundtrack>();
            AddAssetList<TextAsset>();
            AddAssetList<Texture>();
            AddAssetList<VertexAnimation>();
            AddAssetList<Animation>("YAK");
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    // Move to right side of screen.
    ImGui::SameLine();

    // Right panel: selected asset's properties.
    ImGui::BeginGroup();
    {
        const bool propertiesVisible = ImGui::BeginChild(ImGui::GetID("Properties"), ImVec2(panelWidth, ImGui::GetContentRegionAvail().y), true, 0);
        if(propertiesVisible)
        {
            if(mSelectedAsset != nullptr)
            {
                // Draw name of selected Actor as a header.
                ImGui::TextColored(ImVec4(1.0f, 1.0f, 1.0f, 1.0f), "%s", mSelectedAsset->GetName().c_str());
                ImGui::Separator();

                // Display variables of the Actor itself.
                InspectorUtil::RenderVariables(&mSelectedAsset->GetTypeInfo(), mSelectedAsset);
            }
        }
        ImGui::EndChild();
    }
    ImGui::EndGroup();

    // End extra frame padding.
    ImGui::PopStyleVar();

    // End window.
    ImGui::End();
}

template<typename T>
void AssetsTool::AddAssetList(const std::string& id)
{
    // Generate an asset ID based on the asset type and extension.
    const char* typeName = T::StaticTypeName();
    std::string assetId = std::string(typeName) + id;

    // Use asset type as an ID.
    ImGui::PushID(assetId.c_str());

     // Get list of loaded assets of this type, so we can display them in a giant tree view.
    const std::string_map_ci<T*>& loadedAssets = gAssetManager.GetAssets<T>(id);

    // For all nodes, only expand the tree if you click on the arrow.
    ImGuiTreeNodeFlags assetTypeFlags = ImGuiTreeNodeFlags_OpenOnArrow;

    // Draw the tree node.
    bool node_open;
    if(id.empty())
    {
        node_open = ImGui::TreeNodeEx(assetId.c_str(), assetTypeFlags, "%s (%zu)", typeName, loadedAssets.size());
    }
    else
    {
        node_open = ImGui::TreeNodeEx(assetId.c_str(), assetTypeFlags, "%s %s (%zu)", id.c_str(), typeName, loadedAssets.size());
    }

    // If open, draw all the loaded assets of this type.
    if(node_open)
    {
        for(auto& entry : loadedAssets)
        {
            ImGui::PushID(entry.second);

            ImGuiTreeNodeFlags assetFlags = ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_Bullet;

            // If selected, draw as selected.
            if(mSelectedAsset == entry.second)
            {
                assetFlags |= ImGuiTreeNodeFlags_Selected;
            }

            // Draw the tree node.
            bool assetNodeOpen = ImGui::TreeNodeEx("Object", assetFlags, "%s", entry.second->GetName().c_str());

            // If this item is clicked (and not being toggled open with arrow), set it to selected.
            if(ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
            {
                mSelectedAsset = entry.second;
            }

            if(assetNodeOpen)
            {
                ImGui::TreePop();
            }

            // No longer drawing GUI for this asset.
            ImGui::PopID();
        }
        ImGui::TreePop();
    }

    // No longer working on this asset type.
    ImGui::PopID();
}

} // namespace GK3
