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

#include "gk3/Engine/Rendering/BSP.h"

#include <bitset>
#include <iostream>

#include "BinaryReader.h"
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
#include "Vector2.h"
#include "Vector3.h"

namespace GK3 {

void BSPSurface::Activate(const Material& material)
{
    // Activate texture to use for diffuse color.
    if(texture != nullptr)
    {
        texture->Activate(0);
    }
    else
    {
        Texture::Deactivate(0);
    }

    // Activate lightmap texture and multiplier.
    if((flags & BSPSurface::kIgnoreLightmapFlag) != 0 ||
       (flags & BSPSurface::kShadowTextureFlag)  != 0)
    {
        // Some surfaces ignore lightmaps.
        // Just use "plain white" and multiplier of 1 to effectively "do nothing" in lightmap calcs.
        Texture::White.Activate(1);
        material.GetShader()->SetUniformFloat("uLightmapMultiplier", 1.0f);
    }
    else
    {
        // This surface DOES use lightmaps, so activate it!
        // GK3 also implements a feature called "2x Lighting" - basically, just double lightmap colors to make the scene look brighter!
        if(lightmapTexture != nullptr)
        {
            lightmapTexture->Activate(1);
        }
        material.GetShader()->SetUniformFloat("uLightmapMultiplier", 2.0f);
    }

    // Lightmap scale/offsets are used in shaders to calculate proper lightmap UVs.
    Vector4 lightmapUvScaleOffset(lightmapUvScale.x,
                                  lightmapUvScale.y,
                                  lightmapUvOffset.x,
                                  lightmapUvOffset.y);
    material.GetShader()->SetUniformVector4("uLightmapScaleOffset", lightmapUvScaleOffset);
}

TYPEINFO_INIT(BSP, Asset, GENERATE_TYPE_ID)
{

}

void BSP::Load(AssetData& data)
{
    ParseFromData(data.bytes.get(), data.length);

    // Use lightmap shader for BSP rendering.
    mMaterial.SetShader(ShaderCache::GetShader("LightmapTexture"));
}

BSPActor* BSP::CreateBSPActor(const std::string& objectName)
{
    // Find index for object name or fail.
    uint32_t objectIndex = GetObjectIndex(objectName);
    if(objectIndex == UINT32_MAX)
    {
        gReportManager.Log("Error", StringUtil::Format("Error: scene '%s' does not have a scene model of name '%s'", "", objectName.c_str()));
        return nullptr;
    }

    // Find all surfaces/polygons for this object.
    std::vector<BSPSurface*> surfaces;
    std::vector<BSPPolygon*> polygons;
    for(size_t surfaceIndex = 0; surfaceIndex < mSurfaces.size(); ++surfaceIndex)
    {
        if(mSurfaces[surfaceIndex].objectIndex == objectIndex)
        {
            surfaces.push_back(&mSurfaces[surfaceIndex]);

            for(size_t polygonIndex = 0; polygonIndex < mPolygons.size(); ++polygonIndex)
            {
                if(mPolygons[polygonIndex].surfaceIndex == surfaceIndex)
                {
                    polygons.push_back(&mPolygons[polygonIndex]);
                }
            }
        }
    }

    // Based on object polygons, calculate an AABB and a facing direction for the object.
    AABB aabb;
    Vector3 cumulativeFacingDir = Vector3::Zero;
    if(!polygons.empty())
    {
        // Create initial AABB using the first vertex of the first polygon.
        int firstVertexIndexOffset = polygons[0]->vertexIndexOffset;
        aabb = AABB(mVertices[mVertexIndices[firstVertexIndexOffset]], mVertices[mVertexIndices[firstVertexIndexOffset]]);

        // Iterate to continue populating the AABB and calculating the average facing direction.
        for(BSPPolygon* polygon : polygons)
        {
            int start = polygon->vertexIndexOffset;
            int end = start + polygon->vertexIndexCount;
            for(int k = start; k < end; k++)
            {
                aabb.GrowToContain(mVertices[mVertexIndices[k]]);
            }

            // If there are enough vertices, calculate a facing direction for this polygon.
            // Add it to the cumulative facing direction so we can calculate an average later.
            if(polygon->vertexIndexCount > 2)
            {
                cumulativeFacingDir += Triangle::GetNormal(mVertices[mVertexIndices[start]], mVertices[mVertexIndices[start + 1]], mVertices[mVertexIndices[start + 2]]);
            }
        }
    }

    // Create the actor from the set of surfaces/polygons.
    BSPActor* actor = new BSPActor(this, objectName, surfaces, polygons);

    // Assign AABB.
    actor->SetAABB(aabb);

    // Set the actor's rotation based on the average facing direction of the polygons.
    // This isn't perfect, but it does give a good result particularly for boxy objects (posters, paintings, panels, etc).
    if(cumulativeFacingDir != Vector3::Zero && !polygons.empty())
    {
        actor->SetHeading(Heading::FromDirection(cumulativeFacingDir / polygons.size()));
        //Debug::DrawLine(aabb.GetCenter(), aabb.GetCenter() + actor->GetForward() * 10.0f, Color32::Magenta, 30.0f);
    }

    // Position actor at center of BSP object position.
    actor->SetPosition(GetPosition(objectName));
    return actor;
}

bool BSP::RaycastNearest(const Ray& ray, RaycastHit& outHitInfo, bool forWalk)
{
    // Values for tracking closest found hit.
    outHitInfo.t = FLT_MAX;
    std::string* closest = nullptr;

    // Iterate polygons and check each one for intersection with the ray.
    // We must iterate ALL polygons (can't stop at first hit) in case a subsequent polygon is nearer to the start of the ray.
    for(BSPPolygon& polygon : mPolygons)
    {
        // Ignore polygons that are part of non-interactive surfaces.
        BSPSurface& surface = mSurfaces[polygon.surfaceIndex];
        if(surface.interactive || (forWalk && surface.walkHitTest))
        {
            // Do the raycast against the polygon.
            RaycastHit hitInfo;
            if(RaycastPolygon(ray, &polygon, hitInfo))
            {
                hitInfo.name = mObjectNames[surface.objectIndex];
                RaycastTool::LogRaycastHit(hitInfo);

                // Is it closer than any other polygon so far? Then it's our nearest hit.
                if(hitInfo.t < outHitInfo.t)
                {
                    // Save closest distance.
                    outHitInfo.t = hitInfo.t;

                    // Track name of closest object hit.
                    closest = &mObjectNames[surface.objectIndex];
                }
            }
        }
    }

    // If no closest object was found, no hits occurred. Early out.
    if(closest == nullptr) { return false; }

    // Otherwise, fill in out hit info and return.
    outHitInfo.name = *closest;
    return true;
}

bool BSP::RaycastPolygon(const Ray& ray, const BSPPolygon* polygon, RaycastHit& outHitInfo)
{
    // BSP polygons are made up of "triangle fans", so the first vertex is shared by all triangles in the polygon.
    Vector3 p0 = mVertices[mVertexIndices[polygon->vertexIndexOffset]];

    // Check the ray against all triangles that make up this polygon.
    for(int i = 1; i < polygon->vertexIndexCount - 1; i++)
    {
        Vector3 p1 = mVertices[mVertexIndices[polygon->vertexIndexOffset + i]];
        Vector3 p2 = mVertices[mVertexIndices[polygon->vertexIndexOffset + i + 1]];

        // If the ray hits the backside of the polygon, it is not a valid hit - must hit the front side.
        // We can ensure the ray and triangle are facing towards one another using dot product.
        if(Vector3::Dot(ray.direction, Triangle::GetNormal(p0, p1, p2)) < 0.0f)
        {
            // See if the ray intersects the triangle.
            float u = 0.0f;
            float v = 0.0f;
            if(Intersect::TestRayTriangle(ray, p0, p1, p2, outHitInfo.t, u, v))
            {
                // The ray definitely hit this polygon. But if this is a hit test, we need to do more work!
                if(mSurfaces[polygon->surfaceIndex].hitTest && mSurfaces[polygon->surfaceIndex].texture->GetRenderType() != Texture::RenderType::Opaque)
                {
                    // When we did the Ray/Triangle intersection test, we also calculated the barycentric coordinates as a byproduct of that test.
                    // We can use those here to calculate the UV coordinates associated with the ray hit point.
                    Vector2 uv0 = mUVs[mVertexIndices[polygon->vertexIndexOffset]];
                    Vector2 uv1 = mUVs[mVertexIndices[polygon->vertexIndexOffset + i]];
                    Vector2 uv2 = mUVs[mVertexIndices[polygon->vertexIndexOffset + i + 1]];

                    //TODO: This math doesn't totally make sense to me, and I think it needs more scrutinizing.
                    //TODO: Why do u/v/w not correlate to uv0/uv1/uv2 here? Why do we need to negate and flop the UVs?
                    Vector2 pointUV = uv1 * u + uv2 * v + uv0 * (1.0f - u - v);
                    pointUV.y *= -1.0f;
                    pointUV.y = 1.0f - pointUV.y;

                    // We got the UV, convert that into a specific pixel color from this polygon's surface texture.
                    Vector2 pixelPos(pointUV.x * mSurfaces[polygon->surfaceIndex].texture->GetWidth(),
                                     pointUV.y * mSurfaces[polygon->surfaceIndex].texture->GetHeight());
                    bool pixelTransparent = mSurfaces[polygon->surfaceIndex].texture->IsPixelTransparent(pixelPos.x, pixelPos.y);

                    // If the color is transparent, this doesn't count as a hit - the ray "goes through" the transparent area.
                    // But if at all opaque, we count this as a hit.
                    if(!pixelTransparent)
                    {
                        return true;
                    }
                }
                else
                {
                    // This is not a hit test object, so our lives are easier. Just return that we hit it!
                    return true;
                }
            }
        }
    }

    // The ray did not intersect any triangle in this polygon.
    return false;
}

void BSP::SetFloorObjectName(const std::string& floorObjectName)
{
    mFloorObjectIndex = GetObjectIndex(floorObjectName);

    // Flag all surfaces for this object to be walk hit tests.
    for(BSPSurface& surface : mSurfaces)
    {
        if(surface.objectIndex == mFloorObjectIndex)
        {
            surface.walkHitTest = true;
        }
    }
}

bool BSP::GetFloorInfo(const Vector3& position, float& outHeight, Texture*& outTexture)
{
    // Didn't hit anything by default.
    outHeight = 0.0f;
    outTexture = nullptr;

    // No floor was defined - early out.
    if(mFloorObjectIndex == UINT32_MAX) { return false; }

    // Calculate ray origin using passed position, but really high in the air!
    Vector3 rayOrigin = position;
    rayOrigin.y = 10000.0f;

    // Create ray with origin high in the sky and pointing straight down.
    Ray ray(rayOrigin, -Vector3::UnitY);

    // Iterate polygons.
    float nearestT = FLT_MAX;
    for(auto& polygon : mPolygons)
    {
        // Only consider polygons that are part of the floor object.
        BSPSurface& surface = mSurfaces[polygon.surfaceIndex];
        if(surface.objectIndex != mFloorObjectIndex) { continue; }

        // See if ray intersects any triangles in this polygon.
        Vector3 p0 = mVertices[mVertexIndices[polygon.vertexIndexOffset]];
        for(int i = 1; i < polygon.vertexIndexCount - 1; i++)
        {
            Vector3 p1 = mVertices[mVertexIndices[polygon.vertexIndexOffset + i]];
            Vector3 p2 = mVertices[mVertexIndices[polygon.vertexIndexOffset + i + 1]];
            float t = 0.0f;
            if(Intersect::TestRayTriangle(ray, p0, p1, p2, t) && t < nearestT)
            {
                nearestT = t;
                outHeight = ray.GetPoint(t).y;
                outTexture = surface.texture;
            }
        }
    }

    // Return whether we hit anything.
    return nearestT != FLT_MAX;
}

void BSP::SetVisible(const std::string& objectName, bool visible)
{
    // Find index of the object name.
    uint32_t index = GetObjectIndex(objectName);
    if(index == UINT32_MAX) { return; }

    // All surfaces belonging to this object will be hidden.
    for(auto& surface : mSurfaces)
    {
        if(surface.objectIndex == index)
        {
            surface.visible = visible;
        }
    }
}

void BSP::SetTexture(const std::string& objectName, Texture* texture)
{
    // Find index of the object name.
    uint32_t index = GetObjectIndex(objectName);
    if(index == UINT32_MAX) { return; }

    // All surfaces belonging to this object will be hidden.
    for(auto& surface : mSurfaces)
    {
        if(surface.objectIndex == index)
        {
            surface.texture = texture;
        }
    }
}

void BSP::SetHitTest(const std::string& objectName, bool isHitTest)
{
    // Find index of the object name.
    uint32_t index = GetObjectIndex(objectName);
    if(index == UINT32_MAX) { return; }

    // All surfaces belonging to this object will be hidden.
    for(auto& surface : mSurfaces)
    {
        if(surface.objectIndex == index)
        {
            surface.hitTest = isHitTest;
        }
    }
}

bool BSP::Exists(const std::string& objectName) const
{
    return GetObjectIndex(objectName) != UINT32_MAX;
}

bool BSP::IsVisible(const std::string& objectName) const
{
    // Find index of the object name.
    uint32_t index = GetObjectIndex(objectName);
    if(index == UINT32_MAX) { return false; }

    // Find any surface belonging to this object and see if it is visible.
    for(auto& surface : mSurfaces)
    {
        if(surface.objectIndex == index)
        {
            return surface.visible;
        }
    }

    // Worst case, no surfaces belong to this object. Must not be visible then!
    return false;
}

Vector3 BSP::GetPosition(const std::string& objectName) const
{
    // Find index of the object name.
    uint32_t objectIndex = GetObjectIndex(objectName);

    //TODO: Maybe we should return true/false with an out parameter?
    if(objectIndex == UINT32_MAX) { return Vector3::Zero; }

    // Find all surfaces that belong to this object and sum their positions.
    Vector3 pos = Vector3::Zero;
    int vertexCount = 0;
    for(size_t i = 0; i < mSurfaces.size(); i++)
    {
        if(mSurfaces[i].objectIndex == objectIndex)
        {
            for(size_t j = 0; j < mPolygons.size(); j++)
            {
                if(mPolygons[j].surfaceIndex == i)
                {
                    int start = mPolygons[j].vertexIndexOffset;
                    int end = start + mPolygons[j].vertexIndexCount;

                    for(int k = start; k < end; k++)
                    {
                        pos += mVertices[mVertexIndices[k]];
                        ++vertexCount;
                    }
                }
            }
        }
    }

    // Get average position.
    return pos / static_cast<float>(vertexCount);
}

void BSP::ApplyLightmap(const BSPLightmap& lightmap)
{
    // Apply lightmap textures to each surface.
    const std::vector<Texture*>& lightmapTextures = lightmap.GetLightmapTextures();
    for(size_t i = 0; i < mSurfaces.size(); ++i)
    {
        mSurfaces[i].lightmapTexture = lightmapTextures[i];
    }

    // Update light colors now that lightmap textures are populated.
    for(auto& light : mLights)
    {
        if(mSurfaces[light.surfaceIndex].lightmapTexture != nullptr)
        {
            int width = mSurfaces[light.surfaceIndex].lightmapTexture->GetWidth();
            int height = mSurfaces[light.surfaceIndex].lightmapTexture->GetHeight();

            // Use a single center point to calculate the color?
            //light.color = mSurfaces[light.surfaceIndex].lightmapTexture->GetPixelColor(width / 2, height / 2);

            // Or sum and average all pixels in the lightmap?
            Vector3 sums;
            for(int i = 0; i < width; ++i)
            {
                for(int j = 0; j < height; ++j)
                {
                    Color32 color = mSurfaces[light.surfaceIndex].lightmapTexture->GetPixelColor(i, j);
                    sums.x += color.r;
                    sums.y += color.g;
                    sums.z += color.b;
                }
            }
            sums /= static_cast<float>(width * height);
            light.color = Color32(static_cast<int>(sums.x), static_cast<int>(sums.y), static_cast<int>(sums.z));
        }
    }
}

void BSP::DebugDrawAmbientLights(const Vector3& position)
{
    // Visualized what BSP ambient lights affect an object at a given position.
    for(auto& light : mLights)
    {
        float distSq = (position - light.position).GetLengthSq();
        float radiusSq = light.radius * light.radius;
        if(distSq <= radiusSq)
        {
            Debug::DrawSphere(light.position, light.radius, light.color);
        }
    }
}

Color32 BSP::CalculateAmbientLightColor(const Vector3& position)
{
    //TODO: Unclear if this logic is right - may need more work.
    // For each ambient light, see if the position lands inside the light's "sphere of influence."
    Color32 color = Color32::Black;
    for(auto& light : mLights)
    {
        float distSq = (position - light.position).GetLengthSq();
        float radiusSq = light.radius * light.radius;
        if(distSq <= radiusSq)
        {
            // If so, this ambient color contributes to the result, based on how close to center of sphere we are.
            color += Color32::Lerp(light.color, Color32::Black, distSq / radiusSq);
        }
    }
    return color;

    /*
    Vector3 sum;
    int count = 0;
    for(auto& light : mLights)
    {
        float distSq = (position - light.position).GetLengthSq();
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

    return Color32(static_cast<int>(Math::Sqrt(sum.x / count)),
                   static_cast<int>(Math::Sqrt(sum.y / count)),
                   static_cast<int>(Math::Sqrt(sum.z / count)));
    */
}

// For debugging BSP issues, helpful to track polygons rendered and tree depth.
namespace
{
    int renderedPolygonCount = 0;
    int treeDepth = 0;
}

void BSP::RenderOpaque(const Vector3& cameraPosition, const Vector3& cameraDirection)
{
    // Activate material for rendering.
    mMaterial.Activate(Matrix4::Identity);

    // Reset render stat values.
    renderedPolygonCount = 0;
    treeDepth = 0;

    #if defined(USE_TRUE_BSP_RENDERING)
    // NORMAL BSP RENDERING
    // Process the tree and nodes to only render what's in front of the camera.
    // Seems like it'd be quite efficient...BUT modern graphics hardware is actually quite bad at this, due to the number of draw calls!
    RenderTree(mNodes[mRootNodeIndex], cameraPosition, cameraDirection);
    #else
    // ALTERNATIVE BSP RENDERING
    // Just render every surface lol.
    // Surprisingly more efficient than "correct" BSP rendering, since it's fewer draw calls.
    for(BSPSurface& surface : mSurfaces)
    {
        if(!surface.visible) { continue; }
        if(surface.IsTranslucent()) { continue; }

        // Activate
        surface.Activate(mMaterial);

        // Draw
        for(auto& polygon : surface.polygons)
        {
            mVertexArray.DrawTriangleFans(polygon.vertexIndexOffset, polygon.vertexIndexCount);
            renderedPolygonCount++;
        }
    }
    #endif

    //std::cout << "Rendered " << renderedPolygonCount << " polygons." << std::endl;
}

void BSP::RenderTranslucent()
{
    // Activate material for rendering.
    mMaterial.Activate(Matrix4::Identity);

    #if defined(USE_TRUE_BSP_RENDERING)
    BSPPolygon* polygon = mAlphaPolygons;
    while(polygon != nullptr)
    {
        RenderPolygon(*polygon, true);
        polygon = polygon->next;
    }
    mAlphaPolygons = nullptr;
    #else
    for(auto& surface : mSurfaces)
    {
        if(!surface.visible) { continue; }
        if(!surface.IsTranslucent()) { continue; }

        // Activate
        surface.Activate(mMaterial);

        // Draw
        for(auto& polygon : surface.polygons)
        {
            mVertexArray.DrawTriangleFans(polygon.vertexIndexOffset, polygon.vertexIndexCount);
        }
    }
    #endif
}

void BSP::OnPersist(PersistState& ps)
{
    // The only mutable state in BSP is the surfaces.
    ps.Xfer(PERSIST_VAR(mSurfaces), true);
}

uint32_t BSP::GetObjectIndex(const std::string& objectName) const
{
    // Even though there could be "size_t" elements in an array, the BSP file format only supports "uint32_t" elements.
    for(size_t i = 0; i < mObjectNames.size(); i++)
    {
        if(StringUtil::EqualsIgnoreCase(mObjectNames[i], objectName))
        {
            return static_cast<uint32_t>(i);
        }
    }
    return UINT32_MAX;
}

void BSP::ParseFromData(uint8_t* data, uint32_t dataLength)
{
    BinaryReader reader(data, dataLength);

    // 4 bytes: file identifier "NECS" (SCEN backwards).
    std::string identifier = reader.ReadString(4);
    if(identifier != "NECS")
    {
        LOG_ERROR("BSP file %s does not have SCEN file identifier!", mName.c_str());
        return;
    }

    // 4 bytes: version number
    // 4 bytes: content size in bytes
    reader.Skip(8);

    // 4 bytes: index of root node for BSP tree.
    mRootNodeIndex = reader.ReadUInt();

    // 36 bytes: Read in all the header count values.
    uint32_t nameCount = reader.ReadUInt();
    uint32_t vertexCount = reader.ReadUInt();
    uint32_t uvCount = reader.ReadUInt();
    uint32_t vertexIndexCount = reader.ReadUInt();
    uint32_t otherIndexCount = reader.ReadUInt();
    uint32_t surfaceCount = reader.ReadUInt();
    uint32_t planeCount = reader.ReadUInt();
    uint32_t nodeCount = reader.ReadUInt();
    uint32_t polygonCount = reader.ReadUInt();

    // Iterate and read all names.
    mObjectNames.resize(nameCount);
    for(uint32_t i = 0; i < nameCount; ++i)
    {
        reader.ReadString(32, mObjectNames[i]);
    }

    // When reading surfaces, we need to keep track of whether we've previously processed a shadow texture.
    // We don't want to process a single texture more than once!
    std::vector<Texture*> processedShadowTextures;

    // Iterate and read surfaces.
    mSurfaces.resize(surfaceCount);
    for(uint32_t i = 0; i < surfaceCount; ++i)
    {
        BSPSurface& surface = mSurfaces[i];
        surface.objectIndex = reader.ReadUInt();

        surface.texture = gRenderer.LoadSceneTexture(reader.ReadString(32), GetScope());

        surface.lightmapUvOffset = reader.ReadVector2();
        surface.lightmapUvScale = reader.ReadVector2();

        reader.ReadFloat(); // Unknown - I had assumed this was a scale earlier, but I'm not sure.

        // Read in flags. See header for known flags.
        surface.flags = reader.ReadUInt();
        /*
        if(surface.flags != 0)
        {
            std::bitset<32> bs(surface.flags);
            std::cout << mObjectNames[surface.objectIndex] << ": " << bs << std::endl;
        }
        */
    }

    // Iterate and read nodes.
    mNodes.resize(nodeCount);
    for(uint32_t i = 0; i < nodeCount; ++i)
    {
        BSPNode& node = mNodes[i];
        node.frontChildIndex = reader.ReadUShort();
        node.backChildIndex = reader.ReadUShort();

        node.planeIndex = reader.ReadUShort();

        node.polygonIndex = reader.ReadUShort();
        node.polygonIndex2 = reader.ReadUShort();

        node.polygonCount = reader.ReadUShort();
        node.polygonCount2 = reader.ReadUShort();

        // Unknown value - only known values: 0 for root node, 348, 1007, 1009, 1010, 1012, 1074, 30723 for other nodes.
        // Values seem to be the same for all nodes in a single BSP file?
        reader.ReadUShort();
    }

    // Iterate and read polygons.
    mPolygons.resize(polygonCount);
    for(uint32_t i = 0; i < polygonCount; ++i)
    {
        BSPPolygon& polygon = mPolygons[i];
        polygon.vertexIndexOffset = reader.ReadUShort();

        // Unknown value - sometimes zero, but almost always 1073.
        // Mysteriously stuck right in the middle of each polygon hmm...
        reader.ReadUShort();

        polygon.vertexIndexCount = reader.ReadUShort();
        polygon.surfaceIndex = reader.ReadUShort();

        // With "true" BSP rendering, maintaining a list of polygons for a surface is not needed.
        // But otherwise, it's handy to have.
        #if !defined(USE_TRUE_BSP_RENDERING)
        mSurfaces[polygon.surfaceIndex].polygons.push_back(polygon);
        #endif
    }

    // Iterate and read planes.
    mPlanes.reserve(planeCount);
    for(uint32_t i = 0; i < planeCount; ++i)
    {
        float normalX = reader.ReadFloat();
        float normalY = reader.ReadFloat();
        float normalZ = reader.ReadFloat();
        float distance = reader.ReadFloat();
        mPlanes.emplace_back(normalX, normalY, normalZ, distance);
    }

    // Iterate and read vertices.
    mVertices.resize(vertexCount);
    for(uint32_t i = 0; i < vertexCount; ++i)
    {
        mVertices[i] = reader.ReadVector3();
    }

    // Iterate and read UVs.
    mUVs.resize(uvCount);
    for(uint32_t i = 0; i < uvCount; ++i)
    {
        mUVs[i] = reader.ReadVector2();
    }

    // Iterate and read vertex indexes.
    mVertexIndices.resize(vertexIndexCount);
    for(uint32_t i = 0; i < vertexIndexCount; ++i)
    {
        mVertexIndices[i] = reader.ReadUShort();
    }

    // Iterate and read other indexes.
    // After reviewing all BSP files, these always exactly match the vertex indexes? Why bother?
    // Skipped for now - not sure if we'll ever need these.
    reader.Skip(otherIndexCount * 2); // 2 bytes per index.

    // Next up are spheres centers with radiis for each node. Not sure what these are for.
    reader.Skip(nodeCount * 16); // 4 floats per node, each float is 4 bytes

    // The remaining data is NOT present in all BSP files (ex: DEFAULT.BSP).
    // So, only read it if there appears to be more data in the file.
    uint32_t position = reader.GetPosition();
    if(position < dataLength)
    {
        for(uint32_t i = 0; i < surfaceCount; ++i)
        {
            Vector3 lightPos = reader.ReadVector3();
            float radius = reader.ReadFloat();
            reader.Skip(12);

            if(radius > 0.0f) // && (mSurfaces[i].flags & 1) != 0)
            {
                mLights.emplace_back();
                mLights.back().surfaceIndex = i;
                mLights.back().position = lightPos;
                mLights.back().radius = radius;
                mLights.back().color = Color32::Black;
            }

            // Number of indices and triangles for this surface.
            uint32_t indexCount = reader.ReadUInt();
            uint32_t triangleCount = reader.ReadUInt();

            // Next, a certain number of vertex & triangle indexes...for what?
            /*
            for(uint32_t j = 0; j < indexCount; j++)
            {
                reader.ReadUShort(); // vertexIndex
            }
            for(uint32_t j = 0; j < triangleCount; j++)
            {
                reader.ReadUShort(); // p0Index
                reader.ReadUShort(); // p1Index
                reader.ReadUShort(); // p2Index
            }
            */
            reader.Skip(indexCount * 2); // 2 bytes per index
            reader.Skip(triangleCount * 6); // 6 bytes per triangle
        }
    }

    // Generate mesh definition.
    MeshDefinition meshDefinition(MeshUsage::Static, mVertices.size());
    meshDefinition.SetVertexLayout(VertexLayout::Packed);

    meshDefinition.AddVertexData(VertexAttribute::Position, &mVertices[0]);
    meshDefinition.AddVertexData(VertexAttribute::UV1, &mUVs[0]);

    meshDefinition.SetIndexData(mVertexIndices.size(), &mVertexIndices[0]);
    meshDefinition.ownsData = false;

    // Create vertex array.
    mVertexArray = VertexArray(meshDefinition);

    // RC3 has a single notable surface that is stretched and z-fights pretty bad. It's even present in the original game.
    // Force it invisible to fix that!
    if(StringUtil::StartsWith(GetName(), "RC3") && mSurfaces.size() > 582)
    {
        mSurfaces[582].visible = false;
    }
}

#if defined(USE_TRUE_BSP_RENDERING)
void BSP::RenderTree(const BSPNode& node, const Vector3& cameraPosition, const Vector3& cameraDirection)
{
    // Check signed distance of point to plane to determine if point is in front of, behind, or on the plane.
    float signedDistance = mPlanes[node.planeIndex].GetSignedDistance(cameraPosition);

    // Based on camera position/facing direction, we can sometimes avoid rendering entire parts of the BSP tree.
    //TODO: Maybe base this on the camera's FOV rather than hardcoding?
    const float kCameraFacingDot = 0.9f;

    // Determine render order for this node.
    // This makes a "front-to-back" renderer, resulting in no overdraw for opaque rendering.
    bool renderCurrent = true;
    int firstNodeIndex = -1;
    int secondNodeIndex = -1;
    if(Math::IsZero(signedDistance))
    {
        // Point is on plane - render front and back trees. Don't render current node.
        renderCurrent = false;
        firstNodeIndex = node.frontChildIndex;
        secondNodeIndex = node.backChildIndex;
    }
    else if(signedDistance > 0.0f)
    {
        // Point is in front of plane - render front, then back trees.
        firstNodeIndex = node.frontChildIndex;
        secondNodeIndex = node.backChildIndex;

        // If in front of plane AND facing away from plane, there's no need to render the back at all.
        float dot = Vector3::Dot(mPlanes[node.planeIndex].normal, cameraDirection);
        if(dot > kCameraFacingDot)
        {
            secondNodeIndex = -1;
        }
    }
    else
    {
        // Point is behind plane - render back, then front trees.
        firstNodeIndex = node.backChildIndex;
        secondNodeIndex = node.frontChildIndex;

        // If behind plane AND facing away from plane, there's no need to render the front at all.
        float dot = Vector3::Dot(mPlanes[node.planeIndex].normal, cameraDirection);
        if(dot < -kCameraFacingDot)
        {
            secondNodeIndex = -1;
        }
    }

    // Render first tree.
    if(firstNodeIndex >= 0 && firstNodeIndex < mNodes.size())
    {
        ++treeDepth;
        RenderTree(mNodes[firstNodeIndex], cameraPosition, cameraDirection);
        --treeDepth;
    }

    // Render current, maybe (probably).
    if(renderCurrent)
    {
        // Determine whether polygon sets 1 & 2 are present.
        bool hasPolygon1 = node.polygonIndex != 65535 && node.polygonCount > 0;
        bool hasPolygon2 = node.polygonIndex2 != 65535 && node.polygonCount2 > 0;

        // Render first set of polygons.
        if(hasPolygon1)
        {
            for(int i = node.polygonIndex; i < node.polygonIndex + node.polygonCount; i++)
            {
                RenderPolygon(mPolygons[i], false);
            }
        }

        // Render second set of polygons.
        if(hasPolygon2)
        {
            for(int i = node.polygonIndex2; i < node.polygonIndex2 + node.polygonCount2; i++)
            {
                RenderPolygon(mPolygons[i], false);
            }
        }
    }

    // Render second tree.
    if(secondNodeIndex >= 0 && secondNodeIndex < mNodes.size())
    {
        ++treeDepth;
        RenderTree(mNodes[secondNodeIndex], cameraPosition, cameraDirection);
        --treeDepth;
    }
}

void BSP::RenderPolygon(BSPPolygon& polygon, bool translucent)
{
    // If we have a valid surface reference, use it to get rendering configured.
    BSPSurface& surface = mSurfaces[polygon.surfaceIndex];

    // Not going to render non-visible surfaces.
    if(!surface.visible) { return; }

    // Activate
    surface.Activate(mMaterial);

    // If has alpha, don't render it now, but add it to the alpha chain.
    if(surface.texture != nullptr)
    {
        if(surface.texture->GetRenderType() == Texture::RenderType::Translucent && !translucent)
        {
            polygon.next = mAlphaPolygons;
            mAlphaPolygons = &polygon;
            return;
        }
    }

    // Draw the polygon.
    mVertexArray.DrawTriangleFans(polygon.vertexIndexOffset, polygon.vertexIndexCount);
    ++renderedPolygonCount;
}
#endif

} // namespace GK3
