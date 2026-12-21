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


#ifndef NGI_DT_INTERNAL_H
#define NGI_DT_INTERNAL_H

#include "backends/imgui/imgui.h"
#include "backends/imgui/imgui_fonts.h"
#include "backends/imgui/IconsMaterialSymbols.h"

#include "common/array.h"
#include "common/hash-str.h"
#include "common/hashmap.h"
#include "common/path.h"
#include "common/str.h"

namespace Graphics {
struct Surface;
class ManagedSurface;
}

namespace NGI {

struct Dib16;

namespace DT {

/** A picture that lives as a texture of the ImGui backend */
struct ImGuiImage {
	ImTextureID id = 0;
	int width = 0;
	int height = 0;

	bool valid() const { return id != 0; }
};

/** The textures of the tools by a key of the tool's choice; a texture is freed by drop or clear */
class ImageCache {
public:
	~ImageCache() { clear(); }

	/** The image of the key, or an invalid one (id 0) when none was put */
	const ImGuiImage &get(const Common::String &key) const;
	bool has(const Common::String &key) const { return _images.contains(key); }
	/** The surface (32 bit, or 8 bit with the palette of palCount colors) becomes the image of
	 * the key; it replaces an old one */
	const ImGuiImage &put(const Common::String &key, const Graphics::Surface &surface, const byte *palette = nullptr, int palCount = 0);
	void drop(const Common::String &key);
	void clear();
	uint size() const { return _images.size(); }

private:
	Common::HashMap<Common::String, ImGuiImage> _images;
	ImGuiImage _none;
};

/** The surface in the cache of the tool when the key is not there yet: a convenience of put */
const ImGuiImage &putManaged(ImageCache &cache, const Common::String &key, Graphics::ManagedSurface &surface);

/** The picture with a chess board behind it (alpha shows), zoom 1.0 = one pixel of the picture
 * per screen pixel. Returns the screen position of its top left corner so that a tool can draw
 * over it */
ImVec2 showImage(const ImGuiImage &image, float zoom, bool chessBoard = true);

/** A text of the game (windows-1251, or UTF-8 of the XML projects) as UTF-8 for ImGui */
Common::String toUtf8(const Common::String &gameText);

/** A size of bytes as 12.3 KB */
Common::String formatSize(uint64 bytes);

// ---- the tools; every tool has its own state in its file and one show function ----

struct ArchivesState;
struct GraphicsState;
struct AnimationsState;
struct SoundsState;
struct SceneDesignState;

typedef struct ImGuiState {
	bool _showInfo = false;
	bool _showArchives = false;
	bool _showGraphics = false;
	bool _showAnimations = false;
	bool _showSounds = false;
	bool _showSceneDesign = false;

	// every tool creates and frees its own state
	ArchivesState *_archives = nullptr;
	GraphicsState *_graphics = nullptr;
	AnimationsState *_animations = nullptr;
	SoundsState *_sounds = nullptr;
	SceneDesignState *_sceneDesign = nullptr;
} ImGuiState;

extern ImGuiState *_state;

// dt-archives.cpp: the NL and NLS archives of the game (the file tree, a preview by the kind of the
// file)
void initArchives();
void showArchives();
void cleanupArchives();
/** The data layer of the tool without ImGui (--start-movie=dttest=...): lines "DT archives ..."
 * in the log */
void selfTestArchives();
void selfTestArchiveMd5();

// dt-graphics.cpp: the pictures of the archives and of the scene, one by one
void initGraphics();
void showGraphics();
void cleanupGraphics();
/** The data layer of the tool without ImGui (--start-movie=dttest=...): lines "DT graphics ..."
 * in the log */
void selfTestGraphics();
/** Shows the picture `member` of the archive in the Graphics window (the Archives window calls
 * it); opens the window */
void graphicsOpen(const Common::Path &archive, const Common::String &member);

// dt-animations.cpp: statics and movements with their phases, step by step
void initAnimations();
void showAnimations();
void cleanupAnimations();
/** The data layer of the tool without ImGui (--start-movie=dttest=...): lines "DT animations
 * ..." in the log */
void selfTestAnimations();

// dt-sounds.cpp: the sounds of the scene and of the archives
void initSounds();
void showSounds();
void cleanupSounds();
/** The data layer of the tool without ImGui (--start-movie=dttest=...): lines "DT sounds ..."
 * in the log */
void selfTestSounds();
/** Selects the sound `member` of the archive in the Sounds window (the Archives window calls
 * it); opens the window */
void soundsOpen(const Common::Path &archive, const Common::String &member);

// dt-scenedesign.cpp: the design of the scene: pictures, hit areas, walk zones, objects
void initSceneDesign();
void showSceneDesign();
void cleanupSceneDesign();
/** The data layer of the tool without ImGui (--start-movie=dttest=...): lines "DT scenedesign
 * ..." in the log */
void selfTestSceneDesign();

/** dt-selftest-lp.cpp: the 2006 engine pieces that lostpilots runs through ("DT lostpilots ...") */
void selfTestLostpilots();

/** dt-selftest-lp.cpp: the 200502 and 200601 engine pieces ("DT engine2005 ...") */
void selfTestEngine2005();

/** dt-selftest-mdream.cpp: checks of the five tools on the data of mdream (RU 199705):
 * dttest=mdream or one tool: mdream_archives, _graphics, _animations, _sounds, _scenedesign */
void selfTestMdream(const Common::String &tool);

/** dt-selftest-newrobinson.cpp: the loaders and the Ngi32 contexts of New Robinson:
 * dttest=nrload, nrngi32 */
void selfTestNewrobinson(const Common::String &tool);
void selfTestNrMini(const Common::String &what);

/** dt-selftest-load.cpp: every scene is read and counted ("DT <prefix> ..."); true if all read */
bool selfTestProjectScenes(const char *prefix, uint *sceneCount = nullptr, uint *faLists = nullptr);
/** The .fls cue lists of the game folder are read to their last byte */
void selfTestFlsFiles(const char *prefix);
/** A picture file of a scene archive as a Dib16 (descriptor at the end), false if not RB, CB */
bool realDib(const Common::Array<byte> &file, Dib16 &dib);

/** dt-selftest-anigames.cpp: dttest=agngi32 (the 2002 Ngi32.dll against the original) */
void selfTestAniGames(const Common::String &tool);
/** dt-selftest-anigamestools.cpp: dttest=anigames, anigames_<tool>, agtools (the five tools) */
void selfTestAniGamesTools(const Common::String &what);
/** dt-selftest-agleo.cpp: agcod, agres; dt-selftest-agapp.cpp: agapp (Leo.exe of AniGames) */
bool selfTestAnigamesLeo(const Common::String &what);
bool selfTestAnigamesApp(const Common::String &what);
/** dt-selftest-agjoin.cpp: agjoin (AniGames from the intro to the saved game) */
bool selfTestAnigamesJoin(const Common::String &what);
/** dt-selftest-agplay.cpp: agplay (the long scripted play), agfuzz (random input) */
bool selfTestAnigamesPlay(const Common::String &what);
/** dt-selftest-agwidgets.cpp: agwidgets (the widget toolkit of Leo.exe) */
bool selfTestAnigamesWidgets(const Common::String &what);
/** dt-selftest-agmodel.cpp: agmodel_math, agmodel_grid, ... (the model of the strategy game) */
bool selfTestAnigamesModel(const Common::String &what);
/** dt-selftest-agscreens.cpp: agscreen_map (the screens of the strategy game) */
bool selfTestAnigamesScreens(const Common::String &what);
/** dt-selftest-halge.cpp: dttest=halgeload, halgegame, halgetools (Halge) */
void selfTestHalge(const Common::String &tool);
/** dt-selftest-barmalei2000.cpp: dttest=b2kload, b2kngi32, b2ktools (Barmaley Returns) */
void selfTestBarmalei2000(const Common::String &tool);
bool selfTestB2kGame(const Common::String &tool);
/** dt-selftest-b2k0135.cpp: dttest=b2k0135, the stage 2 (scene 135, the monkeys) */
bool selfTestB2k0135(const Common::String &tool);
/** dt-selftest-b2k0183.cpp: dttest=b2k0183, the stage 3 (scene 183, the cliff) */
bool selfTestB2k0183(const Common::String &tool);
/** dt-selftest-b2k2917.cpp: dttest=b2k2917, the stage 5 (scene 2917, the cave in the jungle) */
bool selfTestB2k2917(const Common::String &tool);
/** dt-selftest-b2k2860.cpp: dttest=b2k2860, the stage 7 (scene 2860, the tunnel in the cave) */
bool selfTestB2k2860(const Common::String &tool);
/** dt-selftest-b2k3180.cpp: dttest=b2k3180, the stage 8 (scene 3180, the lake) */
bool selfTestB2k3180(const Common::String &tool);
/** dt-selftest-b2k0842.cpp: dttest=b2k0842, the stage 4 (scene 842, the sea) */
bool selfTestB2k0842(const Common::String &tool);
/** dt-selftest-b2k2835.cpp: dttest=b2k2835, the stage 6 (scene 2835, the tunnel under water) */
bool selfTestB2k2835(const Common::String &tool);
/** dt-selftest-b2k3106.cpp: dttest=b2k3106, the stage 21 (scene 3106, the jeep tied) */
bool selfTestB2k3106(const Common::String &tool);
/** dt-selftest-b2k2805.cpp: dttest=b2k2805, the stage 23 (scene 2805, the wall) */
bool selfTestB2k2805(const Common::String &tool);
/** dt-selftest-b2k3105.cpp: dttest=b2k3105, the stage 20 (scene 3105, the lion tied) */
bool selfTestB2k3105(const Common::String &tool);
/** dt-selftest-b2k3104.cpp: dttest=b2k3104, the stage 19 (scene 3104, the shaman tied) */
bool selfTestB2k3104(const Common::String &tool);
/** dt-selftest-b2k3330.cpp: dttest=b2k3330, the stage 18 (scene 3330, the ways) */
bool selfTestB2k3330(const Common::String &tool);
/** dt-selftest-b2k3404.cpp: dttest=b2k3404, the stage 17 (scene 3404, the well from the outside) */
bool selfTestB2k3404(const Common::String &tool);
/** dt-selftest-b2kfa.cpp: dttest=b2kfa, b2ksea, b2kswitch, b2knotify, b2ktexts, b2kstages */
bool selfTestB2kFa(const Common::String &tool);
/** dt-selftest-b2k0568.cpp: dttest=b2k0568, the stage 1 (scene 568, the house) */
bool selfTestB2k0568(const Common::String &tool);
/** dt-selftest-b2k1673.cpp: dttest=b2k1673, the stage 0 (scene 1673, the jungle) */
bool selfTestB2k1673(const Common::String &tool);
/** dt-selftest-b2k3229.cpp: dttest=b2k3229, the stage 9 (scene 3229, the bridge) */
bool selfTestB2k3229(const Common::String &tool);
/** dt-selftest-b2k2937.cpp: dttest=b2k2937, the stage 16 (scene 2937, the tied monkey) */
bool selfTestB2k2937(const Common::String &tool);
/** dt-selftest-b2k3418.cpp: dttest=b2k3418, the stage 15 (scene 3418, the way with the flower) */
bool selfTestB2k3418(const Common::String &tool);
/** dt-selftest-b2k2950.cpp: dttest=b2k2950, the stage 14 (scene 2950, the tied elephant) */
bool selfTestB2k2950(const Common::String &tool);
/** dt-selftest-b2k3331.cpp: dttest=b2k3331, the stage 13 (scene 3331, the ways) */
bool selfTestB2k3331(const Common::String &tool);
/** dt-selftest-b2k2962.cpp: dttest=b2k2962, the stage 12 (scene 2962, the tied hippo) */
bool selfTestB2k2962(const Common::String &tool);
/** dt-selftest-b2k3403.cpp: dttest=b2k3403, the stage 11 (scene 3403, the well from the inside) */
bool selfTestB2k3403(const Common::String &tool);
/** dt-selftest-b2k4747.cpp: dttest=b2k4747, the stage 10 (scene 4747, the intro) */
bool selfTestB2k4747(const Common::String &tool);
/** dt-selftest-b2kways.cpp: the self tests of the stages 9 to 16 */
bool selfTestB2kWays(const Common::String &tool);
/** dt-selftest-b2k0106.cpp: dttest=b2k0106, the stage 22 (scene 106, the savanna) */
bool selfTestB2k0106(const Common::String &tool);
/** dt-selftest-b2k0106f.cpp: dttest=b2k0106f, the stage 24 (scene 106, the flight) */
bool selfTestB2k0106f(const Common::String &tool);
/** dt-selftest-b2k3290.cpp: dttest=b2k3290, the stage 29 (scene 3290, the end) */
bool selfTestB2k3290(const Common::String &tool);
/** dt-selftest-b2k3242.cpp: dttest=b2k3242, the stage 28 (scene 3242, the ship) */
bool selfTestB2k3242(const Common::String &tool);
/** dt-selftest-b2k2886.cpp: dttest=b2k2886, the stage 26 (scene 2886, the treasure cave) */
bool selfTestB2k2886(const Common::String &tool);
/** dt-selftest-b2k2887.cpp: dttest=b2k2887, the stage 25 (scene 2887, the empty cave) */
bool selfTestB2k2887(const Common::String &tool);
/** dt-selftest-b2kend.cpp: the self tests of the stages 22 to 29 */
bool selfTestB2kEnd(const Common::String &tool);
/** dt-selftest-b2kinv.cpp: dttest=b2kinv, the inventory strip (start with -sc0) */
void selfTestB2kInventory();
/** dt-selftest-b2kmenu.cpp: dttest=b2kmenu, the interface menu and the saved games (-sc0) */
void selfTestB2kMenu();
/** dt-selftest-b2kpl.cpp: dttest=b2kpl, the Polish demo (start with -sc5 or -sc26 on the demo) */
void selfTestB2kPl();
/** dt-selftest-b2ktools.cpp: dttest=b2kstagetools, the helpers of the stage handlers */
void selfTestB2kStageTools();
void selfTestB2kBoy();
/** dt-selftest-b2kunload.cpp: dttest=b2kunload, Stage_unloadScene */
void selfTestB2kUnload();
void selfTestBarmalei2000Parrot(const Common::String &tool);

/** dt-selftest-newbarmalei.cpp: the Ngi32 of 1997 and the data: nbngi32, nbload */
void selfTestNewbarmalei(const Common::String &tool);
/** nbsound and nbmovie: the sounds and the movies of New Barmalei; false for another name */
bool selfTestNbAudio(const Common::String &tool);
/** nbtools (nbarchives, nbgfx, nbanim, nbsnd, nbdesign): the debug tools; false for another name */
bool selfTestNbTools(const Common::String &tool);
/** nbfade, nbstack, nbmenu ...: the shell of New Barmalei; false for another name */
bool selfTestNbShell(const Common::String &tool);
/** nbstatus, nbquiz, nbinit: the status bar, the riddles and the levels; false for another name */
bool selfTestNbState(const Common::String &tool);
/** nbscroll, nbborrow, nbparrot: scroll limits, borrow, parrot and flock; false for another name */
bool selfTestNbCore(const Common::String &tool);
/** nbrotate, nbshade: the drawing of pictures against the original code; false for another name */
bool selfTestNbVrt(const Common::String &tool);

} // namespace DT
} // namespace NGI

#endif
