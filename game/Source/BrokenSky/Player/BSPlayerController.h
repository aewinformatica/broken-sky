#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "BSKeyWatch.h"
#include "BSPlayCamera.h"
#include "BSPlayerKeys.h"
#include "BSPlayerController.generated.h"

class UBSInventoryComponent;
class UBSNetPlayerComponent;

class ABSHeroCharacter;

/**
 * The player's controller: classic MMO controls, read straight from the keys.
 *
 *   W / S            forward / back (back is slower)
 *   A / D            turn; with the right mouse button held they strafe
 *   Q / E            strafe
 *   Right mouse      hold to steer: the hero turns to where the camera looks, at his body's rate, and follows it
 *   Left mouse       hold to look around without turning the hero; released, the camera stays where it was put
 *   Both buttons     run forward
 *   Mouse wheel      zoom
 *   Space            jump; in the air, with a glider: open the wing, and close it again
 *   Num Lock         auto-run on and off
 *   H                get on the default mount, or off it
 *
 * Click to move (the Controls tab's switch, off as the game is made): a left click on open ground gives a walk order.
 * The hero turns to the point and walks to it in a straight line (stage 1: nothing goes round a thing in the way). The
 * order is refused for a point too far, too steep, across deep water or over a drop, and it ends where he arrives, at
 * anything in his way, and at any hand on him: a movement key, the right button's steering, a seat, the wing, the water.
 * It is his own input like the keys': the server hears nothing new (OrderWalkAtScreen, OrderWalkTo, EndWalkOrder).
 * A left click on the open map where no mark is gives an order along the zone's roads (stage 2: the interface finds the
 * way as it finds a quest's route, OrderWalkAlong walks its places one after another). Such a way is not judged when
 * it is given; the ground and the water are looked for just ahead of him as he goes, and the order ends there.
 * Where a leg of the way leaves the roads for long (stage 3), the way a hero can walk it is searched cell by cell of
 * the ground, as the AI players' ways are (UBSAIPlayerSubsystem::FindPlayerWay, SearchWalkWay): round a house,
 * through a gate. A hero stopped on his way has the next stretch searched again from his feet (SearchWalkWayAgain),
 * a few times an order; the search is his own machine's, at the click and at such a stop.
 *
 * The pointer is shown while no mouse button is held, so the interface can be clicked.
 * For tests the same intent can be set from the console: `BSDrive`, `BSLook`, `BSStop` (BSCheats below).
 */
UCLASS()
class BROKENSKY_API ABSPlayerController : public APlayerController, public IBSPlayerKeys
{
	GENERATED_BODY()

public:
	ABSPlayerController();

	virtual void BeginPlay() override;
	/** The server: he goes, and his body still stands. With the accounts service his hero is written now (Net/BSNetRealm.h). */
	virtual void PawnLeavingGame() override;
	/** His own game: the server sends him away and says why ("BSJoin:<code>"; kept for whoever shows it: UBSNetAccount::TakeLastWord). */
	virtual void ClientWasKicked_Implementation(const FText& KickReason) override;

	/**
	 * The engine's controller takes some thirty calls from a client. On a dedicated server only those this game's play needs
	 * are dealt with (the list is in the .cpp); every other is refused here, before its code runs, and so is one a later
	 * engine brings. Online, piece X, 13 Dec 2026: the cheater's client ran a word on the server's console with one of them
	 * (any build but a shipping one does it), stopped the world for every player with another, took another name with a
	 * third, and held the server for eleven seconds with a fourth.
	 */
	virtual void ProcessEvent(UFunction* Function, void* Parms) override;

	/** Where his camera is: a server sends a player what is near it, so it is believed only near his hero
	 *  (UBSNetSettings::CameraReach). GetPlayerViewPoint is what the engine asks as it sends: whatever it was told, and
	 *  wherever the hero has been put since, the eye is the hero's own when the one it has is further than that. */
	virtual void GetPlayerViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;
	virtual void ServerUpdateCamera_Implementation(FVector_NetQuantize CamLoc, int32 CamPitchAndYaw) override;

	virtual void PlayerTick(float DeltaTime) override;
	virtual bool InputKey(const FInputKeyEventArgs& Params) override;
	virtual void SetupInputComponent() override;

	/** Degrees of camera turn for one unit of mouse movement. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "0"))
	float MouseTurnRate = 2.5f;

	/** Degrees a second the hero turns with A and D. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "0"))
	float KeyTurnRate = 190.f;

	/** Degrees a second the camera comes back behind a hero who has moved for a moment with no mouse button held
	 *  (UBSCameraSettings: the moment, and this rate when play begins). 0 never does. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls", meta = (ClampMin = "0"))
	float CameraFollowRate = 110.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls")
	float MinCameraPitch = -80.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls")
	float MaxCameraPitch = 55.f;

	// ---- Click to move: the walk order

	/** The farthest a walk order goes from the hero, centimetres. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkOrderReach = 4000.f;

	/** He has arrived within this of the point (more at speed: a tenth of a second of his way). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkOrderArrive = 40.f;

	/** He walks once he faces the point within this many degrees; before that he turns where he stands. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "1", ClampMax = "90"))
	float WalkOrderFacing = 35.f;

	/** The ground along the order's line may fall at most this much over half a metre; more is a drop and no order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkOrderDrop = 150.f;

	/** Slower than this share of his top speed for WalkOrderStuckSeconds while he walks: something is in his way. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0", ClampMax = "1"))
	float WalkOrderStuckShare = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkOrderStuckSeconds = 0.75f;

	/** The effect played once at the point of an order that was given (Data/effects.json); None: nothing is shown. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move")
	FName WalkOrderMarkRow = TEXT("glide_land");

	/** An order along a way (a click on the map): a place of the way that is not its last counts as passed this near. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRoutePass = 150.f;

	/** On a way he walks while he turns, unless the next place is further than this to a side: then he turns first. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "1", ClampMax = "90"))
	float WalkRouteFacing = 60.f;

	/** On a way the ground is looked for this far ahead of him, further at speed: no ground there within the allowed
	 *  fall (WalkOrderDrop), or deep water, ends the order before he steps there. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRouteAhead = 120.f;

	/** A way's places lie a few metres apart along a road; a longer leg is a straight one over open ground (from him to
	 *  the road, from the road to the place asked for, a place's own link to its road). No leg longer than this, as far
	 *  as an order to a point goes: a longer one runs through whatever stands there (the windmill's 89 m from the
	 *  square's road go through the guild hall), and he goes round a post, not round a house. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRouteOffRoad = 4000.f;

	/** On a way he goes round what stands in it (a notice board, a post, a cart, a person): his body is swept this far
	 *  ahead, further at speed, and where it is stopped he steers to the nearest free side, up to WalkRouteRoundMost
	 *  degrees off (past 90 he walks along a wall, a little away from it), and keeps that side until his own heading
	 *  is free again. A thing he is not round after WalkRouteRoundSeconds (a house's corner, a yard) ends the order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRouteRound = 160.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0", ClampMax = "90"))
	float WalkRouteRoundMost = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRouteRoundSeconds = 2.5f;

	// ---- Click to move: the way round houses (stage 3)

	/** A leg of a way longer than this is no stretch of a road (their places lie a few metres apart): the way a hero can
	 *  walk it is searched cell by cell of the ground (UBSAIPlayerSubsystem::FindPlayerWay), round what stands on it. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRouteSearchLeg = 1200.f;

	/** How many cells of the ground (half a metre each) one such search may look at. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "100"))
	int32 WalkRouteSearchCells = 12000;

	/** And one made as he walks (stopped by a thing: SearchWalkWayAgain): the game stands still for a search's time, and
	 *  the thing is near. 12000 cells are some 140 ms, these some 30. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "100"))
	int32 WalkRouteSearchAgainCells = 2500;

	/** A search that ends as near the place asked for as a hero can get (the place is in a house) is taken when its end
	 *  is this near the place. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRouteSearchNear = 1500.f;

	/** A searched way's places lie along walls and through gates: each is passed this near, not WalkRoutePass. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	float WalkRouteSearchPass = 60.f;

	/** Stopped on a way by a thing he does not get round, the way from where he stands is searched again, so often
	 *  in one order. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Controls|Click to move", meta = (ClampMin = "0"))
	int32 WalkRouteSearchAgain = 3;

	// IBSPlayerKeys: with "Click to move" on, the ground under this point of the picture is where he walks to.
	virtual bool OrderWalkAtScreen(float X, float Y) override;
	// IBSPlayerKeys: a walk order along the places of a way (a click on the map), and what is left of it.
	virtual bool OrderWalkAlong(const TArray<FVector2D>& Points, FString& OutWhy) override;
	virtual void GetWalkRoute(TArray<FVector2D>& Out) const override;

	/** Walk to this point of the world, whatever the switch says. False, with the reason, when the order is refused. */
	bool OrderWalkTo(const FVector& Point, FString* OutWhy = nullptr);

	/** The order is over; Why is a word for the log and for the tests. Nothing happens when there is none. */
	void EndWalkOrder(const TCHAR* Why);

	bool HasWalkOrder() const { return bWalkOrder; }

	/** Test: the player's "Click to move" on (1) or off (0); a test saves nothing. */
	UFUNCTION(Exec)
	void BSClickToMove(int32 On = 1);

	/** Test: a walk order to a point of the world, as a click on that ground gives it. Logs yes, or why it was refused. */
	UFUNCTION(Exec)
	void BSWalkTo(float X, float Y, float Z);

	/** Test: a walk order along a way of one place, this X and Y, as a click on the map gives one (OrderWalkAlong). */
	UFUNCTION(Exec)
	void BSWalkWay(float X, float Y);

	/**
	 * Test: a check of the walk orders. Yes, or an Error line "NO, ...".
	 *   order <0|1>        an order is on now (1) or none is (0)
	 *   given <n>          exactly n orders were given since the game began
	 *   ended <word>       the last order ended with this reason's first word (arrived, hand, way, drive, seat, wing, water, dead, glass, stop, order)
	 *   near <cm>          the hero stands within this of the last order's point
	 *   refused <word>     the last order asked for was refused with this reason's first word (far, steep, sky, water, drop, level, there, state, off)
	 */
	UFUNCTION(Exec)
	void BSWalkExpect(const FString& What, const FString& Value);

	/** Piece L: a public build answers none of this controller's own Exec words (BSTest, BSTeleport, BSSlomo and the rest). */
	virtual bool ProcessConsoleExec(const TCHAR* Cmd, FOutputDevice& Ar, UObject* Executor) override;

	/** Test drive: hold an intent for a time without touching the keys. Forward, right and turn in -1..1. */
	UFUNCTION(Exec)
	virtual void BSDrive(float Forward, float Right, float Turn, float Seconds) override;

	/** Test drive: set the camera's yaw and pitch in degrees. */
	UFUNCTION(Exec)
	void BSLook(float Yaw, float Pitch);

	/** Test drive: end the held intent now. */
	UFUNCTION(Exec)
	void BSStop();

	/** Test drive: jump once. */
	UFUNCTION(Exec)
	void BSJump();

	/** Get on the mount with this id (RidingHorse, ...); with no id, the default mount. */
	UFUNCTION(Exec)
	void BSMount(FName MountId = NAME_None);

	UFUNCTION(Exec)
	void BSDismount();

	/** Print where the hero is and how it moves to the log (LogBrokenSky), for tests. */
	UFUNCTION(Exec)
	void BSWhere();

	/** Print the hero's animation to the log (LogBrokenSky): its class, which one-shot clips are set, what plays now. */
	UFUNCTION(Exec)
	void BSAnim();

	/** Give the player's hero another race and sex, and with them another body: BSBody light_elf f, BSBody orc m.
	 *  A third word gives him a class as well (BSBody orc m cl_mage); the body is the same for every class. Logs the
	 *  mesh it got (LogBrokenSky). */
	UFUNCTION(Exec)
	void BSBody(const FString& Race, const FString& Sex, FName ClassId = NAME_None);

	/** Log every hero in the level (the player's and the AI players') with race, sex, class and the mesh he wears,
	 *  and a last line that counts them: how many wear the body of their race and sex, and how many do not (a fault). */
	UFUNCTION(Exec)
	void BSBodies();

	/**
	 * Log what the player's hero carries and where it sits (LogBrokenSky). With an id, first give him that gear row
	 * (cl_knight, or any +ClassGear= id; the word `class` gives him his class's own again), or a weapon's item id with a look
	 * (+WeaponLooks=, weapons-001: alone, on the sockets of its kind). Drawn: 1 takes the weapons in the
	 * hands, 0 puts them away, left out leaves them. BSGear cl_knight 1, BSGear it_emberwing_blade 1, BSGear class 0, BSGear.
	 */
	UFUNCTION(Exec)
	void BSGear(FName Id = NAME_None, int32 Drawn = -1);

	/**
	 * A test's check of the hero's gear (polish-002). take: how the main piece last changed socket, its first word
	 * (keyed, short, plain, cut or now), and with Clip the clip too (the judge's read of the bow). lean: the piece in the
	 * other hand leans at most Value degrees from upright now (its mesh's longest side; a tall shield laid flat is near
	 * 90). clip: the hero plays this action now (or its Upper cut). fall: the piece in his right hand is turned in the
	 * grip now, as it sits on its socket (a NO with no visible piece there): within a degree of Value degrees, between
	 * "<low>..<high>", within a degree of the turn "<x>,<y>,<z>" (FQuat(X) * FQuat(Y) * FQuat(Z)), or "whole" (his body's
	 * whole turn, FBSHeroBody::FallGrip, which must be more than a degree; pig-fall-001). A value that is not a number is a NO.
	 * death: the sets of the death fix laid on now, "<left arm>,<right arm>,<body>", each a set's name or none
	 * (pig-fall-002, BSDeathFix.h). ground: his lowest joint over the ground under it now, "<low>..<high>" centimetres
	 * (each bone against a line straight down onto the world's static ground; negative under it; pig-fall-002).
	 * Logs "yes" or an error "NO, it is ...".
	 * BSGearExpect take keyed DrawBackLeft, BSGearExpect lean 45, BSGearExpect clip Attack1HShield, BSGearExpect fall whole,
	 * BSGearExpect death none,PigRightMan,PigLiftMan, BSGearExpect ground 2..20, BSGearExpect drop lying 1, BSGearExpect drop held.
	 */
	UFUNCTION(Exec)
	void BSGearExpect(const FString& What, const FString& Value, FName Clip = NAME_None);

	/** Put the hero at a place in the world, centimetres; yaw in degrees (0 looks east, 90 south). The camera follows. */
	UFUNCTION(Exec)
	void BSTeleport(float X, float Y, float Z, float Yaw = 0.f);

	/** Measure frame times for a number of seconds, then log the median, the 95th percentile and the worst (LogBrokenSky). */
	UFUNCTION(Exec)
	void BSPerf(float Seconds = 10.f);

	/** Runs the whole game slower or faster (1 is normal, 0.1 a tenth), for test scripts that take several
	 *  pictures inside one short clip: a picture stalls the game for a frame, and a script's times are game time,
	 *  so at a tenth of the speed that stall costs a tenth of the clip. Logs the rate (LogBrokenSky). */
	UFUNCTION(Exec)
	void BSSlomo(float Rate = 1.f);

	/**
	 * Run a test script: a text file of timed console commands, one per line, `<seconds> <command>`.
	 * Seconds count from the script's start. Besides any console command a line may be
	 * `shot <name>` (a picture with the interface, to Saved/Tests/<name>.png) or `quit`.
	 * Lines starting with # are comments. A relative path is looked up under the project folder.
	 * The game also starts one named on the command line: -BSTest=<file>.
	 */
	UFUNCTION(Exec)
	void BSTest(const FString& File);

	/**
	 * What a running test script waited for has happened (a fight a test's hands were given is over): its clock jumps
	 * to Lead seconds before its next line, so that a line written for the longest fight does not make every fight
	 * take that long. Returns the seconds jumped (0: nothing runs, or the next line is due anyway).
	 */
	virtual float SkipTestWait(float Lead = 1.f) override;

	/**
	 * A part of a running test script has failed and what follows it was written for a hero who got there: the script
	 * goes on at its next line whose command begins with Prefix (Lead seconds before it); the lines between are not
	 * run. False if there is no such line ahead.
	 */
	virtual bool SkipTestTo(const FString& Prefix, float Lead = 1.f) override;

	/**
	 * A running test script's lines due Gap seconds or more from now wait until Done says yes, or Most seconds have
	 * passed and OnGiveUp is called (an online test: the snapshot a line asked for, which a packet sent again can make
	 * seconds late, is taken before the line that changes what it shows). The lines before them run on time. The
	 * holds are looked at before every line, also one a long frame makes due together with the line that asked for
	 * the hold. Each hold is logged.
	 */
	virtual void HoldTestUntil(TFunction<bool()> Done, float Gap, float Most, const FString& What, TFunction<void()> OnGiveUp = nullptr) override;

	/** The whole tick goes on while the game is paused (the photo camera's still time, BSPhotoSubsystem): a test
	 *  script runs on in real seconds and the camera can be turned. The hero himself does not move meanwhile. */
	virtual void SetFullTickWhenPaused(bool bOn) override { bShouldPerformFullTickWhenPaused = bOn; }
	virtual bool GetFullTickWhenPaused() const override { return bShouldPerformFullTickWhenPaused; }

	/** What the mouse does to the camera and to the hero (decision D029): BSPlayCamera.h. The tests' mouse is BSCameraCheats. */
	FBSPlayCamera PlayCamera;

	/** Lets go the keys that nobody holds: BSKeyWatch.h. */
	FBSKeyWatch KeyWatch;

	/** The player's requests to the server in the online game (Net/BSNetPlayerComponent.h). It does nothing in single player. */
	UPROPERTY(VisibleAnywhere, Category = "Online")
	TObjectPtr<UBSNetPlayerComponent> NetPlayer;

	// IBSPlayerKeys: the camera and the rates, for the tests and the cheats of other systems
	virtual FBSPlayCamera& GetPlayCamera() override { return PlayCamera; }
	virtual const FBSPlayCamera& GetPlayCamera() const override { return PlayCamera; }
	virtual float GetKeyTurnRate() const override { return KeyTurnRate; }
	virtual float GetCameraFollowRate() const override { return CameraFollowRate; }
	virtual void SetCameraFollowRate(float Rate) override { CameraFollowRate = Rate; }
	virtual void CancelCameraHold() override { PlayCamera.CancelHold(*this); }
	virtual float GetCameraDegreesACount() const override { return FBSPlayCamera::DegreesACount(*this); }
	virtual void BeginCameraTestDrag(const FVector2f& Degrees, float Seconds) override { PlayCamera.BeginTestDrag(*this, Degrees, Seconds); }
	virtual float GetSteerRate() const override;

private:
	void OnZoomIn();
	void OnZoomOut();
	void OnJumpPressed();
	void OnJumpReleased();
	void OnToggleAutoRun();
	void OnToggleMount();

	UFUNCTION()
	void HandleInventoryReady(UBSInventoryComponent* Inventory);
	UFUNCTION()
	void HandleItemUsed(FName ItemId, int32 Slot);
	TWeakObjectPtr<UBSInventoryComponent> BoundBag;

	bool bAutoRun = false;

	// The walk order (click to move).
	/** This frame of an order: false when it ended. Else OutForward is his step and OutYaw the heading he turns to. */
	bool TickWalkOrder(ACharacter& Hero, IBSHeroPawn& Body, float DeltaTime, float& OutForward, float& OutYaw);
	/** Why he can take no order as he is now (dead, seated, at the spyglass, in the air or the water); empty: he can. */
	FString WalkStateRefusal(const ACharacter& Hero, const IBSHeroPawn& Body) const;
	/** The places of an order along a way, and which of them he walks to now (WalkTo); empty for an order to one point. */
	TArray<FVector2D> WalkRoute;
	int32 WalkRouteNext = 0;
	/** Which of the way's places a search put there (passed at WalkRouteSearchPass). */
	TArray<bool> WalkRouteSearched;
	/** The way a hero can walk from one place to another by the cell search: 1 it reaches To, 2 it ends OutOff cm short
	 *  of it (as near as he can get), 0 none (or no search to ask). OutWay: its places after From. */
	int32 SearchWalkWay(const FVector& From, const FVector2D& To, int32 Cells, TArray<FVector2D>& OutWay, double& OutOff) const;
	/** Stopped on a way: the way from where he stands to the place he walks to (or the one after) is searched and put
	 *  into the way. False: none, or searched too often. */
	bool SearchWalkWayAgain(const ACharacter& Hero);
	int32 WalkSearchedAgain = 0;
	/** How many searches the ways walked so far were given (a test asks). */
	int32 WalkSearches = 0;
	/** The side he goes round a thing in his way by now (-1 left, 1 right, 0 none), kept while the thing is there. */
	int32 WalkRoundSide = 0;
	float WalkRoundSeconds = 0.f;
	/** How often he went round a thing on the ways walked so far (a test asks). */
	int32 WalkRounds = 0;
	bool bWalkOrder = false;
	FVector WalkTo = FVector::ZeroVector;
	float WalkStuckSeconds = 0.f;
	/** The nearest he has been to the point: an order ends when he is plainly past it. */
	double WalkNearest = 0.0;
	int32 WalkOrdersGiven = 0;
	/** Why the last order ended, and why the last one asked for was refused (empty: it was given). */
	FString WalkEnded;
	FString WalkRefused;

	void TickTestScript(float DeltaTime);
	/** Whether a hold keeps back a line due at StepTime, or any hold (bEveryHold: the script's last line); holds that
	 *  are over are taken away, and those past their time given up (HoldTestUntil). */
	bool IsTestHeld(float StepTime, bool bEveryHold = false);

	// The running test script.
	struct FTestStep
	{
		float Time = 0.f;
		FString Command;
	};
	TArray<FTestStep> TestSteps;
	int32 NextTestStep = 0;
	float TestSeconds = 0.f;
	bool bTestRunning = false;
	/** The time of the line being played (a hold it asks for counts from it), or below 0. */
	float StepTimeRunning = -1.f;
	struct FTestHold
	{
		TFunction<bool()> Done;
		float From = 0.f;
		double Until = 0.0;
		double HeldSince = 0.0;
		FString What;
		TFunction<void()> OnGiveUp;
	};
	TArray<FTestHold> TestHolds;

	// Frame time measurement in progress.
	TArray<float> PerfFrames;
	/** The same frames' game thread, render thread and GPU times in ms (BSPerf prints their medians). */
	TArray<float> PerfGame;
	TArray<float> PerfRender;
	TArray<float> PerfGpu;
	float PerfSecondsLeft = 0.f;

	// The test drive's held intent.
	float DriveForward = 0.f;
	float DriveRight = 0.f;
	float DriveTurn = 0.f;
	float DriveSecondsLeft = 0.f;
};
