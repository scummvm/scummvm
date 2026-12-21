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


#ifndef NGI_ANIGAMES_CLIENT_LISTS_H
#define NGI_ANIGAMES_CLIENT_LISTS_H

#include "common/array.h"
#include "common/ptr.h"
#include "common/str.h"
#include "common/str-array.h"

#include "ngi/adv/anigames/interface.h"

namespace NGI {

namespace AniGames {

/** The lines of a section of ani_moves.ini go to slot 0 (ListBase, 10004AA0, 10005E50) */
class ListBase {
public:
	ListBase(IGameServer *server) : _server(server) {}
	virtual ~ListBase() {}

	/** ListBase_loadKind (100057B0): the section of the kind of the scene */
	bool loadKind(int kind);
	/** ListBase_parseSection (100058D0): key before the first space, value up to the first slash */
	void parseSection(const Common::StringArray &lines);
	/** The name of the section of a kind (the table of 100055C0), null for a kind without one */
	static const char *sectionName(int kind);
	/** GetPrivateProfileSectionA: the lines of a section, comments and empty lines left out */
	static bool readSection(const Common::String &path, const Common::String &section, Common::StringArray &lines);

	virtual void addLine(const Common::String &key, const Common::String &value) = 0;

protected:
	IGameServer *_server;
};

/** ParamList (vtable off_1007F014): `set NAME,milliseconds` */
class ParamList : public ListBase {
public:
	struct Param {
		Common::String _name;
		int _value;
	};

	ParamList(IGameServer *server) : ListBase(server) {}

	void addLine(const Common::String &key, const Common::String &value) override;
	/** ParamList_reload (10004A60) */
	void reload(int kind);

	uint size() const { return _params.size(); }
	const Param &at(uint index) const { return _params[index]; }
	/** The value of a name (case-sensitive), false when it is not in the list */
	bool find(const Common::String &name, int &value) const;
	/** ParamList_getFrames (10004D90): the milliseconds of a name in frames of 12 a second */
	uint getFrames(const char *name) const;
	/** ParamList_getValue (10004E60): the milliseconds of a name */
	int getValue(const char *name) const;

private:
	Common::Array<Param> _params;
};

/** PlayList (vtable off_1007F020): `play file.wav,milliseconds`, played at 12 frames a second */
class PlayList : public ListBase {
public:
	struct Play {
		Common::SharedPtr<ISound> _sound;
		int _frame;
	};

	PlayList(IGameServer *server) : ListBase(server) {}

	void addLine(const Common::String &key, const Common::String &value) override;
	/** PlayList_reload (10005E10) */
	void reload(int kind);
	/** PlayList_pulse (10006160): the sounds of the frame play once */
	void pulse(int frame);

	uint size() const { return _plays.size(); }
	const Play &at(uint index) const { return _plays[index]; }

private:
	Common::Array<Play> _plays;
};

} // End of namespace AniGames

} // End of namespace NGI

#endif
