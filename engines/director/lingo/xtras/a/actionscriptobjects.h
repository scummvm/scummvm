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

#ifndef DIRECTOR_LINGO_XTRAS_A_ACTIONSCRIPTOBJECTS_H
#define DIRECTOR_LINGO_XTRAS_A_ACTIONSCRIPTOBJECTS_H

namespace Director {

class ActionScriptObjectsXtraObject : public Object<ActionScriptObjectsXtraObject> {
public:
	ActionScriptObjectsXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace ActionScriptObjectsXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];
extern const BuiltinProto builtins[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_newObject(int nargs);
void m_setCallback(int nargs);
void m_clearASObjects(int nargs);
void m_commonPlayerOptions(int nargs);

} // End of namespace ActionScriptObjectsXtra

} // End of namespace Director

#endif
