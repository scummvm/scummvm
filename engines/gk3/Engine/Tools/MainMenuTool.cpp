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

#include "gk3/Engine/Tools/MainMenuTool.h"

#include <imgui.h>

#include "gk3/Engine/Debug.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/GK3/Scene/SceneConstruction.h"
#include "gk3/Engine/Tools/Tools.h"

namespace GK3 {

void MainMenuTool::Render()
{
    // Render the menu bar.
    if(ImGui::BeginMainMenuBar())
    {
        // FILE menu
        if(ImGui::BeginMenu("File"))
        {
            if(ImGui::MenuItem("Exit Construction Mode"))
            {
                Tools::SetActive(false);
            }
            ImGui::EndMenu();
        }

        // Get current preferences for showing scene visualizations, so we can show the right state in the menu bar.
        Scene* scene = gSceneManager.GetScene();
        bool showSceneCameraBounds = false;
        bool showSceneRegions = false;
        bool showSceneWalkerBoundaries = false;
        if(scene != nullptr)
        {
            showSceneCameraBounds = scene->GetConstruction().GetShowCameraBounds();
            showSceneRegions = scene->GetConstruction().GetShowRegions();
            showSceneWalkerBoundaries = scene->GetConstruction().GetShowWalkerBoundary();
        }

        // VIEW menu
        if(ImGui::BeginMenu("View"))
        {
            if(ImGui::MenuItem("Draw Debug Shapes Over Geometry", nullptr, Debug::GetFlag("DrawDebugShapesOverGeometry")))
            {
                Debug::ToggleFlag("DrawDebugShapesOverGeometry");
            }
            if(ImGui::MenuItem("Bounding Boxes", nullptr, Debug::GetFlag("ShowBoundingBoxes")))
            {
                Debug::ToggleFlag("ShowBoundingBoxes");
            }
            if(ImGui::MenuItem("Camera Bounds", nullptr, showSceneCameraBounds, scene != nullptr))
            {
                scene->GetConstruction().SetShowCameraBounds(!showSceneCameraBounds);
            }
            if(ImGui::MenuItem("Regions/Triggers", nullptr, showSceneRegions, scene != nullptr))
            {
                scene->GetConstruction().SetShowRegions(!showSceneRegions);
            }
            if(ImGui::MenuItem("Walker Bounds", nullptr, showSceneWalkerBoundaries, scene != nullptr))
            {
                scene->GetConstruction().SetShowWalkerBoundary(!showSceneWalkerBoundaries);
            }
            if(ImGui::MenuItem("Walker Paths", nullptr, Debug::GetFlag("ShowWalkerPaths"), scene != nullptr))
            {
                Debug::ToggleFlag("ShowWalkerPaths");
            }
            ImGui::EndMenu();
        }

        // WINDOW menu
        if(ImGui::BeginMenu("Window"))
        {
            if(ImGui::MenuItem("Scene Hierarchy", nullptr, hierarchyToolActive))
            {
                hierarchyToolActive = !hierarchyToolActive;
            }
            if(ImGui::MenuItem("Assets", nullptr, assetsToolActive))
            {
                assetsToolActive = !assetsToolActive;
            }
            if(ImGui::MenuItem("Raycasts", nullptr, raycastToolActive))
            {
                raycastToolActive = !raycastToolActive;
            }
            if(ImGui::MenuItem("Settings", nullptr, settingsToolActive))
            {
                settingsToolActive = !settingsToolActive;
            }
            ImGui::EndMenu();
        }

        /*
        if(ImGui::BeginMenu("File"))
        {
            //ShowExampleMenuFile();
            ImGui::EndMenu();
        }
        if(ImGui::BeginMenu("Edit"))
        {
            if(ImGui::MenuItem("Undo", "CTRL+Z")) { }
            if(ImGui::MenuItem("Redo", "CTRL+Y", false, false)) { }  // Disabled item
            ImGui::Separator();
            if(ImGui::MenuItem("Cut", "CTRL+X")) { }
            if(ImGui::MenuItem("Copy", "CTRL+C")) { }
            if(ImGui::MenuItem("Paste", "CTRL+V")) { }
            ImGui::EndMenu();
        }
        */
        ImGui::EndMainMenuBar();
    }
}

} // namespace GK3
