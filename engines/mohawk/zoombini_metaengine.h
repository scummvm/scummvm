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

#ifndef MOHAWK_ZOOMBINI_METAENGINE_H
#define MOHAWK_ZOOMBINI_METAENGINE_H

#include "common/array.h"
#include "common/keyboard.h"
#include "common/language.h"
#include "common/platform.h"
#include "common/rect.h"
#include "common/scummsys.h"
#include "common/str-enc.h"

namespace Common {

class String;
class U32String;

} // End of namespace Common

namespace Mohawk {

struct MohawkGameDescription;

/** Detector release identity, selected game language and release-specific conventions. */
class ZmbReleaseInfo {
public:
	/** Broad implementation lineages; localized variants retain their parent family. */
	enum class Family {
		/**
		 * v1.0US, v1.0ES, v1.0PT, and v1.0US Demo.
		 *
		 * @remarks
		 * Base Version README Date: 1996-01-15
		 */
		kUsV10,
		/**
		 * v1.0EU, v1.0BR Demo, v1.0GE_2002, v1.1EU, v1.1FR_2002,
		 * v1.0IT and v1.0JP.
		 *
		 * @remarks
		 * Base Version README Date: 1996-03-15
		 */
		kEuropeV1x,
		/**
		 * v1.1US and v1.11KR.
		 *
		 * @remarks
		 * Base Version README Date: 1996-12-04
		 */
		kUsV11,
		/**
		 * v2.0US, v2.0PL, and v2.0US Demo.
		 *
		 * @remarks
		 * Base Version Manual Date: 2001-08-30
		 */
		kTlcV20
	};

	/** Archive supplying this release's route-map resources. */
	enum class MapArchiveKind {
		/** MAP.MHK resources used by the USv1.0 and Europe-v1 families. */
		kMap,
		/** RODMAP.MHK resources used by the USv1.1 and TLCv2.0 families. */
		kRodMap
	};

	/** Executable keyboard layouts, independent of the selected resource language. */
	enum class ShortcutLayout {
		/** US-family and TLC assignments. */
		kUs,
		/** British, French and German EUv1x assignments. */
		kEurope,
		/** Italian EUv1x assignments. */
		kItalian,
		/** Japanese EUv1x assignments, including Ctrl+J to return to Japanese. */
		kJapanese
	};

	/** Shortcuts whose key assignments vary by release. */
	enum class ShortcutKind {
		/** Open the version information dialog. */
		kVersionDialog,
		/** Toggle sound effects using the Options dialog assignment and its release-specific aliases. */
		kOptionsSound,
		/** Toggle music using the Options dialog assignment. */
		kOptionsMusic,
		/**
		 * Toggle sound with the Options sound/music keys swapped during EUv1.x family gameplay, except IT/JP.
		 * Enabling the shortcut fix restores the Options sound assignment.
		 */
		kGameplaySound,
		/**
		 * Toggle music with the Options sound/music keys swapped during EUv1.x family gameplay, except IT/JP.
		 * Enabling the shortcut fix restores the Options music assignment.
		 */
		kGameplayMusic,
		/** Toggle sticky mouse. */
		kStickyMouse,
		/** Toggle cursor visibility while dragging. */
		kCursorVisibility,
		/** (v1.0JP only) Toggle Japanese/Latin generation for future Zoombini names, while playing in Japanese. */
		kNameGeneration,
		/**
		 * (v1.xEU) Request German/English/French with Ctrl+D/E/F.
		 * (v1.0JP) Japanese with Ctrl+J is also available.
		 * (v1.0IT) Inactive.
		 */
		kLangSwitch,
		/** Open the Load dialog. */
		kLoadGame,
		/** Open the Save dialog. */
		kSaveGame
	};

	/** Kinds of in-game UI layout requiring release-specific position, size and spacing adjustments. */
	enum class LayoutKind {
		/** Credit Dialog: text-line drawing rect in @ref Mohawk::ZoombiniDialogCredits. */
		kCreditsText,
		/** Credit Dialog: text clipping area to scroll in @ref Mohawk::ZoombiniDialogCredits. */
		kCreditsScroll,
		/** Credit Dialog: leftOffset adjusts the TLC Miles logo's X coordinate in @ref Mohawk::ZoombiniDialogCredits. */
		kCreditsV20MilesLogo,
		/** MsgBox Dialog: body text rect in @ref Mohawk::ZoombiniDialogMsgBox. */
		kMsgBoxBody,
		/** Options Dialog: title text rect in @ref Mohawk::ZoombiniDialogOptions. */
		kOptionsTitle,
		/** Save/load Dialog: title text rect in @ref Mohawk::ZoombiniDialogSaveLoad. */
		kSaveLoadTitle,
		/** Save Dialog: editable save-name text/caret rect in @ref Mohawk::ZoombiniDialogSave. */
		kSaveNameInput,
		/** RODMAP: hit rects for the practice level selection in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapLegendClick,
		/** RODMAP: legend title rect in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapLegendTitle,
		/** RODMAP: text rect for each four level labels of the legend in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapLegendRow,
		/** RODMAP: panel title rect for the save name or practice heading in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapStatsTitle,
		/** RODMAP: initial row Y position and height for statistics and practice descriptions in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapStatsRow,
		/** RODMAP: label-column width shared by journey statistics and practice descriptions in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapStatsLabel,
		/** RODMAP: per-row vertical advance and height growth for practice return instructions in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapPracticeRowStep,
		/** RODMAP: text rect for map-icon hover puzzle-name tooltip in @ref Mohawk::ZoombiniInteractiveRodMap. */
		kMapTooltip,
		/** RodMap: text bounds for the TLC options button label. */
		kMapOptionsLabel,
		/** PICKER: text rect for Zoombini name preview in @ref Mohawk::ZoombiniShelterPicker. */
		kPickerName,
		/** PICKER: Generate button hit rectangle in @ref Mohawk::ZoombiniShelterPicker. */
		kPickerGenerateButton,
		/** PICKER: Dice button hit rectangle in @ref Mohawk::ZoombiniShelterPicker. */
		kPickerDiceButton,
		/** TOWN: bottomOffset adjusts the memorial body text bounds in @ref Mohawk::ZoombiniShelterTown. */
		kTownMemorialBody,
		/** BASECAMP2: left-max storage scroll button hit rectangle in @ref Mohawk::ZoombiniShelterBasecampTwo. */
		kBasecamp2ScrollLeftMaxButton,
		/** BASECAMP2: left-one storage scroll button hit rectangle in @ref Mohawk::ZoombiniShelterBasecampTwo. */
		kBasecamp2ScrollLeftOneButton,
		/** XFER: population-sign text insets in @ref Mohawk::ZoombiniTransitionXfer. */
		kXferTownPopulationText,
		/** NotiBox: text rect inside any noti-box size in @ref Mohawk::ZoombiniInteractive. */
		kNotiBoxText,
		/** Help Dialog: rect adjustment for the dialog title and page heading in @ref Mohawk::ZoombiniDialogHelp. */
		kHelpHeading,
		/** Help Dialog: instruction body text rect in @ref Mohawk::ZoombiniDialogHelp. */
		kHelpBody,
	};

	/** Independent offsets added to the four edges of a page-owned rectangle. */
	struct LayoutAdjustment {
		int16 leftOffset = 0;
		int16 topOffset = 0;
		int16 rightOffset = 0;
		int16 bottomOffset = 0;

		/** Return the rectangle with this release's edge adjustments applied. */
		Common::Rect apply(const Common::Rect &rect) const;
	};

	/** Construct an instance with release information. */
	explicit ZmbReleaseInfo(const MohawkGameDescription &gameDesc);

	/**
	 * Whether the original package ships multiple language resource sets for in-game switching.
	 * This describes release contents; installed archives are validated separately.
	 */
	bool hasMultipleLangResources() const { return _hasMultipleLangResources; }
	/**
	 * Whether this package uses the Japanese Europe-v1 executable, regardless of selected language.
	 * The language-aware @ref Mohawk::ZmbReleaseInfo::isFamily overload stops matching Japanese after an in-game language change.
	 * The executable layout remains Japanese, so its identity must be checked independently.
	 */
	bool isJapaneseRelease() const;
	/**
	 * Whether the launcher can select a persistent startup language.
	 * Japanese packages use session-only in-game language changes.
	 */
	bool hasLauncherLangSelection() const { return hasMultipleLangResources() && !isJapaneseRelease(); }
	/** Whether this release retains in-game language changes, even if other language resources are absent. */
	bool hasLangSwitch() const;
	/** Whether @p lang belongs to this release's language set, including Japanese on Japanese packages. */
	bool isMultilingualReleaseLang(Common::Language lang) const;
	/** Set a selectable language on a multilingual release; return false for unsupported requests. */
	bool setLanguage(Common::Language lang);
	/** Return the relative MHK directory for @p lang using this release's archive layout. */
	const char *getArchiveRoot(Common::Language lang) const;
	/** Match a broad implementation lineage. */
	bool isFamily(Family family) const;
	/** Match both the implementation family and its language. */
	bool isFamily(Family family, Common::Language lang) const;
	/** Match an implementation family from a detector extra label, including variant suffixes. */
	static bool isExtraFamily(const Common::String &extra, Family family);
	/** Return this executable's keyboard layout, retained across in-game language changes. */
	ShortcutLayout getShortcutLayout() const { return _shortcutLayout; }
	/** Resolve the same executable layout before engine creation, using the detector release label. */
	static ShortcutLayout getShortcutLayout(const Common::String &extra);
	/** Match any v1 implementation family. */
	bool isV1() const;
	/**
	 * Return the release-specific Control shortcut keys for an action, including contextual aliases.
	 * @param fixSwappedSoundMusic Use Options assignments for gameplay sound and music
	 *                             when the release reverses them; ignored for other actions.
	 * @return Ordered keys: the first is the primary key emitted by the keymapper
	 *         to the in-game input handlers; subsequent keys are alternative inputs.
	 */
	static const Common::Array<Common::KeyCode> &getShortcutKeys(ShortcutKind kind, ShortcutLayout layout, bool fixSwappedSoundMusic = false);
	/**
	 * Match the physical Tab inputs that produce the game's Tab character.
	 * @param kbd The keyboard event to match.
	 */
	bool isTabShortcut(const Common::KeyState &kbd) const;
	/**
	 * Match a release-specific shortcut, including physical key aliases.
	 * @param kind The shortcut action to match.
	 * @param kbd The keyboard event to compare with the release's binding.
	 * @param fixSwappedSoundMusic Apply the optional gameplay sound/music assignment fix.
	 */
	bool isShortcut(ShortcutKind kind, const Common::KeyState &kbd, bool fixSwappedSoundMusic = false) const;
	/** Whether the detector marks the release as a demo. */
	bool isDemo() const { return _isDemo; }
	/** Match a demo without implicitly restricting its language. */
	bool isDemo(Family family) const;
	/** Match a demo in one implementation family and language. */
	bool isDemo(Family family, Common::Language lang) const;
	/** Whether the demo starts at a map with fixed practice levels. */
	bool hasDemoPracticeMap() const;
	/** Select MAP.MHK or RODMAP.MHK for this release. */
	MapArchiveKind getMapArchiveKind() const;
	/** Original Macintosh application filename used by text and font resource readers. */
	const char *getMacApplicationName() const;
	/** Whether this release supports localized Zoombini names. */
	bool supportsLocalizedNames() const;
	/** Format a memorial date using the original release's order and punctuation. */
	Common::U32String formatMemorialDate(uint16 year, const Common::U32String &monthText, byte day) const;
	/** Return edge adjustments for an in-game UI layout kind. */
	LayoutAdjustment getLayoutAdjustment(LayoutKind kind) const;
	/**
	 * Return the adjustment for one of the four zero-based map route labels.
	 * @param routeIdx 0-based index for each four routes.
	 */
	LayoutAdjustment getMapRouteLayoutAdjustment(uint32 routeIdx) const;
	/** Return the adjustment for a zero-based Options navigation or toggle label. */
	LayoutAdjustment getOptionsLabelLayoutAdjustment(uint32 buttonIdx) const;
	/**
	 * Detected or selected game language.
	 *
	 * @remarks
	 * Returns UNK_LANG until a multilingual target is initialized.
	 */
	Common::Language getLanguage() const { return _lang; }
	/** Platform recorded by the detector. */
	Common::Platform getPlatform() const { return _platform; }
	/** Code page used by this release's executable strings and save names. */
	Common::CodePage getExeCodePage() const { return getExeCodePage(_lang, _platform); }
	/** Code page used by this release's string resources. */
	Common::CodePage getResCodePage() const { return getResCodePage(_lang, _platform); }
	/** Select the executable/save-name code page when only target language and platform are available. */
	static Common::CodePage getExeCodePage(Common::Language language, Common::Platform platform);
	/** Select the resource code page for a target language and platform. */
	static Common::CodePage getResCodePage(Common::Language language, Common::Platform platform);
	/** Return the display name for a code page used by Zoombini text and save names. */
	static const char *getCodePageName(Common::CodePage codePage);
	/** Compact family label used in diagnostic output. */
	const char *getFamilyName() const;

private:
	/** Detector feature bits used to identify the implementation family. */
	const uint32 _features;
	/** In-game language, selected from the detector or the multilingual target setting. */
	Common::Language _lang;
	/** Detector platform used for release-specific text encodings. */
	const Common::Platform _platform;
	/** Whether the detector marks this release as a demo. */
	const bool _isDemo;
	/** Whether the original package ships multiple language resource sets, independent of launcher selection. */
	const bool _hasMultipleLangResources;
	/** Immutable executable keyboard layout shared with the pre-engine keymapper. */
	const ShortcutLayout _shortcutLayout;
};

class MohawkMetaEngine_Zoombini {
public:
	/** ID of the game keymap that overrides host shortcuts during built-in debugging. */
	static constexpr const char *kBuiltinDebugKeymapId = "zmb_builtin_dbg";

	/** Confirm the currently focused dialog action. */
	static constexpr const char *kActionConfirm = "RETURN";
	/** Toggle dialog visibility and sound effects. */
	static constexpr const char *kActionToggleDialogAndSfx = "TG_SFX";
	/** Toggle background music. */
	static constexpr const char *kActionToggleMusic = "TG_BGM";
	/** Toggle sticky-mouse input. */
	static constexpr const char *kActionToggleStickyMouse = "TG_STKM";
	/** Toggle automatic sticky-mouse input. */
	static constexpr const char *kActionToggleAutoStickyMouse = "TG_AT_STKM";
	/** Toggle transition effects. */
	static constexpr const char *kActionToggleTransitions = "TG_TRNST";
	/** Toggle reduced-action mode. */
	static constexpr const char *kActionToggleLessMoreAction = "TG_ACTN";
	/** Toggle in-game cursor visibility. */
	static constexpr const char *kActionToggleCursor = "TG_CURS";
	/** v1.0JP only: Ctrl+M switches snoid name generation between Japanese and Latin. */
	static constexpr const char *kActionToggleJapaneseNames = "TG_JPN_NAMES";
	/** Replay the puzzle instructions heard before entering the current puzzle. */
	static constexpr const char *kActionReplayPuzzleInstructions = "REPLAY_PUZ_INST";
	/** v2.0US only: Toggle the page narration in the Help dialog. */
	static constexpr const char *kActionToggleHelpDialogNarration = "TG_HLP_DLG_NAR";
	/** v2.0US only: Toggle touch-sense behavior. */
	static constexpr const char *kActionToggleTouchSense = "TG_TSENSE";
	/** Enter practice mode. */
	static constexpr const char *kActionPracticeMode = "PRACTICE";
	/** Start a new game. */
	static constexpr const char *kActionNewGame = "NEWGAME";
	/** Remove the selected save. */
	static constexpr const char *kActionRemoveSave = "DELSAVE";
	/** Request engine quit. */
	static constexpr const char *kActionQuit = "QUIT";

	// Bug fixes.
	/**
	 * Enable fixes for known audio pops.
	 * This is a Zoombini-internal constexpr key to represent Mohawk-inherited string key.
	 */
	constexpr static const char *kOptionFixAudioPops = "fix_audio_pops";
	/** Use the Options sound/music shortcuts during gameplay in European English, French and German releases. */
	static constexpr const char *kOptionFixSwappedSoundMusicShortcuts = "fix_swapped_sound_music_shortcuts";
	/** Enable the Fleens tree-descend feet fix. */
	constexpr static const char *kOptionFixFleensTreeDescendFeetBug = "fix_fleens_tree_descend_feet_bug";
	/** Enable the Hotel MIDI halt fix. */
	constexpr static const char *kOptionFixHotelMidiHaltBug = "fix_hotel_midi_halt_bug";
	/** Enable the Caves level-four silent-MIDI fix. */
	constexpr static const char *kOptionFixCavesL4MidiSilentBug = "fix_caves_l4_midi_silent_bug";

	// Gameplay improvements.
	/** Animation tick-rate selection. */
	enum class TickRate : uint32 {
		/**
		 * Accurate 60TPS tickrate for modern displays.
		 */
		kAccurate60FPS = 0,
		/**
		 * Original engine's 17ms tickrate.
		 */
		kOriginal17ms = 1
	};
	/** Select the animation tick timing. */
	static constexpr const char *kOptionTickRate = "tick_rate";
	/** Enable position interpolation for Zoombinis and their selected moving companions. */
	static constexpr const char *kOptionPositionInterpolation = "position_interpolation";
	/** Requested presentation frequency in Hz, independent of animation tick timing. */
	static constexpr const char *kOptionTargetFrameRate = "target_frame_rate";
	/** Supported presentation frequencies, all integer multiples of the 60 Hz animation clock. */
	enum class TargetFrameRate : uint32 {
		/** Present once per animation tick. */
		k60FPS = 60,
		/** Present twice per animation tick. */
		k120FPS = 120,
		/** Present three times per animation tick. */
		k180FPS = 180,
		/** Present four times per animation tick. */
		k240FPS = 240,
	};
	/** Return a supported presentation frequency, or 60 Hz for an unknown stored value. */
	static TargetFrameRate normalizeTargetFrameRate(int rate);
	/** Enable the enhanced keyboard shortcut set. */
	constexpr static const char *kOptionEnhancedKbdShortcuts = "enhanced_kbd_shortcuts";
	/** Show current remapped shortcuts in the in-game Options dialog. */
	constexpr static const char *kOptionShowRemappedOptionDialogShortcuts = "show_remapped_option_dialog_shortcuts";

	// Gameplay tuning.
	/** Palette-filter selection. */
	enum class PaletteFilter : uint32 {
		/**
		 * Original Windows engine's palette brightening filter.
		 */
		kBrightenPalette = 0,
		/**
		 * Do not apply any filtering, as in the original Macintosh engine.
		 */
		kRawPalette = 1,
	};
	/** Select the palette brightness filter. */
	static constexpr const char *kOptionPaletteFilter = "palette_filter";
	/** Font smoothing selection for Macintosh targets. */
	enum class MacFontSmoothing : uint32 {
		/**
		 * Do not smooth the font rendering (no AA).
		 */
		kDisabled = 0,
		/**
		 * Approximate classic MacOS grayscale font smoothing.
		 *
		 * Note that the exact rendered pixels cannot be perfectly equal to the QuickDraw's result.
		 * We use FreeType NormalWithGridFitting AA as a closist approximiate.
		 */
		kEnabled = 1,
	};
	/** Select smoothing for the original Macintosh fonts. */
	static constexpr const char *kOptionMacFontSmoothing = "mac_font_smoothing";
	/** Return a supported smoothing mode, or no smoothing for an unknown value. */
	static MacFontSmoothing normalizeFontSmoothing(int smoothing);
	/** Pseudo-random generator selection. */
	enum class PrngAlgorithm : uint32 {
		/**
		 * Original engine's LCG PRNG.
		 */
		kOriginalPrng = 0,
		/**
		 * ScummVM standard xorshift-based PRNG.
		 */
		kStandardPrng = 1,
	};
	/** Select the pseudo-random generator algorithm. */
	static constexpr const char *kOptionPrngAlgorithm = "prng_algorithm";
	/**
	 * MIDI soundtrack selection for v1.x releases.
	 * Both songs are the same songs; the instruments and assumed synthesizers are different.
	 */
	enum class MidiSoundtrack : uint32 {
		/**
		 * Select MIDIMPC.MHK for MIDI soundtrack archive.
		 * Assumes GS synthesizers.
		 */
		kWindowsMPC = 0,
		/**
		 * Select MIDIMAC.MHK for MIDI soundtrack archive.
		 * Assumes SC-55 instrumentation.
		 */
		kMacintosh = 1,
	};
	/**
	 * Select the archive for MIDI music playback.
	 * @remarks Broderbund v1.x only; TLC v2.0 rebuild does not contain any MIDI resources.
	 */
	static constexpr const char *kOptionMidiSoundtrack = "midi_soundtrack";
	/** Return the original MIDI soundtrack for the target platform. */
	static MidiSoundtrack getDefaultMidiSoundtrack(Common::Platform platform);
	/** Resolve a stored MIDI soundtrack, falling back to the target platform's original. */
	static MidiSoundtrack normalizeMidiSoundtrack(int soundtrack, Common::Platform platform);
	/** Return the MIDI archive filename for @p soundtrack, reporting invalid kinds as fatal errors. */
	static const char *getMidiArchiveName(MidiSoundtrack soundtrack);
	/** Override the soundtrack for a known single-archive v1 release; otherwise leave it unchanged and return false. */
	static bool getFixedMidiSoundtrack(Common::Platform platform, Common::Language language, bool isDemo, bool isUsV10, MidiSoundtrack &soundtrack);
	/** Enable color-blind presentation adjustments. */
	constexpr static const char *kOptionColorBlindMode = "color_blind_mode";
	/** Play individual Maze landing celebrations ahead of ordinary effects. */
	constexpr static const char *kOptionMazeAlwaysPlayCelebrationSfx = "maze_always_play_celebration_sfx";
	/** Always play the Town memorial sound. */
	constexpr static const char *kOptionTownAlwaysPlayMemorialSfx = "town_always_play_memorial_sfx";
	/** Restore the unused Maze level-4 layout REGS 16607 to the layout pool. */
	constexpr static const char *kOptionMazeRestoreUnusedL4Layout = "maze_restore_unused_l4_layout";
	/** Randomize the next Maze layouts at startup and when layout options change. */
	constexpr static const char *kOptionMazeRandomizeInitialLayout = "maze_randomize_initial_layout";
	/** Restore the dormant Ferry trait-match highlight in every game mode. */
	constexpr static const char *kOptionFerryHighlightTraitMatch = "ferry_restore_unused_highlight_trait_match";

	/** Register Zoombini-specific configuration defaults for the target platform with ConfMan. */
	static void registerDefaultSettings(Common::Platform platform);
};

} // End of namespace Mohawk

#endif // MOHAWK_ZOOMBINI_METAENGINE_H
