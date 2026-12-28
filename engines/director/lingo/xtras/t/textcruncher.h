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

#ifndef DIRECTOR_LINGO_XTRAS_T_TEXTCRUNCHER_H
#define DIRECTOR_LINGO_XTRAS_T_TEXTCRUNCHER_H

namespace Director {

class TextCruncherXtraObject : public Object<TextCruncherXtraObject> {
public:
	TextCruncherXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace TextCruncherXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_SetPosition(int nargs);
void m_GetPosition(int nargs);
void m_SetCaseSensitivity(int nargs);
void m_FindFirst(int nargs);
void m_FindNext(int nargs);
void m_FindPrevious(int nargs);
void m_FindAll(int nargs);
void m_ReplaceFirst(int nargs);
void m_ReplaceNext(int nargs);
void m_ReplaceAll(int nargs);
void m_ToUpperCase(int nargs);
void m_ToLowerCase(int nargs);
void m_GetWordOfCharPosition(int nargs);
void m_GetLineOfCharPosition(int nargs);
void m_GetItemOfCharPosition(int nargs);
void m_HardWrapText(int nargs);
void m_HardCenterText(int nargs);
void m_HardAlignTextRight(int nargs);
void m_GetListOfWords(int nargs);
void m_GetListOfLines(int nargs);
void m_GetListOfItems(int nargs);

} // End of namespace TextCruncherXtra

} // End of namespace Director

#endif
