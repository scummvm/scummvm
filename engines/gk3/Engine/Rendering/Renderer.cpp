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

#include "math/vector3d.h"
#include "gk3/Engine/Rendering/Renderer.h"

#include "common/algorithm.h"
#include "common/str.h"
#include "common/array.h"

#include "common/translation.h"

#include "gk3/Engine/ObjectModel/Actor.h"
#include "gk3/Engine/Assets/AssetManager.h"
#include "gk3/Engine/Rendering/BSP.h"
#include "gk3/Engine/Rendering/Camera.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Rendering/Graphics/GAPI.h"
#include "math/matrix4.h"
#include "gk3/Engine/Rendering/MeshRenderer.h"
#include "gk3/Engine/ObjectModel/RectTransform.h"
#include "gk3/Engine/Rendering/RenderTransforms.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Persistence/SaveManager.h"
#include "gk3/GK3/Scene/SceneManager.h"
#include "gk3/Engine/Rendering/ShaderCache.h"
#include "gk3/Engine/Rendering/Skybox.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/UI/UICanvas.h"
#include "gk3/Engine/UI/UIWidget.h"

#include "gk3/Engine/Rendering/Graphics/OpenGL/GAPI_OpenGL.h"

// Line
namespace GK3 {

static float line_vertices[] = {
	0.0f, 0.0f, 0.0f,
	1.0f, 1.0f, 1.0f};
static float line_colors[] = {
	1.0f, 1.0f, 1.0f, 1.0f,
	1.0f, 1.0f, 1.0f, 1.0f};
Mesh *line = nullptr;

// Axis
static float axis_vertices[] = {
	0.0f, 0.0f, 0.0f,
	5.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 0.0f,
	0.0f, 5.0f, 0.0f,
	0.0f, 0.0f, 0.0f,
	0.0f, 0.0f, 5.0f};
static float axis_colors[] = {
	1.0f, 0.0f, 0.0f, 1.0f,
	1.0f, 0.0f, 0.0f, 1.0f,
	0.0f, 1.0f, 0.0f, 1.0f,
	0.0f, 1.0f, 0.0f, 1.0f,
	0.0f, 0.0f, 1.0f, 1.0f,
	0.0f, 0.0f, 1.0f, 1.0f};
Mesh *axes = nullptr;

static float quad_vertices[] = {
	-0.5f,
	0.5f,
	0.0f, // upper-left
	0.5f,
	0.5f,
	0.0f, // upper-right
	0.5f,
	-0.5f,
	0.0f, // lower-right
	-0.5f,
	-0.5f,
	0.0f, // lower-left
};
static float quad_uvs[] = {
	0.0f, 0.0f, // upper-left
	1.0f, 0.0f, // upper-right
	1.0f, 1.0f, // lower-right
	0.0f, 1.0f  // lower-left
};
static unsigned short quad_indices[] = {
	0, 1, 2, // upper-right triangle
	2, 3, 0  // lower-left triangle
};
Mesh *quad = nullptr;

// UI Quad
static float ui_quad_vertices[] = {
	0.0f,
	1.0f,
	0.0f, // upper-left
	1.0f,
	1.0f,
	0.0f, // upper-right
	1.0f,
	0.0f,
	0.0f, // lower-right
	0.0f,
	0.0f,
	0.0f, // lower-left
};
static float ui_quad_uvs[] = {
	0.0f, 0.0f, // upper-left
	1.0f, 0.0f, // upper-right
	1.0f, 1.0f, // lower-right
	0.0f, 1.0f  // lower-left
};
Mesh *uiQuad = nullptr;

Renderer *gRenderer = nullptr;

Common::Error Renderer::Initialize() {
	// Create the game window (and the GL context, via ScummVM).
	Common::Error error = Window::Create();
	if (error.getCode() != Common::kNoError) {
		return error;
	}

	// Set which graphics API to use.
	if (!GAPI::Set<GAPI_OpenGL>()) {
		Shutdown();
		return Common::Error(Common::kUnknownError, Common::convertFromU32String(_("Failed to initialize OpenGL.")));
	}

	// Make sure the viewport is set to the full window size.
	GAPI::Get()->SetViewport(0, 0, Window::GetWidth(), Window::GetHeight());

// Graphics APIs are inconsistent with their conventions about whether view space should be left or right-handed.
// However, we can configure the graphics API to use whichever approach we prefer by altering their defaults.
#if VIEW_HAND == VIEW_LH
	GAPI::Get()->SetViewSpaceHandedness(GAPI::Handedness::LeftHand);
#else
	GAPI::Get()->SetViewSpaceHandedness(GAPI::Handedness::RightHand);
#endif

	// GK3 vertex data for models & BSP use a clockwise winding order.
	// However, note that *indexes* are counter-clockwise...but that doesn't seem to affect how the data is interpreted?
	GAPI::Get()->SetPolygonWindingOrder(GAPI::WindingOrder::Clockwise);

	// Load default shader.
	Shader *defaultShader = ShaderCache::LoadShader("Texture", "Uber", {"FEATURE_TEXTURING"});
	if (defaultShader == nullptr) {
		Shutdown();
		return Common::Error(Common::kNoGameDataFoundError, Common::convertFromU32String(_("Shader files are missing from gk3.dat.")));
	}
	Material::sDefaultShader = defaultShader;

	// Pre-load additional shaders.
	// One reason this is important is because GL commands can only run on the main thread.
	// Avoid dealing with background thread loading of shaders by loading them all up front.
	ShaderCache::LoadShader("LightmapTexture", "Uber", {"FEATURE_TEXTURING", "FEATURE_LIGHTMAPS"});
	ShaderCache::LoadShader("LitTexture", "Uber", {"FEATURE_TEXTURING", "FEATURE_LIGHTING"});
	ShaderCache::LoadShader("Skybox", "Uber", {"FEATURE_SKYBOX"});
	ShaderCache::LoadShader("TextColorReplace", "Uber", {"FEATURE_TEXTURING", "FEATURE_COLOR_REPLACE"});
	ShaderCache::LoadShader("PointsAsCircles", "Uber", {"FEATURE_TEXTURING", "FEATURE_DRAW_POINTS_AS_CIRCLES"});

	// Create simple shapes (useful for debugging/visualization).
	// Line
	{
		MeshDefinition meshDefinition(MeshUsage::Static, 2);
		meshDefinition.SetVertexLayout(VertexLayout::Packed);
		meshDefinition.ownsData = false; // vertex/index data are the static arrays above

		meshDefinition.AddVertexData(VertexAttribute::Position, line_vertices);
		meshDefinition.AddVertexData(VertexAttribute::Color, line_colors);

		line = new Mesh();
		Submesh *lineSubmesh = line->AddSubmesh(meshDefinition);
		lineSubmesh->SetRenderMode(RenderMode::Lines);
	}

	// Axes
	{
		MeshDefinition meshDefinition(MeshUsage::Static, 6);
		meshDefinition.SetVertexLayout(VertexLayout::Packed);
		meshDefinition.ownsData = false; // vertex/index data are the static arrays above

		meshDefinition.AddVertexData(VertexAttribute::Position, axis_vertices);
		meshDefinition.AddVertexData(VertexAttribute::Color, axis_colors);

		axes = new Mesh();
		Submesh *axesSubmesh = axes->AddSubmesh(meshDefinition);
		axesSubmesh->SetRenderMode(RenderMode::Lines);
	}

	// Quad
	{
		MeshDefinition meshDefinition(MeshUsage::Static, 4);
		meshDefinition.SetVertexLayout(VertexLayout::Packed);
		meshDefinition.ownsData = false; // vertex/index data are the static arrays above

		meshDefinition.AddVertexData(VertexAttribute::Position, quad_vertices);
		meshDefinition.AddVertexData(VertexAttribute::UV1, quad_uvs);
		meshDefinition.SetIndexData(6, quad_indices);

		quad = new Mesh();
		Submesh *quadSubmesh = quad->AddSubmesh(meshDefinition);
		quadSubmesh->SetRenderMode(RenderMode::Triangles);
	}

	// UI Quad
	{
		MeshDefinition meshDefinition(MeshUsage::Static, 4);
		meshDefinition.SetVertexLayout(VertexLayout::Packed);
		meshDefinition.ownsData = false; // vertex/index data are the static arrays above

		meshDefinition.AddVertexData(VertexAttribute::Position, ui_quad_vertices);
		meshDefinition.AddVertexData(VertexAttribute::UV1, ui_quad_uvs);
		meshDefinition.SetIndexData(6, quad_indices);

		uiQuad = new Mesh();
		Submesh *uiQuadSubmesh = uiQuad->AddSubmesh(meshDefinition);
		uiQuadSubmesh->SetRenderMode(RenderMode::Triangles);
	}

	// Do a single render here to make sure the window is cleared/empty.
	// Because this is so early in the engine init process, this will basically just set clear color and present.
	Render();

	// Load rendering prefs.
	mUseMipmaps = gSaveManager->GetPrefs()->GetBool(PREFS_HARDWARE_RENDERER, PREFS_MIPMAPS, true);
	mUseTrilinearFiltering = gSaveManager->GetPrefs()->GetBool(PREFS_HARDWARE_RENDERER, PREFS_TRILINEAR_FILTERING, true);

	return Common::kNoError;
}

void Renderer::Shutdown() {
	// Destroy GPU objects that are not owned by the asset system while the graphics API (and GL context) is still alive.
	// The simple shapes are created in Initialize and shared (via extern) with other files.
	delete line;
	line = nullptr;
	delete axes;
	axes = nullptr;
	delete quad;
	quad = nullptr;
	delete uiQuad;
	uiQuad = nullptr;

	// The shared white/black textures can outlive the GL context, so release their GPU copies here.
	Texture::GetWhite()->ReleaseGPUTexture();
	Texture::GetBlack()->ReleaseGPUTexture();

	if (GAPI::Get() != nullptr) {
		GAPI::Get()->Shutdown();
	}
	// The window itself belongs to ScummVM, so it isn't destroyed here.
}

void Renderer::Clear() {
	// Enable opaque rendering (no blend, write to & test depth buffer).
	// Do this BEFORE clear to avoid some glitchy graphics.
	GAPI::Get()->SetBlendEnabled(false);
	GAPI::Get()->SetDepthWriteEnabled(true);
	GAPI::Get()->SetDepthTestEnabled(true);

	// Clear color and depth buffers from last frame.
	GAPI::Get()->Clear(Color32::Black);
}

void Renderer::Render() {
	// Render camera-oriented stuff.
	Math::Matrix4 projectionMatrix;
	Math::Matrix4 viewMatrix;
	if (mCamera != nullptr) {
		{
			// We'll need the projection and view matrix for the camera a few times below.
			projectionMatrix = mCamera->GetProjectionMatrix();
			viewMatrix = mCamera->GetLookAtMatrix();
		}

		{
			// SKYBOX RENDERING
			// Draw the skybox first, which is just a little cube around the camera.
			// Don't write to depth mask, or else you can ONLY see skybox (b/c again, little cube).
			GAPI::Get()->SetDepthWriteEnabled(false);
			if (mSkybox != nullptr) {
				// To get the "infinite distance" skybox effect, we need to use a look-at
				// matrix that doesn't take the camera's position into account.
				Material::SetViewMatrix(mCamera->GetLookAtMatrixNoTranslate());
				Material::SetProjMatrix(projectionMatrix);
				mSkybox->Render();
			}
			GAPI::Get()->SetDepthWriteEnabled(true);
		}

		{
			// All opaque rendering uses alpha test and culls back faces.
			Material::UseAlphaTest(true);
			GAPI::Get()->SetPolygonCullMode(GAPI::CullMode::Back);

			// Set the view & projection matrices for normal 3D camera-oriented rendering.
			Material::SetViewMatrix(viewMatrix);
			Material::SetProjMatrix(projectionMatrix);

			// Render BSP before normal mesh renderers, since it has a tendency to completely cover most of the screen.
			// This can help reduce overdraw.
			if (mBSP != nullptr) {
				mBSP->RenderOpaque(mCamera->GetOwner()->GetPosition(), mCamera->GetOwner()->GetForward());
			}

			// Render opaque meshes (no particular order).
			// Sorting is probably not worthwhile b/c BSP likely mostly filled the z-buffer at this point.
			// And with the z-buffer, we can render opaque meshed correctly regardless of order.
			for (MeshRenderer *meshRenderer : mMeshRenderers) {
				meshRenderer->Render(true, false);
			}
		}

		{
			// For translucent rendering, we don't use alpha test.
			// We also don't want to cull polygons.
			Material::UseAlphaTest(false);
			GAPI::Get()->SetPolygonCullMode(GAPI::CullMode::None);

			GAPI::Get()->SetBlendEnabled(true);       // enable blending
			GAPI::Get()->SetDepthWriteEnabled(false); // don't write to depth buffer
			GAPI::Get()->SetDepthTestEnabled(true);   // do still test depth buffer

			// Currently, all translucent rendering in the world is lightmaps/shadows/decals. These work great with "Multiply" blend mode.
			// TODO: This seems like a bad global assumption to make, and perhaps the blend mode should be specified by the material.
			GAPI::Get()->SetBlendMode(GAPI::BlendMode::Multiply);

			// Render translucent BSP (only lightmaps currently).
			if (mBSP != nullptr) {
				mBSP->RenderTranslucent();
			}

			// Render all translucent meshes.
			// TODO: Probably about 99% of these meshes are opaque only; it seems a bit wasteful to iterate them again. But maybe it's OK?
			for (MeshRenderer *meshRenderer : mMeshRenderers) {
				meshRenderer->Render(false, true);
			}
		}
	}

	{
		// UI RENDERING (TRANSLUCENT)
		GAPI::Get()->SetBlendEnabled(true);       // enable blending
		GAPI::Get()->SetDepthWriteEnabled(false); // don't write to depth buffer
		GAPI::Get()->SetDepthTestEnabled(false);  // no depth test b/c UI draws over everything

		// UI uses proper alpha blending.
		GAPI::Get()->SetBlendMode(GAPI::BlendMode::AlphaBlend);

		// UI uses a view/proj setup for now - world space for UI maps to pixel size of screen.
		// Bottom-left corner of screen is origin, +x is right, +y is up.
		Material::SetViewMatrix(Math::Matrix4());
		Material::SetProjMatrix(RenderTransforms::MakeOrthoBottomLeft(static_cast<float>(Window::GetWidth()), static_cast<float>(Window::GetHeight())));

		// Render UI elements.
		// Any renderable UI element is contained within a Canvas.
		UICanvas::RenderCanvases();
	}

	{
		// OPAQUE DEBUG RENDERING
		// Switch back to opaque rendering for debug rendering.
		// Debug rendering happens after all else, so any previous function can ask for debug draws successfully.
		GAPI::Get()->SetBlendEnabled(false); // do opaque rendering

		// If depth test is enabled, debug visualizations will be obscured by geometry.
		// This is sometimes helpful, sometimes not...so toggle it on/off as needed.
		GAPI::Get()->SetDepthTestEnabled(!Debug::GetFlag("DrawDebugShapesOverGeometry"));

		// Gotta reset view/proj again...
		if (mCamera != nullptr) {
			Material::SetViewMatrix(viewMatrix);
			Material::SetProjMatrix(projectionMatrix);
		}

#if defined(_DEBUG)
		// Render an axis at the world origin.
		Debug::DrawAxes(Math::Vector3d());
#endif

		// Render debug elements.
		// Any debug commands from earlier are queued internally, and only drawn when this is called!
		Debug::Render();
	}
}

void Renderer::Present() {
	// Present to window.
	GAPI::Get()->Present();
}

void Renderer::AddMeshRenderer(MeshRenderer *mr) {
	mMeshRenderers.push_back(mr);
}

void Renderer::RemoveMeshRenderer(MeshRenderer *mr) {
	auto it = Common::find(mMeshRenderers.begin(), mMeshRenderers.end(), mr);
	if (it != mMeshRenderers.end()) {
		mMeshRenderers.erase(it);
	}
}

Texture *Renderer::LoadSceneTexture(const Common::String &name, AssetScope scope) {
	// Load texture per usual.
	Texture *texture = gAssetManager->LoadAsset<Texture>(name, scope);

	// A "scene" texture means it is rendered as part of the 3D game scene (as opposed to a 2D UI texture).
	// These textures look better if you apply mipmaps and filtering.
	if (texture != nullptr && texture->GetRenderType() != Texture::RenderType::AlphaTest) {
		texture->SetMipmaps(UseMipmaps());
		texture->SetFilterMode(UseTrilinearFiltering() ? Texture::FilterMode::Trilinear : Texture::FilterMode::Bilinear);
	}

	// For some reason, many transparent scene textures in GK3 (mostly foliage) have a single non-transparent pixel at (1, 0).
	// This pixel is obviously supposed to be transparent when rendered.
	if (texture != nullptr && texture->GetRenderType() == Texture::RenderType::AlphaTest) {
		if (texture->GetPixelColor(0, 0) == Color32::Magenta &&
			texture->GetPixelColor(2, 0) == Color32::Magenta &&
			texture->GetPixelColor(1, 1) == Color32::Magenta) {
			texture->SetPixelColor(1, 0, Color32::Magenta);
		}
	}
	return texture;
}

void Renderer::SetSkybox(Skybox *skybox) {
	mSkybox = skybox;
}

void Renderer::SetUseMipmaps(bool useMipmaps) {
	mUseMipmaps = useMipmaps;
	gSaveManager->GetPrefs()->Set(PREFS_HARDWARE_RENDERER, PREFS_MIPMAPS, mUseMipmaps);

	// Dynamically update loaded textures to use mipmaps.
	for (auto &entry : gAssetManager->GetAssets<Texture>()) {
		// The trick is that this map has both UI and scene textures. And we only want to modify *scene* textures.
		// We can look at the current filtering setting as an indicator.
		Texture *texture = entry._value;
		if (texture->GetFilterMode() != Texture::FilterMode::Point) {
			texture->SetMipmaps(mUseMipmaps);
		}
	}
}

void Renderer::SetUseTrilinearFiltering(bool useTrilinearFiltering) {
	mUseTrilinearFiltering = useTrilinearFiltering;
	gSaveManager->GetPrefs()->Set(PREFS_HARDWARE_RENDERER, PREFS_TRILINEAR_FILTERING, mUseTrilinearFiltering);

	// Dynamically update loaded textures to use trilinear filtering.
	for (auto &entry : gAssetManager->GetAssets<Texture>()) {
		// The trick is that this map has both UI and scene textures. And we only want to modify *scene* textures.
		// We can look at the current filtering setting as an indicator.
		Texture *texture = entry._value;
		if (texture->GetFilterMode() != Texture::FilterMode::Point) {
			texture->SetFilterMode(mUseTrilinearFiltering ? Texture::FilterMode::Trilinear : Texture::FilterMode::Bilinear);
		}
	}
}

void Renderer::OnResolutionChanged() {
	// Nothing to update until the graphics API is up.
	if (GAPI::Get() == nullptr) {
		return;
	}

	// Change the viewport to match the new width/height.
	// If you don't do this, the window size changes but the area rendered to doesn't change.
	GAPI::Get()->SetViewport(0, 0, Window::GetWidth(), Window::GetHeight());

	// Because some RectTransforms may rely on the window size, we need to dirty all root RectTransforms in the scene.
	Common::Array<UIWidget *> widgets;
	for (auto &actor : gSceneManager->GetActors()) {
		if (actor->GetTransform()->GetParent() == nullptr && actor->GetTransform()->IsA<RectTransform>()) {
			actor->GetTransform()->SetDirty();

			// Likewise, some UI widgets may rely on window size for positioning/presentation.
			// For example, a UILabel that is in a RectTransform that stretches to the window size.
			// Notify UI widgets that the window size has changed, so they should recalculate too.
			actor->GetComponents<UIWidget>(widgets, true);
			for (UIWidget *widget : widgets) {
				widget->SetDirty();
			}
		}
	}
}

Texture *Renderer::TakeScreenshotToTexture() {
	// The last frame can't be read back from the screen: once it was handed to ScummVM, the contents of the buffer it was drawn to are undefined.
	// Instead, draw the scene again (without presenting it) and read that back, which works the same on desktop OpenGL and OpenGL ES.
	// The next frame starts with a clear, so this has no effect on what is shown.
	GAPI::Get()->SetViewport(0, 0, Window::GetWidth(), Window::GetHeight());
	Clear();
	Render();

	// Create texture with window size.
	Texture *texture = new Texture(Window::GetWidth(), Window::GetHeight());

	// Get the screen pixels into the texture.
	GAPI::Get()->GetScreenPixels(Window::GetWidth(), Window::GetHeight(), texture->GetPixelData());

	// At least in OpenGL, the texture data is from bottom-left, but our texture class assumes top-left.
	// Flipping vertically resolves that.
	texture->FlipVertically();

	// The window's alpha channel isn't meaningful (UI blending leaves it with arbitrary values), so make the image opaque.
	if (texture->GetBytesPerPixel() == 4) {
		uint8_t *pixels = texture->GetPixelData();
		size_t pixelCount = static_cast<size_t>(texture->GetWidth()) * texture->GetHeight();
		for (size_t i = 0; i < pixelCount; ++i) {
			pixels[i * 4 + 3] = 255;
		}
	}
	return texture;
}

} // namespace GK3
