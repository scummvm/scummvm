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

#include "gk3/Engine/Tools/Tools.h"

#include "common/scummsys.h"
#include "common/debug-channels.h"
#include "common/events.h"
#include "common/keyboard.h"
#include "common/system.h"
#ifdef USE_IMGUI
#include "backends/imgui/imgui.h"
#endif

#include "gk3/debug.h"
#include "gk3/Engine/Math/MathUtil.h"
#include "gk3/Engine/Input/InputManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Rendering/Window.h"

#ifdef USE_IMGUI
#include "gk3/Engine/Tools/AssetsTool.h"
#include "gk3/Engine/Tools/HierarchyTool.h"
#include "gk3/Engine/Tools/MainMenuTool.h"
#include "gk3/Engine/Tools/RaycastTool.h"
#include "gk3/Engine/Tools/SettingsTool.h"
#endif

namespace GK3 {

namespace {
// Are tools active globally?
bool toolsActive = false;

#ifdef USE_IMGUI
// Have tools been registered with ScummVM's imgui?
bool toolsInitialized = false;

// Do we want to render the main menu?
// Usually true, but not if we're showing a tool in isolation.
bool renderMainMenu = true;

// Did tools render in the previous imgui frame?
bool toolsRenderedLastFrame = false;

// Individual tools.
MainMenuTool mainMenu;
HierarchyTool hierarchy;
AssetsTool assets;
RaycastTool raycasts;
SettingsTool settings;

// The scale tools are currently rendered at. Zero until first calculated.
float toolsScale = 0.0f;

void RefreshScale() {
	// IMGUI's default font and style look right up to around 1080p. Above that, scale up by whole multiples.
	float scale = MAX(floorf(Window::GetHeight() / 1080.0f), 1.0f);
	if (MathUtil::AreEqual(scale, toolsScale)) {
		return;
	}

	// ScummVM's imgui uses dynamic fonts, so scaling the font is just a style factor (no atlas rebuild).
	// Sizes (paddings, spacings, etc.) are scaled relative to what they currently are.
	ImGuiStyle &style = ImGui::GetStyle();
	style.FontScaleMain = scale;
	style.ScaleAllSizes(scale / MAX(toolsScale, 1.0f));
	toolsScale = scale;
}

void OnImGuiInit() {
	// ScummVM creates the imgui context and backends. Scale is recalculated for the new context.
	toolsScale = 0.0f;
}

// Called by ScummVM's graphics backend between ImGui::NewFrame() and ImGui::Render(), on each screen update.
void OnImGuiRender() {
	ImGuiIO &io = ImGui::GetIO();

	// Handle disabling tools if an isolated tool window (such as settings) was closed.
	// This callback runs before ImGui::Render, so IMGUI's metrics are from the previous frame; only check them if tools rendered then.
	// IMGUI tracks active window count. Note that this is still 1 when nothing is showing (the implicit debug window).
	if (toolsActive && toolsRenderedLastFrame && io.MetricsActiveWindows == 1) {
		toolsActive = false;
	}
	toolsRenderedLastFrame = toolsActive;

	if (!toolsActive) {
		io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange | ImGuiConfigFlags_NoMouse;
		io.MouseDrawCursor = false;
		return;
	}
	io.ConfigFlags &= ~(ImGuiConfigFlags_NoMouseCursorChange | ImGuiConfigFlags_NoMouse);
	io.MouseDrawCursor = true;

	RefreshScale();

	// Render the main menu, which grants access to all other tools.
	// We usually DO want to render this, but not if we're rendering a specific tool in isolation.
	if (renderMainMenu) {
		mainMenu.Render();
	}

	// Render specific tools based on whether they are active.
	hierarchy.Render(mainMenu.hierarchyToolActive);
	assets.Render(mainMenu.assetsToolActive);
	raycasts.Render(mainMenu.raycastToolActive);
	settings.Render(mainMenu.settingsToolActive);
}

void OnImGuiCleanup() {
}
#endif
} // namespace

void Tools::Init() {
#ifdef USE_IMGUI
	if (Available() && !toolsInitialized) {
		// The imgui context and backends are owned by ScummVM; we just provide the per-frame callbacks.
		ImGuiCallbacks callbacks;
		callbacks.init = OnImGuiInit;
		callbacks.render = OnImGuiRender;
		callbacks.cleanup = OnImGuiCleanup;
		g_system->setImGuiCallbacks(callbacks);
		toolsInitialized = true;
	}
#endif
}

void Tools::Shutdown() {
	// Tools start out inactive on every engine run.
	toolsActive = false;

#ifdef USE_IMGUI
	if (toolsInitialized) {
		g_system->setImGuiCallbacks(ImGuiCallbacks());
		toolsInitialized = false;
	}

	// Forget UI state, including selections that point at actors and assets that are now gone.
	renderMainMenu = true;
	toolsRenderedLastFrame = false;
	toolsScale = 0.0f;
	mainMenu = MainMenuTool();
	hierarchy = HierarchyTool();
	assets = AssetsTool();
	RaycastTool::ResetState();
#endif
}

bool Tools::Available() {
#ifdef USE_IMGUI
	return DebugMan.isDebugChannelEnabled(GK3::kDebugTools);
#else
	return false;
#endif
}

void Tools::Update() {
	// Toggle tools with Tab key.
	if (Available() && gInputManager->IsKeyLeadingEdge(Common::KEYCODE_TAB)) {
		SetActive(!Active());
	}
}

void Tools::Render() {
	// Render construction mode.
	// The imgui tool windows themselves are drawn by ScummVM's graphics backend (OnImGuiRender) during updateScreen().
	// TODO: This is *kind of* not the right spot for this, since tools render *after* debug drawing stuff.
	// TODO: So any Debug::Draw* calls will be one frame late. But maybe that's no big deal?
	if (toolsActive) {
		Scene *scene = gSceneManager->GetScene();
		if (scene != nullptr) {
			scene->GetConstruction().Render();
		}
	}
}

void Tools::SetActive(bool active) {
	toolsActive = active && Available();

#ifdef USE_IMGUI
	// If tools are activated via normal means, make sure main menu always renders.
	renderMainMenu = true;
#endif
}

bool Tools::Active() {
	return toolsActive;
}

bool Tools::EatingMouseInputs() {
#ifdef USE_IMGUI
	return toolsActive && ImGui::GetIO().WantCaptureMouse;
#else
	return false;
#endif
}

bool Tools::EatingKeyboardInputs() {
#ifdef USE_IMGUI
	return toolsActive && ImGui::GetIO().WantCaptureKeyboard;
#else
	return false;
#endif
}

void Tools::ShowSettings() {
	// Show settings in isolation. This means:
	// 1) Tools are active.
	// 2) But don't show the main menu - we only want settings.
	// 3) Show the settings tool.
#ifdef USE_IMGUI
	if (!Available()) {
		return;
	}
	toolsActive = true;
	renderMainMenu = false;
	mainMenu.settingsToolActive = true;
#endif
}

float Tools::GetScale() {
#ifdef USE_IMGUI
	return MAX(toolsScale, 1.0f);
#else
	return 1.0f;
#endif
}

} // namespace GK3
