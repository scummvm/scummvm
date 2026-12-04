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

#include "gk3/Engine/Tools/RaycastTool.h"

#include <cstdio>
#include <imgui.h>
#include <vector>

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Primitives/Collisions.h"
#include "Queue.h"

namespace GK3 {

namespace
{
    bool paused = false;

    struct RaycastFrame
    {
        std::vector<RaycastHit> hits;
    };
    Queue<RaycastFrame, 100> frames;
}

/*static*/ void RaycastTool::StartFrame()
{
    if(!paused)
    {
        if(frames.Full())
        {
            frames.Pop();
        }
        frames.Emplace();
    }
}

/*static*/ void RaycastTool::LogRaycastHit(const RaycastHit& raycastHit)
{
    if(!paused)
    {
        if(!frames.Empty())
        {
            frames.Back().hits.push_back(raycastHit);
        }
    }
}

void RaycastTool::Render(bool& toolActive)
{
    if(!toolActive) { return; }

    // Sets the default size of the window on first open.
    ImGui::SetNextWindowSize(ImVec2(430, 450), ImGuiCond_FirstUseEver);

    // Begin the window. Early out if collapsed.
    if(ImGui::Begin("Raycasts", &toolActive))
    {
        if(paused && ImGui::Button("Resume"))
        {
            paused = false;
        }
        else if(!paused && ImGui::Button("Pause"))
        {
            paused = true;
        }

        if(paused)
        {
            ImGui::SameLine();
            if(ImGui::Button("Snapshot"))
            {

            }
        }

        if(!frames.Empty())
        {
            ImGui::Text("Raycasts This Frame:");
            ImGui::Indent();

            std::sort(frames.Back().hits.begin(), frames.Back().hits.end(), [](const RaycastHit& a, const RaycastHit& b){
                return a.t < b.t;
            });

            for(RaycastHit& hit : frames.Back().hits)
            {
                if(hit.actor != nullptr)
                {
                    ImGui::Text("%s (%s) - %f", hit.name.c_str(), hit.actor->GetTypeName(), hit.t);
                }
                else
                {
                    ImGui::Text("%s - %f", hit.name.c_str(), hit.t);
                }
            }
            ImGui::Unindent();
        }
    }

    // End window.
    ImGui::End();
}

} // namespace GK3
