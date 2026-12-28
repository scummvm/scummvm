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

#ifndef DIRECTOR_LINGO_XTRAS_D_DRACCESS_H
#define DIRECTOR_LINGO_XTRAS_D_DRACCESS_H

namespace Director {

class DrAccessXtraObject : public Object<DrAccessXtraObject> {
public:
	DrAccessXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace DrAccessXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_resolveFName(int nargs);
void m_typeCount(int nargs);
void m_typeName(int nargs);
void m_dumpTypes(int nargs);
void m_dumpAppInfo(int nargs);
void m_playerProp(int nargs);
void m_setPlayerProp(int nargs);
void m_rgbToIndex(int nargs);
void m_indexToRgb(int nargs);
void m_castCount(int nargs);
void m_movieProp(int nargs);
void m_setMovieProp(int nargs);
void m_movieToLoop(int nargs);
void m_loopToMovie(int nargs);
void m_makeLoop(int nargs);
void m_labelFrame(int nargs);
void m_labelName(int nargs);
void m_setLabel(int nargs);
void m_addXcast(int nargs);
void m_castProp(int nargs);
void m_setCastProp(int nargs);
void m_indexOfCast(int nargs);
void m_usedMemList(int nargs);
void m_memNameToInd(int nargs);
void m_createMem(int nargs);
void m_deleteMem(int nargs);
void m_dupeMem(int nargs);
void m_castMemProp(int nargs);
void m_setCastMemProp(int nargs);
void m_xferMedia(int nargs);

} // End of namespace DrAccessXtra

} // End of namespace Director

#endif
