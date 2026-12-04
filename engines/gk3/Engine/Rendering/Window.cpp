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

#include "gk3/Engine/Rendering/Window.h"

#include "common/system.h"
#include "common/textconsole.h"
#include "common/translation.h"
#include "engines/util.h"
#include "graphics/opengl/context.h"

#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/Engine/Rendering/Renderer.h"

namespace GK3 {

namespace Window {
// Default window width & height, if no other preference is specified.
const int kDefaultWidth = 1280;
const int kDefaultHeight = 960;

// Size of the drawable area, in pixels.
Resolution currentResolution;

void ReadSizeFromSystem() {
	currentResolution.width = static_cast<uint32_t>(g_system->getWidth());
	currentResolution.height = static_cast<uint32_t>(g_system->getHeight());
}
} // namespace Window

Common::Error Window::CheckSupport() {
	// ScummVM needs to be able to give us an OpenGL (or OpenGL ES) context with shaders.
	if (!g_system->hasFeature(OSystem::kFeatureOpenGLForGame) || !g_system->hasFeature(OSystem::kFeatureShadersForGame)) {
		warning("This ScummVM build/backend does not support OpenGL for 3D games");
		return Common::Error(Common::kUnknownError, Common::convertFromU32String(_("Gabriel Knight 3 needs OpenGL with shader support, which this ScummVM build or graphics backend does not provide.")));
	}
	return Common::kNoError;
}

Common::Error Window::Create() {
	Common::Error error = CheckSupport();
	if (error.getCode() != Common::kNoError) {
		return error;
	}

	// Determine desired window size. This is just the initial size - the user can resize the window afterwards.
	int width = gSaveManager->GetPrefs()->GetInt(PREFS_ENGINE, PREF_SCREEN_WIDTH, kDefaultWidth);
	int height = gSaveManager->GetPrefs()->GetInt(PREFS_ENGINE, PREF_SCREEN_HEIGHT, kDefaultHeight);

	// Create the window and GL context.
	initGraphics3d(width, height);

	// Whatever context ScummVM gave us (desktop OpenGL 2.1+ or OpenGL ES 2.0+) is fine, as long as it can run shaders.
	if (!OpenGLContext.enginesShadersSupported) {
		warning("The OpenGL context doesn't support shaders (context type %d, GLSL %d)", static_cast<int>(OpenGLContext.type), OpenGLContext.glslVersion);
		return Common::Error(Common::kUnknownError, Common::convertFromU32String(_("Gabriel Knight 3 needs an OpenGL context with shader support (OpenGL 2.1 or OpenGL ES 2.0, or newer).")));
	}

	ReadSizeFromSystem();
	return Common::kNoError;
}

bool Window::IsFullscreen() {
	return g_system->getFeatureState(OSystem::kFeatureFullscreenMode);
}

const Window::Resolution &Window::GetResolution() {
	return currentResolution;
}

void Window::OnScreenChanged() {
	// ScummVM can send this event without the size actually changing (e.g. moving between displays).
	Resolution oldResolution = currentResolution;
	ReadSizeFromSystem();
	if (oldResolution.width == currentResolution.width && oldResolution.height == currentResolution.height) {
		return;
	}

	// Remember the windowed size, so the next launch starts at the same size.
	if (!IsFullscreen()) {
		gSaveManager->GetPrefs()->Set(PREFS_ENGINE, PREF_SCREEN_WIDTH, static_cast<int>(currentResolution.width));
		gSaveManager->GetPrefs()->Set(PREFS_ENGINE, PREF_SCREEN_HEIGHT, static_cast<int>(currentResolution.height));
	}

	// Renderer needs to know about the change, so viewport/UI layout can be updated.
	gRenderer->OnResolutionChanged();
}

} // namespace GK3
