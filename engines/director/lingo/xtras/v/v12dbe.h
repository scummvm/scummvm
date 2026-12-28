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

#ifndef DIRECTOR_LINGO_XTRAS_V_V12DBE_H
#define DIRECTOR_LINGO_XTRAS_V_V12DBE_H

#include "common/ptr.h"

namespace Director {

class V12Database;
struct V12Selection;

// The library has two Xtras. This one is the file, the other one a table of it.
class V12DbeXtraObject : public Object<V12DbeXtraObject> {
public:
	V12DbeXtraObject(ObjectType objType);
	V12DbeXtraObject(const V12DbeXtraObject &obj);
	~V12DbeXtraObject() override;

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;

	static V12DbeXtraObject *find(int ref);

	const int _ref;
	Common::SharedPtr<V12Database> _database;

private:
	void link();

	V12DbeXtraObject *_next;	// All objects, for find()
};

class V12TableXtraObject : public Object<V12TableXtraObject> {
public:
	V12TableXtraObject(ObjectType objType);

	bool hasProp(const Common::String &propName) override;
	Datum getProp(const Common::String &propName) override;

	Common::SharedPtr<V12Database> _database;	// Stays open as long as a table needs it
	Common::SharedPtr<V12Selection> _selection;
};

namespace V12DbeXtra {

extern const char *const xlibName;
extern const char *const tableName;
extern const XlibFileDesc fileNames[];

void open(ObjectType type, const Common::Path &path);
void close(ObjectType type);

// The database
void m_db_new(int nargs);
void m_db_Build(int nargs);
void m_db_CloneDatabase(int nargs);
void m_db_CreateField(int nargs);
void m_db_CreateFullIndex(int nargs);
void m_db_CreateIndex(int nargs);
void m_db_CreateTable(int nargs);
void m_db_Custom(int nargs);
void m_db_DeleteTable(int nargs);
void m_db_DumpStructure(int nargs);
void m_db_EditDBStructure(int nargs);
void m_db_FlushToDisk(int nargs);
void m_db_GetPropertyNames(int nargs);
void m_db_GetProperty(int nargs);
void m_db_GetRef(int nargs);
void m_db_PackDatabase(int nargs);
void m_db_ReadDBStructure(int nargs);
void m_db_RenameField(int nargs);
void m_db_SetPassword(int nargs);
void m_db_SetProperty(int nargs);
void m_db_UpdateDBStructure(int nargs);

// The table
void m_table_new(int nargs);
void m_table_AddRecord(int nargs);
void m_table_AutoBinding(int nargs);
void m_table_BindField(int nargs);
void m_table_Custom(int nargs);
void m_table_DataFormat(int nargs);
void m_table_DeleteRecord(int nargs);
void m_table_EditRecord(int nargs);
void m_table_ExportSelection(int nargs);
void m_table_Find(int nargs);
void m_table_GenerateMembers(int nargs);
void m_table_GetField(int nargs);
void m_table_GetMedia(int nargs);
void m_table_GetPosition(int nargs);
void m_table_GetProperty(int nargs);
void m_table_GetSelection(int nargs);
void m_table_GetUnique(int nargs);
void m_table_Go(int nargs);
void m_table_GoFirst(int nargs);
void m_table_GoLast(int nargs);
void m_table_GoNext(int nargs);
void m_table_GoPrevious(int nargs);
void m_table_Import(int nargs);
void m_table_ImportFile(int nargs);
void m_table_NeedSelect(int nargs);
void m_table_OrderBy(int nargs);
void m_table_RefreshBoundFields(int nargs);
void m_table_SelDelete(int nargs);
void m_table_Select(int nargs);
void m_table_SelectAll(int nargs);
void m_table_SelectCount(int nargs);
void m_table_SetCriteria(int nargs);
void m_table_SetField(int nargs);
void m_table_SetIndex(int nargs);
void m_table_SetMedia(int nargs);
void m_table_SetProperty(int nargs);
void m_table_UnbindField(int nargs);
void m_table_UpdateBoundFields(int nargs);
void m_table_UpdateRecord(int nargs);

void m_V12Download(int nargs);
void m_V12DownloadInfo(int nargs);
void m_V12Error(int nargs);
void m_V12ErrorReset(int nargs);
void m_V12Status(int nargs);

} // End of namespace V12DbeXtra

} // End of namespace Director

#endif
