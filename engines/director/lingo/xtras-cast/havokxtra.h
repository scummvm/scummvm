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
#ifndef DIRECTOR_LINGO_XTRAS_CAST_HAVOKXTRA_H
#define DIRECTOR_LINGO_XTRAS_CAST_HAVOKXTRA_H

#include "director/castmember/xtra.h"

namespace Director {

class W3DWorld;
struct HavokWorld;

namespace HavokXtra {

extern const XlibFileDesc fileNames[];

// They do nothing, but then it is known that the game has the Xtra
void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

CastMember *createCastMember(Cast *cast, uint16 castId, XtraCastMember *xtra);

} // End of namespace HavokXtra

struct HavokCallback {
	Common::String handler;
	Datum script;
};

// "Havok" physics cast member (D8.5+), it moves the models of a shockwave3d member
class HavokXtraCastMember : public XtraCastMember {
public:
	HavokXtraCastMember(Cast *cast, uint16 castId, XtraCastMember &source);
	~HavokXtraCastMember() { shutdown(); }

	// The copy is not initialized
	CastMember *duplicate(Cast *cast, uint16 castId) override { return (CastMember *)(new HavokXtraCastMember(cast, castId, *this)); }

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
	void setProp(const Common::String &propName, const Datum &value, bool force = false) override;
	Symbol getMethod(const Common::String &methodName) override;

	void initialize(const Common::SharedPtr<W3DWorld> &models, double tolerance, double scale);
	bool hasFile() const;
	// With the bodies of the HKE file. Returns false if it is damaged.
	bool initialize(const Common::SharedPtr<W3DWorld> &models);
	void shutdown();	// Waits for the end of step()
	void reset();
	void step();

	Common::SharedPtr<HavokWorld> _world;	// nullptr if it is not initialized
	double _tolerance = 0.1;
	double _scale = 0;
	double _timeStep = 0.025f;
	int _subSteps = 5;
	float _deactivation[2] = { 2.0f, 0.1f };
	float _drag[2] = { 0, 0 };
	bool _hasDrag = true;	// In Director it has no effect anymore after the first shutdown() or reset()
	Common::Array<HavokCallback> _stepCallbacks;	// Also without a world
	bool _isStepping = false, _isEnding = false;
};

} // End of namespace Director

#endif
