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

#include "base/plugins.h"

#include "engines/advancedDetector.h"

#include "common/config-manager.h"
#include "common/file.h"
#include "common/macresman.h"
#include "common/formats/winexe.h"

#include "director/director.h"

#include "director/detection_tables.h"
#include "director/detection_paths.h"

static const struct CustomTarget {
	const char *name;
	const char *platform;
	const char *version;
} customTargetList[] = {
	{"vw-mac", "mac", "000" },
	{"vw2-mac", "mac", "050" },
	{"d1-mac", "mac", "100" },
	{"d2-mac", "mac", "200" },
	{"d3-mac", "mac", "300" },
	{"d4-mac", "mac", "400" },
	{"d3-win", "win", "300" },
	{"d4-win", "win", "400" },
	{"d5-mac", "mac", "500" },
	{"d5-win", "win", "500" },
	{"d6-mac", "mac", "600" },
	{"d6-win", "win", "600" },
	{"d65-mac", "mac", "650" },
	{"d65-win", "win", "650" },
	{"d7-mac", "mac", "700" },
	{"d7-win", "win", "700" },
	{"d8-mac", "mac", "800" },
	{"d8-win", "win", "800" },
	{"d9-mac", "mac", "900" },
	{"d9-win", "win", "900" },
	{"d10-mac", "mac", "1000" },
	{"d10-win", "win", "1000" },
	{"d11-mac", "mac", "1100" },
	{"d11-win", "win", "1100" },
	{"d12-mac", "mac", "1200" },
	{"d12-win", "win", "1200" },
	{"director-movie", "win", "400" },
	{ nullptr, nullptr, nullptr }
};

static const DebugChannelDef debugFlagList[] = {
	{Director::kDebug32bpp, "32bpp", "Work in 32bpp mode"},
	{Director::kDebugCompile, "compile", "Lingo Compilation"},
	{Director::kDebugCompileOnly, "compileonly", "Skip Lingo code execution"},
	{Director::kDebugConsole, "console", "Open the debug console"},
	{Director::kDebugDesktop, "desktop", "Show the Classic Mac desktop"},
	{Director::kDebugEndVideo, "endvideo", "Fake that the end of video is reached setting"},
	{Director::kDebugEvents, "events", "Event processing"},
	{Director::kDebugFast, "fast", "Fast (no delay) playback"},
	{Director::kDebugFewFramesOnly, "fewframesonly", "Only run the first 10 frames"},
	{Director::kDebugImages, "images", "Image drawing"},
	{Director::kDebugLingoExec, "lingoexec", "Lingo Execution"},
	{Director::kDebugLingoStrict, "lingostrict", "Drop into debugger on Lingo error"},
	{Director::kDebugLoading, "loading", "Loading"},
	{Director::kDebugNoBytecode, "nobytecode", "Do not execute Lscr bytecode"},
	{Director::kDebugNoLoop, "noloop", "Do not loop the playback"},
	{Director::kDebugParse, "parse", "Lingo code parsing"},
	{Director::kDebugPreprocess, "preprocess", "Lingo preprocessing"},
	{Director::kDebugScreenshot, "screenshot", "screenshot each frame"},
	{Director::kDebugSlow, "slow", "Slow playback"},
	{Director::kDebugSound, "sound", "Sound playback"},
	{Director::kDebugText, "text", "Text rendering"},
	{Director::kDebugXObj, "xobj", "XObjects"},
	{Director::kDebugLingoThe, "lingothe", "Lingo \"the\" entities"},
	{Director::kDebugPaused, "paused", "Pause first movie right after start"},
	{Director::kDebugPauseOnLoad, "pauseonload", "Pause every movie right after loading"},
	{Director::kDebugSaving, "saving", "Show Debug output while saving movies"},
	{Director::kDebugPaths, "paths", "Show path resolving"},
	{Director::kDebugOpenGL, "opengl", "Draw 3D with OpenGL, in the graphics mode OpenGL"},
	DEBUG_CHANNEL_END
};

class DirectorMetaEngineDetection : public AdvancedMetaEngineDetection<Director::DirectorGameDescription> {
private:
	Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _customTarget;
	Common::HashMap<Common::String, bool, Common::IgnoreCase_Hash, Common::IgnoreCase_EqualTo> _fallback_blacklisted_names;

public:
	DirectorMetaEngineDetection() : AdvancedMetaEngineDetection(Director::gameDescriptions, directorGames) {
		_maxScanDepth = 5;
		_directoryGlobs = Director::directoryGlobs;
		_flags = kADFlagMatchFullPaths | kADFlagCanPlayUnknownVariants | kADFlagUseExtraAsHint;

		_fallback_blacklisted_names["Macromedia Projector"] = true;
		_fallback_blacklisted_names["Projector Skeleton"] = true;
		_fallback_blacklisted_names["Director Player"] = true;
		_fallback_blacklisted_names["Projector"] = true;
		_fallback_blacklisted_names[""] = true;

		// initialize customTarget hashmap here
		for (int i = 0; customTargetList[i].name != nullptr; i++)
			_customTarget[customTargetList[i].name] = true;
	}

	const char *getName() const override {
		return "director";
	}

	const char *getEngineName() const override {
		return "Macromedia Director";
	}

	const char *getOriginalCopyright() const override {
		return "Macromedia Director (C) 1990-1995 Macromedia";
	}

	const DebugChannelDef *getDebugChannels() const override {
		return debugFlagList;
	}

	ADDetectedGame fallbackDetect(const FileMap &allFiles, const Common::FSList &fslist, ADDetectedGameExtraInfo **extraInfo) const override;

	DetectedGame toDetectedGame(const ADDetectedGame &adGame, ADDetectedGameExtraInfo *extraInfo) const override;
};

static Director::DirectorGameDescription s_fallbackDesc = {
	{
		"director",
		"",
		AD_ENTRY1(nullptr, nullptr),
		Common::UNK_LANG,
		Common::kPlatformWindows,
		ADGF_TAILMD5,	// We calculate tail of the projector
		GUIO0()
	},
	Director::GID_GENERIC,
	0
};

static char s_fallbacGameIdBuffer[256];
static char s_fallbackFileNameBuffer[51];
static char s_fallbackExtraBuf[256];

ADDetectedGame DirectorMetaEngineDetection::fallbackDetect(const FileMap &allFiles, const Common::FSList &fslist, ADDetectedGameExtraInfo **extraInfo) const {
	// TODO: Handle Mac fallback

	// reset fallback description
	Director::DirectorGameDescription *desc = &s_fallbackDesc;
	desc->desc.gameId = "director";
	desc->desc.extra = "";
	desc->desc.language = Common::UNK_LANG;
	desc->desc.flags = ADGF_TAILMD5; // We calculate tail of the projector
	desc->desc.platform = Common::kPlatformWindows;
	desc->desc.guiOptions = GUIO0();
	desc->desc.filesDescriptions[0].fileName = nullptr;
	desc->version = 0;
	desc->gameGID = Director::GID_GENERIC;

	for (Common::FSList::const_iterator file = fslist.begin(); file != fslist.end(); ++file) {
		if (file->isDirectory())
			continue;

		Common::String fileName = file->getName();
		fileName.toLowercase();

		// first we check the custom target, check whether the filename is in the list of custom target
		// then we read 4 string from it, targetID, gameName, platform and version
		if (_customTarget.contains(fileName)) {
			Common::File f;
			if (!f.open(*file))
				continue;

			Common::String targetID, gameName, platform, version, tmp;

			// First, fill the info based on the filename
			for (int i = 0; customTargetList[i].name != nullptr; i++) {
				if (fileName.equalsIgnoreCase(customTargetList[i].name)) {
					targetID = "director-fallback";
					platform = customTargetList[i].platform;
					version = customTargetList[i].version;
					gameName = Common::String::format("Director Movie %s/v%s", platform.c_str(), version.c_str());
				}
			}

			// Now try to read info from the file
			if (!(tmp = f.readString('\n')).empty())
				targetID = tmp;

			if (!(tmp = f.readString('\n')).empty())
				gameName = tmp;

			if (!(tmp = f.readString('\n')).empty())
				platform = tmp;

			if (!(tmp = f.readString('\n')).empty())
				version = tmp;

			desc->version = atoi(version.c_str());
			desc->desc.platform = Common::parsePlatform(platform);

			// if we have extra info slots
			if (extraInfo != nullptr) {
				*extraInfo = new ADDetectedGameExtraInfo;
				(*extraInfo)->targetID = targetID;
				(*extraInfo)->gameName = gameName;
			}

			ADDetectedGame game(&desc->desc);
			return game;
		}

		if (!fileName.hasSuffix(".exe"))
			continue;

		Common::File f;
		if (!f.open(*file))
			continue;

		f.seek(-4, SEEK_END);

		uint32 offset = f.readUint32LE();

		if (f.eos() || offset == 0 || offset >= (uint32)(f.size() - 4))
			continue;

		f.seek(offset);

		uint32 tag = f.readUint32LE();

		switch (tag) {
		case MKTAG('P', 'J', '9', '3'):
		case MKTAG('3', '9', 'J', 'P'):
			desc->version = 400;
			break;
		case MKTAG('P', 'J', '9', '5'):
			desc->version = 500;
			break;
		case MKTAG('P', 'J', '9', '7'):
			desc->version = 600;
			break;
		case MKTAG('P', 'J', '0', '0'):
			desc->version = 700;
			break;
		case MKTAG('P', 'J', '0', '1'):
			desc->version = 800;
			break;
		default:
			// Prior to version 4, there was no tag here. So we'll use a bit of a
			// heuristic to detect. The first field is the entry count, of which
			// there should only be one.
			if ((tag & 0xFFFF) != 1)
				continue;

			f.skip(3);

			uint32 mmmSize = f.readUint32LE();

			if (f.eos() || mmmSize == 0)
				continue;

			byte fileNameSize = f.readByte();

			if (f.eos())
				continue;

			f.skip(fileNameSize);
			byte directoryNameSize = f.readByte();

			if (f.eos())
				continue;

			f.skip(directoryNameSize);

			if (f.pos() != f.size() - 4)
				continue;

			// Assume v3 at this point (for now at least)
			desc->version = 300;
		}

		strncpy(s_fallbackFileNameBuffer, fileName.c_str(), 50);
		s_fallbackFileNameBuffer[50] = '\0';
		desc->desc.filesDescriptions[0].fileName = s_fallbackFileNameBuffer;

		Common::String extra;
		Common::String sanitizedName;
		Common::WinResources *exe = Common::WinResources::createFromEXE(&f);
		if (exe) {
			Common::WinResources::VersionInfo *versionInfo = exe->getVersionResource(1);
			if (versionInfo) {
				Common::String internalName = versionInfo->hash["InternalName"].encode();
				Common::String fileDescription = versionInfo->hash["FileDescription"].encode();

				warning("Director fallback detection int name: %s", internalName.c_str());
				warning("Director fallback detection file name: %s", fileDescription.c_str());
				warning("Director fallback detection version: v%d.%d.%dr%d", versionInfo->fileVersion[0], versionInfo->fileVersion[1], versionInfo->fileVersion[2], versionInfo->fileVersion[3]);

				// The tag stayed the same after D8, but these have the version of Director
				if (desc->version == 800 && internalName == "Projector" && versionInfo->fileVersion[0] >= 8 && versionInfo->fileVersion[0] <= 12)
					desc->version = versionInfo->fileVersion[0] * 100 + (versionInfo->fileVersion[1] >= 5 ? 50 : 0);

				if (!_fallback_blacklisted_names.contains(fileDescription)) {
					if (extraInfo != nullptr) {
						*extraInfo = new ADDetectedGameExtraInfo;
						(*extraInfo)->gameName = fileDescription;

						sanitizedName = AdvancedMetaEngineDetectionBase::sanitizeName(fileDescription.c_str(), fileDescription.size());
						Common::strlcpy(s_fallbacGameIdBuffer, sanitizedName.c_str(), sizeof(s_fallbacGameIdBuffer) - 1);
						desc->desc.gameId = s_fallbacGameIdBuffer;

						extra = Common::String::format("v%d.%d.%dr%d", versionInfo->fileVersion[0], versionInfo->fileVersion[1], versionInfo->fileVersion[2], versionInfo->fileVersion[3]);
					}
				}
				delete versionInfo;
			}
			delete exe;
		}
		if (extra.empty()) {
			extra = Common::String::format("D%d.%02d", desc->version / 100, desc->version % 100);
		}
		Common::strlcpy(s_fallbackExtraBuf, extra.c_str(), sizeof(s_fallbackExtraBuf) - 1);
		desc->desc.extra = s_fallbackExtraBuf;

		warning("Director fallback detection %s (uses tail MD5)", extra.c_str());

		ADDetectedGame game(&desc->desc);

		FileProperties tmp;
		Common::Path filename(file->getPathInArchive());
		if (getFileProperties(allFiles, kMD5Tail, filename, tmp)) {
			game.hasUnknownFiles = true;
			game.matchedFiles[filename] = tmp;
		}

		return game;
	}

	// Now, if we have --start-movie supplied, let's consider that
	// the developer knows what they're doing and report Director game
	if (ConfMan.hasKey("start_movie")) {
		// Check if the start movie is in MacBinary format

		if (ConfMan.get("start_movie").hasSuffixIgnoreCase(".exe")) {
			warning("Director fallback detection: Start movie has .exe extension, reporting as Windows Director game");
			desc->desc.platform = Common::kPlatformWindows;
			return ADDetectedGame(&desc->desc);
		}

		for (Common::FSList::const_iterator file = fslist.begin(); file != fslist.end(); ++file) {
			Common::String fileName = file->getName();

			if (!fileName.equalsIgnoreCase(ConfMan.get("start_movie")))
				continue;

			Common::File f;
			if (!f.open(*file))
				continue;

			if (Common::MacResManager::isMacBinary(f)) {
				warning("Director fallback detection: Start movie is in MacBinary format, reporting as Mac Director game");
				desc->desc.platform = Common::kPlatformMacintosh;

				f.seek(0);

				Common::MacFinderInfo info;
				Common::MacFinderExtendedInfo fxinfo;
				if (Common::MacResManager::getFinderInfoFromMacBinary(&f, info, fxinfo)) {
					switch (info.type) {
					case MKTAG('V', 'W', 'S', 'C'):	// VideoWorks II movies ("scenes")
						desc->version = 10;
						break;
					case MKTAG('V', 'W', 'Z', 'P'):	// VideoWorks + Director Overview ("Zorro")
						desc->version = 20;
						break;

					case MKTAG('V', 'W', 'O', 'V'):	// Overview, a slide list
						desc->version = info.creator == MKTAG('M', 'M', 'D', 'R') ? 100 : 20;
						break;

					case MKTAG('V', 'W', 'C', '0'):	// Compiled by the accelerator
						desc->version = 100;
						break;

					case MKTAG('V', 'W', 'P', 'R'):	// "VideoWorks Pro" = Director 1.0 / 2.0
						desc->version = 100;
						break;
					case MKTAG('V', 'W', 'M', 'D'):	// Director 3.0
						desc->version = 300;
						break;

					default: {
						// Since Director 4 the movie is in the data fork, and its VWCF
						// tells the actual version, see below
						f.seek(128);

						const uint32 dataTag = f.readUint32BE();
						if (dataTag == MKTAG('R', 'I', 'F', 'X') || dataTag == MKTAG('X', 'F', 'I', 'R'))
							desc->version = 400;
						else
							warning("Director fallback detection: Start movie has unrecognized Finder type %s, cannot determine version", tag2str(info.type));
						break;
					}
					}

					warning("Director fallback detection: Start movie Finder info type %s, version guessed as %d", tag2str(info.type), desc->version);
				}
			} else {
				f.seek(0);
				uint32 initialTag = f.readUint32BE();

				if (ConfMan.get("start_movie").hasSuffixIgnoreCase(".mmm")) {
					desc->version = 200;
				} else {
					desc->version = 400; // We start from 400, and then the VWCF file will tell us the actual version
				}

				// Non-MacBinary files start from D3
				switch (initialTag) {
				case MKTAG('R', 'I', 'F', 'X'):
					desc->desc.platform = Common::kPlatformMacintosh;
					break;
				case MKTAG('R', 'I', 'F', 'F'):	// Before Director 4, the Mac had resources only
				case MKTAG('X', 'F', 'I', 'R'):
				case MKTAG('F', 'F', 'I', 'R'):
					desc->desc.platform = Common::kPlatformWindows;
					break;
				default:
					warning("Director fallback detection: Start movie does not have a valid RIFF tag, cannot determine platform");
					return ADDetectedGame();
				}
			}

			return ADDetectedGame(&desc->desc);
		}

		warning("Director fallback detection: Failed to open start movie at %s", ConfMan.get("start_movie").c_str());
	}

	return ADDetectedGame();
}

DetectedGame DirectorMetaEngineDetection::toDetectedGame(const ADDetectedGame &adGame, ADDetectedGameExtraInfo *extraInfo) const {
	DetectedGame game = AdvancedMetaEngineDetectionBase::toDetectedGame(adGame, extraInfo);
	const Director::DirectorGameDescription *desc = reinterpret_cast<const Director::DirectorGameDescription *>(adGame.desc);

	if (desc->desc.platform == Common::kPlatformMacintosh || desc->desc.platform == Common::kPlatformPippin)
		game.appendGUIOptions(Common::getGameGUIOptionsDescription(GAMEOPTION_GAMMA_CORRECTION));
	if (!(desc->desc.flags & Director::GF_TRUECOLOR))
		game.appendGUIOptions(Common::getGameGUIOptionsDescription(GAMEOPTION_TRUE_COLOR));

	if (desc->version < 200 && desc->desc.platform == Common::kPlatformMacintosh)
		game.appendGUIOptions(Common::getGameGUIOptionsDescription(GUIO2(GUIO_RENDERMACINTOSH, GUIO_RENDERMACINTOSHBW)));

	return game;
}

REGISTER_PLUGIN_STATIC(DIRECTOR_DETECTION, PLUGIN_TYPE_ENGINE_DETECTION, DirectorMetaEngineDetection);
