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
#include "director/director.h"
#include "director/movie.h"
#include "director/lingo/xtras-cast/physicsvalues.h"
#include "director/lingo/xtras-cast/shockwave3dxtra.h"

namespace Director {

namespace PhysicsValues {

int findName(const char *const *names, const Common::String &name) {
	for (int i = 0; names[i]; i++)
		if (name.equalsIgnoreCase(names[i]))
			return i;
	return -1;
}

Symbol findMethod(const MethodProto *protos, const Common::String &name, AbstractObject *target) {
	Symbol sym;
	for (const MethodProto *m = protos; m->name; m++) {
		if (!name.equalsIgnoreCase(m->name))
			continue;

		sym.name = new Common::String(m->name);
		sym.type = HBLTIN;
		sym.nargs = m->minArgs;
		sym.maxArgs = m->maxArgs;
		sym.u.bltin = m->func;
		sym.target = target;
		break;
	}

	return sym;
}

Datum makeSymbol(const Common::String &name) {
	Datum d(name);
	d.type = SYMBOL;
	return d;
}

Datum makeVector(const Math::Vector3d &vector) {
	return Datum(new VectorObject(vector));
}

Datum makeList() {
	Datum d;
	d.type = ARRAY;
	d.u.farr = new FArray;
	return d;
}

Datum makeRotation(const Math::Quaternion &rotation) {
	Math::Vector3d axis(rotation.x(), rotation.y(), rotation.z());
	const float length = axis.length();
	Datum list = makeList();
	list.u.farr->arr.push_back(makeVector(length > 0.00001f ? axis * (1 / length) : Math::Vector3d(1, 0, 0)));
	list.u.farr->arr.push_back(Datum(length > 0.00001f ? 2 * atan2(length, rotation.w()) * 180 / M_PI : 0.0));
	return list;
}

bool getVector(const Datum &value, Math::Vector3d &vector) {
	const VectorObject *object = LingoValues::toVector(value);
	if (object)
		vector = object->_vector;
	return object != nullptr;
}

bool isNumber(const Datum &value) {
	return value.type == INT || value.type == FLOAT;
}

bool getRotation(const Datum &value, Math::Quaternion &rotation) {
	Math::Vector3d axis;
	if (value.type != ARRAY || value.u.farr->arr.size() != 2 || !getVector(value.u.farr->arr[0], axis) || !isNumber(value.u.farr->arr[1]))
		return false;

	if (axis.length() > 0)
		axis.normalize();
	else
		axis = Math::Vector3d(1, 0, 0);

	const float angle = value.u.farr->arr[1].asFloat() * M_PI / 360;
	axis *= sinf(angle);
	rotation = Math::Quaternion(axis.x(), axis.y(), axis.z(), cosf(angle));

	return true;
}

bool checkVector(const Datum &value, Math::Vector3d &vector) {
	const bool isVector = getVector(value, vector);
	if (!isVector)
		g_lingo->lingoError("Vector expected");
	return isVector;
}

Shockwave3DXtraCastMember *getWorldMember(const Datum &value) {
	Shockwave3DXtraCastMember *member = nullptr;
	if (value.type == CASTREF || value.type == STRING) {
		const CastMemberID id = value.asMemberID();
		member = Shockwave3DXtraCastMember::from(g_director->getCurrentMovie()->getCastMember(id));
	}

	if (member)
		member->load();
	else
		g_lingo->lingoError("Cast member expected");

	return member;
}

} // End of namespace PhysicsValues

} // End of namespace Director
