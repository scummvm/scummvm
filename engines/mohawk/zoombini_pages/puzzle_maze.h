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

#ifndef MOHAWK_ZOOMBINI_PAGES_PUZZLE_MAZE_H
#define MOHAWK_ZOOMBINI_PAGES_PUZZLE_MAZE_H

#include "common/array.h"
#include "common/hashmap.h"
#include "mohawk/zoombini_pages/grid_traversal.h"
#include "mohawk/zoombini_pages/puzzle_base.h"

namespace Mohawk {

/**
 * Bubblewonder Abyss puzzle page (@ref ZoombiniPageType::kMaze).
 * Route 4, Puzzle 3
 *
 * Zoombinis traverse a 13x13 device grid in bubbles.
 * White and conditional arrows redirect them.
 * Colored switches rotate linked arrows, while whirlpools and collisions reject the Zoombinis.
 * Sticky cells hold them until released.
 */
class ZoombiniPuzzleMaze : public ZoombiniPuzzle {
public:
	/** Create the Bubblewonder Abyss puzzle page. */
	ZoombiniPuzzleMaze(MohawkEngine_Zoombini *vm);
	/** Release maze cells, runners, overlays, and page resources. */
	~ZoombiniPuzzleMaze() override;
	/** Static puzzle name used by debug answer descriptions. */
	static constexpr const char *kPageName = ZmbXferRouteInfo::kXferPageNameBubblewonderAbyss;
	static constexpr int kRouteNumber = 4;
	static constexpr int kRoutePuzzleIdx = 3;
	/** Memory cap on retained nodes in the generic answer search. */
	static constexpr uint32 kDebugMazeMaxRetainedNodes = 320000;
	/** Memory cap on retained nodes in each condition-repair probe. */
	static constexpr uint32 kMazeRepairMaxRetainedNodes = 20000;
	/** Shared wall-clock budget in milliseconds for the original-layout probe and all condition-repair candidates. */
	static constexpr uint32 kMazeRepairTimeLimit = 10000;
	/** Return the puzzle name used by debug answer descriptions. */
	const char *getPageName() const override { return kPageName; }
	int getRouteNumber() const override { return kRouteNumber; }
	int getRoutePuzzleIdx() const override { return kRoutePuzzleIdx; }
	/** Describe page-specific debugger commands. */
	Common::String debugGetPageCommandHelp() const override;

	/** Generate the device grid and initialize the active pack. */
	void open() override;
	/** Select the Bubblewonder Abyss puzzle music. */
	void setBackgroundMusic() override;
	/** Select the Bubblewonder Abyss background bitmap. */
	void setBackgroundBitmap() override;
	/** Initialize puzzle states and departure transfer source. */
	void initStates() override;
	/** Load device cells, arrows, bubbles, and Zoombini features. */
	void loadFeatures() override;
	/** Restart the global Snoid fidget inactivity period after Bubblewonder Abyss loads. */
	bool requiresFidgetActivityResetOnLoad() const override { return true; }
	/** Select the fixed Bubblewonder Abyss F1 help prompt after maze construction. */
	void initHelpPrompt() override;

protected:
	/**
	 * Prefer an individual upper-right landing cheer over effects when the Maze celebration option is enabled.
	 * The shared sound queue keeps ordinary speech ahead of this optional cheer.
	 */
	bool shouldPreferFeatureVoiceOverEffects(const ZmbFeature *feature) const override;
	/** Interpolate traversal roots across grid notification markers without dispatching their events early. */
	bool getNextInterpolationMove(const ZmbFeature *feature, Common::Point &delta, uint32 &startFrame, uint32 &durationFrames) const override;
	/** Select bubbles that share their riding Snoid's deterministic translation. */
	bool getShapeInterpolationGroup(ZmbFeature *feature, const ZmbHotspot &hotspot, uint32 &key, uint32 &leader) const override;
	/**
	 * Describe the generated maze and search for a complete launch order.
	 * @param[in] args Optional time budget in seconds, from 1 through 60; empty uses five seconds.
	 * @return Answer text with search time and iteration counts, or command usage for invalid arguments.
	 */
	Common::String debugGetAnswer(const Common::Array<Common::String> &args = Common::Array<Common::String>()) const override;
	/** Describe the answer command and its optional search-time budget. */
	Common::String debugGetAnswerCommandHelp() const override;
	/** Process cell, collision, and exit animation callbacks. */
	void onFeatureAnimEvent(ZmbFeature *feature, int16 eventCode) override;
	/**
	 * Queue the exact-flag depth reorder after an upper-left or upper-right arrival walk completes.
	 * Lower-left and lower-right arrivals are bare Snoids owned by positional Z-sorting.
	 */
	void onSnoidWalkCompleted(ZmbSnoid *snoid) override;
	/** Update pre-render control state. */
	void onPreTickFrame() override;
	/** Process rendered callbacks, traversal queues, and celebrations. */
	void onPostRenderFrame() override;
	/** Return the sound priority used by maze SCRB playback. */
	const ZoombiniPage::ScriptSoundPriorityRanges &getScriptSoundPriorityRanges() const override;
	/** Start a maze drag or handle a page control click. */
	ZmbEventHandleResult onLButtonDown(const Common::Point &absPos, const Common::Point &relPos) override;
	/** Constrain drag movement to the maze's entrance region. */
	void endDrag(const Common::Point &dropPos) override;
	/** Return the maze-specific drag constraint rectangle. */
	const Common::Rect &getDragConstraintRect() const override;

private:
	/** One-based moving launcher shape indices in page tBMP 9000. */
	enum ShapeIdx : uint16 {
		/** First side-view bubble emitted by a launcher. */
		kResShape9000_LauncherSideBubbleFirst25 = 25,
		/** Last side-view bubble pose. */
		kResShape9000_LauncherSideBubbleLast37 = 37,
		/** First front-view bubble emitted by a launcher. */
		kResShape9000_LauncherFrontBubbleFirst39 = 39,
		/** Last front-view bubble pose. */
		kResShape9000_LauncherFrontBubbleLast48 = 48,
		/** First front-view launcher hoop pose. */
		kResShape9000_LauncherFrontHoopFirst54 = 54,
		/** Rear rim of the front-view launcher hoop. */
		kResShape9000_LauncherFrontHoopLast65 = 65,
		/** First side-view launcher hoop pose. */
		kResShape9000_LauncherSideHoopFirst66 = 66,
		/** Last side-view launcher hoop pose. */
		kResShape9000_LauncherSideHoopLast77 = 77,
		/** First reverse-view launcher hoop pose. */
		kResShape9000_LauncherReverseHoopFirst110 = 110,
		/** Last reverse-view launcher hoop pose. */
		kResShape9000_LauncherReverseHoopLast124 = 124,
		/** Resting side-view launcher hoop. */
		kResShape9000_LauncherRestingHoop215 = 215,
		/** Final emitted bubble pose shared by the launcher views. */
		kResShape9000_LauncherBubbleFinal216 = 216,
	};
	/** Return the emitted-bubble motion key, or zero for independent launcher parts and effects. */
	static uint32 getLauncherPresentationGroup(int16 shapeIdx);

	/** Authored four-way movement directions used by Maze arrows and launchers. */
	enum MazeDirection : int16 {
		/** One column toward the left. */
		kMazeDirection00_West = 0,
		/** One row toward the bottom. */
		kMazeDirection01_South = 1,
		/** One column toward the right. */
		kMazeDirection02_East = 2,
		/** One row toward the top. */
		kMazeDirection03_North = 3
	};

	/** Waiting terrain group and zero-based index into the per-corner state arrays. */
	enum MazeCornerGroup : int16 {
		/** Lower-left starting and return area used at every difficulty. */
		kLowerLeft00 = 0,
		/** Upper-left intermediate area reachable only at level 4. */
		kUpperLeft01 = 1,
		/** Lower-right intermediate area reachable only at level 4. */
		kLowerRight02 = 2,
		/** Upper-right accepted area used at every difficulty. */
		kUpperRight03 = 3
	};

	/** Base shape indices of the seven colored tBMP 5100 cell-shape banks. */
	enum class MazeColorShapeBase : int16 {
		kRed52 = 52,
		kOrange73 = 73,
		kYellow94 = 94,
		kGreen115 = 115,
		kCyan136 = 136,
		kPurple157 = 157,
		kMagenta178 = 178
	};

	/** Authored behavior codes for one Maze layout cell. */
	enum MazeCellType : int16 {
		/** Empty grid location with no device behavior. */
		kMazeCellType00_Empty = 0,
		/** Whirlpool that rejects the incoming Zoombini. */
		kMazeCellType01_Whirlpool = 1,
		/** Conditional arrow that redirects only a matching Zoombini. */
		kMazeCellType02_TraitArrow = 2,
		/** Ordinary arrow that may rotate after a Zoombini passes. */
		kMazeCellType03_FixedArrow = 3,
		/** Colored arrow controlled by a matching switch group. */
		kMazeCellType04_ColoredArrow = 4,
		/** Colored Sticky cell that holds the incoming Zoombini. */
		kMazeCellType05_ColoredSticky = 5,
		/** Colored switch that rotates and releases its matching group. */
		kMazeCellType06_ColoredSwitch = 6,
		/** (NO-OP) Unused cell value with a dedicated visual shape, does not affect routing. */
		kMazeCellType07_Unused = 7,
		/** Boundary exit at the lower-left corner. */
		kMazeCellType20_ExitLowerLeft = 20,
		/** Level-4 boundary exit at the upper-left intermediate corner. */
		kMazeCellType21_ExitUpperLeft = 21,
		/** Level-4 boundary exit at the lower-right intermediate corner. */
		kMazeCellType22_ExitLowerRight = 22,
		/** Successful boundary exit at the upper-right corner. */
		kMazeCellType23_ExitUpperRight = 23,
	};

	/**
	 * Per-Zoombini traversal state for Bubblewonder Abyss.
	 *
	 * Grid cells have a separate lifetime.
	 * This record contains the runner's current logical cell, render position,
	 * rejection/exit flags, and the SCRS table selected from the runner's feet
	 * trait and travel direction.
	 */
	struct MazeRunnerState {
		/** Current grid column. */
		int16 col = 0;
		/** Current grid row. */
		int16 row = 0;
		/** Previous grid column. */
		int16 oldCol = 0;
		/** Previous grid row. */
		int16 oldRow = 0;
		/** Authored movement direction. */
		int16 direction = kMazeDirection00_West;
		/** Waiting terrain group most recently reached through a Maze boundary. */
		MazeCornerGroup cornerGroup = kLowerLeft00;
		/** Render position X in pixels. */
		int16 pixelX = 0;
		/** Render position Y in pixels. */
		int16 pixelY = 0;
		/** Bubble feature owned by this runner. */
		ZmbFeature *bubbleFeature = nullptr;
		/** Collision or exit overlay feature owned by this runner. */
		ZmbFeature *overlayFeature = nullptr;
		/** Launcher seat from which the runner entered. */
		int16 launcherSeatIdx = -1;
		/** Assigned corner waiting position. */
		int16 cornerArrivalPosIdx = -1;
		/** Exit phase: boundary effect, handoff, or feet celebration. */
		int16 exitStage = 0;
		/** Feet trait value used to select the movement table. */
		byte feetTrait = 0;
		/** Whether the runner has been placed on the grid. */
		bool placed = false;
		/** Whether the runner is moving through the grid. */
		bool moving = false;
		/** Whether a sticky cell is holding the runner. */
		bool waiting = false;
		/** Whether rejection SCRS playback is active. */
		bool rejecting = false;
		/** Whether the boundary turn/exit SCRS is active. */
		bool boundaryExit = false;
		/** Whether this runner has collided with another runner. */
		bool collided = false;
		/** Whether the collision companion has handed off to the pop SCRS. */
		bool collisionPopStarted = false;

		/** SCRS IDs for directional walk, alternate walk, idle, special, and feet entries. */
		int16 scrsTable[12] = {};

		void clear() {
			col = row = oldCol = oldRow = 0;
			direction = kMazeDirection00_West;
			cornerGroup = kLowerLeft00;
			pixelX = pixelY = 0;
			bubbleFeature = nullptr;
			overlayFeature = nullptr;
			launcherSeatIdx = cornerArrivalPosIdx = -1;
			exitStage = 0;
			feetTrait = 0;
			placed = moving = waiting = rejecting = boundaryExit = collided = false;
			collisionPopStarted = false;
			memset(scrsTable, 0, sizeof(scrsTable));
		}
	};

	/**
	 * One device cell decoded from a Maze layout 16600-series REGS resource.
	 *
	 * @remark Maze layout is comprised of severals REGS resources.
	 * REGS 16600-series define logical cell behavior.
	 * REGS 16000 supplies screen anchors.
	 * REGS 18000/18001 supply tBMP 5100 shape registration offsets.
	 */
	struct MazeCellState {
		/** Cell behavior code from the authored grid. */
		MazeCellType type = kMazeCellType00_Empty;
		/** Grid row occupied by the cell. */
		int16 row = 0;
		/** Grid column occupied by the cell. */
		int16 col = 0;
		/** Activation wave group assigned to the cell. */
		int16 waveGroup = 0;
		/** Direction availability flags for the cell. */
		bool dirFlags[4] = {false, false, false, false};
		/** Current direction output of the cell. */
		int16 direction = 0;
		/** Whether passing the cell cycles its direction. */
		bool cycleOnPass = false;
		/** Trait category required by the cell. */
		int16 traitCategory = 0;
		/** Trait value required by the cell. */
		int16 traitVal = 0;
		/** Base shape ID used by the cell. */
		int16 shapeBase = 0;
		/** Runner currently held by the cell, or -1. */
		int16 heldRunner = -1;
		/** Frame at which the cell activation began. */
		int16 activationFrame = 0;
		/** Whether the cell's visual activation is active. */
		bool activationActive = false;
		/** Fixed number of frames between visual advances. */
		uint16 visualFrameInterval = 0;
		/** Next frame at which the cell visual may advance. */
		uint32 nextVisualFrame = 0;
	};

	/**
	 * One condition cell whose trait test the restored-layout repair replaced.
	 * The cell keeps its authored trait category; only the value it looks for
	 * moves, so the recorded pair is what the cell asked before the substitution.
	 * @remark Only used for Maze L4 Restored Layout.
	 */
	struct MazeConditionSubstitution {
		/** Index into the maze cell list. */
		int16 cellIdx = -1;
		/** Trait category the cell tested as authored. */
		int16 fromCategory = 0;
		/** Trait value the cell tested as authored. */
		int16 fromValue = 0;
	};

	/** Maze-specific REGS layout selector, separate from puzzle difficulty. */
	enum MazeLayoutLevel : int16 {
		kMazeLayoutLevel1 = 1,
		kMazeLayoutLevel2 = 2,
		kMazeLayoutLevel3 = 3,
		kMazeLayoutLevel4 = 4,
		/** Fixed REGS 16609 layout used by small level-4 packs. */
		kMazeLayoutLevel4SmallPack = 5
	};

	/** Page-local maze cells, arrows, bubbles, exits, and animations. */
	enum PageResourceId : int16 {
		kResBackground5000 = 5000,

		// Terrain bitmaps
		kResBitmapTerrain100 = 100,

		// Shape bitmaps
		kResBitmapShape5100_Creature = 5100,
		kResBitmapShape6000_GoMapButtons = 6000,
		kResBitmapShape7000_Maze = 7000,
		kResBitmapShape8000_Mudball = 8000,
		kResBitmapShape9000_Path = 9000,
		kResBitmapShape10000_Cell = 10000,
		kResBitmapShape12000_Exit = 12000,

		kResRegs16000_Maze = 16000,
		kResRegs16501_Collision = 16501,
		kResRegs16600_MazeLayoutL1Base = 16600,
		kResRegs16601_MazeLayoutL1Alt = 16601,
		kResRegs16602_MazeLayoutL2Base = 16602,
		kResRegs16603_MazeLayoutL2Alt = 16603,
		kResRegs16604_MazeLayoutL3Base = 16604,
		kResRegs16605_MazeLayoutL3Alt = 16605,
		kResRegs16606_MazeLayoutL4Base = 16606,
		kResRegs16607_MazeLayoutL4Unused = 16607, // Not selected by the level-4 variant cycle, which steps by two.
		kResRegs16608_MazeLayoutL4Alt = 16608,
		kResRegs16609_MazeLayoutL4Except = 16609,
		kResRegs17000_Exit = 17000,
		kResRegs18000_Entrance = 18000,

		kResScrb7000_CreatureBase = 7000,
		kResScrb7014_HighlightBase = 7014,
		kResScrb8000_MudballBase = 8000,
		kResScrb8001_Foreground = 8001,
		kResScrb8002_ForegroundAlt = 8002,
		kResScrb8003_ForegroundThird = 8003,
		kResScrb8004_FinalOverlayA = 8004,
		kResScrb8005_FinalForeground = 8005,
		kResScrb8006_Obstacle = 8006,
		kResScrb8007_ObstacleAlt = 8007,
		kResScrb8008_FinalForegroundAlt = 8008,
		kResScrb8009_FinalOverlay = 8009,
		kResScrb8010_FinalForegroundThird = 8010,
		kResScrb8011_Noop = 8011,
		kResScrb9000_PathBase = 9000,
		kResScrb9001_PathShadow = 9001,
		kResScrb9003_PathCreature = 9003,
		kResScrb9005_CreatureBase = 9005,
		kResScrb9006_CreatureSlot = 9006,
		kResScrb9007_CreatureSlotAlt = 9007,
		kResScrb10000_CellBase = 10000,
		kResScrb10003_CollisionBubbleVariant = 10003,
		kResScrb10004_CollisionBubble0 = 10004,
		kResScrb10005_CollisionBubble1 = 10005,
		kResScrb10006_CollisionBubble2 = 10006,
		kResScrb10007_CollisionBubble3 = 10007,
		kResScrb10008_CollisionBubble4 = 10008,
		kResScrb10009_CollisionBubble5 = 10009,
		kResScrb10010_CollisionBubble6 = 10010,
		kResScrb10011_CollisionBubble7 = 10011,
		kResScrb10012_CollisionOverlay0 = 10012,
		kResScrb10015_CollisionOverlay1 = 10015,
		kResScrb10018_CollisionOverlay2 = 10018,
		kResScrb10021_CollisionOverlay3 = 10021,
		kResScrb10024_CollisionOverlay4 = 10024,
		kResScrb10027_CollisionOverlay5 = 10027,
		kResScrb10030_BubbleBase = 10030,
		kResScrb10031_BubbleOverlay = 10031,
		kResScrb10040_ExitBubbleBase = 10040,
		kResScrb10041_BubbleOverlayAlt = 10041,
		kResScrb10042_CellTraversalAlt0 = 10042,
		kResScrb10043_CellTraversalAlt1 = 10043,
		kResScrb10044_CellTraversalAlt2 = 10044,
		kResScrb12000_ExitBase = 12000,
		kResScrb12001_Overlay = 12001,

		kResScrs14000_RejectBase = 14000,
		kResScrs14004_RejectFinal = 14004,
		kResScrs14006_RejectFlight = 14006,
		kResScrs14007_RejectAlt = 14007,
		kResScrs14999_IdleBase = 14999,
		kResScrs15000_NormalBase = 15000,
		kResScrs15004_Special1Base = 15004,
		kResScrs15009_Special2Base = 15009,
		kResScrs15014_Direction0Base = 15014,
		kResScrs15019_Direction1Base = 15019,
		kResScrs15024_Direction2Base = 15024,
		kResScrs15029_Direction3Base = 15029,
		kResScrs15035_CollisionBase0 = 15035,
		kResScrs15040_CollisionBase1 = 15040,
		kResScrs15045_CollisionBase2 = 15045,
		kResScrs15050_CollisionBase3 = 15050,
		kResScrs15055_Direction0AltBase = 15055,
		kResScrs15060_Direction1AltBase = 15060,
		kResScrs15065_Direction2AltBase = 15065,
		kResScrs15070_Direction3AltBase = 15070,
		kResScrs15075_FeetBase = 15075,
		kResScrs15080_TraversalBase = 15080,
		kResScrs15085_TraversalBase = 15085,
		kResScrs15090_CelebrationBase = 15090,

		kResSound5101_ImpactAlternate0 = 5101,
		kResSound5102_ImpactAlternate1 = 5102,
		kResSound5103_ImpactFinal = 5103,

		// Sound ranges used by getScriptSoundPriority().
		kResSoundRange5100_ImpactBase = 5100,
		kResSoundRange5103_ImpactFinal = 5103,
		kResSoundRange5104_ImpactLast = 5104,
		kResSoundRange9000_PathBase = 9000,
		kResSoundRange9001_PathShadow = 9001,
		kResSoundRange10000_CellBase = 10000,
		kResSoundRange10001_CollisionOverlay0 = 10001,
		kResSoundRange10002_CollisionBubbleStart = 10002,
		kResSoundRange10004_CollisionBubble0 = 10004,
		kResSoundRange11000_SpecialBase = 11000,
		kResSoundRange12000_ExitBase = 12000,
	};

	/** Grid entity lifecycle and collision callbacks. */
	enum GridEntityEventCode : int16 {
		kGridEntityEventCode000_ToggleFacing = 0,
		kGridEntityEventCode020_CollisionReservePhase0 = 20,
		kGridEntityEventCode021_CollisionAdvancePhase0 = 21,
		kGridEntityEventCode030_CollisionReservePhase1 = 30,
		kGridEntityEventCode031_CollisionAdvancePhase1 = 31,
		kGridEntityEventCode040_CollisionReservePhase2 = 40,
		kGridEntityEventCode041_CollisionAdvancePhase2 = 41,
		kGridEntityEventCode050_CollisionReservePhase3 = 50,
		kGridEntityEventCode051_CollisionAdvancePhase3 = 51,
		kGridEntityEventCode061_CollisionAdvancePhase4 = 61,
		kGridEntityEventCode063_RaiseCollisionOverlay = 63,
		kGridEntityEventCode091_FinishBoundaryExit = 91,
		kGridEntityEventCode092_ReleaseRejectedRunner = 92
	};

	/** Launcher SCRB callbacks use numeric event codes from the resource scripts. */
	enum LauncherEventCode : int16 {
		kLauncherEventCode050_LoadCreatureCompanion = 50,
		kLauncherEventCode061_StartDirectTraversal = 61,
		kLauncherEventCode062_StartNormalTraversal = 62,
		kLauncherEventCode064_QueueTraversalColumnRelink = 64,
		kLauncherEventCode065_StartInitialTraversal = 65,
		kLauncherEventCode066_FinishLauncher = 66,
		kLauncherEventCode071_StartTableTraversal = 71,
		kLauncherEventCode072_StartDirectTraversal = 72,
		kLauncherEventCode074_QueueTraversalColumnRelinkAlt = 74,
		kLauncherEventCode075_StartInitialTraversalAlt = 75,
		kLauncherEventCode076_FinishLauncherAlt = 76,
		kLauncherEventCode081_StartTableTraversalAlt = 81,
		kLauncherEventCode082_StartDirectTraversalAlt = 82,
		kLauncherEventCode084_QueueTraversalColumnRelinkAlt2 = 84,
		kLauncherEventCode085_StartInitialTraversalAlt = 85,
		kLauncherEventCode086_FinishLauncherAlt2 = 86
	};

	/** Terminal outcome of a read-only launcher-route simulation. */
	enum class LaunchSimulationOutcome : int16 {
		/** The route used an invalid direction, left the grid, or failed to advance. */
		kInvalidTraversalMinus04 = -4,
		/** The route did not terminate within the simulation step limit. */
		kStepLimitExceededMinus03 = -3,
		/** The route stopped at a colored Sticky cell. */
		kHeldAtColoredStickyMinus02 = -2,
		/** The route entered a whirlpool and was rejected. */
		kRejectedByWhirlpoolMinus01 = -1,
		/** The route returned through the lower-left boundary. */
		kExitLowerLeft00 = 0,
		/** The route returned through the level-4 upper-left boundary. */
		kExitUpperLeft01 = 1,
		/** The route returned through the level-4 lower-right boundary. */
		kExitLowerRight02 = 2,
		/** The route reached the accepted upper-right completion boundary. */
		kExitUpperRight03 = 3
	};

	/** Simulate one legal launcher choice without changing the live Maze state. */
	LaunchSimulationOutcome simulateNextLaunch(const ZmbSnoid *snoid, int16 seatIdx, Common::Array<int16> *switchCells = nullptr) const;

	// --- Initialization ---
	/** Select the level-specific 16600-series Maze layout REGS resource. */
	void loadLayoutRegsConfigByLevel();
	/** Read the launcher header and cell records from the selected layout REGS resource. */
	void loadLayoutRegsData();
	/** Create the authored creature launcher features. */
	void createCreatureFeatures();
	/** Create remaining grid, bubble, and overlay features. */
	void createRemainingCreatureFeatures();

	/**
	 * Move the drop-target helper of every seat whose launcher is @ref kResScrb9003_PathCreature
	 * to just behind that launcher, so the launcher's full-coverage dormant badge cannot erase it.
	 */
	void relinkSolidLauncherDropTargetHelpers();
	/** Load the Maze REGS tables for cell anchors, offsets, and collision overlays. */
	void loadRegsCoordinateTables();
	/** Generate the complete grid during page setup. */
	void initGridAndSelectPaths();
	/** Place base nodes on empty grid from static tables. */
	void generateBaseNodes();
	/** Initialize the SCRS animation table for a runner based on feet trait. */
	void initRunnerAnimTable(int16 runnerIdx);

	// Path selection ---

	/** Clear the partial and complete trait records used during path selection. */
	void clearTraitSelectionTables();
	/** Collect Zoombini traits into @ref ZoombiniPuzzleMaze::_pathCandidateTraits. */
	void collectZmbTraits();
	/**
	 * Remove candidates matching @p traitSlotIdx, rebuild @ref ZoombiniPuzzleMaze::_pathTraitMatchCounts,
	 * and return the remaining candidate count.
	 */
	int16 removeMatchingPathCandidatesAndRecount(int16 traitSlotIdx);
	/** Rebuild the working candidate records with only Zoombinis matching @p traitSlotIdx. */
	int16 collectMatchingPathCandidates(int16 traitSlotIdx);
	/** Init connection table from free slots. */
	void initConnectionTable();
	/** Rebuild reachability list. */
	int16 rebuildReachabilityList();
	/** Fallback: all slots reachable. */
	void initAllSlotsReachable();
	/** Find best slot in score range. */
	int16 findBestTraitSlotInRange(int16 minScore, int16 maxScore);
	/** Find highest-scored slot of same category. */
	int16 findHighestScoredSlotInRange(int16 excludeSlot, int16 minScore, int16 maxScore);
	/** Find highest-scored slot excluding one. */
	int16 findHighestScoredSlot(int16 excludeSlot);
	/** Get score for slot. */
	int16 getTraitMatchCount(int16 traitSlotIdx) const;
	/** Count path slots with a nonzero trait-match count. */
	int16 countScoredPathSlots();
	/** Build the sparse list of path slots with zero current matches. */
	void initFreePathSlotList();
	/** Count the nonzero entries in the sparse free-path-slot list. */
	int16 countFreePathSlots();
	/** Find best next slot with uniqueness. */
	int16 findBestNextSlot(int16 searchIdx);
	/** Commit best slot. */
	int16 commitBestTraitSlot(int16 maxThreshold, int16 minThreshold);
	/** Find and commit next slot. */
	int16 findAndCommitNextSlot(int16 slotIdx, int16 direction);
	/** Find and commit new trait slot. */
	int16 findAndCommitNewTraitSlot(int16 maxThreshold, int16 minThreshold);
	// Path selection algorithms (dispatched by difficulty)
	/** Build the level 1 path assignment. */
	void buildZmbAssignmentAlt2();
	/** Build the level 2 variant 0 path assignment. */
	void buildZmbAssignmentAlt();
	/** Select path slots for level 2 variant 1 and level 3 variant 0. */
	void selectPathSlots2();
	/** Select path slots for level 3 variant 1 and low-count level 4. */
	void selectPathSlots();
	/** Build the level 4 path assignment list. */
	void buildZmbAssignmentList();
	/** Select a random reachable path slot. */
	int16 randomReachableSlot();
	/** Select a random slot from the sparse free-path-slot list. */
	int16 randomFreePathSlot();

	// --- Grid device initialization/rendering ---
	/** Initialize the page-owned state decoded from all layout cell records. */
	void initGridCellStates();
	/** Decode and register one layout cell state. */
	void registerGridCellState();
	/** Render the 13x13 maze cell layer. */
	ZmbRenderResult renderGridCells(ZmbFeature *feature);
	/** Adjust ordinary bubble hotspots to the current grid cell position. */
	void adjustBubbleHotspotPosition(ZmbFeature *feature, ZmbHotspotGroup *hsGroup, Common::Array<ZmbHotspot> &hotspots);
	/** Adjust the exit bubble hotspot to the current grid cell position. */
	void adjustExitBubbleHotspotPosition(ZmbFeature *feature, ZmbHotspotGroup *hsGroup, Common::Array<ZmbHotspot> &hotspots);
	/** Draw one cell shape at its grid position. */
	void drawCellShape(int16 shapeId, const Common::Point &cellPos);
	/** Return the mutable Maze cell state at @p cellIdx. */
	MazeCellState *getCellState(int16 cellIdx);
	/** Return the read-only Maze cell state at @p cellIdx. */
	const MazeCellState *getCellState(int16 cellIdx) const;
	/** Convert row and column coordinates to the flat cell index. */
	int16 getCellStateIndex(int16 row, int16 col) const;

	// Process the queues from @ref ZoombiniPuzzleMaze::onPostRenderFrame().

	/** Process all Maze queues in their authored frame order. */
	void processQueues();
	/** Start SCRB setup for queued launcher seats. */
	void processLauncherSetupQueue();
	/** Advance queued runner movement. */
	void processMovementQueue();
	/** Raise queued collision companions before the page overlay anchor. */
	void processCollisionOverlayRelinkQueue();
	/** Relink queued traversal Snoids before their launch-column depth anchors. */
	void processTraversalColumnRelinkQueue();
	/** Start queued feet-specific celebrations for accepted runners. */
	void processAcceptedCelebrationQueue();
	/** Apply deferred upper-left and upper-right depth reorders before exit completion work. */
	void processArrivalDepthReorderRequests();
	/** Complete queued rejection and boundary-exit sequences. */
	void processExitCompletionQueue();
	/** Dispatch runners whose movement SCRS reached the next cell. */
	void processCellArrivalQueue();
	/** Assign paired runners to collision-crossing SCRBs. */
	void processCollisionPairQueue();

	// --- Queue helpers ---

	/** Load the authored launcher SCRB for a queued seat. */
	void setupLauncherScrb(int16 launcherSeatIdx);
	/** Start the initial traversal script for a runner. */
	void startInitialTraversal(int16 runnerIdx, ZmbScrsCompletionMode completionMode);

	/** Move runner one cell on grid. */
	void moveZmbOnGrid(int16 runnerIdx);

	/** Dispatch based on cell type after row change. */
	void handleRowChange(MazeCellType cellType, int16 runnerIdx);

	/** Process runner arrival at exit. */
	void handleArrival(MazeCornerGroup cornerGroup, int16 runnerIdx);
	/** Sort an exact Snoid flag group by its logical depth and link it after column zero. */
	void reorderExactFlagSnoidGroupByDepth(uint32 exactFlags);

	/** Assign crossing SCRB pairs, which handles collision between two snoids. */
	void assignCrossRunnerScrbs(int16 runner1Idx, int16 runner2Idx);

	/**
	 * Handle an animation event raised by a collision companion overlay.
	 * @return true when @p feature is a companion overlay and the event was consumed.
	 */
	bool handleCollisionOverlayEvent(ZmbFeature *feature, int16 eventCode);

	// --- Cell type routing (row-change handler) ---

	/** Turn node arrival. */
	void zmbArriveAtNode(MazeCellType cellType, int16 runnerIdx);

	/** Straight node arrival (alt). */
	void zmbArriveAtNodeAlt(int16 cellIdx, int16 runnerIdx);

	/** Intersection movement step. */
	void moveRunnerStep(int16 cellIdx, int16 runnerIdx);

	/** Trait matching movement step. */
	void moveRunnerStepAlt(int16 cellIdx, int16 runnerIdx);

	/** Setup collision tracking at hitchhiker. */
	void zmbSetupCollisionTracking(int16 cellIdx, int16 runnerIdx);

	/** Activate a wave-group switch and update its linked cell states. */
	void activateWaveGroupSwitch(int16 cellIdx);
	/** Finish a runner's exit stage and update arrival counts. */
	void finishRunnerExit(int16 runnerIdx);
	/** Release bubble, overlay, and traversal visual ownership. */
	void releaseRunnerTraversalVisuals(int16 runnerIdx);
	/** Remove a placed runner from its cell and page maps. */
	void removePlacedRunner(int16 runnerIdx);
	/** Activate a runner bubble at a position. */
	void activateRunnerBubble(int16 runnerIdx, int16 scrbId, const Common::Point &pos);
	void activateRunnerBubble(int16 runnerIdx, int16 scrbId, const Common::Point &pos,
							  uint32 flags);

	// --- Click handling ---

	/** Map the shared empty drop target at a point to its authored launcher seat. */
	int16 findSeatAtPoint(const Common::Point &pos) const;

	/** Find an idle snoid at the given point for drag start. */
	ZmbSnoid *findIdleSnoidAtPoint(const Common::Point &pos) const;

	/** Drop a zoombini onto a grid seat and start moving. */
	void handleGridDrop(int16 seatIdx, ZmbSnoid *snoid);

	// --- SCRB animation dispatch ---

	/** SCRB animation event handler. */
	void processScrbAnimEvent(ZmbFeature *feature, int16 eventCode);

	/** Collision tracking callback. */
	void handleTraversalGridEvent(int16 eventCode, int16 runnerIdx);

	// --- Celebration / idle ---
	/** Select and start idle celebration animations for eligible Snoids. */
	void processIdleAnimations();

	// --- Helpers ---

	/**
	 * Translate the maze's authored direction code to a canonical grid direction.
	 *
	 * The @ref ZoombiniPuzzleMaze::MazeDirection encoding is 0=West, 1=South, 2=East, and 3=North. It differs from
	 * @ref ZmbGridDirection, so every cell advance goes through this translation.
	 */
	static bool decodeMazeGridDirection(int16 direction, ZmbGridDirection &gridDirection);

	/** Get the trait value for one-based category number @p traitKindNum (1-4). */
	static byte getTraitByCategory(const ZmbTrait &trait, int16 traitKindNum);

	/** Find runner index by snoid ID. */
	int16 findRunnerBySnoidId(uint16 snoidId) const;

	/** Find runner index by feature ID. */
	int16 findRunnerByFeatureId(uint16 featureId) const;

	/** Find seat index by creature obstacle/shadow feature identity. */
	int16 findSeatByFeature(const ZmbFeature *feature) const;

	// =================================================================
	// Static data tables
	// =================================================================

	/** Pedestal positions for zoombini lineup. */
	static constexpr Common::Point kSnoidPositions[20]{
		Common::Point(287, 394),
		Common::Point(260, 426),
		Common::Point(224, 447),
		Common::Point(188, 441),
		Common::Point(157, 455),
		Common::Point(263, 384),
		Common::Point(219, 397),
		Common::Point(184, 388),
		Common::Point(155, 402),
		Common::Point(121, 417),
		Common::Point(226, 354),
		Common::Point(189, 349),
		Common::Point(156, 354),
		Common::Point(131, 375),
		Common::Point(85, 394),
		Common::Point(164, 311),
		Common::Point(125, 324),
		Common::Point(79, 352),
		Common::Point(29, 318),
		Common::Point(15, 285),
	};

	/** Record whether each creature slot from 0 through 13 casts a shadow. */
	static constexpr int16 kCreatureHasShadow[14]{
		0,
		0,
		0,
		1,
		1,
		1,
		1,
		1,
		1,
		0,
		0,
		0,
		1,
		1,
	};

	/** Creature type ID per slot: 0=base, 1=type1, 2=type2. */
	static constexpr int16 kCreatureTypeId[14]{
		0,
		0,
		0,
		0,
		0,
		0,
		1,
		1,
		1,
		2,
		2,
		2,
		2,
		2,
	};

	/**
	 * Creature launcher SCRB table indexed by slot.
	 * A creature shadow, when present, uses the next SCRB ID after the slot's base ID.
	 */
	static constexpr int16 kCreatureScrbTable[14]{
		kResScrb9000_PathBase,
		kResScrb9000_PathBase,
		kResScrb9000_PathBase,
		kResScrb9001_PathShadow,
		kResScrb9001_PathShadow,
		kResScrb9001_PathShadow,
		kResScrb9001_PathShadow,
		kResScrb9001_PathShadow,
		kResScrb9001_PathShadow,
		kResScrb9000_PathBase,
		kResScrb9000_PathBase,
		kResScrb9000_PathBase,
		kResScrb9003_PathCreature,
		kResScrb9003_PathCreature,
	};

	/**
	 * Pixel position per seat (x, y).
	 * Entry positions are stored as 14 packed x/y pairs.
	 */
	static constexpr Common::Point kSeatPositions[14]{
		Common::Point(101, 283),
		Common::Point(148, 282),
		Common::Point(188, 280),
		Common::Point(195, 275),
		Common::Point(203, 297),
		Common::Point(210, 316),
		Common::Point(95, 65),
		Common::Point(100, 81),
		Common::Point(104, 96),
		Common::Point(622, 271),
		Common::Point(576, 288),
		Common::Point(545, 287),
		Common::Point(543, 286),
		Common::Point(554, 308),
	};

	/**
	 * Pixel position per launcher SCRB.
	 * These match the absolute first-hotspot positions of SCRB 7000..7013.
	 * They are not Snoid snap points.
	 */
	static constexpr Common::Point kLauncherPositions[14]{
		Common::Point(91, 295),
		Common::Point(138, 294),
		Common::Point(178, 292),
		Common::Point(185, 287),
		Common::Point(193, 309),
		Common::Point(201, 328),
		Common::Point(85, 77),
		Common::Point(90, 93),
		Common::Point(94, 108),
		Common::Point(612, 283),
		Common::Point(576, 300),
		Common::Point(535, 299),
		Common::Point(533, 298),
		Common::Point(544, 320),
	};

	/** Grid coordinates per seat (row, col). */
	static constexpr Common::Point kSeatGridCoords[14]{
		Common::Point(0, 9),
		Common::Point(1, 9),
		Common::Point(2, 9),
		Common::Point(4, 10),
		Common::Point(4, 11),
		Common::Point(4, 12),
		Common::Point(3, 0),
		Common::Point(3, 1),
		Common::Point(3, 2),
		Common::Point(12, 10),
		Common::Point(11, 10),
		Common::Point(10, 10),
		Common::Point(8, 11),
		Common::Point(8, 12),
	};

	/** Facing-left selector per seat. The two lower-right seats face left. */
	static constexpr bool kSeatFacingLeft[14]{
		false,
		false,
		false,
		false,
		false,
		false,
		false,
		false,
		false,
		false,
		false,
		false,
		true,
		true,
	};

	/** Authored entry direction per seat. */
	static constexpr MazeDirection kSeatMoveDirection[14]{
		kMazeDirection00_West,
		kMazeDirection00_West,
		kMazeDirection00_West,
		kMazeDirection01_South,
		kMazeDirection01_South,
		kMazeDirection01_South,
		kMazeDirection01_South,
		kMazeDirection01_South,
		kMazeDirection01_South,
		kMazeDirection00_West,
		kMazeDirection00_West,
		kMazeDirection00_West,
		kMazeDirection03_North,
		kMazeDirection03_North,
	};

	/** Common-image indices used by Maze seat launchers. */
	enum SeatCommonImageIndex : byte {
		/** Front-facing common pose. */
		kSeatCommonImageIndex00_Front = 0,
		/** Launcher-specific common pose. */
		kSeatCommonImageIndex02_LauncherVariant = 2
	};

	/** Common-image index to materialize for each seat launcher. */
	static constexpr SeatCommonImageIndex kSeatCommonImageIndex[14]{
		kSeatCommonImageIndex00_Front,
		kSeatCommonImageIndex00_Front,
		kSeatCommonImageIndex00_Front,
		kSeatCommonImageIndex02_LauncherVariant,
		kSeatCommonImageIndex02_LauncherVariant,
		kSeatCommonImageIndex02_LauncherVariant,
		kSeatCommonImageIndex02_LauncherVariant,
		kSeatCommonImageIndex02_LauncherVariant,
		kSeatCommonImageIndex02_LauncherVariant,
		kSeatCommonImageIndex00_Front,
		kSeatCommonImageIndex00_Front,
		kSeatCommonImageIndex00_Front,
		kSeatCommonImageIndex02_LauncherVariant,
		kSeatCommonImageIndex02_LauncherVariant,
	};

	/** Base node cell types (18 entries covering each boundary exit). */
	static constexpr MazeCellType kBaseNodeTypes[18]{
		kMazeCellType20_ExitLowerLeft,
		kMazeCellType20_ExitLowerLeft,
		kMazeCellType20_ExitLowerLeft,
		kMazeCellType20_ExitLowerLeft,
		kMazeCellType20_ExitLowerLeft,
		kMazeCellType21_ExitUpperLeft,
		kMazeCellType21_ExitUpperLeft,
		kMazeCellType21_ExitUpperLeft,
		kMazeCellType21_ExitUpperLeft,
		kMazeCellType22_ExitLowerRight,
		kMazeCellType22_ExitLowerRight,
		kMazeCellType22_ExitLowerRight,
		kMazeCellType22_ExitLowerRight,
		kMazeCellType23_ExitUpperRight,
		kMazeCellType23_ExitUpperRight,
		kMazeCellType23_ExitUpperRight,
		kMazeCellType23_ExitUpperRight,
		kMazeCellType23_ExitUpperRight,
	};

	/** Base node coordinates (row, col) -- 18 pairs. */
	static constexpr Common::Point kBaseNodeCoords[18]{
		Common::Point(0, 10),
		Common::Point(1, 10),
		Common::Point(2, 10),
		Common::Point(2, 11),
		Common::Point(2, 12),
		Common::Point(0, 2),
		Common::Point(1, 2),
		Common::Point(1, 1),
		Common::Point(1, 0),
		Common::Point(10, 12),
		Common::Point(10, 11),
		Common::Point(11, 11),
		Common::Point(12, 10),
		Common::Point(10, 0),
		Common::Point(10, 1),
		Common::Point(10, 2),
		Common::Point(11, 2),
		Common::Point(12, 3),
	};

	/** Trait offset table: {0, 5, 10, 15} for Hair/Eyes/Nose/Feet. */
	static constexpr int16 kTraitOffsets[4]{
		0,
		5,
		10,
		15,
	};

	/**
	 * Arrival positions per direction: 4 directions x 20 positions.
	 * Coordinates are stored as packed x/y pairs.
	 */
	static constexpr Common::Point kArrivalPositions[80]{
		// Direction 0 - left/center exit
		Common::Point(287, 394),
		Common::Point(260, 426),
		Common::Point(224, 447),
		Common::Point(188, 441),
		Common::Point(157, 455),
		Common::Point(263, 384),
		Common::Point(219, 397),
		Common::Point(184, 388),
		Common::Point(155, 402),
		Common::Point(121, 417),
		Common::Point(226, 354),
		Common::Point(189, 349),
		Common::Point(156, 354),
		Common::Point(131, 375),
		Common::Point(85, 394),
		Common::Point(164, 311),
		Common::Point(125, 324),
		Common::Point(79, 352),
		Common::Point(29, 318),
		Common::Point(15, 285),
		// Direction 1 - top exit
		Common::Point(4, 86),
		Common::Point(29, 70),
		Common::Point(50, 68),
		Common::Point(70, 68),
		Common::Point(94, 63),
		Common::Point(7, 102),
		Common::Point(30, 86),
		Common::Point(55, 79),
		Common::Point(72, 79),
		Common::Point(8, 116),
		Common::Point(33, 100),
		Common::Point(56, 93),
		Common::Point(73, 93),
		Common::Point(9, 131),
		Common::Point(34, 115),
		Common::Point(99, 108),
		Common::Point(74, 108),
		Common::Point(57, 108),
		Common::Point(97, 79),
		Common::Point(98, 93),
		// Direction 2 - right exit
		Common::Point(633, 311),
		Common::Point(613, 311),
		Common::Point(590, 336),
		Common::Point(571, 340),
		Common::Point(551, 345),
		Common::Point(632, 297),
		Common::Point(612, 297),
		Common::Point(589, 321),
		Common::Point(570, 325),
		Common::Point(550, 330),
		Common::Point(629, 281),
		Common::Point(609, 281),
		Common::Point(588, 307),
		Common::Point(569, 311),
		Common::Point(549, 316),
		Common::Point(589, 291),
		Common::Point(566, 296),
		Common::Point(546, 300),
		Common::Point(634, 336),
		Common::Point(614, 336),
		// Direction 3 - right-top exit (completion direction)
		Common::Point(621, 18),
		Common::Point(624, 40),
		Common::Point(624, 64),
		Common::Point(625, 84),
		Common::Point(594, 20),
		Common::Point(598, 40),
		Common::Point(593, 60),
		Common::Point(594, 75),
		Common::Point(594, 90),
		Common::Point(556, 32),
		Common::Point(560, 50),
		Common::Point(555, 72),
		Common::Point(563, 94),
		Common::Point(511, 42),
		Common::Point(515, 60),
		Common::Point(521, 80),
		Common::Point(529, 100),
		Common::Point(476, 67),
		Common::Point(484, 89),
		Common::Point(594, 104),
	};

	/** Per-corner drag bounds. */
	/**
	 * Immutable drag bounds are instance members because Common::Rect requires
	 * runtime construction and ScummVM prohibits global C++ constructors.
	 */
	const Common::Rect _dragConstraintRects[4] = {
		Common::Rect(0, 250, 300, 479),
		Common::Rect(0, 0, 200, 175),
		Common::Rect(450, 230, 639, 400),
		Common::Rect(400, 0, 639, 200),
	};

	/** Creature companion SCRB table indexed by creature type (0/1/2). */
	static constexpr int16 kCreatureTypeScrbTable[3]{
		kResScrb9005_CreatureBase,
		kResScrb9006_CreatureSlot,
		kResScrb9007_CreatureSlotAlt,
	};

	/** Path selection threshold table. */
	static constexpr int16 kPathSelectThresholds[20]{
		0,
		1,
		1,
		2,
		2,
		3,
		3,
		4,
		4,
		5,
		5,
		6,
		6,
		7,
		7,
		8,
		8,
		0,
		1,
		0,
	};

	/** One-based trait categories used to group path slots. */
	enum PathSlotTraitCategory : byte {
		/** Reserved path slot with no trait category. */
		kPathSlotTraitCategory00_None = 0,
		/** Hair trait path slots. */
		kPathSlotTraitCategory01_Hair = 1,
		/** Eye trait path slots. */
		kPathSlotTraitCategory02_Eyes = 2,
		/** Nose trait path slots. */
		kPathSlotTraitCategory03_Nose = 3,
		/** Feet trait path slots. */
		kPathSlotTraitCategory04_Feet = 4
	};

	/** Trait category table indexed by path slot. */
	static constexpr PathSlotTraitCategory kSlotTraitCategories[21]{
		kPathSlotTraitCategory00_None,
		kPathSlotTraitCategory01_Hair,
		kPathSlotTraitCategory01_Hair,
		kPathSlotTraitCategory01_Hair,
		kPathSlotTraitCategory01_Hair,
		kPathSlotTraitCategory01_Hair,
		kPathSlotTraitCategory02_Eyes,
		kPathSlotTraitCategory02_Eyes,
		kPathSlotTraitCategory02_Eyes,
		kPathSlotTraitCategory02_Eyes,
		kPathSlotTraitCategory02_Eyes,
		kPathSlotTraitCategory03_Nose,
		kPathSlotTraitCategory03_Nose,
		kPathSlotTraitCategory03_Nose,
		kPathSlotTraitCategory03_Nose,
		kPathSlotTraitCategory03_Nose,
		kPathSlotTraitCategory04_Feet,
		kPathSlotTraitCategory04_Feet,
		kPathSlotTraitCategory04_Feet,
		kPathSlotTraitCategory04_Feet,
		kPathSlotTraitCategory04_Feet,
	};

	/** Convert a survivor score into the number of path candidates to examine. */
	static constexpr int16 kScoreToLoopCount[17]{
		1,
		1,
		1,
		1,
		4,
		4,
		4,
		7,
		7,
		7,
		10,
		10,
		10,
		13,
		13,
		13,
		16,
	};

	/** Provide the base shape index for each path-color group before shuffling. */
	static constexpr int16 kStaticPathPool[11]{
		0,
		31,
		52,
		73,
		94,
		115,
		136,
		157,
		178,
		0,
		0,
	};

	/** Select the SCRS variant and table offset associated with each seat. */
	static constexpr int16 kSeatFlagValue[14]{
		0,
		0,
		0,
		1,
		1,
		1,
		1,
		1,
		1,
		0,
		0,
		0,
		2,
		2,
	};

	/**
	 * Trait slot mapping: maps slot index (0-20) to trait category offset.
	 * @ref ZoombiniPuzzleMaze::kTraitSlotKind maps each slot to @ref ZmbTrait::TraitKind.
	 * The mapping covers the path slot indices from 0 through 20.
	 */
	static constexpr ZmbTrait::TraitKind kTraitSlotKind[21]{
		ZmbTrait::kTraitHair,
		ZmbTrait::kTraitHair,
		ZmbTrait::kTraitHair,
		ZmbTrait::kTraitHair,
		ZmbTrait::kTraitHair,
		ZmbTrait::kTraitHair, // 0-5
		ZmbTrait::kTraitEyes,
		ZmbTrait::kTraitEyes,
		ZmbTrait::kTraitEyes,
		ZmbTrait::kTraitEyes,
		ZmbTrait::kTraitEyes, // 6-10
		ZmbTrait::kTraitNose,
		ZmbTrait::kTraitNose,
		ZmbTrait::kTraitNose,
		ZmbTrait::kTraitNose,
		ZmbTrait::kTraitNose, // 11-15
		ZmbTrait::kTraitFeet,
		ZmbTrait::kTraitFeet,
		ZmbTrait::kTraitFeet,
		ZmbTrait::kTraitFeet,
		ZmbTrait::kTraitFeet, // 16-20
	};

	/**
	 * Trait slot mapping: maps slot index (0-20) to trait value (0-5).
	 * The mapping covers the path slot indices from 0 through 20.
	 */
	static constexpr int16 kTraitSlotValue[21]{
		0,
		1,
		2,
		3,
		4,
		5, // 0-5
		1,
		2,
		3,
		4,
		5, // 6-10
		1,
		2,
		3,
		4,
		5, // 11-15
		1,
		2,
		3,
		4,
		5, // 16-20
	};

	// =================================================================
	// Debug answer plan search helpers (static; no instance state)
	// =================================================================

	// Grid and pack limits shared by the solver-only plan types below.
	static const int kDebugMazeRows = 13;
	static const int kDebugMazeCols = 13;
	static const int kDebugMazeMaxCells = 64;
	static const int kDebugMazeMaxSnoids = 20;
	static const int kDebugMazeSeatCount = 14;
	static const int kDebugMazeMaxStagingKeys = 4;

	/** Cells whose arrow direction can change while the puzzle is played. */
	static const int kDebugMazeMaxControlCells = 16;
	/** Distinct combinations those cells can hold. */
	static const int kDebugMazeMaxControlStates = 48;
	/** Sticky cells the generic search tracks. */
	static const int kDebugMazeMaxStickyCells = 8;
	/** Control launches one generic plan may contain. */
	static const int kDebugMazeMaxControlSteps = 40;

	// Plan builders advance private simulation state; the live page is read only when constructing the context.

	/** Read-only layout and pack snapshot shared by the answer-plan builders. */
	struct SolverPlanContext {
		MazeCellType cellTypes[kDebugMazeRows][kDebugMazeCols];
		int16 cellIndices[kDebugMazeRows][kDebugMazeCols];
		int16 traitCategories[kDebugMazeRows][kDebugMazeCols];
		int16 traitVals[kDebugMazeRows][kDebugMazeCols];
		bool directionFlags[kDebugMazeRows][kDebugMazeCols][4];
		int16 initialDirections[kDebugMazeRows][kDebugMazeCols];
		MazeCellState cells[kDebugMazeMaxCells];
		int16 cellCount;
		const ZmbSnoid *snoids[kDebugMazeMaxSnoids];
		int16 snoidCount;
		bool seatActive[kDebugMazeSeatCount];
		int16 seatCorner[kDebugMazeSeatCount];
		int16 seatRow[kDebugMazeSeatCount];
		int16 seatCol[kDebugMazeSeatCount];
		int16 seatDirection[kDebugMazeSeatCount];
	};

	/** Position of one Zoombini inside a simulated plan state. */
	struct SolverPlanSnoidState {
		int16 corner;
		int16 row;
		int16 col;
		int16 direction;
		int16 heldCellIdx;
		bool accepted;
	};

	/** Mutable maze state advanced while simulating an answer-plan launch sequence. */
	struct SolverPlanState {
		int16 directions[kDebugMazeRows][kDebugMazeCols];
		int16 stickyHeldSnoids[kDebugMazeMaxCells];
		SolverPlanSnoidState snoids[kDebugMazeMaxSnoids];
	};

	/** Result of one trait test encountered during a simulated launch. */
	struct SolverTraitDecision {
		int16 cellIdx;
		bool matched;
	};

	/** Recorded launch effects used to verify a plan and describe its steps. */
	struct SolverPlanAction {
		int16 snoidIdx;
		int16 launcherSeatIdx;
		int16 rootOutcome;
		Common::Array<int16> switchGroups;
		Common::Array<int16> pushedSnoids;
		Common::Array<int16> releasedSnoids;
		Common::Array<SolverTraitDecision> traitDecisions;

		void clear() {
			snoidIdx = -1;
			launcherSeatIdx = -1;
			rootOutcome = -4;
			switchGroups.clear();
			pushedSnoids.clear();
			releasedSnoids.clear();
			traitDecisions.clear();
		}
	};

	/** Complete Level4 relay plan with its selected keys and ordered actions. */
	struct SolverLevel4Plan {
		bool valid = false;
		int16 primaryGroup = 0;
		int16 finalStickyGroup = 0;
		int16 rescueGroup = 0;
		int16 highwayGroup = 0;
		int16 stagingStickyGroup = 0;
		int16 stagingCorner = 0;
		int16 stagingKeyCount = 0;
		/** Selected staging keys, or -1 for unused entries. */
		int16 stagingKeys[kDebugMazeMaxStagingKeys];
		int16 stagingKey = -1;
		int16 primaryKey = -1;
		int16 pusherKey = -1;
		int16 rescueKey = -1;
		int16 finalKey = -1;
		int16 highwaySeat = -1;
		int16 highwaySnoidCount = 0;
		bool rescueReleasesStagingKey = false;
		SolverPlanAction stageStagingActions[kDebugMazeMaxStagingKeys];
		SolverPlanAction stageHighwaySwitchActions[kDebugMazeMaxStagingKeys];
		SolverPlanAction stageStaging;
		SolverPlanAction stagePrimary;
		SolverPlanAction stageHighwaySwitch;
		SolverPlanAction stageRescue;
		SolverPlanAction stagePush;
		SolverPlanAction stageFinal;

		/** Construct an unselected Level-4 relay plan. */
		SolverLevel4Plan() {
			memset(stagingKeys, -1, sizeof(stagingKeys));
		}
	};

	/**
	 * Candidate assignment of colored groups to the Level4 relay roles.
	 *
	 * Choose the four roles together so each uses a distinct group with the required devices.
	 */
	struct SolverLevel4GroupSelection {
		/** Group activated by the primary key before the staging keys enter the highway. */
		int16 primaryGroup;
		/** Sticky group used to hold the primary key and later the pusher key. */
		int16 finalStickyGroup;
		/** Group whose switch releases or moves the staging relay. */
		int16 rescueGroup;
		/** Group activated while the staging keys traverse the highway. */
		int16 highwayGroup;
	};

	/**
	 * Candidate relay after the staging keys complete their highway launches.
	 *
	 * The saved state and actions seed the search for rescue, push, and final launches.
	 */
	struct SolverLevel4StagedRelay {
		/** Simulated state after every staging key has made its highway launch. */
		SolverPlanState postHighwayState;
		/** Number of staging keys and actions stored in the fixed-size arrays. */
		int16 stagingKeyCount = 0;
		/** Selected keys that first moved to the common staging corner. */
		int16 stagingKeys[kDebugMazeMaxStagingKeys];
		/** Actions that transferred the staging keys to the common corner. */
		SolverPlanAction stagingActions[kDebugMazeMaxStagingKeys];
		/** Actions that sent the staging keys through the highway switch. */
		SolverPlanAction highwayActions[kDebugMazeMaxStagingKeys];
		/** Common corner occupied before the staging keys enter the highway. */
		int16 stagingCorner = -1;
		/** Group of the sticky cell holding a staging key after the highway phase. */
		int16 stagingStickyGroup = 0;
		/** Key and action that activated the primary switch before the highway phase. */
		int16 primaryKey = -1;
		SolverPlanAction primaryAction;

		/** Construct an empty staged relay candidate. */
		SolverLevel4StagedRelay() {
			memset(stagingKeys, -1, sizeof(stagingKeys));
		}
	};

	/** Level1-Level3 answer plan with an optional two-switch phase. */
	struct SolverLevel123Plan {
		bool valid = false;
		bool hasSwitchPhase = false;
		int16 priorityCategory = 0;
		int16 priorityValue = 0;
		bool priorityMatched = false;
		bool precursorInPriorityGroup = false;
		int16 priorityCount = 0;
		int16 remainderCount = 0;
		int16 precursorKey = -1;
		int16 victim = -1;
		int16 finalKey = -1;
		int16 precursorGroup = 0;
		int16 finalGroup = 0;
		int16 victimActionIdx = -1;
		int16 finalActionIdx = -1;
		Common::Array<SolverPlanAction> actions;

		SolverLevel123Plan() = default;
	};

	/** One Zoombini mid-trace while simulating a launch; direction uses the authored encoding. */
	struct SolverMovingSnoid {
		int16 snoidIdx;
		int16 row;
		int16 col;
		/**
		 * 0=West
		 * 1=South
		 * 2=East
		 * 3=North
		 */
		int16 direction;
	};

	/** Terminal of one traced route. Sticky cells add their slot to the sticky base. */
	enum SolverRouteTerminal {
		kDebugMazeRouteGoal = -3,
		kDebugMazeRouteRejected = -2,
		kDebugMazeRouteStickyBase = 8
	};

	/** Where one Zoombini stands in a generic search node. */
	enum SolverSnoidSpot {
		kDebugMazeSpotAccepted = -3,
		kDebugMazeSpotHeld = -1
	};

	/** One traced route, precomputed per Zoombini class, launcher and control state. */
	struct SolverRouteResult {
		int16 terminal;
		int16 arriveDirection;
		int16 nextControlState;
		uint16 pressedGroups;
	};

	/** One full arrow-direction grid, passed by reference through the route tracer. */
	struct SolverDirectionGrid {
		int16 directions[kDebugMazeRows][kDebugMazeCols];
	};

	/**
	 * Precomputed routes used to screen candidate launches and test relaxed reachability.
	 * Zoombinis with identical trait-test results share a route class.
	 */
	struct SolverTables {
		int16 controlCellIdx[kDebugMazeMaxControlCells];
		int16 controlRows[kDebugMazeMaxControlCells];
		int16 controlCols[kDebugMazeMaxControlCells];
		int16 controlCellCount;
		int16 stickyCells[kDebugMazeMaxStickyCells];
		int16 stickyRows[kDebugMazeMaxStickyCells];
		int16 stickyCols[kDebugMazeMaxStickyCells];
		int16 stickyGroups[kDebugMazeMaxStickyCells];
		int16 stickyCount;
		int16 controlStates[kDebugMazeMaxControlStates][kDebugMazeMaxControlCells];
		int16 controlStateCount;
		int16 classOf[kDebugMazeMaxSnoids];
		int16 classRepresentative[kDebugMazeMaxSnoids];
		int16 classCount;
		int16 snoidCount;
		int16 seats[kDebugMazeSeatCount];
		int16 seatCorner[kDebugMazeSeatCount];
		int16 seatCount;
		int16 baseDirections[kDebugMazeRows][kDebugMazeCols];
		SolverRouteResult launchRoutes[kDebugMazeMaxSnoids][kDebugMazeSeatCount][kDebugMazeMaxControlStates];
		SolverRouteResult resumeRoutes[kDebugMazeMaxSnoids][kDebugMazeMaxStickyCells][4][kDebugMazeMaxControlStates];
	};

	/**
	 * One generic search node.
	 * @ref ZoombiniPuzzleMaze::SolverSearchNode::covered records earlier direct delivery opportunities.
	 * The complete replay inserts and verifies those deliveries instead of expanding separate search branches.
	 */
	struct SolverSearchNode {
		int32 parent;
		uint32 covered;
		int8 controlState;
		int8 keySnoid;
		int8 keySeat;
		int8 depth;
		int8 spot[kDebugMazeMaxSnoids];
		int8 stickyHolder[kDebugMazeMaxStickyCells];
		int8 stickyDirection[kDebugMazeMaxStickyCells];
	};

	/** Working sets of the relaxed reachability test that prunes dead branches. */
	struct SolverReachSet {
		bool stateReached[kDebugMazeMaxControlStates];
		int16 stateList[kDebugMazeMaxControlStates];
		int16 stateCount;
		bool available[kDebugMazeMaxSnoids][3];
		bool occupant[kDebugMazeMaxStickyCells][kDebugMazeMaxSnoids][4];
		bool exitDirection[kDebugMazeMaxStickyCells][4];
	};

	/** One launch of a generic plan. */
	struct SolverGenericStep {
		int16 snoidIdx = -1;
		int16 launcherSeatIdx = -1;
		bool controlStep = false;
		int16 outcome = -4;
		int16 stickyCellIdx = -1;
		Common::Array<int16> switchGroups;
		Common::Array<int16> pushedSnoids;
		Common::Array<int16> releasedSnoids;

		SolverGenericStep() = default;
	};

	/** One selected control launch in the generic solver's parent chain. */
	struct SolverKeyLaunch {
		/** Zoombini selected to perform the control launch. */
		int16 snoidIdx;
		/** Launcher selected for the control launch. */
		int16 launcherSeatIdx;
	};

	/**
	 * Ordered launch list that delivers every Zoombini of the pack.
	 * @ref ZoombiniPuzzleMaze::SolverGenericPlan::postSpots records each launched Zoombini's resulting position.
	 * The progress report compares these positions with the live pack.
	 */
	struct SolverGenericPlan {
		bool valid = false;
		int16 controlStepCount = 0;
		Common::Array<SolverGenericStep> steps;
		Common::Array<int16> postSpots;

		SolverGenericPlan() = default;
	};

	/** Memory bound for one layout-agnostic launch-order search. */
	struct SolverSearchMemoryLimits {
		/** Maximum retained nodes; limits memory usage independently of the wall-clock budget. */
		uint32 maxRetainedNodes;
	};

	/** Status published by one layout-agnostic answer-plan search. */
	struct SolverGenericSearchResult {
		/** Whether all queued search nodes were exhausted without finding a plan. */
		bool searchExhausted = false;
		/** Whether the time budget or memory cap stopped the search. */
		bool limitReached = false;
		/** Whether the shared deadline stopped the search, retained independently of later output formatting. */
		bool timeLimitReached = false;
		/** Number of candidate control launches examined by the search. */
		uint32 stepsUsed = 0;

		SolverGenericSearchResult() = default;
	};

	/** Shared wall-clock budget and simulated-launch count for one answer query or internal probe. */
	struct SolverBudget {
		/**
		 * Start the clock for a bounded search, or create an untimed simulation.
		 * @param[in] searchTimeLimit Budget in milliseconds; zero disables the time cap.
		 */
		explicit SolverBudget(uint32 searchTimeLimit = 0);
		/** Return whether the wall-clock budget has elapsed, accounting for unsigned clock wraparound. */
		bool isExpired() const;
		/** Millisecond clock value at the start of the query; shared by every search phase. */
		uint32 started = 0;
		/** Time budget in milliseconds; zero disables the cap for untimed simulations. */
		uint32 timeLimit;
		/** Simulated-launch attempts, including verification replays; retained on every return path. */
		uint32 steps = 0;
	};

	/**
	 * Parse the answer command's optional search-time budget.
	 * @param[in] args Arguments after answer; empty uses five seconds, otherwise one integer from 1 through 60.
	 * @param[out] timeLimit Receives the budget in milliseconds on success.
	 * @return True for valid arguments; false requests the command's usage text.
	 */
	static bool parseDebugSearchTimeLimit(const Common::Array<Common::String> &args, uint32 &timeLimit);

	/**
	 * Canonical state bytes stored inline, with a cached hash and exact equality.
	 * Each layout below describes one complete key; each record field occupies one byte.
	 * Factories append fields with @ref ZoombiniPuzzleMaze::SolverStateKey::appendByte, then compute the hash.
	 *
	 * @ref ZoombiniPuzzleMaze::SolverStateKey::fromPlanState writes:
	 * @code
	 * [cell directions: cellCount bytes][Zoombini 0: 3 bytes][Zoombini 1: 3 bytes]...
	 * Zoombini record: [corner + 5][heldCellIdx + 2][flags]
	 * Total bytes: cellCount + snoidCount * 3
	 * @endcode
	 * Cell directions use layout-cell order and are stored as direction + 5; Zoombini records use pack order.
	 * Flag bit 0 marks acceptance; remaining bits store held heading + 1, or zero when not held.
	 *
	 * @ref ZoombiniPuzzleMaze::SolverStateKey::fromSearchNode writes:
	 * @code
	 * [control state: 1 byte][route class 0: 8 bytes]...[sticky slot 0: 2 bytes]...
	 * Route-class record: [bucket 0 + 1]...[bucket 7 + 1]
	 * Sticky-slot record: [occupant class + 2][heading + 1]
	 * Total bytes: 1 + classCount * 8 + stickyCount * 2
	 * @endcode
	 * The control-state index is stored as index + 1; route-class records use class order.
	 * Bucket pairs 0/1, 2/3, and 4/5 count uncovered/covered Zoombinis at the lower-left, upper-left, and lower-right corners.
	 * Bucket 6 counts accepted Zoombinis; bucket 7 is unused.
	 * Held Zoombinis are represented by sticky-slot records in slot order; an empty slot has occupant class -1.
	 */
	class SolverStateKey {
	public:
		/**
		 * Copy only the active encoding bytes and cached hash.
		 * @param[in] other Completed state key to copy.
		 */
		SolverStateKey(const SolverStateKey &other);
		/**
		 * Replace this key without copying unused buffer capacity.
		 * @param[in] other Completed state key to copy; may be this key.
		 * @return This key after assignment.
		 */
		SolverStateKey &operator=(const SolverStateKey &other);
		/**
		 * Build an exact routing-state key for the accepted-only search's visited set.
		 * Encode directions in layout-cell order, then each pack slot's corner, held-cell index, accepted flag, and held heading.
		 * Only layout cells can change direction; other grid entries remain fixed within one search.
		 * Held-cell positions and occupants follow from the cell indices; non-held headings are replaced on the next launch.
		 * The layout, traits, launchers, and delivery requirements are fixed within one search and are not encoded again.
		 * @param[in] context Fixed layout and active pack size for this search.
		 * @param[in] state Simulated routing state; pack identity remains significant.
		 * @return Inline state bytes with a cached 32-bit FNV-1a hash; equality compares the bytes as well.
		 */
		static SolverStateKey fromPlanState(const SolverPlanContext &context, const SolverPlanState &state);
		/**
		 * Build an exact canonical key for the generic search's visited set.
		 * Encode the control-state index, class counts by corner and coverage, then each sticky slot's occupant class and heading.
		 * Zoombinis with identical trait-test results are interchangeable, so their pack identities are omitted.
		 * The layout and route-class tables are fixed within one search and are not encoded again.
		 * Search parents, launch records, and depth describe how a node was reached and are omitted.
		 * @param[in] tables Fixed route classes and active sticky slots for this search.
		 * @param[in] node Routing state whose equivalent class-member permutations share one key.
		 * @return Inline canonical bytes with a cached 32-bit FNV-1a hash; equality compares the bytes as well.
		 */
		static SolverStateKey fromSearchNode(const SolverTables &tables, const SolverSearchNode &node);
		/** Return the cached hash used to locate a visited-state entry. */
		uint32 getHash() const;
		/**
		 * Compare complete encodings only when their hashes and lengths match.
		 * @param[in] other State key to compare with this key.
		 * @return True only for identical canonical byte sequences.
		 */
		bool operator==(const SolverStateKey &other) const;

	private:
		/** Start an empty key for one of the canonical state factories. */
		SolverStateKey();
		/**
		 * Append one serialized state byte and increase the used length.
		 * Factories validate the complete encoding length before appending to the fixed buffer.
		 * Call only while building a key, before @ref ZoombiniPuzzleMaze::SolverStateKey::updateHash.
		 * @param[in] value Encoded state byte to append.
		 */
		void appendByte(byte value);
		/** Compute the 32-bit FNV-1a hash once, after the factory finishes encoding the state. */
		void updateHash();
		/** Upper bound for either canonical encoding; generic class counts require more bytes than the plan state. */
		static constexpr uint32 kMaxEncodingSize = 1 + kDebugMazeMaxSnoids * 8 + kDebugMazeMaxStickyCells * 2;
		/**
		 * Cached 32-bit FNV-1a hash of the serialized state bytes
		 * in @ref ZoombiniPuzzleMaze::SolverStateKey::_encoding.
		 */
		uint32 _hash = 0;
		/**
		 * Number of bytes used by the serialized state
		 * in @ref ZoombiniPuzzleMaze::SolverStateKey::_encoding.
		 */
		uint32 _size = 0;
		/**
		 * Serialized representation of the current search state, used for hashing and exact comparison.
		 * Only the first @ref ZoombiniPuzzleMaze::SolverStateKey::_size bytes are initialized, read, or copied.
		 */
		byte _encoding[kMaxEncodingSize];
	};

	/** Adapt cached state hashes to @ref Common::HashMap without rehashing the encoding. */
	struct SolverStateKeyHash {
		/**
		 * Return a key's cached 32-bit hash for table lookup.
		 * @param[in] key Canonical state key whose bytes have already been hashed.
		 * @return Cached FNV-1a hash; key equality resolves hash collisions.
		 */
		uint operator()(const SolverStateKey &key) const;
	};

	/** Visited encodings; matching 32-bit hashes still require complete key equality. */
	using SolverVisitedStates = Common::HashMap<SolverStateKey, bool, SolverStateKeyHash>;

	/**
	 * Mutable state shared by every recursive call in one accepted-only search.
	 *
	 * Each branch receives a separate @ref ZoombiniPuzzleMaze::SolverPlanState.
	 * Required deliveries, the final key, the action list, and visited states are shared across branches.
	 */
	struct SolverAcceptedPlanSearch {
		/** Whether each pack slot must reach the accepted exit before completion. */
		bool requiredSnoids[kDebugMazeMaxSnoids] = {};
		/** Optional final key launched after all required Snoids are accepted. */
		int16 finalSnoid = -1;
		/** Switch group that the optional final key must press. */
		int16 finalSwitchGroup = 0;
		/** Accepted launch sequence accumulated along the current recursive branch. */
		Common::Array<SolverPlanAction> actions;
		/** Simulated state that reached the requested accepted-plan outcome. */
		SolverPlanState resultState;
		/** Canonical encodings of states already explored, with exact equality checks after hash lookup. */
		SolverVisitedStates visited;
		/** Number of states inserted into @ref ZoombiniPuzzleMaze::SolverAcceptedPlanSearch::visited. */
		int32 visitedStateCount = 0;

		/** Start with no required deliveries, reserved final key, actions, or visited states. */
		SolverAcceptedPlanSearch() {}
	};

	/**
	 * Simulate one launch and its pushes, releases, and switch effects in @p state and @p action.
	 * Each permitted launch attempt consumes a step from @p budget.
	 * Failed simulations may leave partial changes.
	 * @return true when the launch and all resulting movement finish within the simulation limits.
	 */
	static bool debugMazeApplyPlanLaunch(const SolverPlanContext &context, SolverPlanState &state, int16 snoidIdx, int16 seatIdx, SolverPlanAction &action, SolverBudget &budget);
	/**
	 * Find a launch that stages a key at an upper-left or lower-right corner without pressing a switch.
	 * A non-negative @p requiredCorner restricts the destination.
	 * Update @p state and @p action only on success.
	 */
	static bool debugTransferMazeStagingKey(const SolverPlanContext &context, SolverPlanState &state, int16 snoidIdx, int16 requiredCorner, SolverPlanAction &action, SolverBudget &budget);
	/** Complete a staged Level4 relay with batch, rescue, push, and final launches within @p budget. */
	static bool debugCompleteExpandedMazeL4Plan(const SolverPlanContext &context, const SolverLevel4StagedRelay &stagedRelay, SolverLevel4Plan &plan, SolverBudget &budget);
	/** Search for a complete Level4 relay using the selected switch groups and shared @p budget. */
	static bool debugBuildMazeL4PlanForGroups(const SolverPlanContext &context, const SolverLevel4GroupSelection &groupSel, SolverLevel4Plan &plan, SolverBudget &budget);
	/**
	 * Search switch-group combinations for a complete Level4 relay within the shared @p budget.
	 * @param[in] context Starting layout and party to analyze.
	 * @param[out] plan Receives the complete relay plan on success.
	 * @param[in,out] budget Query deadline and cumulative simulated-launch count.
	 * @return True when a complete relay was found; false on failure or timeout.
	 */
	static bool debugBuildMazeL4Plan(const SolverPlanContext &context, SolverLevel4Plan &plan, SolverBudget &budget);
	/**
	 * Search recursively for accepted launches of all required Zoombinis without pressing switches.
	 * An optional final key must reach the goal and press only its requested switch group.
	 * Successful actions and the resulting state are stored in @p search.
	 */
	static bool debugFindMazeAcceptedPlan(const SolverPlanContext &context, const SolverPlanState &state, SolverAcceptedPlanSearch &search, SolverBudget &budget);
	/** Build a complete L1-L3 plan using only accepted launches that press no switches. */
	static bool debugBuildMazeSimplePlan(const SolverPlanContext &context, SolverLevel123Plan &plan, SolverBudget &budget);
	/** Build a L1-L3 plan with two branch-switch groups and a trait-based launch order. */
	static bool debugBuildMazeSwitchPlan(const SolverPlanContext &context, SolverLevel123Plan &plan, SolverBudget &budget);
	/** Select the L1-L3 plan builder according to whether switches control any branch arrows. */
	static bool debugBuildMazePlan(const SolverPlanContext &context, SolverLevel123Plan &plan, SolverBudget &budget);

	// Generic (layout-agnostic) answer-plan search.
	/** Return the solver slot for a sticky cell, or -1 when the cell is absent from @p tables. */
	static int16 debugMazeStickySlot(const SolverTables &tables, int16 cellIdx);
	/** Restore base arrow directions in @p grid and apply the indexed control state when valid. */
	static void debugMazeApplyControlState(const SolverTables &tables, int16 stateIdx, SolverDirectionGrid &grid);
	/** Return the control-state index matching @p grid, or -1 when no stored state matches. */
	static int16 debugMazeControlStateIndex(const SolverTables &tables, const SolverDirectionGrid &grid);
	/** Trace one Zoombini to a route terminal, recording switches and updating arrow directions in @p grid. */
	static void debugMazeTraceRoute(const SolverPlanContext &context, const SolverTables &tables, const SolverMovingSnoid &start, SolverDirectionGrid &grid, SolverRouteResult &route);
	/**
	 * Precompute control states, equivalent Zoombini classes, and launch and sticky-resume routes.
	 * @param[in] context Starting layout and party to analyze.
	 * @param[out] tables Receives the precomputed routes on success.
	 * @param[in] budget Shared query deadline, including table preparation.
	 * @return false when the context is invalid, exceeds table capacities, or the time budget expires.
	 */
	static bool debugMazeBuildSolverTables(const SolverPlanContext &context, SolverTables &tables, const SolverBudget &budget);
	/** Expand a compact search node into arrow directions, Zoombini positions, and sticky-cell occupants. */
	static void debugMazeSolverNodeToPlanState(const SolverPlanContext &context, const SolverTables &tables, const SolverSearchNode &node, SolverPlanState &state);
	/**
	 * Copy simulated positions and control state into @p node.
	 * @return false when the control state is unknown or a Zoombini has been rejected.
	 */
	static bool debugMazeSolverNodeFromPlanState(const SolverTables &tables, const SolverPlanState &state, SolverSearchNode &node);
	/** Return a launcher at @p corner whose route reaches the goal without pressing switches, or -1. */
	static int16 debugMazeSolverPlainSeat(const SolverTables &tables, int16 classIdx, int16 corner, int16 controlState);
	/** Mark Zoombinis with a direct goal route in the current control state as covered. */
	static void debugMazeSolverUpdateCover(const SolverTables &tables, SolverSearchNode &node);
	/** Count Zoombinis that are neither accepted nor covered by a previously found direct goal route. */
	static int16 debugMazeSolverUncovered(const SolverTables &tables, const SolverSearchNode &node);
	/** Add a valid, previously unseen control state to @p reach and return whether the set changed. */
	static bool debugMazeSolverAddState(SolverReachSet &reach, int16 stateIdx);
	/**
	 * Expand relaxed reachability until no new routes remain or the time budget expires.
	 * @param[in] tables Precomputed launch and sticky-resume routes.
	 * @param[in,out] reach Reachable control states, corners, and sticky occupants.
	 * @param[in] budget Shared query deadline.
	 */
	static void debugMazeSolverExpandReach(const SolverTables &tables, SolverReachSet &reach, const SolverBudget &budget);
	/**
	 * Check the remaining Zoombinis against the relaxed reachability model.
	 * @param[in] tables Precomputed launch and sticky-resume routes.
	 * @param[in] node Candidate routing state to check.
	 * @param[in] budget Shared query deadline.
	 * @return False when the node can be pruned or time has expired; true permits further search without proving a complete plan.
	 */
	static bool debugMazeSolverGoalReachable(const SolverTables &tables, const SolverSearchNode &node, const SolverBudget &budget);
	/**
	 * Replay control launches, insert ordinary deliveries, and verify that every Zoombini is accepted.
	 * @param[in] context Starting layout and party to analyze.
	 * @param[in] tables Precomputed launch and sticky-resume routes.
	 * @param[in] keyLaunches Control launches in their chosen order.
	 * @param[out] plan Receives the complete plan on success; partial steps are invalid on failure.
	 * @param[in,out] budget Shared query deadline and cumulative simulated-launch count.
	 * @return True only when the complete plan has been verified within the time budget.
	 */
	static bool debugMazeGenericPlanFromKeys(const SolverPlanContext &context, const SolverTables &tables,
											 const Common::Array<SolverKeyLaunch> &keyLaunches, SolverGenericPlan &plan, SolverBudget &budget);
	/**
	 * Search for a complete launch order using layout-derived tables within @p memoryLimits and @p budget.
	 * Store search cost and termination status in @p result; return true only for a verified complete plan.
	 * @param[in] context Starting layout and party to analyze.
	 * @param[out] plan Receives the complete launch order on success.
	 * @param[in] memoryLimits Upper bound on retained search nodes.
	 * @param[out] result Candidate-launch count and search termination status.
	 * @param[in,out] budget Shared query deadline and cumulative simulated-launch count, including verification replays.
	 */
	static bool debugBuildMazeGenericPlan(const SolverPlanContext &context, SolverGenericPlan &plan,
										  const SolverSearchMemoryLimits &memoryLimits, SolverGenericSearchResult &result, SolverBudget &budget);

	/** Fill the search context from the current grid, launchers, and pack. */
	void debugBuildMazePlanContext(SolverPlanContext &context) const;
	/**
	 * Run a solvability probe for the current layout and pack.
	 * @param[in,out] budget Shared repair deadline and cumulative simulated-launch count.
	 * @return True only when a complete launch order has been verified.
	 */
	bool isMazeLayoutSolvable(SolverBudget &budget) const;
	/**
	 * Change a condition cell's trait test and synchronize the runtime and solver grids.
	 * @param cellIdx Index of the condition cell.
	 * @param traitKindNum One-based category number (1-4).
	 * @param traitVal Appearance required by the condition.
	 */
	void setConditionCellTrait(int16 cellIdx, int16 traitKindNum, int16 traitVal);
	/**
	 * Try one trait-condition substitution when the arriving pack cannot finish the restored Level4 layout as authored.
	 * The original-layout probe and all candidates share a ten-second wall-clock budget.
	 * Unsuccessful trials restore the authored condition, including when the budget expires.
	 * @return true when a changed condition produces a verified complete plan.
	 */
	bool repairRestoredL4LayoutConditionCell();
	/** Format a condition substitution for both the answer text and the log. */
	Common::String describeConditionSubstitution(const MazeConditionSubstitution &substitution) const;
	/** Log the substituted trait conditions and the number of simulated launches used to verify the repair. */
	void logConditionSubstitutions(uint32 stepsUsed) const;
	/**
	 * Return the live Zoombini's waiting corner or accepted/held solver marker.
	 * Return -4 when no stable position is available.
	 */
	int16 debugMazeLiveSnoidSpot(const SolverPlanContext &context, int16 snoidIdx) const;
	/** Describe one plan step's switches, pushes, releases, and terminal outcome using the selected color names. */
	Common::String debugMazeGenericStepText(const SolverPlanContext &context, const SolverGenericStep &step, bool colorBlindMode) const;

	/** Return the authored direction's compass name, or an unknown-direction label when invalid. */
	static const char *debugMazeDirectionName(int16 direction);
	/** Return the color name associated with an arrow shape bank, or an unknown-color label. */
	static const char *debugMazeColorName(MazeColorShapeBase shapeBase);
	/** Describe a simulated launch's terminal outcome for the answer text. */
	static const char *debugMazeOutcomeName(LaunchSimulationOutcome outcome);
	/** Return the name of an exit corner, or an unknown-corner label when invalid. */
	static const char *debugMazePlanCornerName(int16 corner);
	/** Return the next enabled direction in the four-way cycle, retaining the current direction when none is enabled. */
	static int16 debugMazeNextDirection(int16 direction, const bool *dirFlags);
	/** Read a cell's initial direction from its layout REGS record, using @p fallback when the record is unavailable. */
	static int16 debugMazeInitialDirection(const Common::Array<int16> &regsData, int16 cellIdx, int16 fallback);
	/** Test whether @p cells contains the requested cell index. */
	static bool debugMazeContainsCell(const Common::Array<int16> &cells, int16 cellIdx);
	/** Test whether a candidate key reaches an exit or sticky cell instead of a trap, loop, or invalid route. */
	static bool debugMazeIsPreferredKeyOutcome(LaunchSimulationOutcome outcome);
	/** Test whether @p values contains the requested value. */
	static bool debugMazeArrayContains(const Common::Array<int16> &values, int16 value);
	/** Return the trait value for one-based @p traitKindNum (1-4), or zero for an invalid number. */
	static byte debugMazeTraitVal(const ZmbTrait &trait, int16 traitKindNum);
	/** Initialize a simulated grid with no sticky occupants and every Zoombini waiting at the lower-left corner. */
	static void debugMazeInitializePlanState(const SolverPlanContext &context, SolverPlanState &state);
	/** Test whether the indexed simulated Zoombini has reached the completion exit. */
	static bool debugMazePlanSnoidAccepted(const SolverPlanState &state, int16 snoidIdx);
	/** Test whether the indexed Zoombini is held by a sticky cell belonging to @p waveGroup. */
	static bool debugMazePlanSnoidHeldInGroup(const SolverPlanContext &context, const SolverPlanState &state, int16 snoidIdx, int16 waveGroup);
	/** Test whether every Zoombini in @p context is accepted in the simulated state. */
	static bool debugMazePlanAllAccepted(const SolverPlanContext &context, const SolverPlanState &state);
	/** Test whether the five Level4 key roles use distinct Zoombini indices. */
	static bool debugMazePlanDistinctKeys(int16 stagingKey, int16 primaryKey, int16 rescueKey, int16 pusherKey, int16 finalKey);
	/** Test whether @p snoidIdx belongs to the active staging-key list. */
	static bool debugMazePlanIsStagingKey(const int16 *stagingKeys, int16 stagingKeyCount, int16 snoidIdx);
	/** Test whether two valid Zoombinis have identical values in all four trait categories. */
	static bool debugMazePlanSameTraits(const SolverPlanContext &context, int16 firstSnoid, int16 secondSnoid);
	/** Test whether a Zoombini satisfies the match or nonmatch for one-based @p traitKindNum (1-4). */
	static bool debugMazePlanMatchesTrait(const SolverPlanContext &context, int16 snoidIdx, int16 traitKindNum, int16 traitVal, bool matched);
	/** Test whether a simulated action presses exactly one switch group and that group is @p switchGroup. */
	static bool debugMazePlanActionPressesOnly(const SolverPlanAction &action, int16 switchGroup);
	/** Return the first switch cell belonging to @p waveGroup, or -1 when no such cell exists. */
	static int16 debugMazePlanGroupSwitchCell(const SolverPlanContext &context, int16 waveGroup);
	/** Describe a launcher's coordinates, optionally including its screen quadrant. */
	static Common::String debugMazeLauncherLabel(const Common::Point (&launcherPositions)[14], int16 seatIdx, bool includeRegion);
	/** Format the distinct trait conditions encountered by a simulated action. */
	static Common::String debugMazePlanRouteFilters(const SolverPlanContext &context, const SolverPlanAction &action);
	/** Format a trait equality or inequality for one-based @p traitKindNum (1-4) in the answer text. */
	static Common::String debugMazePlanTraitCondition(int16 traitKindNum, int16 traitVal, bool matched);
	/** Return a staging key's printed ordinal, distinguishing multiple keys with letter suffixes. */
	static Common::String debugMazePlanStagingLabel(const SolverLevel4Plan &plan, int16 stagingKey);
	/** Format the ordered staging-key launches for the staging or highway-switch phase. */
	static Common::String debugMazePlanStagingLaunchSequence(const SolverLevel4Plan &plan, bool highwayPhase, const Common::Point (&launcherPositions)[14]);
	/** Return a switch group's display color name, applying the color-assistance substitution when enabled. */
	static const char *debugMazePlanGroupColor(const SolverPlanContext &context, int16 waveGroup, bool colorBlindMode);

	// =================================================================
	// Member variables
	// =================================================================

	// --- Layout and variant ---

	/** Maze-only layout selector; this is not the shared puzzle difficulty. */
	MazeLayoutLevel _layoutLevel = kMazeLayoutLevel1;
	/** REGS resource selected for the active layout. */
	int16 _mazeLayoutRegsId = kResRegs16600_MazeLayoutL1Base;
	/** Selected per-level REGS variant index, or zero for the fixed layout. */
	int16 _levelVariantIdx = 0;
	/** Condition cells substituted to make the restored layout completable. */
	Common::Array<MazeConditionSubstitution> _conditionSubstitutions;

	// --- REGS data ---
	/** Number of validated ten-word cell records in the selected layout REGS. */
	int16 _layoutCellRecordCount = 0;
	/** One-based launcher seat identifiers from layout header words 1 through 9. */
	int16 _launcherSeatIds[10] = {};
	/** Header and ten-word cell records from the selected 16600-series layout resource. */
	Common::Array<int16> _layoutRegsWords;
	/** Values from REGS 16501 used to select collision overlay bases. */
	Common::Array<int16> _collisionOverlayRegs;

	// --- REGS coordinate tables ---
	/** X registration offsets from REGS 18000 for tBMP 5100 cell shapes. */
	Common::Array<int16> _shapeRegsX;
	/** Y registration offsets from REGS 18001 for tBMP 5100 cell shapes. */
	Common::Array<int16> _shapeRegsY;
	/** X registration values from REGS 17000 for bubble shapes. */
	Common::Array<int16> _bubbleShapeRegsX;
	/** Y registration values from REGS 17001 for bubble shapes. */
	Common::Array<int16> _bubbleShapeRegsY;

	// --- Grid state (13x13) ---
	/** Number of rows in the Maze grid. */
	static const int kGridRows = 13;
	/** Number of columns in the Maze grid. */
	static const int kGridCols = 13;

	/** Cell behavior codes for the authored grid. */
	MazeCellType _cellTypes[kGridRows][kGridCols] = {};
	/** Index into @ref _cellStates for each authored cell, or -1. */
	int16 _cellStateIdx[kGridRows][kGridCols];
	/** Per-cell trait category, or zero for no trait constraint. */
	int16 _cellTraitKind[kGridRows][kGridCols] = {};
	/** Per-cell trait value, or zero for no trait constraint. */
	int16 _cellTraitVal[kGridRows][kGridCols] = {};
	/** Per-node direction availability flags. */
	bool _nodeDirFlags[kGridRows][kGridCols][4] = {};
	/** Current direction output of each node. */
	int16 _nodeDirection[kGridRows][kGridCols] = {};
	/** Whether a node cycles its direction when passed. */
	bool _nodeCycleFlag[kGridRows][kGridCols] = {};
	/** Screen anchor of each grid cell, decoded from REGS 16000. */
	Common::Point _gridCellPos[kGridRows][kGridCols] = {};

	/** Maximum number of decoded layout cell states. */
	static const int kMaxCellStates = 64;
	/** Page-owned state decoded from the layout cell records. */
	MazeCellState _cellStates[kMaxCellStates];
	/** Number of valid entries in @ref _cellStates. */
	int16 _cellStateCount = 0;
	/** Base shape selected for each activation wave group. */
	int16 _waveGroupShapeBase[9] = {};

	// Collision tracking grid.
	/** Number of recorded collision candidates in each cell (0 or 1). */
	int16 _collisionCandidateCount[kGridRows][kGridCols] = {};
	/** Index of the first runner recorded for collision detection in each cell, or -1. */
	int16 _collisionCandidateRunnerIdx[kGridRows][kGridCols];

	// --- Per-runner state ---
	/** Maximum number of active Maze runners. */
	static const int kMaxRunners = 20;
	/** Logical traversal state for each active runner. */
	MazeRunnerState _runnerStates[kMaxRunners];
	/** Snoid ID paired with each runner state. */
	uint16 _runnerSnoidIds[kMaxRunners] = {};
	/** Number of active runner states. */
	int16 _runnerCount = 0;

	// Each authored cell belongs to one of eight activation wave groups.
	/** Number of activation waves in the authored maze. */
	static const int kMaxWaveGroups = 8;
	/** Cell-state indices grouped by activation wave. */
	int16 _waveGroupCellIndices[kMaxWaveGroups][kMaxCellStates];
	/** Number of cell-state indices in each activation wave. */
	int16 _waveGroupCellCounts[kMaxWaveGroups];

	// --- Path selection state ---
	/** Working trait record for each of up to twenty Zoombinis. */
	ZmbTrait _pathCandidateTraits[20];
	/** Match score for each candidate path slot. */
	int16 _pathTraitMatchCounts[21] = {};
	/** Connection table used while selecting path slots. */
	int16 _connectionTable[21] = {};
	/** Sparse free-slot list: entry @c i is @c i when the slot has zero matches, otherwise zero. */
	int16 _freePathSlotList[21] = {};
	/** Slots currently reachable from the generated graph. */
	int16 _reachablePathSlots[21] = {};
	/** Output path slot selected for each Zoombini. */
	int16 _selectedPathSlots[20] = {};
	/** Number of selected path slots and next output write index. */
	int16 _selectedPathSlotCount = 0;
	/** Next selected path slot to assign to a trait-arrow cell. */
	int16 _nextPathSlotAssignmentIdx = 0;
	/** Number of reachable path slots. */
	int16 _reachablePathSlotCount = 0;
	/** Number of nonzero entries in @ref _freePathSlotList. */
	int16 _freePathSlotCount = 0;
	/** Number of trait assignments committed to the path. */
	int16 _committedTraitCount = 0;
	/** Partial trait records used as uniqueness masks; empty fields are ignored. */
	ZmbTrait _uniqueCheckTraits[20];
	/** Complete trait records committed to selected paths. */
	ZmbTrait _committedTraits[20];
	/** Shuffled path candidate pool. */
	int16 _shuffledPathPool[11] = {};
	/** Selected layout variant reused by variant-sensitive path generation. */
	int16 _pathLayoutVariantIdx = 0;

	// --- Grid runner init ---
	/** Read cursor for grid REGS initialization. */
	int16 _layoutCellReadIdx = 0;

	// Queue capacities for grid setup, movement, and crossing work.
	/** Capacity of ordinary Maze work queues. */
	static const int kMaxQueueSize = 21;
	/** Capacity of paired-runner collision queues. */
	static const int kMaxCrossQueueSize = 42;

	/** Launcher seat indices waiting for SCRB setup. */
	int16 _launcherSetupQueue[kMaxQueueSize] = {};
	/** Number of queued launcher seats. */
	int16 _launcherSetupQueueSize = 0;

	// The remaining Maze queues store Maze runner indices.
	/** Runner indices waiting for a movement step. */
	int16 _movementQueue[kMaxQueueSize] = {};
	/** Number of queued movement steps. */
	int16 _movementQueueSize = 0;

	/** Runner indices whose collision companion must be raised before the page overlay. */
	int16 _collisionOverlayRelinkQueue[kMaxQueueSize] = {};
	/** Number of queued collision-companion relinks. */
	int16 _collisionOverlayRelinkQueueSize = 0;

	/** Runner indices queued by launcher events 64, 74, and 84 for launch-column depth relinking. */
	int16 _traversalColumnRelinkQueue[kMaxQueueSize] = {};
	/** Number of queued traversal-column relinks. */
	int16 _traversalColumnRelinkQueueSize = 0;

	/** Accepted runner indices waiting for feet-specific celebration SCRS playback. */
	int16 _acceptedCelebrationQueue[kMaxQueueSize] = {};
	/** Number of queued accepted-runner celebrations. */
	int16 _acceptedCelebrationQueueSize = 0;

	/** Exact flags shared by level-4 upper-left waiting Snoids. */
	static constexpr uint32 kUpperLeftWaitingSnoidFlags = ZmbFeature::FLAG_00000001_TYPE_SNOID | ZmbFeature::FLAG_00008000_LOOP_ANIM;
	/** Exact flags shared by upper-right waiting and traversing Snoids. */
	static constexpr uint32 kUpperRightWaitingSnoidFlags = ZmbFeature::FLAG_00000001_TYPE_SNOID | ZmbFeature::FLAG_00008000_LOOP_ANIM | ZmbFeature::FLAG_04000000_OVERLAY;
	/** Whether the level-4 upper-left group requires a depth reorder on the next Maze queue pass. */
	bool _upperLeftArrivalDepthReorderPending = false;
	/** Whether the upper-right group requires a depth reorder on the next Maze queue pass. */
	bool _upperRightArrivalDepthReorderPending = false;

	/** Runner indices waiting for rejection or boundary-exit completion. */
	int16 _exitCompletionQueue[kMaxQueueSize] = {};
	/** Number of queued exit completions. */
	int16 _exitCompletionQueueSize = 0;
	/** Runner indices waiting for next-cell dispatch. */
	int16 _cellArrivalQueue[kMaxQueueSize] = {};
	/** Number of queued cell arrivals. */
	int16 _cellArrivalQueueSize = 0;

	/** Paired runner indices waiting for collision SCRB assignment. */
	int16 _collisionPairQueue[kMaxCrossQueueSize] = {};
	/** Number of queued collision pairs. */
	int16 _collisionPairQueueSize = 0;

	// Arrival position counters (per direction 0-3).
	/**
	 * First lower-left waiting position handed out to an arriving Zoombini.
	 * Slots below this index belong to the initial pack lineup.
	 */
	static const int16 kLowerLeftArrivalPosStart = 16;
	/** Next corner waiting position for each arrival direction. */
	int16 _arrivalPosCounter[4] = {kLowerLeftArrivalPosStart, 0, 0, 0};

	// Placed runner tracking.
	/** Runner indices currently placed on the grid. */
	int16 _placedRunnerIndices[10] = {};
	/** Number of placed runners. */
	int16 _placedRunnerCount = 0;

	// Launcher assignment.
	/** One-based seat marker for each occupied launcher, or zero when empty. */
	int16 _launcherOccupancyMarkers[14] = {};
	/** Maze runner index paired with each launcher seat, or -1. */
	int16 _launcherRunnerIndices[14];

	// --- Feature runners ---
	/** Page overlay anchor before which collision companion overlays are raised. */
	ZmbFeature *_collisionOverlayAnchorFeature = nullptr;
	/** Shared visual companions indexed by authored launcher type. */
	ZmbFeature *_launcherCompanionFeatures[3] = {};
	/** DRAW_ON_REG drop-target helpers indexed by launcher seat. */
	ZmbFeature *_launcherDropTargetFeatures[14] = {};
	/** Primary launcher features indexed by seat. */
	ZmbFeature *_launcherFeatures[14] = {};
	/** Optional launcher shadow features indexed by seat. */
	ZmbFeature *_launcherShadowFeatures[14] = {};
	/** Callback-free overlay anchors retained for authored column depth links. */
	ZmbFeature *_columnDepthAnchors[12] = {};

	// --- Puzzle phase ---
	/** Whether the cell grid has been initialized. */
	bool _gridInitialized = false;
	/** Whether the Maze frame loop may consume its runner and animation queues. */
	bool _queueProcessingEnabled = false;
	/** Whether each launcher seat is present in the selected layout header. */
	bool _launcherSeatEnabled[14] = {};

	// --- Animation event state ---
	/** Alternates the two collision impact sounds. */
	int16 _soundAlternator = 0;

	// Celebration state ---
	/** Whether a celebration batch should be selected. */
	bool _celebrationTrigger = false;
	// Maze owns the eligibility scan and completion target; selection history survives page visits.
	/** Number of celebration animations already played. */
	int16 _celebrationsPlayed = 0;
	/** Number of Snoids targeted by the current celebration batch. */
	int16 _celebrationTarget = 0;

	// --- Zoombini count ---
	/** Number of accepted runners whose exit sequence has completed. */
	int16 _acceptedExitCompletionCount = 0;

	/** Whether Go is enabled after the first accepted upper-right boundary entry. */
	bool _goButtonEnabled = false;

	/** Number of runners that entered accepted boundary cell type 23. */
	int16 _acceptedBoundaryEntryCount = 0;
};

} // End of namespace Mohawk

#endif
