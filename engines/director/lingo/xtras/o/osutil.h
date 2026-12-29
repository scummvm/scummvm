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

#ifndef DIRECTOR_LINGO_XTRAS_O_OSUTIL_H
#define DIRECTOR_LINGO_XTRAS_O_OSUTIL_H

namespace Director {

class OSUtilXtraObject : public Object<OSUtilXtraObject> {
public:
	OSUtilXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;
};

namespace OSUtilXtra {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_OSUtil(int nargs);
void m_OSFileCreate(int nargs);
void m_OSFileModify(int nargs);
void m_OSFileBackup(int nargs);
void m_OSResourceForkSize(int nargs);
void m_OSDataForkSize(int nargs);
void m_OSVolumeCreate(int nargs);
void m_OSVolumeModify(int nargs);
void m_OSVolumeBackup(int nargs);
void m_OSVolumeSize(int nargs);
void m_OSVolumeFree(int nargs);
void m_OSVolumeFiles(int nargs);
void m_OSVolumeFolders(int nargs);
void m_OSVolumeList(int nargs);
void m_OSSpecialPath(int nargs);
void m_OSRename(int nargs);
void m_OSDelete(int nargs);
void m_OSMove(int nargs);
void m_OSGetFileInfo(int nargs);
void m_OSSetFileInfo(int nargs);
void m_OSGetFileFlags(int nargs);
void m_OSSetFileFlagBundle(int nargs);
void m_OSSetFileFlagInvisible(int nargs);
void m_OSSetFileFlagNameLocked(int nargs);
void m_OSSetFileFlagCustomIcon(int nargs);
void m_OSSetFileFlagBeenInited(int nargs);
void m_OSSetFileFlagArchive(int nargs);
void m_OSSetFileFlagReadOnly(int nargs);
void m_OSSetFileFlagSystem(int nargs);
void m_OSGetComment(int nargs);
void m_OSSetComment(int nargs);
void m_OSCreateDir(int nargs);
void m_OSIsDirectory(int nargs);
void m_OSGetFileNamesinFolder(int nargs);
void m_OSResourceCopy(int nargs);
void m_OSDataCopy(int nargs);
void m_OSFileCopy(int nargs);
void m_OSFlattenMovie(int nargs);
void m_OSIsPowerPC(int nargs);
void m_OSGestalt(int nargs);
void m_OSConstDate(int nargs);
void m_OSOwnerName(int nargs);
void m_OSMachineName(int nargs);
void m_OSSelectVolume(int nargs);
void m_OSSelectFolder(int nargs);
void m_OSQTVersion(int nargs);
void m_OSSMVersion(int nargs);
void m_OSUtilVersion(int nargs);
void m_OSSelectFile(int nargs);
void m_OSFlushEvents(int nargs);
void m_OSFlushEventsMask(int nargs);
void m_OSSetEventMask(int nargs);
void m_OSClearEventMask(int nargs);
void m_OSSetFileCreate(int nargs);
void m_OSSetFileModify(int nargs);
void m_OSSetFileBackup(int nargs);
void m_OSFontList(int nargs);
void m_OSSetScreenDump(int nargs);
void m_OSSearchTypeCreator(int nargs);
void m_OSSearchFileName(int nargs);
void m_OSEject(int nargs);
void m_OSGetDriverName(int nargs);
void m_OSStripDataFork(int nargs);
void m_OSStripResourceFork(int nargs);
void m_OSSetFileLock(int nargs);
void m_OSGetProcess(int nargs);
void m_OSGetProcessList(int nargs);
void m_OSKillProcess(int nargs);
void m_OSPowerKey(int nargs);
void m_OSVolumeSerialNumber(int nargs);
void m_OSToRegister(int nargs);
void m_OSRegister(int nargs);

} // End of namespace OSUtilXtra

} // End of namespace Director

#endif
