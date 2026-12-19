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

#include "common/debug.h"
#include "common/system.h"

#include "audio/audiostream.h"

#include "ngi/ngi.h"
#include "ngi/debugger/dt-archives-data.h"
#include "ngi/debugger/dt-internal.h"
#include "ngi/debugger/dt-sounds-data.h"

namespace NGI {
namespace DT {

enum {
	kTabScene,
	kTabArchives,
	kTabFiles,
	kTabCount,
	// the sounds of the scene are read again this often
	kSceneRefreshMs = 150
};

struct SoundsState {
	SoundSources _sources;
	uint _generation = 0;
	bool _built = false;
	SoundPlayer _player;

	// the sound in the player: a source of the lists, or one of the scene
	int _current = -1;
	int _currentSceneId = -1;
	bool _fromScene = false;
	bool _running = false;

	int _tab = kTabScene;
	int _wantTab = -1;
	ImGuiTextFilter _filter[kTabCount];
	Common::String _filterText[kTabCount];
	/** the sources of the archives and of the files tab that pass the filter */
	Common::Array<uint> _rows[kTabCount];
	int _scrollTo = -1;

	Common::Array<SceneSound> _scene;
	uint32 _sceneStamp = 0;

	bool _loop = false;
	bool _autoNext = false;
	int _volume = 255;
	int _balance = 0;

	// soundsOpen asks for a sound before the lists exist
	bool _openPending = false;
	Common::String _openArchive;
	Common::String _openMember;
};

static ArchiveIndex &index() {
	return sharedArchiveIndex();
}

static void rebuildRows(SoundsState &st, int tab) {
	st._rows[tab].clear();

	const uint first = tab == kTabArchives ? 0 : st._sources.archiveCount();
	const uint last = tab == kTabArchives ? st._sources.archiveCount() : st._sources.size();

	for (uint i = first; i < last; i++) {
		const SoundSource &source = st._sources.at(i);

		if (!st._filter[tab].IsActive() || st._filter[tab].PassFilter(source._label.c_str()) || st._filter[tab].PassFilter(source._group.c_str()))
			st._rows[tab].push_back(i);
	}
}

static void build(SoundsState &st) {
	st._sources.build(index());
	st._generation = index().generation();
	st._built = true;
	st._current = -1;
	st._filterText[kTabArchives] = "?";
	st._filterText[kTabFiles] = "?";
}

static void loadSource(SoundsState &st, const SoundSource &source) {
	st._running = false;
	st._player.load(index(), source);
}

static void applyLevels(SoundsState &st) {
	st._player.setVolume(st._volume);
	st._player.setBalance(st._balance);
}

static void startPlayer(SoundsState &st) {
	if (!st._player.loaded())
		return;

	st._running = st._player.play(st._loop, st._volume, st._balance);
}

static void selectSource(SoundsState &st, int idx, bool play) {
	st._current = idx;
	st._fromScene = false;
	loadSource(st, st._sources.at(idx));

	if (play)
		startPlayer(st);
}

static void selectSceneSound(SoundsState &st, const SceneSound &sound, bool play) {
	st._current = -1;
	st._fromScene = true;
	st._currentSceneId = sound._id;
	loadSource(st, sourceOfSceneSound(index(), sound));

	if (play)
		startPlayer(st);
}

// the sound before or after the current one in the list it was chosen from
static void selectRelative(SoundsState &st, int delta, bool play) {
	if (st._fromScene) {
		for (uint i = 0; i < st._scene.size(); i++) {
			if (st._scene[i]._id != st._currentSceneId)
				continue;

			const int next = (int)i + delta;
			if (next >= 0 && next < (int)st._scene.size())
				selectSceneSound(st, st._scene[next], play);

			return;
		}

		return;
	}

	const int tab = st._current >= 0 && (uint)st._current < st._sources.archiveCount() ? kTabArchives : kTabFiles;
	const Common::Array<uint> &rows = st._rows[tab];

	for (uint i = 0; i < rows.size(); i++) {
		if ((int)rows[i] != st._current)
			continue;

		const int next = (int)i + delta;
		if (next >= 0 && next < (int)rows.size()) {
			st._scrollTo = rows[next];
			selectSource(st, rows[next], play);
		}

		return;
	}
}

static Common::String formatTime(uint32 ms) {
	return Common::String::format("%u:%02u.%03u", ms / 60000, (ms / 1000) % 60, ms % 1000);
}

static void drawPlayer(SoundsState &st) {
	SoundPlayer &player = st._player;

	if (!player.loaded()) {
		ImGui::TextDisabled(player.message().empty() ? "Choose a sound in one of the lists" : player.message().c_str());
	} else {
		const SoundFormat &format = player.format();

		ImGui::Text("%s", player.source()._label.c_str());
		ImGui::SameLine();
		ImGui::TextDisabled("(%s)", player.source()._group.c_str());

		if (format._valid)
			ImGui::Text("%s  %u channel%s  %u Hz  %u bit  %s  %s", format._codec.c_str(), format._channels, format._channels == 1 ? "" : "s", format._rate, format._bits,
				formatTime(format._lengthMs).c_str(), formatSize(format._bytes).c_str());

		if (!player.message().empty())
			ImGui::TextColored(ImVec4(0.75f, 0.35f, 0.0f, 1.0f), "%s", player.message().c_str());
	}

	const bool active = player.loaded() && player.active();

	if (ImGui::Button(ICON_MS_SKIP_PREVIOUS "##prev"))
		selectRelative(st, -1, st._running);
	ImGui::SameLine();

	if (ImGui::Button(ICON_MS_PLAY_ARROW "##play"))
		startPlayer(st);
	ImGui::SameLine();

	if (ImGui::Button(player.paused() ? ICON_MS_PLAY_ARROW "##resume" : ICON_MS_PAUSE "##pause") && active)
		player.pause(!player.paused());
	ImGui::SameLine();

	if (ImGui::Button(ICON_MS_STOP "##stop")) {
		player.stop();
		st._running = false;
	}
	ImGui::SameLine();

	if (ImGui::Button(ICON_MS_SKIP_NEXT "##next"))
		selectRelative(st, 1, st._running);
	ImGui::SameLine();

	if (ImGui::Checkbox(ICON_MS_REPEAT " Loop", &st._loop) && active && !player.paused())
		startPlayer(st);
	ImGui::SameLine();
	ImGui::Checkbox("Auto play next", &st._autoNext);

	const uint32 length = player.format()._lengthMs;
	const uint32 elapsed = active ? MIN(player.elapsedMs(), length ? length : player.elapsedMs()) : 0;

	ImGui::ProgressBar(length ? (float)elapsed / length : 0.0f, ImVec2(-FLT_MIN, 0),
		Common::String::format("%s / %s", formatTime(elapsed).c_str(), formatTime(length).c_str()).c_str());

	ImGui::SetNextItemWidth(160.0f);
	if (ImGui::SliderInt("Volume", &st._volume, 0, 255))
		applyLevels(st);
	ImGui::SameLine();
	ImGui::SetNextItemWidth(160.0f);
	if (ImGui::SliderInt("Pan", &st._balance, -127, 127))
		applyLevels(st);

	const MixerInfo mixer = getMixerInfo();

	if (!mixer._ready) {
		ImGui::TextDisabled("The mixer is not ready");
	} else {
		Common::String types;

		for (int i = 0; i < 4; i++)
			types += Common::String::format("%s %d%s  ", kMixerTypeNames[i], mixer._volume[i], mixer._active[i] ? "*" : "");

		ImGui::TextDisabled("Mixer: %u sounds of the game play, the player %s. Volume per type (* = a channel runs): %s", countPlaying(st._scene),
			active ? (player.paused() ? "is paused" : "plays") : "is idle", types.c_str());
	}
}

static void drawSceneTab(SoundsState &st) {
	if (st._scene.empty()) {
		ImGui::TextDisabled("No sounds in the lists of the game now");
		return;
	}

	ImGui::TextDisabled("%u sounds in the lists of the game; click = load, double click = play", st._scene.size());

	const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_ScrollX | ImGuiTableFlags_RowBg |
		ImGuiTableFlags_SizingFixedFit;

	if (!ImGui::BeginTable("SceneSounds", 9, flags))
		return;

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableSetupColumn("List", 0, 36.0f);
	ImGui::TableSetupColumn("Id", 0, 60.0f);
	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn("File", 0, 200.0f);
	ImGui::TableSetupColumn("Type", 0, 90.0f);
	ImGui::TableSetupColumn("Loop", 0, 40.0f);
	ImGui::TableSetupColumn("State", 0, 70.0f);
	ImGui::TableSetupColumn("Copies", 0, 50.0f);
	ImGui::TableSetupColumn("Vol", 0, 40.0f);
	ImGui::TableHeadersRow();

	for (uint i = 0; i < st._scene.size(); i++) {
		const SceneSound &sound = st._scene[i];

		ImGui::PushID(i);
		ImGui::TableNextRow();
		ImGui::TableNextColumn();
		ImGui::Text("%d", sound._list);
		ImGui::TableNextColumn();

		const bool selected = st._fromScene && st._currentSceneId == sound._id;

		if (ImGui::Selectable(Common::String::format("%d", sound._id).c_str(), selected, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick)) {
			selectSceneSound(st, sound, ImGui::IsMouseDoubleClicked(0));
		}

		ImGui::TableNextColumn();
		ImGui::TextUnformatted(sound._name.c_str());
		ImGui::TableNextColumn();
		ImGui::TextUnformatted(sound._file.c_str());
		ImGui::TableNextColumn();
		ImGui::TextUnformatted(sound._type.c_str());
		ImGui::TableNextColumn();
		ImGui::TextUnformatted(sound._looped ? "yes" : "");
		ImGui::TableNextColumn();

		if (sound._playing)
			ImGui::TextColored(ImVec4(0.0f, 0.5f, 0.1f, 1.0f), "playing");
		else if (sound._paused)
			ImGui::TextColored(ImVec4(0.6f, 0.4f, 0.0f, 1.0f), "paused");

		ImGui::TableNextColumn();
		if (sound._copies)
			ImGui::Text("%d", sound._copies);
		ImGui::TableNextColumn();
		if (sound._volume >= 0)
			ImGui::Text("%d", sound._volume);

		ImGui::PopID();
	}

	ImGui::EndTable();
}

static void drawSourceTab(SoundsState &st, int tab) {
	ImGuiTextFilter &filter = st._filter[tab];

	filter.Draw("Filter (inc,-exc)", 260.0f);

	if (st._filterText[tab] != filter.InputBuf) {
		st._filterText[tab] = filter.InputBuf;
		rebuildRows(st, tab);
	}

	const Common::Array<uint> &rows = st._rows[tab];
	ImGui::SameLine();
	ImGui::TextDisabled("%u of %u", rows.size(), tab == kTabArchives ? st._sources.archiveCount() : st._sources.fileCount());

	if (rows.empty()) {
		ImGui::TextDisabled(tab == kTabArchives ? "No sounds in the archives of this game" : "No loose .wav or .ogg files in the folder of the game");
		return;
	}

	const ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit;

	if (!ImGui::BeginTable("Sources", 4, flags))
		return;

	ImGui::TableSetupScrollFreeze(0, 1);
	ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
	ImGui::TableSetupColumn(tab == kTabArchives ? "Archive" : "Folder", 0, 150.0f);
	ImGui::TableSetupColumn("Size", 0, 80.0f);
	ImGui::TableSetupColumn("Id", 0, 60.0f);
	ImGui::TableHeadersRow();

	// the row to show after a soundsOpen or next: the clipper keeps it in the range
	int scrollRow = -1;

	if (st._scrollTo >= 0) {
		for (uint i = 0; i < rows.size(); i++) {
			if ((int)rows[i] == st._scrollTo)
				scrollRow = i;
		}
	}

	ImGuiListClipper clipper;

	clipper.Begin(rows.size());
	if (scrollRow >= 0)
		clipper.IncludeItemByIndex(scrollRow);

	while (clipper.Step()) {
		for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
			const int idx = rows[row];
			const SoundSource &source = st._sources.at(idx);

			ImGui::PushID(idx);
			ImGui::TableNextRow();
			ImGui::TableNextColumn();

			if (ImGui::Selectable(source._label.c_str(), st._current == idx && !st._fromScene, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowDoubleClick))
				selectSource(st, idx, ImGui::IsMouseDoubleClicked(0));

			if (row == scrollRow) {
				ImGui::SetScrollHereY(0.5f);
				st._scrollTo = -1;
			}

			ImGui::TableNextColumn();
			ImGui::TextUnformatted(source._group.c_str());
			ImGui::TableNextColumn();
			ImGui::Text("%s", formatSize(source._size).c_str());
			ImGui::TableNextColumn();
			if (source._id >= 0)
				ImGui::Text("%d", source._id);
			ImGui::PopID();
		}
	}
	clipper.End();

	ImGui::EndTable();
}

static void processPending(SoundsState &st) {
	if (!st._openPending)
		return;

	st._openPending = false;

	const int idx = st._sources.find(st._openArchive, st._openMember);
	if (idx < 0)
		return;

	st._wantTab = kTabArchives;
	st._filter[kTabArchives].Clear();
	st._filterText[kTabArchives] = "?";
	st._scrollTo = idx;
	selectSource(st, idx, false);
}

void initSounds() {
	_state->_sounds = new SoundsState();
}

void showSounds() {
	if (!_state->_showSounds)
		return;

	SoundsState &st = *_state->_sounds;

	ImGui::SetNextWindowSize(ImVec2(900, 600), ImGuiCond_FirstUseEver);

	if (ImGui::Begin("Sounds", &_state->_showSounds)) {
		if (!st._built || st._generation != index().generation()) {
			build(st);
			rebuildRows(st, kTabArchives);
			rebuildRows(st, kTabFiles);
		}

		processPending(st);

		const uint32 now = g_system->getMillis();

		if (now - st._sceneStamp >= kSceneRefreshMs) {
			st._scene = collectSceneSounds();
			st._sceneStamp = now;
		}

		// a sound that ended by itself: the next one when asked for
		if (st._running && st._player.loaded() && !st._player.active()) {
			st._running = false;

			if (st._autoNext && !st._loop)
				selectRelative(st, 1, true);
		}

		drawPlayer(st);

		if (ImGui::BeginTabBar("SoundTabs")) {
			static const char *const names[kTabCount] = { "Scene", "Archives", "Files" };

			for (int tab = 0; tab < kTabCount; tab++) {
				if (ImGui::BeginTabItem(names[tab], nullptr, st._wantTab == tab ? ImGuiTabItemFlags_SetSelected : 0)) {
					st._tab = tab;

					if (tab == kTabScene)
						drawSceneTab(st);
					else
						drawSourceTab(st, tab);

					ImGui::EndTabItem();
				}
			}

			st._wantTab = -1;
			ImGui::EndTabBar();
		}
	}

	ImGui::End();
}

static void logSource(const char *what, const SoundSource &source, const SoundFormat &format) {
	debug("DT sounds %s %s/%s: %s %u ch %u Hz %u bit %u ms %u bytes, decodable %d", what, source._group.c_str(), source._label.c_str(), format._codec.c_str(),
		format._channels, format._rate, format._bits, format._lengthMs, format._bytes, format._decodable);
}

void selfTestSounds() {
	ArchiveIndex &archives = sharedArchiveIndex();
	SoundSources sources;

	sources.build(archives);

	// the count and the size per archive
	uint archivesWithSounds = 0;

	for (uint a = 0; a < archives.size(); a++) {
		uint count = 0;
		uint64 bytes = 0;

		for (uint i = 0; i < sources.archiveCount(); i++) {
			if (sources.at(i)._archive == (int)a) {
				count++;
				bytes += sources.at(i)._size;
			}
		}

		if (!count)
			continue;

		archivesWithSounds++;
		debug("DT sounds archive %s count %u size %llu", archives.at(a)._name.c_str(), count, (unsigned long long)bytes);
	}

	debug("DT sounds in %u archives: %u sounds; loose files: %u", archivesWithSounds, sources.archiveCount(), sources.fileCount());

	// the loose files per folder
	Common::Array<Common::String> folders;
	Common::Array<uint> folderCounts;

	for (uint i = sources.archiveCount(); i < sources.size(); i++) {
		uint f = 0;

		while (f < folders.size() && folders[f] != sources.at(i)._group)
			f++;

		if (f == folders.size()) {
			folders.push_back(sources.at(i)._group);
			folderCounts.push_back(0);
		}

		folderCounts[f]++;
	}

	for (uint f = 0; f < folders.size(); f++)
		debug("DT sounds folder %s count %u", folders[f].c_str(), folderCounts[f]);

	// the decoded format of the first 3 sounds of the archives and of the files
	for (int pass = 0; pass < 2; pass++) {
		const uint first = pass ? sources.archiveCount() : 0;
		const uint last = pass ? sources.size() : sources.archiveCount();

		for (uint i = first; i < last && i < first + 3; i++) {
			Common::Array<byte> data;
			SoundFormat format;

			if (!readSoundSource(archives, sources.at(i), data)) {
				debug("DT sounds %s %s: cannot be read", pass ? "file" : "format", sources.at(i)._label.c_str());
				continue;
			}

			delete decodeSound(data, format);
			logSource(pass ? "file" : "format", sources.at(i), format);
		}
	}

	// every wave of every archive is decoded, the first 5 that the engine's decoders reject are named
	{
		uint ok = 0;
		uint bad = 0;

		for (uint i = 0; i < sources.archiveCount(); i++) {
			Common::Array<byte> data;
			SoundFormat format;

			if (readSoundSource(archives, sources.at(i), data)) {
				delete decodeSound(data, format);
				if (format._decodable) {
					ok++;
					continue;
				}
			}

			if (bad++ < 5)
				debug("DT sounds not decodable %s/%s: %s %u ch %u Hz %u bit", sources.at(i)._group.c_str(), sources.at(i)._label.c_str(), format._codec.c_str(),
					format._channels, format._rate, format._bits);
		}

		debug("DT sounds decode check of all archives: %u ok, %u not", ok, bad);
	}

	// the player on its own channel
	{
		SoundPlayer player;
		const uint pick = 0;

		if (sources.size() && player.load(archives, sources.at(pick))) {
			const bool started = player.play(false, 200, 0);
			const bool active = player.active();

			player.pause(true);
			const bool paused = player.paused() && player.active();
			player.pause(false);
			player.stop();

			debug("DT sounds player %s: started %d active %d paused %d active after stop %d", sources.at(pick)._label.c_str(), started, active, paused, player.active());
		} else {
			debug("DT sounds player: no sound to load");
		}
	}

	const MixerInfo mixer = getMixerInfo();
	debug("DT sounds mixer ready %d volumes plain %d music %d effect %d speech %d", mixer._ready, mixer._volume[0], mixer._volume[1], mixer._volume[2], mixer._volume[3]);

	// the sound lists of the engine now
	const Common::Array<SceneSound> scene = collectSceneSounds();
	debug("DT sounds scene %d: %u sounds in the lists (%s)", currentSceneId(), scene.size(),
		g_ngi->usesXMLProject() ? "sound manager" : ((g_ngi->usesEngine2005() || g_ngi->usesEngine1997() || g_ngi->usesEngine2000()) ? "sound lists of the scenes" : "sound lists of the scene"));

	for (uint i = 0; i < scene.size() && i < 40; i++) {
		const SceneSound &sound = scene[i];

		debug("DT sounds scene list %d id %d name \"%s\" file %s %s type %s loop %d playing %d copies %d", sound._list, sound._id, sound._name.c_str(),
			sound._file.c_str(), sound._inLibrary ? "in a library" : "as a file", sound._type.c_str(), sound._looped, sound._playing, sound._copies);
	}

	if (scene.size() > 40)
		debug("DT sounds scene ... and %u more", scene.size() - 40);

	// the sounds of the scene that the player finds: 3 are decoded, 3 missing ones are named
	uint found = 0;
	uint decoded = 0;
	uint missing = 0;

	for (uint i = 0; i < scene.size(); i++) {
		const SoundSource source = sourceOfSceneSound(archives, scene[i]);

		if (!source.valid()) {
			if (missing++ < 3)
				debug("DT sounds scene source id %d %s: NOT found", scene[i]._id, scene[i]._file.c_str());
			continue;
		}

		found++;

		if (decoded < 3) {
			Common::Array<byte> data;
			SoundFormat format;

			if (readSoundSource(archives, source, data)) {
				decoded++;
				delete decodeSound(data, format);
				logSource("scene format", source, format);
			}
		}
	}

	debug("DT sounds scene sounds the player can read: %u of %u", found, scene.size());
}

void soundsOpen(const Common::Path &archive, const Common::String &member) {
	_state->_showSounds = true;

	if (!_state->_sounds)
		return;

	SoundsState &st = *_state->_sounds;

	st._openArchive = archive.getLastComponent().toString();
	st._openMember = member;
	st._openPending = true;
}

void cleanupSounds() {
	delete _state->_sounds;
	_state->_sounds = nullptr;
}

} // namespace DT
} // namespace NGI
