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

/*************************************
 *
 * HKE files, the scenes which the exporters of Havok write.
 *
 * The first byte is 'A' for a text or 'B' for a binary file. Both have the same content:
 * keywords and values in a fixed order. In a text they are separated by white space, and a
 * space inside a name is 0x80. In a binary file a keyword is its hash, after a mark if it
 * begins or ends a section, a string ends with a zero, a bool has one byte, and all other
 * values have 32 bits, little endian. Older binary files do not have the marks.
 *
 * What only belongs to the preview (cameras, materials, lights, display bodies) and the
 * markers are skipped.
 *
 *************************************/

#include "common/endian.h"
#include "common/textconsole.h"

#include "director/lingo/xtras-cast/havokfile.h"

namespace Director {

namespace {

const uint32 kSectionMark = 0x12abcdef;

class HavokReader {
public:
	HavokReader(const Common::Array<byte> &data) : _pos(data.data() + 1), _end(data.data() + data.size()), _isBinary(data[0] == 'B') {}

	bool isGood() const { return _isGood; }
	bool fail() { return _isGood = false; }

	bool accept(const char *keyword);	// Only moves on if it is the next one
	void expect(const char *keyword) { _isGood = accept(keyword) && _isGood; }
	void skipTo(const char *keyword);	// Behind it
	Common::String readKeyword(const char *const *keywords);	// One of them, or an empty string
	Common::String readString();
	float readFloat();
	int readInt();
	bool readBool();
	Math::Vector3d readVector();
	Math::Quaternion readRotation();	// The angle and the axis

	float readFloat(const char *keyword) { expect(keyword); return readFloat(); }
	bool readBool(const char *keyword) { expect(keyword); return readBool(); }
	Common::String readString(const char *keyword) { expect(keyword); return readString(); }
	Math::Vector3d readVector(const char *keyword) { expect(keyword); return readVector(); }
	Math::Quaternion readRotation(const char *keyword) { expect(keyword); return readRotation(); }

private:
	static uint32 getHash(const Common::String &text);
	Common::String readWord();
	uint32 readBits();
	uint32 readHash();

	const byte *_pos, *const _end;
	const bool _isBinary;
	bool _isGood = true;
};

} // End of anonymous namespace

uint32 HavokReader::getHash(const Common::String &text) {
	uint32 hash = 0;
	for (uint i = 0; i < text.size(); i++) {
		hash = (hash << 4) + (byte)text[i];
		const uint32 high = hash & 0xf0000000;
		hash = (hash ^ (high >> 24)) & ~high;
	}
	return hash;
}

Common::String HavokReader::readWord() {
	Common::String word;
	while (_pos < _end && *_pos <= ' ')
		_pos++;
	while (_pos < _end && *_pos > ' ')
		word += (char)*_pos++;
	if (word.empty())
		fail();
	return word;
}

uint32 HavokReader::readBits() {
	if (_end - _pos < 4) {
		_pos = _end;
		fail();
		return 0;
	}
	_pos += 4;
	return READ_LE_UINT32(_pos - 4);
}

uint32 HavokReader::readHash() {
	if (!_isBinary)
		return getHash(readWord());
	const uint32 hash = readBits();
	return hash == kSectionMark ? readBits() : hash;
}

bool HavokReader::accept(const char *keyword) {
	const byte *const start = _pos;
	const bool wasGood = _isGood;
	if (readHash() == getHash(keyword) && _isGood)
		return true;
	_pos = start;
	_isGood = wasGood;
	return false;
}

void HavokReader::skipTo(const char *keyword) {
	const uint32 hash = getHash(keyword);
	if (!_isBinary) {
		while (_isGood && getHash(readWord()) != hash) {}
		return;
	}

	// The sizes of what is skipped are not known
	for (; _end - _pos >= 8; _pos++) {
		if (READ_LE_UINT32(_pos) == kSectionMark && READ_LE_UINT32(_pos + 4) == hash) {
			_pos += 8;
			return;
		}
	}

	fail();
}

Common::String HavokReader::readKeyword(const char *const *keywords) {
	const uint32 hash = readHash();
	for (; *keywords; keywords++)
		if (getHash(*keywords) == hash)
			return *keywords;
	return Common::String();
}

Common::String HavokReader::readString() {
	Common::String text;
	if (!_isBinary) {
		text = readWord();
		for (uint i = 0; i < text.size(); i++)
			if ((byte)text[i] == 0x80)
				text.setChar(' ', i);

		return text;
	}

	while (_pos < _end && *_pos)
		text += (char)*_pos++;
	if (_pos == _end)
		fail();
	else
		_pos++;

	return text;
}

float HavokReader::readFloat() {
	float value;
	if (_isBinary) {
		byte bytes[4];
		WRITE_LE_UINT32(bytes, readBits());
		value = READ_LE_FLOAT32(bytes);
	} else {
		value = atof(readWord().c_str());
	}

	if (fabsf(value) < 1e20f)
		return value;

	fail();		// Also if it is no number

	return 0;
}

int HavokReader::readInt() {
	return _isBinary ? (int)readBits() : atoi(readWord().c_str());
}

bool HavokReader::readBool() {
	if (!_isBinary)
		return readWord() == "TRUE";
	if (_pos == _end)
		return fail();
	return *_pos++ != 0;
}

Math::Quaternion getHavokRotation(const Math::Vector3d &axis, float angle) {
	const double part = sin(angle * 0.5);
	return Math::Quaternion(part * axis.x(), part * axis.y(), part * axis.z(), cos(angle * 0.5));
}

Math::Vector3d HavokReader::readVector() {
	const float x = readFloat(), y = readFloat(), z = readFloat();
	return Math::Vector3d(x, y, z);
}

Math::Quaternion HavokReader::readRotation() {
	const float angle = readFloat();
	const Math::Vector3d axis = readVector();
	return getHavokRotation(axis, angle);
}

static void readGeometry(HavokReader &reader, HavokFile &file) {
	if (!reader.accept("Inline")) {
		reader.skipTo("END_GEOMETRY");
		return;
	}

	file.geometryNames.push_back(reader.readString());
	HavokFile::Geometry geometry;
	for (int i = reader.readInt(); i > 0 && reader.isGood(); i--)
		geometry.points.push_back(reader.readVector());

	for (int i = reader.readInt(); i > 0 && reader.isGood(); i--) {
		for (int j = 0; j < 3; j++) {
			const uint index = reader.readInt();
			if (index < geometry.points.size())
				geometry.triangles.push_back(index);
			else
				reader.fail();
		}
	}

	reader.expect("END_GEOMETRY");
	if (geometry.triangles.empty())
		reader.fail();
	file.geometries.push_back(geometry);
}

static void readPrimitive(HavokReader &reader, int version, const HavokFile &file, HavokFile::Body &body) {
	static const char *const types[] = { "GeometricPrimitive", "SphericalPrimitive", "PlanarPrimitive", nullptr };
	const Common::String type = reader.readKeyword(types);
	if (type.empty()) {
		reader.skipTo("END_PRIMITIVE");
		return;
	}

	HavokFile::Primitive primitive;
	reader.readString();	// The name
	primitive.mass = reader.readFloat("MASS");
	primitive.rotation = reader.readRotation("ROTATION");
	primitive.translation = reader.readVector("TRANSLATION");

	if (type == types[0]) {
		primitive.type = HavokFile::Primitive::kGeometry;
		const Common::String name = reader.readString("GEOMETRY");
		primitive.geometry = 0;

		while (primitive.geometry < file.geometries.size() && file.geometryNames[primitive.geometry] != name)
			primitive.geometry++;
		if (primitive.geometry == file.geometries.size())
			reader.fail();
		if (version >= 140)
			primitive.isConvex = reader.readBool("CONVEX");
	} else if (type == types[1]) {
		primitive.type = HavokFile::Primitive::kSphere;
		primitive.radius = reader.readFloat("RADIUS");
	} else {
		primitive.type = HavokFile::Primitive::kPlane;
		primitive.normal = reader.readVector("PLANE");
		primitive.distance = reader.readFloat();
		if (primitive.normal.length() == 0)
			reader.fail();
	}

	primitive.hasNoCollisions = reader.readBool("COLLISIONS_DISABLED");
	reader.expect("END_PRIMITIVE");
	body.primitives.push_back(primitive);
}

static void readBody(HavokReader &reader, int version, HavokFile &file) {
	HavokFile::Body body;
	body.name = reader.readString();
	body.restitution = reader.readFloat("ELLASTICITY");
	body.friction = reader.readFloat("STATIC_FRICTION");
	reader.readFloat("DYNAMIC_FRICTION");	// Lingo only knows the other one

	body.rotation = reader.readRotation("ROTATION");
	body.translation = reader.readVector("TRANSLATION");
	body.linearVelocity = reader.readVector("LINEAR_VELOCITY");
	body.angularVelocity = reader.readVector("ANGULAR_VELOCITY");
	body.hasNoCollisions = reader.readBool("COLLISIONS_DISABLED");
	body.isActive = reader.readBool("ACTIVE");
	body.displacement = reader.readVector("DISPLACEMENT");

	while (reader.accept("DISPLAY_BODY")) {
		reader.readString();
		if (version >= 160)
			reader.expect("CASTS_SHADOWS");
		reader.readBool();
	}

	while (reader.accept("BEGIN_PRIMITIVE"))
		readPrimitive(reader, version, file, body);
	reader.expect("END_RIGID_BODY");
	if (body.primitives.empty())
		reader.fail();
	body.collection = file.collections.size() - 1;
	file.bodies.push_back(body);
}

static void readPair(HavokReader &reader, HavokFile &file) {
	HavokFile::Pair pair;
	for (auto &it : pair.names)
		it = reader.readString();
	file.disabledPairs.push_back(pair);
}

static void readCollection(HavokReader &reader, int version, HavokFile &file) {
	static const char *const solvers[] = { "Euler", "RK45", nullptr };
	if (!reader.accept("RBCollection")) {
		reader.skipTo("END_COLLECTION");
		return;
	}

	HavokFile::Collection collection;
	collection.name = reader.readString();
	reader.expect("ODE_SOLVER");
	collection.isRungeKutta = reader.readKeyword(solvers) == solvers[1];
	file.collections.push_back(collection);
	reader.readFloat("REFRESH_RATE");

	while (reader.accept("BEGIN_RIGID_BODY"))
		readBody(reader, version, file);
	while (reader.accept("NO_COLLISION"))
		readPair(reader, file);
	reader.expect("END_COLLECTION");
}

static void readAction(HavokReader &reader, int version, HavokFile &file) {
	static const char *const types[] = { "Spring", "Dashpot", "AngularDashpot", "Drag", "Deactivator", nullptr };
	const Common::String type = reader.readKeyword(types);
	if (type.empty()) {
		reader.skipTo("END_ACTION");
		return;
	}

	HavokFile::Action action;
	action.name = reader.readString();

	if (type == types[3]) {
		file.hasDrag = true;
		action.type = HavokFile::Action::kDrag;
		file.drag[0] = reader.readFloat("LINEAR_DRAG");
		file.drag[1] = reader.readFloat("ANGULAR_DRAG");

		reader.expect("END_ACTION");
		file.actions.push_back(action);
		return;
	}

	const Common::String collection = reader.readString("COLLECTION");
	for (uint i = 0; i < file.collections.size(); i++)
		if (file.collections[i].name == collection)
			action.collection = i;

	if (type == types[4]) {	// Director does not use the values
		reader.readFloat("ENERGY");
		reader.readFloat("PERIOD");
		reader.expect("SAMPLES");
		reader.readInt();
		reader.expect("END_ACTION");
		return;
	}

	if (type == types[0]) {
		action.type = HavokFile::Action::kSpring;
		action.bodies[0] = reader.readString("BODY_A");
		action.points[0] = reader.readVector("POINT_A");
		action.bodies[1] = reader.readString("BODY_B");
		action.points[1] = reader.readVector("POINT_B");
		action.strength = reader.readFloat("RESTITUTION");
		action.restLength = reader.readFloat("REST_LENGTH");
		action.damping = reader.readFloat("DAMPING");

		if (version >= 140) {
			action.onCompression = reader.readBool("ON_COMPRESSION");
			action.onExtension = reader.readBool("ON_EXTENSION");
		}
	} else {
		const bool isLinear = type == types[1];
		action.type = isLinear ? HavokFile::Action::kDashpot : HavokFile::Action::kAngularDashpot;
		action.strength = reader.readFloat("STRENGTH");
		action.damping = reader.readFloat("DAMPING");

		const bool hasTwo = reader.readBool("TWO_BODIES");
		action.bodies[0] = reader.readString("BODY_A");
		if (isLinear)
			action.points[0] = reader.readVector("LOCAL_POINT_A");
		if (hasTwo)
			action.bodies[1] = reader.readString("BODY_B");
		if (isLinear)
			action.points[1] = reader.readVector(hasTwo ? "LOCAL_POINT_B" : "WORLD_POINT_A");
		else
			action.rotation = reader.readRotation("ROTATION");
	}

	reader.expect("END_ACTION");
	file.actions.push_back(action);
}

static void readSubspace(HavokReader &reader, int version, HavokFile &file) {
	reader.readString();
	file.gravity = reader.readVector("GRAVITY");
	file.tolerance = reader.readFloat("TOLERANCE");
	reader.expect("RESOLVER");
	static const char *const resolvers[] = { "ComplexFriction", nullptr };
	if (reader.readKeyword(resolvers).empty())
		warning("HavokFile: Unknown resolver, uses %s", resolvers[0]);

	while (reader.isGood() && !reader.accept("END_SUBSPACE")) {
		if (reader.accept("BEGIN_COLLECTION"))
			readCollection(reader, version, file);
		else if (reader.accept("NO_COLLISION"))
			readPair(reader, file);
		else if (reader.accept("BEGIN_ACTION"))
			readAction(reader, version, file);
		else
			reader.fail();
	}
}

bool HavokFile::read(const Common::Array<byte> &data) {
	if (data.empty() || (data[0] != 'A' && data[0] != 'B'))
		return false;

	HavokReader reader(data);
	reader.expect("BEGIN_WORLD");
	reader.readString();
	reader.expect("VERSION");
	const int version = reader.readInt();
	scale = reader.readFloat("WORLD_SCALE");
	if (reader.accept("BEGIN_DISPLAY_WORLD"))
		reader.skipTo("END_DISPLAY_WORLD");

	while (reader.isGood() && !reader.accept("END_WORLD")) {
		if (reader.accept("BEGIN_GEOMETRY"))
			readGeometry(reader, *this);
		else if (reader.accept("BEGIN_SUBSPACE"))
			readSubspace(reader, version, *this);
		else if (reader.accept("BEGIN_MARKER_LIST"))
			reader.skipTo("END_MARKER_LIST");
		else
			reader.fail();
	}

	return reader.isGood() && scale > 0;
}

} // End of namespace Director
