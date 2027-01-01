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

#include "common/endian.h"
#include "common/file.h"
#include "hollywood/runaway/runaway2/engine.h"

namespace Hollywood {
namespace Runaway2 {

class Scene5070 final : public RunawayScene {
public:
	bool loadExtraGraphics(RunawayEngine &vm) const override { return loadGlobeFrames(vm); }
	bool loadMap(RunawayEngine &vm) const override;
	void enter(RunawayEngine &vm, uint entry) const override;
	void onFlagChange(RunawayEngine &vm, Flag id) const override;
	void draw(RunawayEngine &vm) const override;
	bool canWalkInRoom(const RunawayEngine &vm) const override { return false; }
	const char *actionCaption(const RunawayEngine &vm, byte id, bool use) const override;
	bool performAction(RunawayEngine &vm, uint action) const override;
	SceneId speechRoom(const RunawayEngine &vm) const override { return kCabin; }

private:
	static bool loadGlobeFrames(RunawayEngine &vm);
};

namespace {

const Hotspot kHotspots[] = {
	{nullptr, {}, {}, 0, 0, 0, 0, 0, 0, nullptr},
	{"SPIN GLOBE TO THE RIGHT", {}, {}, 301, 301, 0, 0, 4, 4, "#"},
	{"SPIN GLOBE TO THE LEFT", {}, {}, 302, 302, 0, 0, 4, 4, "#"},
	{"LEAVE", {}, {}, 303, 303, 0, 0, 4, 4, "#"}
};

} // End of anonymous namespace

static const Scene5070 kGlobeScene;

const Room kScene5070 = {
	kGlobe, 1024, 600, 6, {0, 0, 0, 0},
	kHotspots, ARRAYSIZE(kHotspots), nullptr, 0, nullptr, 0,
	nullptr, 0,
	nullptr, 0, -1, 80, kGlobeScene
};

bool Scene5070::loadMap(RunawayEngine &vm) const {
	return vm.loadWalkMap(vm._archive, 1, false);
}

void Scene5070::enter(RunawayEngine &vm, uint) const {
	vm._position = Common::Point(512, 400);
	vm.setFlag(kGlobeStep, 0);
}

void Scene5070::onFlagChange(RunawayEngine &vm, Flag id) const {
	if (id == kGlobeAngle && !loadGlobeFrames(vm))
		vm._error = Common::Error(Common::kReadingFailed, "Cannot load a Runaway 2 globe animation");
}

void Scene5070::draw(RunawayEngine &vm) const {
	vm.drawGraphic(4, vm._animation ? vm._animationFrame : 0);
	if (vm._animation)
		return;
	static const struct {
		byte angle;
		int y;
		const char *name;
	} labels[] = {
		{0, 307, "SPAIN"}, {0, 201, "ENGLAND"}, {0, 378, "MAURITANIA"},
		{1, 246, "FRANCE"}, {1, 428, "LIBYA"}, {2, 256, "GERMANY"},
		{2, 170, "SCANDINAVIA"}, {2, 336, "ITALY"}, {3, 329, "GREECE"},
		{3, 420, "EGYPT"}, {4, 239, "MUSCOVY"}, {5, 435, "ARABIAN PENINSULA"},
		{6, 351, "PERSIA"}, {8, 435, "INDIA"}, {9, 180, "TARTARIA"},
		{10, 275, "MONGOLIA"}, {11, 385, "CATHAY"}, {13, 252, "UPPER INDIA"},
		{14, 314, "JAPAN"}, {17, 131, "ONE DRAGON HERE"}, {21, 456, "TARANTULAS HERE"},
		{21, 180, "WAZOWSKILAND"}, {25, 225, "DOUGLASVILLE"}, {26, 407, "NEW SPAIN"},
		{28, 446, "CUBA"}, {28, 310, "FLORIDA"}, {29, 190, "FRENCH AMERICA"},
		{31, 263, "NEWFOUNDLAND"}, {35, 131, "ONE KRAKEN HERE"}
	};
	for (const auto &label : labels) {
		if (label.angle == vm.flag(kGlobeAngle))
			vm._font.drawMenuString(vm._screen.surfacePtr(), vm._strings.translate(label.name), 0, kRunawayViewportTop + label.y - 10,
				vm._screen.w, RunawayFont::getColor(0), Graphics::kTextAlignCenter);
	}
}

const char *Scene5070::actionCaption(const RunawayEngine &vm, byte id, bool) const {
	if (vm.flag(kFedParrot) == 5)
		return id == 1 ? "SPIN GLOBE TO THE EAST" : id == 2 ? "SPIN GLOBE TO THE WEST" : "GIVE UP";
	return "#";
}

bool Scene5070::performAction(RunawayEngine &vm, uint action) const {
	if (action == 303) { // Leave the globe and return to the cabin.
		vm.goTo(5016);
		return true;
	}
	if (action != 301 && action != 302)
		return false;

	// Each click moves ten degrees. Keep the combination in detents so
	// that a saved position and a saved partial solution agree.
	const bool east = action == 301; // Spin right (301, east) or left (302, west).
	const int angle = vm.flag(kGlobeAngle);
	const int target = (angle + (east ? 1 : 35)) % 36;
	vm.effect(80 + vm.randomVariant(4));
	// East uses the current sector, west plays the preceding one backwards.
	if (east)
		vm.animate(4, 1, 9);
	vm.changeFlag(kGlobeAngle, target);
	vm.animate(4, east ? 0 : 9, 0);

	static const byte stops[] = {0, 14, 31, 3};
	const uint step = vm.flag(kGlobeStep);
	if (step && east != (step != 2)) {
		for (uint i = 0; i < step; ++i) {
			vm.effect(85);
			if (i + 1 < step)
				vm.delay(500 + i * 100);
		}
		vm.changeFlag(kGlobeStep, 0);
		vm.say(18, vm.flag(kFedParrot) != 5 ? 60 : vm.flag(kWrongTurn) && vm.randomVariant(4) ? 62 : 61);
		if (vm.flag(kFedParrot) == 5)
			vm.setFlag(kWrongTurn);
	} else if (target == stops[step]) {
		if (step + 1 == ARRAYSIZE(stops)) {
			if (vm.flag(kFedParrot) != 5) {
				vm.reply(18, 50 + (vm.flag(kGuessedCode) ? vm.randomVariant(3) : 0), 22);
				vm.setFlag(kGuessedCode);
			} else {
				vm.effect(84);
				vm.say(18, 10);
				vm.goTo(5100);
			}
		} else {
			vm.effect(84);
			vm.changeFlag(kGlobeStep, step + 1);
		}
	}
	return true;
}

bool Scene5070::loadGlobeFrames(RunawayEngine &vm) {
	// E07 stores a frame per degree. Read just one ten-degree turn
	// instead of keeping the entire 150 MiB pixel bank in memory.
	const uint first = vm.flag(kGlobeAngle) * 10;
	Common::Array<byte> index;
	if (first >= 360 || !vm._archive.readVariableChunk(4, index) || index.size() != 2 + 360 * 14 ||
			READ_LE_UINT16(index.data()) != 360 || !vm._archive.isValidChunk(5))
		return false;
	const byte *entries = index.data() + 2 + first * 14;
	const uint32 start = READ_LE_UINT32(entries);
	const uint32 end = first + 10 == 360 ? vm._archive.chunkSize(5) : READ_LE_UINT32(entries + 10 * 14);
	if (end <= start || end > vm._archive.chunkSize(5))
		return false;

	Common::File file;
	const uint64 offset = (uint64)vm._archive.chunkTable().offsets[5] + start;
	if (!file.open(vm._archive.fileName()) || offset + (end - start) > (uint64)file.size() || !file.seek(offset))
		return false;
	Common::Array<byte> pixels;
	pixels.resize(end - start);
	if (file.read(pixels.data(), pixels.size()) != pixels.size())
		return false;

	// Rebase the ten frame descriptors for the normal room decoder.
	Common::Array<byte> descriptors;
	descriptors.resize(2 + 10 * 14);
	WRITE_LE_UINT16(descriptors.data(), 10);
	memcpy(descriptors.data() + 2, entries, 10 * 14);
	for (uint i = 0; i < 10; ++i) {
		byte *entry = descriptors.data() + 2 + i * 14;
		WRITE_LE_UINT32(entry, READ_LE_UINT32(entry) - start);
	}
	return vm._graphics[4].loadAnimation(descriptors, Common::move(pixels));
}

} // End of namespace Runaway2
} // End of namespace Hollywood
