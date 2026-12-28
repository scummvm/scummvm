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

#include "common/algorithm.h"
#include "common/file.h"
#include "common/textconsole.h"

#include "magicturn/scene.h"

namespace MagicTurn {

static const float kFarClipPlane = 150000.0f; // The sky is a very large box

Scene::Scene(Renderer &gfx, const World &world, MaterialManager &materialManager) :
		_gfx(gfx), _world(world), _house(world.getHouse()), _materialManager(materialManager), _rnd("magicturn_scene"),
		_lightMaps(world.getHouseModel(), gfx), _modelParams("dobjparm.txt"), _nearClipPlane(0.0f), _stepCount(0) {
	loadHouseNodes();
	loadGlows();
}

void Scene::loadHouseNodes() {
	const ObjParamManager nodeParams("objparam.txt");
	const Model &model = _world.getHouseModel();
	Common::Array<Math::Matrix4> pose;
	model.getPose(0, pose);
	_houseNodes.resize(model.getNodes().size());
	for (uint i = 0; i < _houseNodes.size(); i++) {
		HouseNode &houseNode = _houseNodes[i];
		const Model::Node &node = model.getNodes()[i];
		houseNode.matrix = pose[i];
		houseNode.lodFactor = nodeParams.getObjParam(node.name, "lodk", 1.0f);
		houseNode.drawn = false;
		if (node.meshes[0] == Model::kNone)
			continue;

		const Model::Mesh &mesh = model.getMeshes()[node.meshes[0]];
		houseNode.center = mesh.center;
		houseNode.matrix.transform(&houseNode.center, true);
		const Math::Vector3d min = mesh.boundingBox.getMin();
		const Math::Vector3d max = mesh.boundingBox.getMax();
		for (int j = 0; j < 8; j++) {
			Math::Vector3d &corner = houseNode.corners[j];
			corner.set((j & 1 ? max : min).x(), (j & 2 ? max : min).y(), (j & 4 ? max : min).z());
			houseNode.matrix.transform(&corner, true);
		}
	}
}

void Scene::loadGlows() {
	Common::File file;
	if (!file.open("glows.txt"))
		error("Could not open glows.txt");

	// Example: "glow0 x=-1945, y=-985, z=985, glow_size=250, obj_size=300, bright=130, parent=svetl02"
	while (!file.eos()) {
		const Common::String line = file.readLine();
		float x, y, z;
		int brightness;
		char lamp[32];
		Glow glow;
		if (sscanf(line.c_str(), "glow%*d x=%f , y=%f , z=%f , glow_size=%f , obj_size=%f , bright=%d , parent=%31s",
				&x, &y, &z, &glow.size, &glow.lampSize, &brightness, lamp) != 7)
			continue;
		glow.position.set(x, y, z);
		glow.color = Color::fromBrightness(brightness);
		glow.drawn = false;
		const Common::Array<Model::Node> &nodes = _world.getHouseModel().getNodes();
		glow.lampNode = 0;
		while (glow.lampNode < nodes.size() && !nodes[glow.lampNode].name.equalsIgnoreCase(lamp))
			glow.lampNode++;
		if (glow.lampNode == nodes.size())
			error("Could not find lamp %s in the house", lamp);
		_glows.push_back(glow);
	}
}

void Scene::draw(const Camera &camera, uint stepCount) {
	const float kNearClipPlane = 4.9f;
	const float kGardenNearClipPlane = 100.0f;
	_camera = camera;
	_stepCount = stepCount;
	for (HouseNode &houseNode : _houseNodes)
		houseNode.drawn = false;
	for (Glow &glow : _glows)
		glow.drawn = false;

	const int cameraRoom = _camera.getObject().room;
	const bool isInGarden = cameraRoom == _house.getGarden();
	const Common::Rect screenRect(Renderer::kOriginalWidth, Renderer::kOriginalHeight);
	const Frustum frustum(_camera, screenRect);

	// Draw everything that is visible through the portals of the room, with a near clip plane as far as possible
	Common::Array<const House::Portal *> portals;
	Common::Array<Common::Rect> portalRects;
	float nearClipPlane = kFarClipPlane;
	for (const House::Portal &portal : _house.getRoom(cameraRoom).portals) {
		const Common::Array<Math::Vector3d> points = clipPortal(portal, frustum);
		if (points.empty())
			continue;
		portals.push_back(&portal);
		portalRects.push_back(getScreenRect(points));
		for (const Math::Vector3d &point : points)
			nearClipPlane = MIN(nearClipPlane, _camera.worldToCamera(point).z());
	}
	if (portals.empty())
		nearClipPlane = kNearClipPlane;
	setupCamera(isInGarden ? kGardenNearClipPlane : MAX(nearClipPlane, kNearClipPlane));
	_roomStack.push_back(cameraRoom);
	for (uint i = 0; i < portals.size(); i++)
		drawRoom(portals[i]->room, portalRects[i], true);
	_roomStack.clear();
	if (!isInGarden) {
		drawGlows();
		drawTransparentTriangles();
		_gfx.clearDepthBuffer();
		setupCamera(kNearClipPlane);
	}

	// Draw the room of the camera
	drawRoom(cameraRoom, screenRect, false);
	drawSparkle();
	drawGlows();
	drawTransparentTriangles();
	drawLines();
	drawNearGlows();
}

void Scene::setupCamera(float nearClipPlane) {
	_nearClipPlane = nearClipPlane;
	_gfx.setupCameraPerspective(_camera.getObject().getMatrix(), Camera::kFieldOfView, nearClipPlane, kFarClipPlane);
}

/** Get the visible part of a portal. The array is empty if nothing is visible. */
Common::Array<Math::Vector3d> Scene::clipPortal(const House::Portal &portal, const Frustum &frustum) const {
	Common::Array<Math::Vector3d> points;
	if (portal.triangles[0].plane.getSignedDistance(_camera.getPosition()) < 0.0f)
		return points;
	for (const House::Triangle &triangle : portal.triangles) {
		Common::Array<Math::Vector3d> polygon(triangle.vertices, 3);
		frustum.clipPolygon(polygon);
		points.push_back(polygon);
	}
	return points;
}

Common::Rect Scene::getScreenRect(const Common::Array<Math::Vector3d> &points) const {
	Math::Vector2d min = _camera.worldToScreen(points[0]);
	Math::Vector2d max = min;
	for (const Math::Vector3d &point : points) {
		const Math::Vector2d screenPoint = _camera.worldToScreen(point);
		min.setX(MIN(min.getX(), screenPoint.getX()));
		min.setY(MIN(min.getY(), screenPoint.getY()));
		max.setX(MAX(max.getX(), screenPoint.getX()));
		max.setY(MAX(max.getY(), screenPoint.getY()));
	}
	return Common::Rect(min.getX(), min.getY(), max.getX(), max.getY());
}

/**
 * Draw a room and its contents
 *
 * @param rect		part of the screen where the room is visible
 * @param followPortals	whether to also draw the rooms behind the portals
 */
void Scene::drawRoom(int number, const Common::Rect &rect, bool followPortals) {
	const float kLowDetailSize = 0.07f;
	const House::Room &room = _house.getRoom(number);
	const Frustum frustum(_camera, rect, _nearClipPlane);
	const Model &model = _world.getHouseModel();
	if (!_houseNodes[room.node].drawn)
		drawHouseNode(number, room.node, 0);

	for (const House::Part &part : room.parts) {
		const HouseNode &houseNode = _houseNodes[part.node];
		if (houseNode.drawn || !frustum.isInside(houseNode.corners, ARRAYSIZE(houseNode.corners)))
			continue;
		const Model::Node &node = model.getNodes()[part.node];
		const float distance = houseNode.center.getDistanceTo(_camera.getPosition());
		const float size = model.getMeshes()[node.meshes[0]].radius / distance * houseNode.lodFactor;
		drawHouseNode(number, part.node, size < kLowDetailSize && node.meshes[1] != Model::kNone ? 1 : 0);
	}

	if (followPortals) {
		_roomStack.push_back(number);
		for (const House::Portal &portal : room.portals) {
			if (Common::find(_roomStack.begin(), _roomStack.end(), portal.room) != _roomStack.end())
				continue;
			const Common::Array<Math::Vector3d> points = clipPortal(portal, frustum);
			if (!points.empty())
				drawRoom(portal.room, getScreenRect(points), true);
		}
		_roomStack.pop_back();
	}

	drawObjects(number, frustum);
}

void Scene::drawHouseNode(int room, int number, int level) {
	HouseNode &houseNode = _houseNodes[number];
	houseNode.drawn = true;
	const Common::String &roomName = _house.getRoom(room).name;
	const LightGroup *lights = _lightManager.getLightGroup(roomName);
	const Model &model = _world.getHouseModel();
	const Model::Node &node = model.getNodes()[number];
	if (node.meshes[level] == Model::kNone)
		return;

	const Model::Mesh &mesh = model.getMeshes()[node.meshes[level]];
	for (int i = 0; i < mesh.batchCount; i++) {
		const Model::Batch &batch = model.getBatches()[mesh.firstBatch + i];
		if (batch.flags & Model::kBatchPortal)
			continue;
		// These materials have a variant for the garden and for the laboratory
		Common::String materialName = model.getMaterials()[batch.material];
		if (materialName.hasPrefix("|") && (room == _house.getGarden() || roomName.equalsIgnoreCase("r_lab")))
			materialName += '|';
		const Material &material = _materialManager.getMaterial(materialName);

		const Math::Vector3d *positions = &model.getPositions()[batch.firstVertex];
		const Math::Vector3d *normals = &model.getNormals()[batch.firstVertex];
		const Color *colors = &_lightMaps.getColors()[batch.firstVertex];
		VertexArrays vertices = {positions, &model.getTexCoords()[batch.firstVertex], colors, nullptr};
		if (material.opacity < 255) {
			_colors.assign(colors, colors + batch.vertexCount);
			for (Color &color : _colors)
				color.a = material.opacity;
			vertices.colors = _colors.data();
		}
		if (material.specular > 0.0f && lights) {
			_specularColors.resize(batch.vertexCount);
			for (uint j = 0; j < batch.vertexCount; j++) {
				Math::Vector3d position = positions[j];
				Math::Vector3d normal = normals[j];
				houseNode.matrix.transform(&position, true);
				houseNode.matrix.transform(&normal, false);
				const float specular = lights->computeSpecular(position, normal, _camera.getPosition(), material);
				_specularColors[j] = Color::fromBrightness(specular, vertices.colors[j].a);
			}
			vertices.specularColors = _specularColors.data();
		}
		const RenderState state = getRenderState(material, batch, nullptr);
		drawTriangles(state, vertices, houseNode.matrix, &model.getIndices()[batch.firstIndex], batch.indexCount, material.isBackground);
	}

	if (level == 0)
		drawLightMaps(number);
}

void Scene::drawLightMaps(int node) {
	const Model &model = _world.getHouseModel();
	_gfx.setModelMatrix(_houseNodes[node].matrix);
	for (const LightMaps::Patch &patch : _lightMaps.getPatches(node)) {
		const uint32 firstVertex = patch.batch->firstVertex;
		const Math::Vector2d *texCoords = &_lightMaps.getTexCoords()[firstVertex];
		const VertexArrays vertices = {&model.getPositions()[firstVertex], texCoords, &_lightMaps.getColors()[firstVertex], nullptr};
		const bool doubleSided = patch.batch->flags & Model::kBatchDoubleSided;
		const RenderState state(_lightMaps.getTexture(patch.texture), kBlendMultiply, doubleSided);
		_gfx.drawTriangles(state, vertices, &model.getIndices()[patch.firstIndex], patch.indexCount);
	}
}

void Scene::drawObjects(int room, const Frustum &frustum) {
	for (uint i = World::kFirstObject; i < _world.getObjectCount(); i++) {
		const Object *object = _world.getObject(i);
		if (!object || object->room != room || !object->visible || object->holder != -1)
			continue;
		const Math::Matrix4 matrix = object->getMatrix();
		Common::Array<Math::Matrix4> pose;
		if (!drawObject(*object, *object, matrix, frustum, pose))
			continue;
		const Object *held = _world.getObject(object->held);
		Common::Array<Math::Matrix4> heldPose;
		if (held && (uint)object->heldNode < pose.size())
			drawObject(*held, *object, matrix * pose[object->heldNode] * held->getMatrix(), frustum, heldPose);
	}
}

/**
 * Draw an object if it is visible
 *
 * @param holder	the object that holds it, which determines the lighting, or the object itself
 * @param pose		set to the transformations of the nodes
 */
bool Scene::drawObject(const Object &object, const Object &holder, const Math::Matrix4 &matrix, const Frustum &frustum,
		Common::Array<Math::Matrix4> &pose) {
	const float kLowDetailSize = 0.05f;
	const float kHideDetailsSize = 0.025f;
	const Model &model = *_world.getModel(object.model);
	const int frame = object.animationStart + object.frame;
	Math::Vector3d center = model.getCenter(frame);
	matrix.transform(&center, true);
	if (!frustum.isSphereInside(center, model.getRadius()))
		return false;

	const float distance = center.getDistanceTo(_camera.getPosition());
	const float size = model.getRadius() / distance * _modelParams.getObjParam(model.getName(), "lodk", 1.0f);
	const bool lowDetail = size < kLowDetailSize;
	const bool hideDetails = size < kHideDetailsSize && _modelParams.hasObjParam(model.getName(), "loddis");
	const bool isLit = _lightManager.getLightGroup(_house.getRoom(holder.room).name) != nullptr;
	const ObjectLight light = computeObjectLight(holder, center);
	model.getPose(frame, pose);
	for (uint i = 0; i < pose.size(); i++) {
		const Model::Node &node = model.getNodes()[i];
		const bool hasLowDetail = node.meshes[1] != Model::kNone;
		if (node.meshes[0] == Model::kNone || (hideDetails && !hasLowDetail))
			continue;
		const Math::Matrix4 nodeMatrix = matrix * pose[i];
		const ObjectLight nodeLight = light.toNodeSpace(nodeMatrix);
		drawObjectNode(object, model, i, lowDetail && hasLowDetail ? 1 : 0, nodeMatrix, isLit ? &nodeLight : nullptr);
	}
	return true;
}

ObjectLight Scene::computeObjectLight(const Object &object, const Math::Vector3d &center) const {
	ObjectLight light(center, _camera.getPosition());
	float depth;
	float zoneAmount = 0.0f;
	if (const House::Zone *zone = _house.findZone(object.room, object.position, depth)) {
		if (const LightGroup *lights = _lightManager.getLightGroup(zone->name)) {
			zoneAmount = depth > lights->transitionDistance ? 1.0f : depth / lights->transitionDistance;
			light.addGroup(*lights, zoneAmount);
		}
	}
	const LightGroup *lights = _lightManager.getLightGroup(_house.getRoom(object.room).name);
	if (lights && zoneAmount < 1.0f)
		light.addGroup(*lights, 1.0f - zoneAmount);
	return light;
}

/** @param light	in the space of the node, or nullptr for a white ambient light */
void Scene::drawObjectNode(const Object &object, const Model &model, int node, int level, const Math::Matrix4 &matrix,
		const ObjectLight *light) {
	const Model::Mesh &mesh = model.getMeshes()[model.getNodes()[node].meshes[level]];
	for (int i = 0; i < mesh.batchCount; i++) {
		const Model::Batch &batch = model.getBatches()[mesh.firstBatch + i];
		const Material &material = _materialManager.getMaterial(model.getMaterials()[batch.material]);
		const Math::Vector3d *positions = &model.getPositions()[batch.firstVertex];
		const Math::Vector3d *normals = &model.getNormals()[batch.firstVertex];
		const bool hasSpecular = light && material.specular > 0.0f;
		_colors.resize(batch.vertexCount);
		_specularColors.resize(batch.vertexCount);
		for (uint j = 0; j < batch.vertexCount; j++) {
			_colors[j] = Color::fromBrightness(light ? light->computeDiffuse(normals[j], material) : 255.0f, material.opacity);
			if (!hasSpecular)
				continue;
			const float specular = light->computeSpecular(normals[j], material);
			_specularColors[j] = Color::fromBrightness(specular, material.opacity);
			updateSparkle(object, &positions[j], matrix, specular, material.sparkleInterval);
		}

		RenderState state = getRenderState(material, batch, &object);
		VertexArrays vertices = {positions, &model.getTexCoords()[batch.firstVertex], _colors.data(), nullptr};
		if (hasSpecular)
			vertices.specularColors = _specularColors.data();
		if (object.metal && !material.isTransparent()) {
			state.texture = _materialManager.getTexture("ENVIR1.0");
			vertices.texCoords = computeEnvironmentMapping(batch, model, matrix);
		}
		drawTriangles(state, vertices, matrix, &model.getIndices()[batch.firstIndex], batch.indexCount);
	}
}

const Math::Vector2d *Scene::computeEnvironmentMapping(const Model::Batch &batch, const Model &model, const Math::Matrix4 &matrix) {
	// The texture also moves with the position of the object
	const Math::Vector3d center = _camera.worldToCamera(matrix.getPosition()) * 0.5f;
	const Math::Vector2d offset(center.x() - floorf(center.x()) + 0.5f, center.y() - floorf(center.y()) + 0.5f);
	_texCoords.resize(batch.vertexCount);
	for (uint i = 0; i < batch.vertexCount; i++) {
		Math::Vector3d normal = model.getNormals()[batch.firstVertex + i];
		matrix.transform(&normal, false);
		normal = _camera.getObject().toObjectSpace(normal) * 0.5f;
		_texCoords[i] = offset + Math::Vector2d(normal.x(), normal.y());
	}
	return _texCoords.data();
}

/** @param object	nullptr for the house */
RenderState Scene::getRenderState(const Material &material, const Model::Batch &batch, const Object *object) {
	const uint kStepsPerTexture = 22;
	int index = 0;
	if (material.kind == Material::kKindAnimated)
		index = _stepCount / kStepsPerTexture % material.textures.size();
	else if (object && material.kind == Material::kKindMouth)
		index = object->mouth;
	else if (object && material.kind == Material::kKindEyes)
		index = object->eyes;
	else if (object && material.kind == Material::kKindShadow)
		index = object->shadow;
	index = CLIP<int>(index, 0, material.textures.size() - 1);
	return RenderState(_materialManager.getTexture(material.textures[index]), material.blendMode, batch.flags & Model::kBatchDoubleSided);
}

/** Draw the opaque triangles, and store the transparent ones for later */
void Scene::drawTriangles(const RenderState &state, const VertexArrays &vertices, const Math::Matrix4 &matrix, const uint16 *indices,
		uint indexCount, bool isBackground) {
	if (state.blendMode == kBlendNone) {
		_gfx.setModelMatrix(matrix);
		_gfx.drawTriangles(state, vertices, indices, indexCount);
		return;
	}

	for (uint i = 0; i < indexCount; i += 3) {
		TransparentTriangle triangle(state);
		float minDepth = kFarClipPlane;
		float depthSum = 0.0f;
		for (int j = 0; j < 3; j++) {
			const uint16 index = indices[i + j];
			triangle.positions[j] = vertices.positions[index];
			matrix.transform(&triangle.positions[j], true);
			triangle.texCoords[j] = vertices.texCoords[index];
			triangle.colors[j] = vertices.colors[index];
			if (vertices.specularColors)
				triangle.specularColors[j] = vertices.specularColors[index];
			else
				triangle.specularColors[j] = Color::fromBrightness(0.0f, triangle.colors[j].a);
			const float depth = _camera.worldToCamera(triangle.positions[j]).z();
			minDepth = MIN(minDepth, depth);
			depthSum += depth;
		}
		triangle.depth = isBackground ? kFarClipPlane : 0.9f * minDepth + 0.1f * 0.3333f * depthSum;
		_transparentTriangles.push_back(triangle);
	}
}

void Scene::drawTransparentTriangles() {
	const uint16 indices[] = {0, 1, 2};
	Common::sort(_transparentTriangles.begin(), _transparentTriangles.end());
	_gfx.setModelMatrix(Math::Matrix4());
	for (const TransparentTriangle &triangle : _transparentTriangles) {
		bool hasSpecular = false;
		for (const Color &specularColor : triangle.specularColors)
			hasSpecular = hasSpecular || specularColor.r > 0;
		const Color *specularColors = hasSpecular ? triangle.specularColors : nullptr;
		const VertexArrays vertices = {triangle.positions, triangle.texCoords, triangle.colors, specularColors};
		_gfx.drawTriangles(triangle.state, vertices, indices, ARRAYSIZE(indices));
	}
	_transparentTriangles.clear();
}

/** Draw the glows as billboards, slightly in front of their lamps */
void Scene::drawGlows() {
	const float kMinDistanceFactor = 1.6f;
	const Math::Vector2d texCoords[] = {
		Math::Vector2d(0, 0),
		Math::Vector2d(1, 0),
		Math::Vector2d(1, 1),
		Math::Vector2d(0, 1)
	};
	const uint16 indices[] = {0, 2, 1, 3, 2, 0};
	for (Glow &glow : _glows) {
		const Math::Vector3d toCamera = _camera.getPosition() - glow.position;
		const float distance = toCamera.getMagnitude();
		if (glow.drawn || !_houseNodes[glow.lampNode].drawn || distance <= glow.lampSize * kMinDistanceFactor)
			continue;
		glow.drawn = true;

		const Math::Vector3d center = glow.position + toCamera * (glow.lampSize / distance);
		const float size = glow.size * (distance - glow.lampSize) / distance;
		Math::Vector3d positions[4];
		Color colors[4];
		for (int i = 0; i < 4; i++) {
			const Math::Vector2d corner = (texCoords[i] - Math::Vector2d(0.5f, 0.5f)) * size;
			positions[i] = center + _camera.getObject().toWorldSpace(Math::Vector3d(corner.getX(), corner.getY(), 0.0f));
			colors[i] = glow.color;
		}
		const RenderState state(_materialManager.getTexture("GLOW.0"), kBlendAdditive, true);
		drawTriangles(state, {positions, texCoords, colors, nullptr}, Math::Matrix4(), indices, ARRAYSIZE(indices));
	}
}

/** Draw the glows of the lamps that are too close to the camera, on top of everything else */
void Scene::drawNearGlows() {
	const float kMinDepth = 50.0f;
	for (const Glow &glow : _glows) {
		const float depth = _camera.worldToCamera(glow.position).z();
		if (glow.drawn || !_houseNodes[glow.lampNode].drawn || depth < kMinDepth)
			continue;
		const Math::Vector2d center = _camera.worldToScreen(glow.position);
		const float radius = glow.size / 2.0f * Camera::getFocalLength() / depth;
		const Math::Vector2d extent(radius, radius);
		const Math::Rect2d texRect(Math::Vector2d(0, 0), Math::Vector2d(1, 1));
		const RenderState state(_materialManager.getTexture("GLOW.0"), kBlendAdditive);
		_gfx.setupCameraOrtho();
		_gfx.drawRect2D(state, Math::Rect2d(center - extent, center + extent), texRect, glow.color);
	}
}

/** Draw the lines as billboards with a constant width on the screen */
void Scene::drawLines() {
	const float kWidth = 0.002f;
	const Math::Vector2d texCoords[4];
	const uint16 indices[] = {0, 1, 2, 0, 2, 3};
	const RenderState state(nullptr, kBlendNone, true);
	_gfx.setModelMatrix(Math::Matrix4());
	for (const Line &line : _world.getLines()) {
		if (line.group == -1 || line.start == line.end)
			continue;
		Math::Vector3d positions[4];
		for (int i = 0; i < 2; i++) {
			const Math::Vector3d &end = i == 0 ? line.start : line.end;
			Math::Vector3d side = Math::Vector3d::crossProduct(line.start - line.end, end - _camera.getPosition());
			side.normalize();
			side = side * (end.getDistanceTo(_camera.getPosition()) * kWidth / 2.0f);
			positions[i == 0 ? 0 : 3] = end + side;
			positions[i == 0 ? 1 : 2] = end - side;
		}
		const Color color = Color::fromRGB(line.color);
		const Color colors[] = {color, color, color, color};
		_gfx.drawTriangles(state, {positions, texCoords, colors, nullptr}, indices, ARRAYSIZE(indices));
	}
}

/** Maybe start a sparkle on a vertex, and update the position of the current one */
void Scene::updateSparkle(const Object &object, const Math::Vector3d *vertex, const Math::Matrix4 &matrix, float specular,
		int interval) {
	const float kMinSpecular = 71.0f;
	const uint kProbability = 50;
	const uint kStepsPerInterval = 48;
	if (!_sparkle.active) {
		if (interval == 0 || specular < kMinSpecular || _stepCount - _sparkle.start <= _sparkle.interval)
			return;
		if (_rnd.getRandomNumber(kProbability - 1) != 0)
			return;
		_sparkle.active = true;
		_sparkle.start = _stepCount;
		_sparkle.interval = interval * kStepsPerInterval;
		_sparkle.angle = 0.0f;
		_sparkle.objectSerial = object.serial;
		_sparkle.vertex = vertex;
	}
	if (_sparkle.objectSerial == object.serial && _sparkle.vertex == vertex) {
		_sparkle.position = *vertex;
		matrix.transform(&_sparkle.position, true);
	}
}

/** Draw the sparkle, which grows and then shrinks. There is a model for each size. */
void Scene::drawSparkle() {
	const uint kDuration = 300;
	const uint kStepsPerSize = 20;
	const uint kMaxSize = 4;
	const uint kLongInterval = 3000;
	const int kSmallestModel = 244;
	const float kSpin = 0.0015f;
	if (!_sparkle.active)
		return;
	const uint time = _stepCount - _sparkle.start;
	if (time > kDuration) {
		_sparkle.active = false;
		_sparkle.start = _stepCount;
		return;
	}
	_sparkle.angle += time * kSpin;
	uint size = MIN(MIN(time, kDuration - time) / kStepsPerSize, kMaxSize);
	if (_sparkle.interval > kLongInterval)
		size = MIN<uint>(size, 1);

	Object star;
	star.model = kSmallestModel - size;
	star.position = _sparkle.position;
	star.setAngles(star.getAnglesTo(_camera.getPosition(), Math::Vector3d(0.0f, 1.0f, 0.0f)));
	star.rotate(Math::Vector3d(0.0f, 0.0f, _sparkle.angle));
	const Model *model = _world.getModel(star.model);
	if (!model)
		return;
	Common::Array<Math::Matrix4> pose;
	model->getPose(0, pose);
	for (uint i = 0; i < pose.size(); i++) {
		if (model->getNodes()[i].meshes[0] != Model::kNone)
			drawObjectNode(star, *model, i, 0, star.getMatrix() * pose[i], nullptr);
	}
}

} // End of namespace MagicTurn
