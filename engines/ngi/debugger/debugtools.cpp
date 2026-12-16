/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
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


#include "backends/imgui/imgui.h"

#include "common/config-manager.h"
#include "common/debug.h"
#include "common/tokenizer.h"
#include "common/system.h"

#include "ngi/ngi.h"
#include "ngi/debugger/testmode.h"

#include "ngi/debugger/debugtools.h"
#include "ngi/debugger/dt-internal.h"

namespace NGI {

namespace DT {

ImGuiState *_state = nullptr;

static void showInfo() {
	if (!_state->_showInfo)
		return;

	TestInfo info;
	testmode_getInfo(info);

	// beside the game window, not over the game
	const ImGuiViewport *viewport = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(ImVec2(viewport->Pos.x + viewport->Size.x + 10, viewport->Pos.y), ImGuiCond_FirstUseEver);
	ImGui::SetNextWindowSize(ImVec2(440, MIN(420.0f, viewport->Size.y)), ImGuiCond_FirstUseEver);
	if (ImGui::Begin("Info", &_state->_showInfo)) {
		ImGui::Text("Frame %d  step %u ms%s", info.frame, info.step, info.fast ? "  (FAST: 6 updates per frame)" : "");
		if (!info.pendingSpot.empty())
			ImGui::TextColored(ImVec4(0.6f, 0.4f, 0.0f, 1.0f), "Dude goes to: %s", info.pendingSpot.c_str());

		ImGui::SeparatorText("Scene");
		ImGui::Text("%s", info.sceneName.c_str());
		ImGui::Text("Camera %d, %d", info.camera.x, info.camera.y);
		ImGui::Text("Mouse %d, %d (scene %d, %d)", info.mouse.x, info.mouse.y, info.mouseInScene.x, info.mouseInScene.y);

		ImGui::SeparatorText("Dude");
		if (!info.hero) {
			ImGui::TextDisabled("not in the scene");
		} else {
			ImGui::Text("Position %d, %d  z %d", info.heroPos.x, info.heroPos.y, info.heroZ);
			ImGui::Text("Flags 0x%02x%s%s", info.heroFlags, (info.heroFlags & 4) ? " visible" : "", info.heroMirror ? " MIRROR" : "");
			ImGui::Text("%s %s", info.heroMoving ? "Movement" : "Statics", info.heroAction.c_str());
			if (info.heroMoving) {
				ImGui::ProgressBar(info.phases > 1 ? (float)info.phase / (info.phases - 1) : 0.0f, ImVec2(-FLT_MIN, 0),
					Common::String::format("phase %d / %d", info.phase, info.phases).c_str());
				ImGui::Text("Movement position %d, %d  frame delay %d ms", info.movementPos.x, info.movementPos.y, info.loopDelay);
			}
			ImGui::Text("Size %d x %d  anchor %d, %d", info.size.x, info.size.y, info.anchor.x, info.anchor.y);
			ImGui::Text("Quad %d, %d - %d, %d", info.quad.left, info.quad.top, info.quad.right, info.quad.bottom);
		}

		ImGui::SeparatorText(Common::String::format("Queues running: %u", info.queues.size()).c_str());
		for (const Common::String &queue : info.queues)
			ImGui::BulletText("%s", queue.c_str());
	}
	ImGui::End();
}

void onImGuiInit() {
	ImGuiIO &io = ImGui::GetIO();
	io.Fonts->AddFontDefault();

	// the names of the Russian games are shown in Cyrillic
	static const ImWchar cyrillicRanges[] = {
		0x0020, 0x00FF, // Basic Latin + Latin Supplement
		0x0400, 0x04FF, // Cyrillic
		0
	};

	io.FontDefault = ImGui::addTTFFontFromArchive("LiberationSans-Regular.ttf", 16.0f, nullptr, cyrillicRanges);

	ImFontConfig iconsConfig;
	iconsConfig.MergeMode = true;
	iconsConfig.PixelSnapH = false;
	iconsConfig.OversampleH = 3;
	iconsConfig.OversampleV = 3;
	iconsConfig.GlyphOffset = {0, 4};

	static const ImWchar iconsRanges[] = {ICON_MIN_MS, ICON_MAX_MS, 0};
	ImGui::addTTFFontFromArchive("MaterialSymbolsSharp.ttf", 16.0f, &iconsConfig, iconsRanges);

	// bright windows with black text, as the Director debugger's light theme
	ImGui::StyleColorsLight();

	_state = new ImGuiState();
	// the test mode (the fast flag or a boot spot) opens the Info window by itself
	_state->_showInfo = testmode_active();

	// --start-movie=dtopen=archives,graphics,... opens windows at the start (docs/debugtools.md)
	if (ConfMan.hasKey("start_movie")) {
		Common::StringTokenizer actions(ConfMan.get("start_movie"), ";");

		while (!actions.empty()) {
			const Common::String action = actions.nextToken();

			if (!action.hasPrefix("dtopen="))
				continue;

			const Common::String list = "," + action.substr(7) + ",";
			_state->_showInfo |= list.contains(",info,");
			_state->_showArchives = list.contains(",archives,");
			_state->_showGraphics = list.contains(",graphics,");
			_state->_showAnimations = list.contains(",animations,");
			_state->_showSounds = list.contains(",sounds,");
			_state->_showSceneDesign = list.contains(",scenedesign,");
		}
	}

	initArchives();
	initGraphics();
	initAnimations();
	initSounds();
	initSceneDesign();
}

void onImGuiRender() {
	if (!debugChannelSet(-1, kDebugImGui)) {
		ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange | ImGuiConfigFlags_NoMouse;
		return;
	}

	if (!_state)
		return;

	ImGui::GetIO().ConfigFlags &= ~(ImGuiConfigFlags_NoMouseCursorChange | ImGuiConfigFlags_NoMouse);

	if (ImGui::BeginMainMenuBar()) {
		if (ImGui::BeginMenu("View")) {
			ImGui::SeparatorText("Game");

			ImGui::MenuItem("Info", nullptr, &_state->_showInfo);
			ImGui::MenuItem("Scene design", nullptr, &_state->_showSceneDesign);

			ImGui::SeparatorText("Resources");

			ImGui::MenuItem("Archives", nullptr, &_state->_showArchives);
			ImGui::MenuItem("Graphics", nullptr, &_state->_showGraphics);
			ImGui::MenuItem("Animations", nullptr, &_state->_showAnimations);
			ImGui::MenuItem("Sounds", nullptr, &_state->_showSounds);
			ImGui::EndMenu();
		}
		ImGui::EndMainMenuBar();
	}

	showInfo();
	showArchives();
	showGraphics();
	showAnimations();
	showSounds();
	showSceneDesign();
}

void onImGuiCleanup() {
	if (_state) {
		cleanupSceneDesign();
		cleanupSounds();
		cleanupAnimations();
		cleanupGraphics();
		cleanupArchives();
	}

	delete _state;
	_state = nullptr;
}

} // namespace DT

} // namespace NGI
