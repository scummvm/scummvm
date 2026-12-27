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

#ifndef DIRECTOR_LINGO_XTRAS_S_SPEECHXTRA_H
#define DIRECTOR_LINGO_XTRAS_S_SPEECHXTRA_H

namespace Director {

class SpeechXtraXtraObject : public Object<SpeechXtraXtraObject> {
public:
	SpeechXtraXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace SpeechXtraXtra {

extern const char *xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

extern const BuiltinProto builtins[];

void m_voiceCount(int nargs);
void m_voiceGet(int nargs);
void m_voiceGetAll(int nargs);
void m_voiceGetPitch(int nargs);
void m_voiceGetRate(int nargs);
void m_voiceGetVolume(int nargs);
void m_voiceInitialize(int nargs);
void m_voicePause(int nargs);
void m_voiceResume(int nargs);
void m_voiceSet(int nargs);
void m_voiceSetPitch(int nargs);
void m_voiceSetRate(int nargs);
void m_voiceSetVolume(int nargs);
void m_voiceSpeak(int nargs);
void m_voiceState(int nargs);
void m_voiceStop(int nargs);
void m_voiceWordPos(int nargs);

} // End of namespace SpeechXtraXtra

} // End of namespace Director

#endif
