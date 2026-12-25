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

// Manages rendering system state, as well as high level rendering pipeline.
// Actual rendering commands are delegated to the underlying "graphics API" (GAPI) implementation.
//
#ifndef GK3_ENGINE_RENDERING_RENDERER_H
#define GK3_ENGINE_RENDERING_RENDERER_H

#include "common/array.h"

#include "common/error.h"

#include "gk3/Engine/Assets/Asset.h"
#include "gk3/Engine/Rendering/Window.h"

namespace GK3 {

class BSP;
class Camera;
class MeshRenderer;
class Model;
class Shader;
class Skybox;
class Texture;

class Renderer {
public:
	// On failure, everything created so far is released again.
	Common::Error Initialize();
	void Shutdown();

	void Clear();
	void Render();
	void Present();

	void SetCamera(Camera *camera) { mCamera = camera; }
	Camera *GetCamera() const { return mCamera; }

	void AddMeshRenderer(MeshRenderer *mc);
	void RemoveMeshRenderer(MeshRenderer *mc);

	void SetBSP(BSP *bsp) { mBSP = bsp; }
	BSP *GetBSP() const { return mBSP; }

	Texture *LoadSceneTexture(const Common::String &name, AssetScope scope = AssetScope::Global);

	void SetSkybox(Skybox *skybox);

	void SetUseMipmaps(bool useMipmaps);
	void SetUseTrilinearFiltering(bool useTrilinearFiltering);
	bool UseMipmaps() const { return mUseMipmaps; }
	bool UseTrilinearFiltering() const { return mUseTrilinearFiltering; }

	// Called (by Window) when the size of the window's drawable area changed.
	// Updates the viewport and anything in the UI that depends on the window size.
	void OnResolutionChanged();

	// Renders the scene again (without presenting it) and returns what was drawn, for save thumbnails.
	// The caller owns the texture.
	Texture *TakeScreenshotToTexture();

private:
	// Our camera in the scene - we currently only support one.
	Camera *mCamera = nullptr;

	// List of mesh components to render.
	Common::Array<MeshRenderer *> mMeshRenderers;

	// A BSP to render.
	BSP *mBSP = nullptr;

	// A skybox to render.
	Skybox *mSkybox = nullptr;

	// Global texture settings.
	bool mUseMipmaps = true;
	bool mUseTrilinearFiltering = true;
};

extern Renderer *gRenderer;

} // namespace GK3

#endif
