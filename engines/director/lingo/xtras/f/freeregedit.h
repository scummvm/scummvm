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

#ifndef DIRECTOR_LINGO_XTRAS_F_FREEREGEDIT_H
#define DIRECTOR_LINGO_XTRAS_F_FREEREGEDIT_H

namespace Director {

class FreeRegEditXtraObject : public Object<FreeRegEditXtraObject> {
public:
	FreeRegEditXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace FreeRegEditXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_freeReadRegString(int nargs);
void m_freeReadRegNum(int nargs);
void m_freeWriteRegString(int nargs);
void m_freeWriteRegNum(int nargs);
void m_freeCreateRegKey(int nargs);
void m_freeDeleteRegKey(int nargs);
void m_freeEnumRegKey(int nargs);
void m_freeEnumRegValue(int nargs);
void m_freeReadINI(int nargs);
void m_freeWriteINI(int nargs);
void m_freeIsNT(int nargs);
void m_freeDeleteRegValue(int nargs);
void m_freeReadINISection(int nargs);
void m_freeDeleteINISection(int nargs);
void m_freeReadINISectionNames(int nargs);

} // End of namespace FreeRegEditXtra

} // End of namespace Director

#endif
