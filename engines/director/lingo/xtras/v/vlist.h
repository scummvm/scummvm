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

#ifndef DIRECTOR_LINGO_XTRAS_V_VLIST_H
#define DIRECTOR_LINGO_XTRAS_V_VLIST_H

namespace Director {

class VListXtraObject : public Object<VListXtraObject> {
public:
	VListXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;

	Common::String _fileName;
};

namespace VListXtra {

extern const char *const xlibName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

void m_new(int nargs);
void m_write(int nargs);
void m_read(int nargs);
void m_compression(int nargs);
void m_binarymode(int nargs);
void m_fileExist(int nargs);
void m_fileSpace(int nargs);
void m_fileDialogOpen(int nargs);
void m_fileDialogSave(int nargs);
void m_writeBinary(int nargs);
void m_readBinary(int nargs);
void m_deleteFile(int nargs);
void m_sorted(int nargs);
void m_count(int nargs);
void m_contentType(int nargs);
void m_size(int nargs);
void m_sizeOnDisk(int nargs);
void m_platform(int nargs);
void m_dirVersion(int nargs);
void m_encrypted(int nargs);
void m_fileName(int nargs);
void m_compressed(int nargs);
void m_compressionRatio(int nargs);
void m_binaryContent(int nargs);

void m_vList_register(int nargs);
void m_vList_version(int nargs);
void m_vList_error(int nargs);
void m_vList_errorString(int nargs);
void m_isSame(int nargs);
void m_fpReset(int nargs);
void m_numRef(int nargs);
void m_float32P(int nargs);
void m_float32(int nargs);
void m_vList_checkMedia(int nargs);
void m_vList_readFromMedia(int nargs);
void m_setFileName(int nargs);
void m_vList_to_sf(int nargs);
void m_b64_encode_compress(int nargs);
void m_b64_encode(int nargs);
void m_b64_decode(int nargs);
void m_sortP(int nargs);
void m_concatenate(int nargs);
void m_newList(int nargs);
void m_newPropList(int nargs);
void m_lengthBinary(int nargs);
void m_vList_size(int nargs);
void m_vList_sizeOnDisk(int nargs);
void m_duplicateSort(int nargs);
void m_setPropAt(int nargs);
void m_insertAt(int nargs);
void m_insertPropAt(int nargs);
void m_appendProp(int nargs);
void m_changeProp(int nargs);
void m_unsort(int nargs);

} // End of namespace VListXtra

} // End of namespace Director

#endif
