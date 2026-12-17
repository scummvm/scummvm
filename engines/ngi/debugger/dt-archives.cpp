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

#include "common/algorithm.h"
#include "common/config-manager.h"
#include "common/debug.h"
#include "common/file.h"
#include "common/md5.h"
#include "common/memstream.h"

#include "ngi/ngi.h"
#include "ngi/ngiarchive.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-internal.h"

namespace NGI {
namespace DT {

enum {
	kViewAuto,
	kViewText,
	kViewHex,
	// a file larger than this is not read for the preview
	kPreviewMax = 16 * 1024 * 1024,
	// the text of a preview is cut here
	kTextMax = 256 * 1024
};

/** The files of an archive as the table shows them, kept until sort or filter change */
struct FileView {
	int _column = -1;
	int _direction = 0;
	uint _filterVersion = 0;
	Common::Array<uint> _order;
};

struct ArchiveGroup {
	Common::String _name;
	Common::Array<uint> _archives;
};

struct ArchivesState {
	ArchiveIndex *_index = nullptr;
	uint _generation = 0;
	bool _scanned = false;
	Common::Array<ArchiveGroup> _groups;
	Common::Array<FileView> _views;

	ImGuiTextFilter _filter;
	/** the filter text of the last build and what it found */
	Common::String _filterText;
	uint _filterVersion = 1;
	Common::Array<uint> _archiveHits;
	bool _onlyScene = false;

	int _selArchive = -1;
	int _selFile = -1;

	// the preview of the selected file, read once
	Common::Array<byte> _data;
	Common::String _text;
	bool _textBuilt = false;
	Common::String _message;
	WavInfo _wav;
	bool _isText = false;
	int _view = kViewAuto;

	char _saveDir[512] = {};
	Common::String _status;
};

static void buildGroups(ArchivesState &st) {
	st._groups.clear();
	st._views.clear();
	st._views.resize(st._index->size());
	st._archiveHits.resize(st._index->size());

	for (uint i = 0; i < st._index->size(); i++) {
		const Common::String &group = st._index->at(i)._group;
		uint g = 0;

		while (g < st._groups.size() && st._groups[g]._name != group)
			g++;

		if (g == st._groups.size()) {
			ArchiveGroup entry;
			entry._name = group;
			st._groups.push_back(entry);
		}

		st._groups[g]._archives.push_back(i);
	}
}

static void rescan(ArchivesState &st, bool again) {
	if (again)
		rescanSharedArchiveIndex();

	st._index = &sharedArchiveIndex();
	st._generation = st._index->generation();
	st._scanned = true;
	st._selArchive = -1;
	st._selFile = -1;
	st._data.clear();
	st._filterVersion++;
	st._filterText = "?";
	buildGroups(st);
}

static bool fileMatches(const ImGuiTextFilter &filter, const ArchiveFile &file) {
	return filter.PassFilter(file._name.c_str());
}

// which archives have a name or a file that passes the filter, computed when the text changes
static void updateFilter(ArchivesState &st) {
	if (st._filterText == st._filter.InputBuf)
		return;

	st._filterText = st._filter.InputBuf;
	st._filterVersion++;

	for (uint i = 0; i < st._index->size(); i++) {
		const ArchiveInfo &info = st._index->at(i);
		bool hit = !st._filter.IsActive() || st._filter.PassFilter(info._name.c_str());

		for (uint f = 0; !hit && f < info._files.size(); f++)
			hit = fileMatches(st._filter, info._files[f]);

		st._archiveHits[i] = hit;
	}
}

// the bytes as UTF-8 text, control characters as dots (a String must not hold a 0)
static void buildText(ArchivesState &st) {
	const uint n = MIN<uint>(st._data.size(), kTextMax);
	Common::String raw;

	for (uint i = 0; i < n; i++) {
		const byte c = st._data[i];

		raw += (c < 32 && c != '\t' && c != '\n' && c != '\r') || c == 127 ? '.' : (char)c;
	}

	st._text = toUtf8(raw);
	st._textBuilt = true;
}

static void loadPreview(ArchivesState &st) {
	st._data.clear();
	st._text.clear();
	st._textBuilt = false;
	st._message.clear();
	st._wav = WavInfo();
	st._isText = false;

	if (st._selArchive < 0 || st._selFile < 0 || st._selArchive >= (int)st._index->size() || st._selFile >= (int)st._index->at(st._selArchive)._files.size())
		return;

	const ArchiveInfo &info = st._index->at(st._selArchive);
	const ArchiveFile &file = info._files[st._selFile];

	if (file._outside) {
		st._message = "The table of the archive puts this file over the end of the archive file";
		return;
	}
	if (file._size > kPreviewMax) {
		st._message = "The file is larger than " + formatSize(kPreviewMax) + ": not read";
		return;
	}
	if (!st._index->readMember(st._selArchive, file._name, st._data, kPreviewMax)) {
		st._message = "The file could not be read";
		return;
	}

	if (file._kind == kFileSound)
		parseWavHeader(st._data.data(), st._data.size(), st._wav);

	st._isText = file._kind == kFileText || looksLikeText(st._data.data(), st._data.size());
	if (st._isText && st._data.size() > kTextMax)
		st._message = "Text cut at " + formatSize(kTextMax);
}

static void saveFile(ArchivesState &st) {
	const ArchiveFile &file = st._index->at(st._selArchive)._files[st._selFile];
	const Common::Path dir(Common::String(st._saveDir), '/');
	const Common::Path path = dir.appendComponent(file._name);

	Common::Array<byte> data;
	if (!st._index->readMember(st._selArchive, file._name, data, 0x7fffffff)) {
		st._status = "Save failed: the file could not be read";
		return;
	}

	Common::DumpFile out;
	if (!out.open(path, true)) {
		st._status = "Save failed: cannot create " + path.toString();
		return;
	}

	out.write(data.data(), data.size());
	out.finalize();
	st._status = Common::String::format("Saved %u bytes to %s", data.size(), path.toString().c_str());
}

static void select(ArchivesState &st, int archive, int file) {
	if (st._selArchive == archive && st._selFile == file)
		return;

	st._selArchive = archive;
	st._selFile = file;
	st._status.clear();
	loadPreview(st);
}

static ImVec4 kindColor(FileKind kind) {
	switch (kind) {
	case kFilePicture:
	case kFileBitmap:
		return ImVec4(0.1f, 0.35f, 0.7f, 1.0f);
	case kFileSound:
		return ImVec4(0.0f, 0.5f, 0.1f, 1.0f);
	case kFileText:
		return ImVec4(0.55f, 0.4f, 0.0f, 1.0f);
	case kFileOther:
		return ImVec4(0.4f, 0.4f, 0.4f, 1.0f);
	default:
		return ImVec4(0.65f, 0.3f, 0.0f, 1.0f);
	}
}

// the order of the files of an archive for the table: filtered, then by the column of the table
static const Common::Array<uint> &fileOrder(ArchivesState &st, uint archive, int column, int direction) {
	FileView &view = st._views[archive];

	if (view._column == column && view._direction == direction && view._filterVersion == st._filterVersion)
		return view._order;

	const ArchiveInfo &info = st._index->at(archive);

	view._column = column;
	view._direction = direction;
	view._filterVersion = st._filterVersion;
	view._order.clear();

	for (uint i = 0; i < info._files.size(); i++) {
		if (!st._filter.IsActive() || fileMatches(st._filter, info._files[i]) || st._filter.PassFilter(info._name.c_str()))
			view._order.push_back(i);
	}

	struct Less {
		const Common::Array<ArchiveFile> &_files;
		int _column;
		int _direction;

		Less(const Common::Array<ArchiveFile> &files, int column, int direction) : _files(files), _column(column), _direction(direction) {}

		bool operator()(uint a, uint b) const {
			const ArchiveFile &x = _files[a];
			const ArchiveFile &y = _files[b];
			int cmp = 0;

			switch (_column) {
			case 0:
				cmp = x._name.compareToIgnoreCase(y._name);
				break;
			case 1:
				cmp = x._size < y._size ? -1 : (x._size > y._size ? 1 : 0);
				break;
			case 3:
				cmp = x._flags < y._flags ? -1 : (x._flags > y._flags ? 1 : 0);
				break;
			case 4:
				cmp = x._kind < y._kind ? -1 : (x._kind > y._kind ? 1 : 0);
				break;
			default:
				cmp = x._pos < y._pos ? -1 : (x._pos > y._pos ? 1 : 0);
				break;
			}

			if (!cmp)
				cmp = a < b ? -1 : 1;

			return _direction > 0 ? cmp > 0 : cmp < 0;
		}
	};

	Common::sort(view._order.begin(), view._order.end(), Less(info._files, column, direction));

	return view._order;
}

static void drawHex(const Common::Array<byte> &data) {
	const int rows = (data.size() + 15) / 16;
	ImGuiListClipper clipper;

	clipper.Begin(rows);
	while (clipper.Step()) {
		for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
			char line[96];
			char ascii[17];
			int len = snprintf(line, sizeof(line), "%08x  ", row * 16);

			for (int i = 0; i < 16; i++) {
				const uint pos = row * 16 + i;

				if (pos < data.size()) {
					len += snprintf(line + len, sizeof(line) - len, "%02x ", data[pos]);
					ascii[i] = data[pos] >= 32 && data[pos] < 127 ? data[pos] : '.';
				} else {
					len += snprintf(line + len, sizeof(line) - len, "   ");
					ascii[i] = ' ';
				}

				if (i == 7)
					len += snprintf(line + len, sizeof(line) - len, " ");
			}

			ascii[16] = 0;
			ImGui::Text("%s %s", line, ascii);
		}
	}
	clipper.End();
}

static void drawArchiveFacts(ArchivesState &st, const ArchiveInfo &info) {
	ImGui::SeparatorText(info._name.c_str());
	ImGui::Text("Folder %s", info._path.toString().c_str());
	ImGui::Text("Group %s", info._group.c_str());
	ImGui::Text("Scene %d%s", info._sceneId, info._soundLib ? "  (library of sounds)" : "");
	ImGui::Text("File of %s, %u entries, %s of data", formatSize(info._diskSize).c_str(), info._files.size(), formatSize(info._totalSize).c_str());

	if (info._broken)
		ImGui::TextColored(ImVec4(0.8f, 0.1f, 0.1f, 1.0f), "No valid table: the file is damaged or not an NL archive");
	if (info._outside)
		ImGui::TextColored(ImVec4(0.75f, 0.35f, 0.0f, 1.0f), "%u entries reach over the end of the file", info._outside);

	if (ImGui::BeginTable("Kinds", 3, ImGuiTableFlags_Borders | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg)) {
		ImGui::TableSetupColumn("Kind");
		ImGui::TableSetupColumn("Files");
		ImGui::TableSetupColumn("Size");
		ImGui::TableHeadersRow();

		for (int k = 0; k < kFileKindCount; k++) {
			if (!info._kindCount[k])
				continue;

			ImGui::TableNextRow();
			ImGui::TableNextColumn();
			ImGui::TextColored(kindColor((FileKind)k), "%s", fileKindName((FileKind)k));
			ImGui::TableNextColumn();
			ImGui::Text("%u", info._kindCount[k]);
			ImGui::TableNextColumn();
			ImGui::Text("%s", formatSize(info._kindSize[k]).c_str());
		}

		ImGui::EndTable();
	}

	(void)st;
}

static void drawFileDetails(ArchivesState &st) {
	const ArchiveInfo &info = st._index->at(st._selArchive);
	const ArchiveFile &file = info._files[st._selFile];

	ImGui::SeparatorText(displayName(file._name).c_str());
	ImGui::Text("in %s", info._name.c_str());
	ImGui::TextColored(kindColor(file._kind), "%s", fileKindName(file._kind));
	ImGui::SameLine();
	ImGui::Text("size %d (%s)  pos %d  flags 0x%08x  extVal %d", file._size, formatSize(file._size > 0 ? file._size : 0).c_str(), file._pos, (uint)file._flags, file._extVal);

	if (file._outside)
		ImGui::TextColored(ImVec4(0.75f, 0.35f, 0.0f, 1.0f), "The entry reaches over the end of the archive file");

	if ((file._kind == kFilePicture || file._kind == kFileBitmap) && ImGui::Button(ICON_MS_IMAGE " Open in Graphics"))
		graphicsOpen(info._path, file._name);

	if (file._kind == kFileSound) {
		if (ImGui::Button(ICON_MS_MUSIC_NOTE " Open in Sounds"))
			soundsOpen(info._path, file._name);
		if (st._wav._valid)
			ImGui::Text("%s", describeWav(st._wav).c_str());
		else if (!st._data.empty())
			ImGui::TextDisabled("not a RIFF wave: %s", st._data.size() >= 4 && !memcmp(st._data.data(), "OggS", 4) ? "Ogg Vorbis" : "unknown format");
	}

	if (ImGui::Button(ICON_MS_CONTENT_COPY " Copy name"))
		ImGui::SetClipboardText(displayName(file._name).c_str());

	ImGui::SameLine();
	if (ImGui::Button(ICON_MS_SAVE " Save file"))
		saveFile(st);

	ImGui::SameLine();
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::InputText("##savedir", st._saveDir, sizeof(st._saveDir));

	if (!st._status.empty())
		ImGui::TextWrapped("%s", st._status.c_str());
	if (!st._message.empty())
		ImGui::TextColored(ImVec4(0.6f, 0.4f, 0.0f, 1.0f), "%s", st._message.c_str());

	ImGui::RadioButton("Auto", &st._view, kViewAuto);
	ImGui::SameLine();
	ImGui::RadioButton("Text", &st._view, kViewText);
	ImGui::SameLine();
	ImGui::RadioButton("Hex", &st._view, kViewHex);

	if (st._data.empty())
		return;

	ImGui::SameLine();
	ImGui::TextDisabled("%u bytes read", st._data.size());

	const bool text = st._view == kViewText || (st._view == kViewAuto && st._isText);

	if (ImGui::BeginChild("Preview", ImVec2(0, 0), ImGuiChildFlags_Borders, ImGuiWindowFlags_HorizontalScrollbar)) {
		if (text) {
			if (!st._textBuilt)
				buildText(st);
			ImGui::TextUnformatted(st._text.c_str());
		} else {
			drawHex(st._data);
		}
	}
	ImGui::EndChild();
}

static void drawTree(ArchivesState &st, int sceneId) {
	const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable | ImGuiTableFlags_Sortable | ImGuiTableFlags_ScrollY |
		ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_RowBg | ImGuiTableFlags_Hideable;

	if (!ImGui::BeginTable("Archives", 6, flags))
		return;

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoHide);
	ImGui::TableSetupColumn("Size", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_PreferSortDescending, 80.0f);
	ImGui::TableSetupColumn("Pos", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_DefaultSort, 80.0f);
	ImGui::TableSetupColumn("Flags", ImGuiTableColumnFlags_WidthFixed, 90.0f);
	ImGui::TableSetupColumn("Kind", ImGuiTableColumnFlags_WidthFixed, 70.0f);
	ImGui::TableSetupColumn("extVal", ImGuiTableColumnFlags_WidthFixed | ImGuiTableColumnFlags_NoSort | ImGuiTableColumnFlags_DefaultHide, 70.0f);
	ImGui::TableHeadersRow();

	int column = 2;
	int direction = -1;

	if (const ImGuiTableSortSpecs *specs = ImGui::TableGetSortSpecs()) {
		if (specs->SpecsCount > 0) {
			column = specs->Specs[0].ColumnIndex;
			direction = specs->Specs[0].SortDirection == ImGuiSortDirection_Descending ? 1 : -1;
		}
	}

	for (uint g = 0; g < st._groups.size(); g++) {
		const ArchiveGroup &group = st._groups[g];

		// the groups and archives that have no hit stay out while the filter is on
		uint visible = 0;
		uint64 bytes = 0;

		for (uint a = 0; a < group._archives.size(); a++) {
			const uint idx = group._archives[a];

			if (st._archiveHits[idx] && (!st._onlyScene || st._index->at(idx)._sceneId == sceneId))
				visible++;
			bytes += st._index->at(idx)._diskSize;
		}

		if (!visible)
			continue;

		ImGui::PushID(g);
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		const bool groupOpen = ImGui::TreeNodeEx(Common::String::format("%s  [%u archives]", group._name.c_str(), visible).c_str(),
			ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_SpanFullWidth);
		ImGui::TableNextColumn();
		ImGui::TextDisabled("%s", formatSize(bytes).c_str());

		if (groupOpen) {
			for (uint a = 0; a < group._archives.size(); a++) {
				const uint idx = group._archives[a];
				const ArchiveInfo &info = st._index->at(idx);

				if (!st._archiveHits[idx] || (st._onlyScene && info._sceneId != sceneId))
					continue;

				const bool current = sceneId >= 0 && info._sceneId == sceneId;
				ImGui::PushID(idx);
				ImGui::TableNextRow();
				ImGui::TableNextColumn();

				ImGuiTreeNodeFlags nodeFlags = ImGuiTreeNodeFlags_SpanFullWidth | ImGuiTreeNodeFlags_OpenOnArrow;
				if (st._selArchive == (int)idx && st._selFile < 0)
					nodeFlags |= ImGuiTreeNodeFlags_Selected;
				if (info._files.empty())
					nodeFlags |= ImGuiTreeNodeFlags_Leaf;

				if (current)
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.0f, 0.5f, 0.1f, 1.0f));

				const bool open = ImGui::TreeNodeEx(Common::String::format("%s%s", info._name.c_str(), current ? "   <- scene" : "").c_str(), nodeFlags);

				if (current)
					ImGui::PopStyleColor();

				if (ImGui::IsItemClicked() && !ImGui::IsItemToggledOpen())
					select(st, idx, -1);

				ImGui::TableNextColumn();
				ImGui::Text("%s", formatSize(info._diskSize).c_str());
				ImGui::TableNextColumn();
				ImGui::TextDisabled("%u files", info._files.size());

				if (open) {
					const Common::Array<uint> &order = fileOrder(st, idx, column, direction);
					ImGuiListClipper clipper;

					clipper.Begin(order.size());
					while (clipper.Step()) {
						for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
							const uint f = order[row];
							const ArchiveFile &file = info._files[f];

							ImGui::PushID(f);
							ImGui::TableNextRow();
							ImGui::TableNextColumn();

							const bool selected = st._selArchive == (int)idx && st._selFile == (int)f;

							ImGui::TreeNodeEx(displayName(file._name).c_str(), ImGuiTreeNodeFlags_Leaf | ImGuiTreeNodeFlags_NoTreePushOnOpen |
								ImGuiTreeNodeFlags_SpanFullWidth | (selected ? ImGuiTreeNodeFlags_Selected : 0));

							if (ImGui::IsItemClicked())
								select(st, idx, f);

							ImGui::TableNextColumn();
							ImGui::Text("%d", file._size);
							ImGui::TableNextColumn();
							ImGui::Text("%d", file._pos);
							ImGui::TableNextColumn();
							ImGui::Text("0x%08x", (uint)file._flags);
							ImGui::TableNextColumn();
							ImGui::TextColored(kindColor(file._kind), "%s", fileKindName(file._kind));
							ImGui::TableNextColumn();
							ImGui::Text("%d", file._extVal);
							ImGui::PopID();
						}
					}
					clipper.End();

					ImGui::TreePop();
				}

				ImGui::PopID();
			}

			ImGui::TreePop();
		}

		ImGui::PopID();
	}

	ImGui::EndTable();
}

void initArchives() {
	ArchivesState *st = new ArchivesState();

	const Common::Path save = ConfMan.getPath("savepath");
	Common::String dir = save.empty() ? Common::String(".") : save.toString('/');
	Common::strlcpy(st->_saveDir, dir.c_str(), sizeof(st->_saveDir));

	_state->_archives = st;
}

void showArchives() {
	if (!_state->_showArchives)
		return;

	ArchivesState &st = *_state->_archives;

	ImGui::SetNextWindowSize(ImVec2(1000, 640), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Archives", &_state->_showArchives)) {
		// the Sounds tool may have made the index first, or scanned it again
		if (!st._scanned || st._generation != sharedArchiveIndex().generation())
			rescan(st, false);

		updateFilter(st);

		const int sceneId = currentSceneId();

		st._filter.Draw("Filter (inc,-exc)", 260.0f);
		ImGui::SameLine();
		ImGui::Checkbox("Only the scene archives", &st._onlyScene);
		ImGui::SameLine();
		if (ImGui::Button("Rescan"))
			rescan(st, true);

		ImGui::Text("%u archives, %u files, %s of data; scene %d", st._index->size(), st._index->totalFiles(), formatSize(st._index->totalBytes()).c_str(), sceneId);

		if (ImGui::BeginChild("Tree", ImVec2(ImGui::GetContentRegionAvail().x * 0.55f, 0), ImGuiChildFlags_None)) {
			if (st._index->size())
				drawTree(st, sceneId);
			else
				ImGui::TextDisabled("No NL or NLS archives in the folder of the game (the XML projects keep their data in files)");
		}
		ImGui::EndChild();

		ImGui::SameLine();

		if (ImGui::BeginChild("Details", ImVec2(0, 0), ImGuiChildFlags_Borders)) {
			if (st._selArchive < 0 || st._selArchive >= (int)st._index->size())
				ImGui::TextDisabled("Select an archive or a file");
			else if (st._selFile < 0 || st._selFile >= (int)st._index->at(st._selArchive)._files.size())
				drawArchiveFacts(st, st._index->at(st._selArchive));
			else
				drawFileDetails(st);
		}
		ImGui::EndChild();
	}

	ImGui::End();
}

void selfTestArchives() {
	ArchiveIndex &index = sharedArchiveIndex();

	debug("DT archives folder: %u archives, %u files, %llu bytes", index.size(), index.totalFiles(), (unsigned long long)index.totalBytes());

	uint kindCount[kFileKindCount] = {};
	uint broken = 0;
	uint outside = 0;

	for (uint i = 0; i < index.size(); i++) {
		const ArchiveInfo &info = index.at(i);

		debug("DT archives %s files %u size %u scene %d group \"%s\"%s%s", info._name.c_str(), info._files.size(), info._diskSize, info._sceneId,
			info._group.c_str(), info._soundLib ? " sounds" : "", info._broken ? " BROKEN" : "");

		Common::String kinds;
		for (int k = 0; k < kFileKindCount; k++) {
			kindCount[k] += info._kindCount[k];

			if (info._kindCount[k])
				kinds += Common::String::format(" %s=%u", fileKindName((FileKind)k), info._kindCount[k]);
		}

		debug("DT archives %s kinds%s", info._name.c_str(), kinds.c_str());

		if (info._broken)
			broken++;
		outside += info._outside;
	}

	Common::String kinds;
	for (int k = 0; k < kFileKindCount; k++) {
		if (kindCount[k])
			kinds += Common::String::format(" %s=%u", fileKindName((FileKind)k), kindCount[k]);
	}

	debug("DT archives kinds of the game:%s", kinds.c_str());
	debug("DT archives broken %u outside %u", broken, outside);

	// the first file with data: read it back, the size must be the one of the table
	for (uint i = 0; i < index.size(); i++) {
		const ArchiveInfo &info = index.at(i);

		uint f = 0;

		while (f < info._files.size() && (info._files[f]._outside || info._files[f]._name.empty() || !info._files[f]._size))
			f++;

		if (f == info._files.size())
			continue;

		Common::Array<byte> data;
		const bool ok = index.readMember(i, info._files[f]._name, data);

		// a packed member holds extVal bytes after the unpacking
		const int32 expected = info._files[f]._flags & kPackedLzss ? info._files[f]._extVal : info._files[f]._size;

		debug("DT archives read %s/%s %u bytes of %d: %s", info._name.c_str(), info._files[f]._name.c_str(), data.size(), expected,
			ok && (int)data.size() == expected ? "ok" : "MISMATCH");
		break;
	}

	debug("DT archives scene %d, archives of it:", currentSceneId());
	for (uint i = 0; i < index.size(); i++) {
		if (currentSceneId() >= 0 && index.at(i)._sceneId == currentSceneId())
			debug("DT archives scene archive %s", index.at(i)._name.c_str());
	}
}

// every member read through the archive reader: its size and md5 (a packed one after unpacking)
void selfTestArchiveMd5() {
	ArchiveIndex &index = sharedArchiveIndex();
	uint members = 0;
	uint failed = 0;

	for (uint i = 0; i < index.size(); i++) {
		const ArchiveInfo &info = index.at(i);

		for (uint f = 0; f < info._files.size(); f++) {
			if (info._files[f]._outside || info._files[f]._name.empty())
				continue;

			Common::Array<byte> data;

			if (!index.readMember(i, info._files[f]._name, data, 0x7fffffff)) {
				debug("DT md5 %s %s unreadable", info._name.c_str(), info._files[f]._name.c_str());
				failed++;
				continue;
			}

			Common::MemoryReadStream stream(data.data(), data.size());

			debug("DT md5 %s %s %u %s", info._name.c_str(), info._files[f]._name.c_str(), data.size(), Common::computeStreamMD5AsString(stream).c_str());
			members++;
		}
	}

	debug("DT md5 members %u unreadable %u", members, failed);
}

void cleanupArchives() {
	delete _state->_archives;
	releaseSharedArchiveIndex();
	_state->_archives = nullptr;
}

} // namespace DT
} // namespace NGI
