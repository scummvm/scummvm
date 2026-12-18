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

#include "common/scummsys.h"

#ifdef USE_IMGUI

#include "backends/imgui/imgui.h"
#include "common/array.h"
#include "common/queue.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Primitives/Collisions.h"
#include "gk3/Engine/Tools/Tools.h"

namespace GK3 {

namespace {
bool paused = false;

// How many frames of raycasts are recorded.
const int kMaxFrames = 100;

struct RaycastFrame {
	Common::Array<RaycastHit> hits;
};

// Recorded frames. Created on first use and deleted in ResetState (no global constructors).
Common::Queue<RaycastFrame> *framesPtr = nullptr;

Common::Queue<RaycastFrame> &Frames() {
	if (framesPtr == nullptr) {
		framesPtr = new Common::Queue<RaycastFrame>();
	}
	return *framesPtr;
}
} // namespace

/*static*/ void RaycastTool::ResetState() {
	paused = false;
	delete framesPtr;
	framesPtr = nullptr;
}

/*static*/ void RaycastTool::StartFrame() {
	if (!paused) {
		Common::Queue<RaycastFrame> &frames = Frames();
		if (frames.size() >= kMaxFrames) {
			frames.pop();
		}
		frames.emplace();
	}
}

/*static*/ void RaycastTool::LogRaycastHit(const RaycastHit &raycastHit) {
	if (!paused) {
		Common::Queue<RaycastFrame> &frames = Frames();
		if (!frames.empty()) {
			frames.back().hits.push_back(raycastHit);
		}
	}
}

void RaycastTool::Render(bool &toolActive) {
	if (!toolActive) {
		return;
	}

	// Sets the default size of the window on first open.
	ImGui::SetNextWindowSize(ImVec2(430 * Tools::GetScale(), 450 * Tools::GetScale()), ImGuiCond_FirstUseEver);

	// Begin the window. Early out if collapsed.
	if (ImGui::Begin("Raycasts", &toolActive)) {
		if (paused && ImGui::Button("Resume")) {
			paused = false;
		} else if (!paused && ImGui::Button("Pause")) {
			paused = true;
		}

		if (paused) {
			ImGui::SameLine();
			if (ImGui::Button("Snapshot")) {
			}
		}

		Common::Queue<RaycastFrame> &frames = Frames();
		if (!frames.empty()) {
			ImGui::Text("Raycasts This Frame:");
			ImGui::Indent();

			Common::sort(frames.back().hits.begin(), frames.back().hits.end(), [](const RaycastHit &a, const RaycastHit &b) {
				return a.t < b.t;
			});

			for (RaycastHit &hit : frames.back().hits) {
				if (hit.actor != nullptr) {
					ImGui::Text("%s (%s) - %f", hit.name.c_str(), hit.actor->GetTypeName(), hit.t);
				} else {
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

#else

namespace GK3 {

/*static*/ void RaycastTool::StartFrame() {}
/*static*/ void RaycastTool::LogRaycastHit(const RaycastHit &) {}
/*static*/ void RaycastTool::ResetState() {}

} // namespace GK3

#endif // USE_IMGUI
