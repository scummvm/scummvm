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

#include "gk3/Engine/Math/MathUtil.h"
#include "math/aabb.h"
#include "math/ray.h"
#include "math/matrix4.h"
#include "math/vector4d.h"
#include "gk3/Engine/Rendering/BSP.h"

#include "common/memstream.h"

#include "gk3/Engine/IO/StreamUtil.h"
#include "gk3/Engine/Rendering/BSPActor.h"
#include "gk3/Engine/Rendering/BSPLightmap.h"
#include "gk3/Engine/Debug.h"
#include "gk3/Engine/Tools/RaycastTool.h"
#include "gk3/Engine/Rendering/Renderer.h"
#include "gk3/Engine/Reports/ReportManager.h"
#include "gk3/Engine/Rendering/Shader.h"
#include "gk3/Engine/Rendering/ShaderCache.h"
#include "gk3/Engine/Util/StringUtil.h"
#include "gk3/Engine/Rendering/Texture.h"
#include "gk3/Engine/Primitives/Triangle.h"
#include "math/vector2d.h"
#include "math/vector3d.h"

namespace GK3 {

void BSPSurface::Activate(const Material &material) {
	// Activate texture to use for diffuse color.
	if (texture != nullptr) {
		texture->Activate(0);
	} else {
		Texture::Deactivate(0);
	}

	// Activate lightmap texture and multiplier.
	if ((flags & BSPSurface::kIgnoreLightmapFlag) != 0 ||
		(flags & BSPSurface::kShadowTextureFlag) != 0) {
		// Some surfaces ignore lightmaps.
		// Just use "plain white" and multiplier of 1 to effectively "do nothing" in lightmap calcs.
		Texture::GetWhite()->Activate(1);
		material.GetShader()->SetUniformFloat("uLightmapMultiplier", 1.0f);
	} else {
		// This surface DOES use lightmaps, so activate it!
		// GK3 also implements a feature called "2x Lighting" - basically, just double lightmap colors to make the scene look brighter!
		if (lightmapTexture != nullptr) {
			lightmapTexture->Activate(1);
		}
		material.GetShader()->SetUniformFloat("uLightmapMultiplier", 2.0f);
	}

	// Lightmap scale/offsets are used in shaders to calculate proper lightmap UVs.
	Math::Vector4d lightmapUvScaleOffset(lightmapUvScale.getX(),
										 lightmapUvScale.getY(),
										 lightmapUvOffset.getX(),
										 lightmapUvOffset.getY());
	material.GetShader()->SetUniformVector4("uLightmapScaleOffset", lightmapUvScaleOffset);
}

TYPEINFO_INIT(BSP, Asset, GENERATE_TYPE_ID) {
}

void BSP::Load(AssetData &data) {
	ParseFromData(data.bytes.get(), data.length);

	// Use lightmap shader for BSP rendering.
	mMaterial.SetShader(ShaderCache::GetShader("LightmapTexture"));
}

BSPActor *BSP::CreateBSPActor(const Common::String &objectName) {
	// Find index for object name or fail.
	uint32_t objectIndex = GetObjectIndex(objectName);
	if (objectIndex == UINT32_MAX) {
		gReportManager->Log("Error", Common::String::format("Error: scene '%s' does not have a scene model of name '%s'", "", objectName.c_str()));
		return nullptr;
	}

	// Find all surfaces/polygons for this object.
	Common::Array<BSPSurface *> surfaces;
	Common::Array<BSPPolygon *> polygons;
	for (size_t surfaceIndex = 0; surfaceIndex < mSurfaces.size(); ++surfaceIndex) {
		if (mSurfaces[surfaceIndex].objectIndex == objectIndex) {
			surfaces.push_back(&mSurfaces[surfaceIndex]);

			for (size_t polygonIndex = 0; polygonIndex < mPolygons.size(); ++polygonIndex) {
				if (mPolygons[polygonIndex].surfaceIndex == surfaceIndex) {
					polygons.push_back(&mPolygons[polygonIndex]);
				}
			}
		}
	}

	// Based on object polygons, calculate an AABB and a facing direction for the object.
	Math::Vector3d zero;
	Math::AABB aabb(zero, zero);
	Math::Vector3d cumulativeFacingDir = Math::Vector3d();
	if (!polygons.empty()) {
		// Create initial AABB using the first vertex of the first polygon.
		int firstVertexIndexOffset = polygons[0]->vertexIndexOffset;
		aabb = Math::AABB(mVertices[mVertexIndices[firstVertexIndexOffset]], mVertices[mVertexIndices[firstVertexIndexOffset]]);

		// Iterate to continue populating the AABB and calculating the average facing direction.
		for (BSPPolygon *polygon : polygons) {
			int start = polygon->vertexIndexOffset;
			int end = start + polygon->vertexIndexCount;
			for (int k = start; k < end; k++) {
				aabb.expand(mVertices[mVertexIndices[k]]);
			}

			// If there are enough vertices, calculate a facing direction for this polygon.
			// Add it to the cumulative facing direction so we can calculate an average later.
			if (polygon->vertexIndexCount > 2) {
				cumulativeFacingDir += Triangle::GetNormal(mVertices[mVertexIndices[start]], mVertices[mVertexIndices[start + 1]], mVertices[mVertexIndices[start + 2]]);
			}
		}
	}

	// Create the actor from the set of surfaces/polygons.
	BSPActor *actor = new BSPActor(this, objectName, surfaces, polygons);

	// Assign AABB.
	actor->SetAABB(aabb);

	// Set the actor's rotation based on the average facing direction of the polygons.
	// This isn't perfect, but it does give a good result particularly for boxy objects (posters, paintings, panels, etc).
	if (!MathUtil::AreEqual(cumulativeFacingDir, Math::Vector3d()) && !polygons.empty()) {
		actor->SetHeading(Heading::FromDirection(cumulativeFacingDir / polygons.size()));
		// Debug::DrawLine(aabb.GetCenter(), aabb.GetCenter() + actor->GetForward() * 10.0f, Color32::Magenta, 30.0f);
	}

	// Position actor at center of BSP object position.
	actor->SetPosition(GetPosition(objectName));
	return actor;
}

bool BSP::RaycastNearest(const Math::Ray &ray, RaycastHit &outHitInfo, bool forWalk) {
	// Values for tracking closest found hit.
	outHitInfo.t = MathUtil::kFloatMax;
	Common::String *closest = nullptr;

	// Iterate polygons and check each one for intersection with the ray.
	// We must iterate ALL polygons (can't stop at first hit) in case a subsequent polygon is nearer to the start of the ray.
	for (BSPPolygon &polygon : mPolygons) {
		// Ignore polygons that are part of non-interactive surfaces.
		BSPSurface &surface = mSurfaces[polygon.surfaceIndex];
		if (surface.interactive || (forWalk && surface.walkHitTest)) {
			// Do the raycast against the polygon.
			RaycastHit hitInfo;
			if (RaycastPolygon(ray, &polygon, hitInfo)) {
				hitInfo.name = mObjectNames[surface.objectIndex];
				RaycastTool::LogRaycastHit(hitInfo);

				// Is it closer than any other polygon so far? Then it's our nearest hit.
				if (hitInfo.t < outHitInfo.t) {
					// Save closest distance.
					outHitInfo.t = hitInfo.t;

					// Track name of closest object hit.
					closest = &mObjectNames[surface.objectIndex];
				}
			}
		}
	}

	// If no closest object was found, no hits occurred. Early out.
	if (closest == nullptr) {
		return false;
	}

	// Otherwise, fill in out hit info and return.
	outHitInfo.name = *closest;
	return true;
}

bool BSP::RaycastPolygon(const Math::Ray &ray, const BSPPolygon *polygon, RaycastHit &outHitInfo) {
	// BSP polygons are made up of "triangle fans", so the first vertex is shared by all triangles in the polygon.
	Math::Vector3d p0 = mVertices[mVertexIndices[polygon->vertexIndexOffset]];

	// Check the ray against all triangles that make up this polygon.
	for (int i = 1; i < polygon->vertexIndexCount - 1; i++) {
		Math::Vector3d p1 = mVertices[mVertexIndices[polygon->vertexIndexOffset + i]];
		Math::Vector3d p2 = mVertices[mVertexIndices[polygon->vertexIndexOffset + i + 1]];

		// If the ray hits the backside of the polygon, it is not a valid hit - must hit the front side.
		// We can ensure the ray and triangle are facing towards one another using dot product.
		if (Math::Vector3d::dotProduct(ray.getDirection(), Triangle::GetNormal(p0, p1, p2)) < 0.0f) {
			// See if the ray intersects the triangle.
			float u = 0.0f;
			float v = 0.0f;
			if (Intersect::TestRayTriangle(ray, p0, p1, p2, outHitInfo.t, u, v)) {
				// The ray definitely hit this polygon. But if this is a hit test, we need to do more work!
				if (mSurfaces[polygon->surfaceIndex].hitTest && mSurfaces[polygon->surfaceIndex].texture->GetRenderType() != Texture::RenderType::Opaque) {
					// When we did the Ray/Triangle intersection test, we also calculated the barycentric coordinates as a byproduct of that test.
					// We can use those here to calculate the UV coordinates associated with the ray hit point.
					Math::Vector2d uv0 = mUVs[mVertexIndices[polygon->vertexIndexOffset]];
					Math::Vector2d uv1 = mUVs[mVertexIndices[polygon->vertexIndexOffset + i]];
					Math::Vector2d uv2 = mUVs[mVertexIndices[polygon->vertexIndexOffset + i + 1]];

					// TODO: This math doesn't totally make sense to me, and I think it needs more scrutinizing.
					// TODO: Why do u/v/w not correlate to uv0/uv1/uv2 here? Why do we need to negate and flop the UVs?
					Math::Vector2d pointUV = uv1 * u + uv2 * v + uv0 * (1.0f - u - v);
					pointUV.setY(-pointUV.getY());
					pointUV.setY(1.0f - pointUV.getY());

					// We got the UV, convert that into a specific pixel color from this polygon's surface texture.
					Math::Vector2d pixelPos(pointUV.getX() * mSurfaces[polygon->surfaceIndex].texture->GetWidth(),
											pointUV.getY() * mSurfaces[polygon->surfaceIndex].texture->GetHeight());
					bool pixelTransparent = mSurfaces[polygon->surfaceIndex].texture->IsPixelTransparent(pixelPos.getX(), pixelPos.getY());

					// If the color is transparent, this doesn't count as a hit - the ray "goes through" the transparent area.
					// But if at all opaque, we count this as a hit.
					if (!pixelTransparent) {
						return true;
					}
				} else {
					// This is not a hit test object, so our lives are easier. Just return that we hit it!
					return true;
				}
			}
		}
	}

	// The ray did not intersect any triangle in this polygon.
	return false;
}

void BSP::SetFloorObjectName(const Common::String &floorObjectName) {
	mFloorObjectIndex = GetObjectIndex(floorObjectName);

	// Flag all surfaces for this object to be walk hit tests.
	for (BSPSurface &surface : mSurfaces) {
		if (surface.objectIndex == mFloorObjectIndex) {
			surface.walkHitTest = true;
		}
	}
}

bool BSP::GetFloorInfo(const Math::Vector3d &position, float &outHeight, Texture *&outTexture) {
	// Didn't hit anything by default.
	outHeight = 0.0f;
	outTexture = nullptr;

	// No floor was defined - early out.
	if (mFloorObjectIndex == UINT32_MAX) {
		return false;
	}

	// Calculate ray origin using passed position, but really high in the air!
	Math::Vector3d rayOrigin = position;
	rayOrigin.y() = 10000.0f;

	// Create ray with origin high in the sky and pointing straight down.
	Math::Ray ray(rayOrigin, -MathUtil::Vector3UnitY());

	// Iterate polygons.
	float nearestT = MathUtil::kFloatMax;
	for (auto &polygon : mPolygons) {
		// Only consider polygons that are part of the floor object.
		BSPSurface &surface = mSurfaces[polygon.surfaceIndex];
		if (surface.objectIndex != mFloorObjectIndex) {
			continue;
		}

		// See if ray intersects any triangles in this polygon.
		Math::Vector3d p0 = mVertices[mVertexIndices[polygon.vertexIndexOffset]];
		for (int i = 1; i < polygon.vertexIndexCount - 1; i++) {
			Math::Vector3d p1 = mVertices[mVertexIndices[polygon.vertexIndexOffset + i]];
			Math::Vector3d p2 = mVertices[mVertexIndices[polygon.vertexIndexOffset + i + 1]];
			float t = 0.0f;
			if (Intersect::TestRayTriangle(ray, p0, p1, p2, t) && t < nearestT) {
				nearestT = t;
				outHeight = PrimitiveUtil::GetPoint(ray, t).y();
				outTexture = surface.texture;
			}
		}
	}

	// Return whether we hit anything.
	return nearestT != MathUtil::kFloatMax;
}

void BSP::SetVisible(const Common::String &objectName, bool visible) {
	// Find index of the object name.
	uint32_t index = GetObjectIndex(objectName);
	if (index == UINT32_MAX) {
		return;
	}

	// All surfaces belonging to this object will be hidden.
	for (auto &surface : mSurfaces) {
		if (surface.objectIndex == index) {
			surface.visible = visible;
		}
	}
}

void BSP::SetTexture(const Common::String &objectName, Texture *texture) {
	// Find index of the object name.
	uint32_t index = GetObjectIndex(objectName);
	if (index == UINT32_MAX) {
		return;
	}

	// All surfaces belonging to this object will be hidden.
	for (auto &surface : mSurfaces) {
		if (surface.objectIndex == index) {
			surface.texture = texture;
		}
	}
}

void BSP::SetHitTest(const Common::String &objectName, bool isHitTest) {
	// Find index of the object name.
	uint32_t index = GetObjectIndex(objectName);
	if (index == UINT32_MAX) {
		return;
	}

	// All surfaces belonging to this object will be hidden.
	for (auto &surface : mSurfaces) {
		if (surface.objectIndex == index) {
			surface.hitTest = isHitTest;
		}
	}
}

bool BSP::Exists(const Common::String &objectName) const {
	return GetObjectIndex(objectName) != UINT32_MAX;
}

bool BSP::IsVisible(const Common::String &objectName) const {
	// Find index of the object name.
	uint32_t index = GetObjectIndex(objectName);
	if (index == UINT32_MAX) {
		return false;
	}

	// Find any surface belonging to this object and see if it is visible.
	for (auto &surface : mSurfaces) {
		if (surface.objectIndex == index) {
			return surface.visible;
		}
	}

	// Worst case, no surfaces belong to this object. Must not be visible then!
	return false;
}

Math::Vector3d BSP::GetPosition(const Common::String &objectName) const {
	// Find index of the object name.
	uint32_t objectIndex = GetObjectIndex(objectName);

	// TODO: Maybe we should return true/false with an out parameter?
	if (objectIndex == UINT32_MAX) {
		return Math::Vector3d();
	}

	// Find all surfaces that belong to this object and sum their positions.
	Math::Vector3d pos = Math::Vector3d();
	int vertexCount = 0;
	for (size_t i = 0; i < mSurfaces.size(); i++) {
		if (mSurfaces[i].objectIndex == objectIndex) {
			for (size_t j = 0; j < mPolygons.size(); j++) {
				if (mPolygons[j].surfaceIndex == i) {
					int start = mPolygons[j].vertexIndexOffset;
					int end = start + mPolygons[j].vertexIndexCount;

					for (int k = start; k < end; k++) {
						pos += mVertices[mVertexIndices[k]];
						++vertexCount;
					}
				}
			}
		}
	}

	// An object with no polygons has no position.
	if (vertexCount == 0) {
		return Math::Vector3d();
	}

	// Get average position.
	return pos / static_cast<float>(vertexCount);
}

void BSP::ApplyLightmap(const BSPLightmap &lightmap) {
	// Apply lightmap textures to each surface.
	const Common::Array<Texture *> &lightmapTextures = lightmap.GetLightmapTextures();
	for (size_t i = 0; i < mSurfaces.size(); ++i) {
		mSurfaces[i].lightmapTexture = i < lightmapTextures.size() ? lightmapTextures[i] : nullptr;
	}

	// Update light colors now that lightmap textures are populated.
	for (auto &light : mLights) {
		if (mSurfaces[light.surfaceIndex].lightmapTexture != nullptr) {
			int width = mSurfaces[light.surfaceIndex].lightmapTexture->GetWidth();
			int height = mSurfaces[light.surfaceIndex].lightmapTexture->GetHeight();

			// Use a single center point to calculate the color?
			// light.color = mSurfaces[light.surfaceIndex].lightmapTexture->GetPixelColor(width / 2, height / 2);

			// Or sum and average all pixels in the lightmap?
			Math::Vector3d sums;
			for (int i = 0; i < width; ++i) {
				for (int j = 0; j < height; ++j) {
					Color32 color = mSurfaces[light.surfaceIndex].lightmapTexture->GetPixelColor(i, j);
					sums.x() += color.r;
					sums.y() += color.g;
					sums.z() += color.b;
				}
			}
			sums /= static_cast<float>(width * height);
			light.color = Color32(static_cast<int>(sums.x()), static_cast<int>(sums.y()), static_cast<int>(sums.z()));
		}
	}
}

void BSP::DebugDrawAmbientLights(const Math::Vector3d &position) {
	// Visualized what BSP ambient lights affect an object at a given position.
	for (auto &light : mLights) {
		float distSq = (position - light.position).getSquareMagnitude();
		float radiusSq = light.radius * light.radius;
		if (distSq <= radiusSq) {
			Debug::DrawSphere(light.position, light.radius, light.color);
		}
	}
}

Color32 BSP::CalculateAmbientLightColor(const Math::Vector3d &position) {
	// TODO: Unclear if this logic is right - may need more work.
	//  For each ambient light, see if the position lands inside the light's "sphere of influence."
	Color32 color = Color32::Black;
	for (auto &light : mLights) {
		float distSq = (position - light.position).getSquareMagnitude();
		float radiusSq = light.radius * light.radius;
		if (distSq <= radiusSq) {
			// If so, this ambient color contributes to the result, based on how close to center of sphere we are.
			color += Color32::Lerp(light.color, Color32::Black, distSq / radiusSq);
		}
	}
	return color;

	/*
	Math::Vector3d sum;
	int count = 0;
	for(auto& light : mLights)
	{
		float distSq = (position - light.position).getSquareMagnitude();
		float radiusSq = light.radius * light.radius;
		if(distSq <= radiusSq)
		{
			// If so, this ambient color contributes to the result, based on how close to center of sphere we are.
			Color32 color = Color32::Lerp(light.color, Color32::Black, distSq / radiusSq);
			sum.x += color.GetR() * color.GetR();
			sum.y += color.GetG() * color.GetG();
			sum.z += color.GetB() * color.GetB();
			count++;
		}
	}

	return Color32(static_cast<int>(sqrtf(sum.x / count)),
				   static_cast<int>(sqrtf(sum.y / count)),
				   static_cast<int>(sqrtf(sum.z / count)));
	*/
}

void BSP::RenderOpaque(const Math::Vector3d &cameraPosition, const Math::Vector3d &cameraDirection) {
	// Activate material for rendering.
	mMaterial.Activate(Math::Matrix4());

#if defined(USE_TRUE_BSP_RENDERING)
	// NORMAL BSP RENDERING
	// Process the tree and nodes to only render what's in front of the camera.
	// Seems like it'd be quite efficient...BUT modern graphics hardware is actually quite bad at this, due to the number of draw calls!
	RenderTree(mNodes[mRootNodeIndex], cameraPosition, cameraDirection);
#else
	// ALTERNATIVE BSP RENDERING
	// Just render every surface lol.
	// Surprisingly more efficient than "correct" BSP rendering, since it's fewer draw calls.
	for (BSPSurface &surface : mSurfaces) {
		if (!surface.visible) {
			continue;
		}
		if (surface.IsTranslucent()) {
			continue;
		}

		// Activate
		surface.Activate(mMaterial);

		// Draw
		for (auto &polygon : surface.polygons) {
			mVertexArray.DrawTriangleFans(polygon.vertexIndexOffset, polygon.vertexIndexCount);
		}
	}
#endif
}

void BSP::RenderTranslucent() {
	// Activate material for rendering.
	mMaterial.Activate(Math::Matrix4());

#if defined(USE_TRUE_BSP_RENDERING)
	BSPPolygon *polygon = mAlphaPolygons;
	while (polygon != nullptr) {
		RenderPolygon(*polygon, true);
		polygon = polygon->next;
	}
	mAlphaPolygons = nullptr;
#else
	for (auto &surface : mSurfaces) {
		if (!surface.visible) {
			continue;
		}
		if (!surface.IsTranslucent()) {
			continue;
		}

		// Activate
		surface.Activate(mMaterial);

		// Draw
		for (auto &polygon : surface.polygons) {
			mVertexArray.DrawTriangleFans(polygon.vertexIndexOffset, polygon.vertexIndexCount);
		}
	}
#endif
}

void BSP::OnPersist(PersistState &ps) {
	// The only mutable state in BSP is the surfaces.
	ps.Xfer(mSurfaces, true);
}

uint32_t BSP::GetObjectIndex(const Common::String &objectName) const {
	// Even though there could be "size_t" elements in an array, the BSP file format only supports "uint32_t" elements.
	for (size_t i = 0; i < mObjectNames.size(); i++) {
		if (mObjectNames[i].equalsIgnoreCase(objectName)) {
			return static_cast<uint32_t>(i);
		}
	}
	return UINT32_MAX;
}

void BSP::ParseFromData(uint8_t *data, uint32_t dataLength) {
	Common::MemoryReadStream reader(data, dataLength);

	// 4 bytes: file identifier "NECS" (SCEN backwards).
	Common::String identifier = ReadFixedString(reader, 4);
	if (identifier != "NECS") {
		LOG_ERROR("BSP file %s does not have SCEN file identifier!", mName.c_str());
		return;
	}

	// 4 bytes: version number
	// 4 bytes: content size in bytes
	reader.skip(8);

	// 4 bytes: index of root node for BSP tree.
	mRootNodeIndex = reader.readUint32LE();

	// 36 bytes: Read in all the header count values.
	uint32_t nameCount = reader.readUint32LE();
	uint32_t vertexCount = reader.readUint32LE();
	uint32_t uvCount = reader.readUint32LE();
	uint32_t vertexIndexCount = reader.readUint32LE();
	uint32_t otherIndexCount = reader.readUint32LE();
	uint32_t surfaceCount = reader.readUint32LE();
	uint32_t planeCount = reader.readUint32LE();
	uint32_t nodeCount = reader.readUint32LE();
	uint32_t polygonCount = reader.readUint32LE();

	// Iterate and read all names.
	mObjectNames.resize(nameCount);
	for (uint32_t i = 0; i < nameCount; ++i) {
		mObjectNames[i] = ReadFixedString(reader, 32);
	}

	// When reading surfaces, we need to keep track of whether we've previously processed a shadow texture.
	// We don't want to process a single texture more than once!
	Common::Array<Texture *> processedShadowTextures;

	// Iterate and read surfaces.
	mSurfaces.resize(surfaceCount);
	for (uint32_t i = 0; i < surfaceCount; ++i) {
		BSPSurface &surface = mSurfaces[i];
		surface.objectIndex = reader.readUint32LE();

		surface.texture = gRenderer->LoadSceneTexture(ReadFixedString(reader, 32), GetScope());

		surface.lightmapUvOffset = ReadVector2(reader);
		surface.lightmapUvScale = ReadVector2(reader);

		reader.readFloatLE(); // Unknown - I had assumed this was a scale earlier, but I'm not sure.

		// Read in flags. See header for known flags.
		surface.flags = reader.readUint32LE();
	}

	// Iterate and read nodes.
	mNodes.resize(nodeCount);
	for (uint32_t i = 0; i < nodeCount; ++i) {
		BSPNode &node = mNodes[i];
		node.frontChildIndex = reader.readUint16LE();
		node.backChildIndex = reader.readUint16LE();

		node.planeIndex = reader.readUint16LE();

		node.polygonIndex = reader.readUint16LE();
		node.polygonIndex2 = reader.readUint16LE();

		node.polygonCount = reader.readUint16LE();
		node.polygonCount2 = reader.readUint16LE();

		// Unknown value - only known values: 0 for root node, 348, 1007, 1009, 1010, 1012, 1074, 30723 for other nodes.
		// Values seem to be the same for all nodes in a single BSP file?
		reader.readUint16LE();
	}

	// Iterate and read polygons.
	mPolygons.resize(polygonCount);
	for (uint32_t i = 0; i < polygonCount; ++i) {
		BSPPolygon &polygon = mPolygons[i];
		polygon.vertexIndexOffset = reader.readUint16LE();

		// Unknown value - sometimes zero, but almost always 1073.
		// Mysteriously stuck right in the middle of each polygon hmm...
		reader.readUint16LE();

		polygon.vertexIndexCount = reader.readUint16LE();
		polygon.surfaceIndex = reader.readUint16LE();

// With "true" BSP rendering, maintaining a list of polygons for a surface is not needed.
// But otherwise, it's handy to have.
#if !defined(USE_TRUE_BSP_RENDERING)
		mSurfaces[polygon.surfaceIndex].polygons.push_back(polygon);
#endif
	}

	// Iterate and read planes.
	mPlanes.reserve(planeCount);
	for (uint32_t i = 0; i < planeCount; ++i) {
		float normalX = reader.readFloatLE();
		float normalY = reader.readFloatLE();
		float normalZ = reader.readFloatLE();
		float distance = reader.readFloatLE();
		mPlanes.push_back(Math::Plane(Math::Vector3d(normalX, normalY, normalZ), distance));
	}

	// Iterate and read vertices.
	mVertices.resize(vertexCount);
	for (uint32_t i = 0; i < vertexCount; ++i) {
		mVertices[i] = ReadVector3(reader);
	}

	// Iterate and read UVs.
	mUVs.resize(uvCount);
	for (uint32_t i = 0; i < uvCount; ++i) {
		mUVs[i] = ReadVector2(reader);
	}

	// Iterate and read vertex indexes.
	mVertexIndices.resize(vertexIndexCount);
	for (uint32_t i = 0; i < vertexIndexCount; ++i) {
		mVertexIndices[i] = reader.readUint16LE();
	}

	// Iterate and read other indexes.
	// After reviewing all BSP files, these always exactly match the vertex indexes? Why bother?
	// Skipped for now - not sure if we'll ever need these.
	reader.skip(otherIndexCount * 2); // 2 bytes per index.

	// Next up are spheres centers with radiis for each node. Not sure what these are for.
	reader.skip(nodeCount * 16); // 4 floats per node, each float is 4 bytes

	// The remaining data is NOT present in all BSP files (ex: DEFAULT.BSP).
	// So, only read it if there appears to be more data in the file.
	uint32_t position = reader.pos();
	if (position < dataLength) {
		for (uint32_t i = 0; i < surfaceCount; ++i) {
			Math::Vector3d lightPos = ReadVector3(reader);
			float radius = reader.readFloatLE();
			reader.skip(12);

			if (radius > 0.0f) // && (mSurfaces[i].flags & 1) != 0)
			{
				mLights.emplace_back();
				mLights.back().surfaceIndex = i;
				mLights.back().position = lightPos;
				mLights.back().radius = radius;
				mLights.back().color = Color32::Black;
			}

			// Number of indices and triangles for this surface.
			uint32_t indexCount = reader.readUint32LE();
			uint32_t triangleCount = reader.readUint32LE();

			// Next, a certain number of vertex & triangle indexes...for what?
			/*
			for(uint32_t j = 0; j < indexCount; j++)
			{
				reader.readUint16LE(); // vertexIndex
			}
			for(uint32_t j = 0; j < triangleCount; j++)
			{
				reader.readUint16LE(); // p0Index
				reader.readUint16LE(); // p1Index
				reader.readUint16LE(); // p2Index
			}
			*/
			reader.skip(indexCount * 2);    // 2 bytes per index
			reader.skip(triangleCount * 6); // 6 bytes per triangle
		}
	}

	// Generate mesh definition.
	MeshDefinition meshDefinition(MeshUsage::Static, mVertices.size());
	meshDefinition.SetVertexLayout(VertexLayout::Packed);

	meshDefinition.AddVertexData(VertexAttribute::Position, mVertices.data());
	meshDefinition.AddVertexData(VertexAttribute::UV1, mUVs.data());

	meshDefinition.SetIndexData(mVertexIndices.size(), mVertexIndices.data());
	meshDefinition.ownsData = false;

	// Create vertex array.
	mVertexArray = VertexArray(meshDefinition);

	// RC3 has a single notable surface that is stretched and z-fights pretty bad. It's even present in the original game.
	// Force it invisible to fix that!
	if (GetName().hasPrefix("RC3") && mSurfaces.size() > 582) {
		mSurfaces[582].visible = false;
	}
}

#if defined(USE_TRUE_BSP_RENDERING)
void BSP::RenderTree(const BSPNode &node, const Math::Vector3d &cameraPosition, const Math::Vector3d &cameraDirection) {
	// Check signed distance of point to plane to determine if point is in front of, behind, or on the plane.
	float signedDistance = mPlanes[node.planeIndex].getSignedDistance(cameraPosition);

	// Based on camera position/facing direction, we can sometimes avoid rendering entire parts of the BSP tree.
	// TODO: Maybe base this on the camera's FOV rather than hardcoding?
	const float kCameraFacingDot = 0.9f;

	// Determine render order for this node.
	// This makes a "front-to-back" renderer, resulting in no overdraw for opaque rendering.
	bool renderCurrent = true;
	int firstNodeIndex = -1;
	int secondNodeIndex = -1;
	if (MathUtil::IsZero(signedDistance)) {
		// Point is on plane - render front and back trees. Don't render current node.
		renderCurrent = false;
		firstNodeIndex = node.frontChildIndex;
		secondNodeIndex = node.backChildIndex;
	} else if (signedDistance > 0.0f) {
		// Point is in front of plane - render front, then back trees.
		firstNodeIndex = node.frontChildIndex;
		secondNodeIndex = node.backChildIndex;

		// If in front of plane AND facing away from plane, there's no need to render the back at all.
		float dot = Math::Vector3d::dotProduct(mPlanes[node.planeIndex]._normal, cameraDirection);
		if (dot > kCameraFacingDot) {
			secondNodeIndex = -1;
		}
	} else {
		// Point is behind plane - render back, then front trees.
		firstNodeIndex = node.backChildIndex;
		secondNodeIndex = node.frontChildIndex;

		// If behind plane AND facing away from plane, there's no need to render the front at all.
		float dot = Math::Vector3d::dotProduct(mPlanes[node.planeIndex]._normal, cameraDirection);
		if (dot < -kCameraFacingDot) {
			secondNodeIndex = -1;
		}
	}

	// Render first tree.
	if (firstNodeIndex >= 0 && firstNodeIndex < mNodes.size()) {
		RenderTree(mNodes[firstNodeIndex], cameraPosition, cameraDirection);
	}

	// Render current, maybe (probably).
	if (renderCurrent) {
		// Determine whether polygon sets 1 & 2 are present.
		bool hasPolygon1 = node.polygonIndex != 65535 && node.polygonCount > 0;
		bool hasPolygon2 = node.polygonIndex2 != 65535 && node.polygonCount2 > 0;

		// Render first set of polygons.
		if (hasPolygon1) {
			for (int i = node.polygonIndex; i < node.polygonIndex + node.polygonCount; i++) {
				RenderPolygon(mPolygons[i], false);
			}
		}

		// Render second set of polygons.
		if (hasPolygon2) {
			for (int i = node.polygonIndex2; i < node.polygonIndex2 + node.polygonCount2; i++) {
				RenderPolygon(mPolygons[i], false);
			}
		}
	}

	// Render second tree.
	if (secondNodeIndex >= 0 && secondNodeIndex < mNodes.size()) {
		RenderTree(mNodes[secondNodeIndex], cameraPosition, cameraDirection);
	}
}

void BSP::RenderPolygon(BSPPolygon &polygon, bool translucent) {
	// If we have a valid surface reference, use it to get rendering configured.
	BSPSurface &surface = mSurfaces[polygon.surfaceIndex];

	// Not going to render non-visible surfaces.
	if (!surface.visible) {
		return;
	}

	// Activate
	surface.Activate(mMaterial);

	// If has alpha, don't render it now, but add it to the alpha chain.
	if (surface.texture != nullptr) {
		if (surface.texture->GetRenderType() == Texture::RenderType::Translucent && !translucent) {
			polygon.next = mAlphaPolygons;
			mAlphaPolygons = &polygon;
			return;
		}
	}

	// Draw the polygon.
	mVertexArray.DrawTriangleFans(polygon.vertexIndexOffset, polygon.vertexIndexCount);
}
#endif

} // namespace GK3
