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

#ifndef MAGICTURN_SCENE_H
#define MAGICTURN_SCENE_H

#include "common/array.h"
#include "common/random.h"
#include "common/rect.h"

#include "magicturn/camera.h"
#include "magicturn/lightmanager.h"
#include "magicturn/lightmaps.h"
#include "magicturn/materialmanager.h"
#include "magicturn/objparammanager.h"
#include "magicturn/world.h"

namespace MagicTurn {

/** Draws the house and the objects */
class Scene {
public:
	Scene(Renderer &gfx, const World &world, MaterialManager &materialManager);

	void draw(const Camera &camera, uint stepCount);

private:
	/** The precomputed data of a node of the house */
	struct HouseNode {
		Math::Matrix4 matrix;
		Math::Vector3d center;
		Math::Vector3d corners[8]; // Bounding box
		float lodFactor;
		bool drawn; // In this frame
	};

	/** The glow around a lamp */
	struct Glow {
		Math::Vector3d position;
		float size;
		float lampSize;
		Color color;
		uint lampNode;
		bool drawn; // In this frame
	};

	/** The star that sometimes appears on a specular highlight, there is at most one at a time */
	struct Sparkle {
		bool active;
		uint start;    // Step count when it appeared, or when the previous one disappeared
		uint interval; // Minimum time before the next one, in steps
		float angle;
		int objectSerial;
		const Math::Vector3d *vertex; // Of the model
		Math::Vector3d position;

		Sparkle() : active(false), start(0), interval(0), angle(0.0f), objectSerial(-1), vertex(nullptr) {}
	};

	struct TransparentTriangle {
		RenderState state;
		float depth;
		Math::Vector3d positions[3];
		Math::Vector2d texCoords[3];
		Color colors[3];
		Color specularColors[3];

		explicit TransparentTriangle(const RenderState &renderState) : state(renderState), depth(0.0f) {}

		// From back to front
		bool operator<(const TransparentTriangle &other) const { return depth > other.depth; }
	};

	void loadHouseNodes();
	void loadGlows();

	void setupCamera(float nearClipPlane);
	void drawRoom(int number, const Common::Rect &rect, bool followPortals);
	Common::Array<Math::Vector3d> clipPortal(const House::Portal &portal, const Frustum &frustum) const;
	Common::Rect getScreenRect(const Common::Array<Math::Vector3d> &points) const;
	void drawHouseNode(int room, int number, int level);
	void drawLightMaps(int node);
	void drawObjects(int room, const Frustum &frustum);
	bool drawObject(const Object &object, const Object &holder, const Math::Matrix4 &matrix, const Frustum &frustum,
			Common::Array<Math::Matrix4> &pose);
	void drawObjectNode(const Object &object, const Model &model, int node, int level, const Math::Matrix4 &matrix,
			const ObjectLight *light);
	ObjectLight computeObjectLight(const Object &object, const Math::Vector3d &center) const;
	const Math::Vector2d *computeEnvironmentMapping(const Model::Batch &batch, const Model &model, const Math::Matrix4 &matrix);

	RenderState getRenderState(const Material &material, const Model::Batch &batch, const Object *object);
	void drawTriangles(const RenderState &state, const VertexArrays &vertices, const Math::Matrix4 &matrix, const uint16 *indices,
			uint indexCount, bool isBackground = false);
	void drawTransparentTriangles();

	void drawGlows();
	void drawNearGlows();
	void drawLines();
	void updateSparkle(const Object &object, const Math::Vector3d *vertex, const Math::Matrix4 &matrix, float specular,
			int interval);
	void drawSparkle();

	Renderer &_gfx;
	const World &_world;
	const House &_house;
	MaterialManager &_materialManager;
	Common::RandomSource _rnd; // The one of the game must not depend on how many frames are drawn
	LightManager _lightManager;
	LightMaps _lightMaps;
	ObjParamManager _modelParams;
	Common::Array<HouseNode> _houseNodes;
	Common::Array<Glow> _glows;
	Sparkle _sparkle;

	// State of the current frame
	Camera _camera;
	float _nearClipPlane;
	uint _stepCount;
	Common::Array<int> _roomStack; // From the room of the camera to the current one
	Common::Array<TransparentTriangle> _transparentTriangles;

	// Temporary vertex attributes, kept to avoid allocations
	Common::Array<Color> _colors;
	Common::Array<Color> _specularColors;
	Common::Array<Math::Vector2d> _texCoords;
};

} // End of namespace MagicTurn

#endif // MAGICTURN_SCENE_H
