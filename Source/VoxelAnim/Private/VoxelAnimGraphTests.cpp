// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimAssets.h"
#include "VoxelAnimGraphInstance.h"
#include "VoxelAnimGraphTestInstance.h"
#include "VoxelAnimNode_PlaySequence.h"
#include "VoxelAnimNode_Sink.h"
#include "VoxelAnimNode_StateMachine.h"
#include "VoxelAnimStateMachine.h"
#include "Misc/AutomationTest.h"

#if WITH_DEV_AUTOMATION_TESTS

namespace
{
	UVoxelAnimSequence* MakeTwoFrameSequence()
	{
		UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
		TArray<FVoxelPose> Frames;
		Frames.AddDefaulted(2);
		Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);
		return Sequence;
	}

	/**
	 * Hand-built three-state fixture: Idle (0) -> Walk (1) -> Run (2).
	 *
	 * Each state owns an entry sink linked to its own PlaySequence node, which
	 * mirrors what the Phase 4 compiler will bake into the generated class.
	 */
	struct FVoxelAnimStateMachineFixture
	{
		UVoxelAnimSequence* IdleSequenceAsset = nullptr;
		UVoxelAnimSequence* WalkSequenceAsset = nullptr;
		UVoxelAnimSequence* RunSequenceAsset = nullptr;

		FVoxelAnimNode_PlaySequence IdlePlay;
		FVoxelAnimNode_PlaySequence WalkPlay;
		FVoxelAnimNode_PlaySequence RunPlay;

		FVoxelAnimNode_Sink IdleSink;
		FVoxelAnimNode_Sink WalkSink;
		FVoxelAnimNode_Sink RunSink;

		FVoxelAnimNode_StateMachine Node;

		void Build()
		{
			IdleSequenceAsset = MakeTwoFrameSequence();
			WalkSequenceAsset = MakeTwoFrameSequence();
			RunSequenceAsset = MakeTwoFrameSequence();

			IdlePlay.AnimSequence = IdleSequenceAsset;
			WalkPlay.AnimSequence = WalkSequenceAsset;
			RunPlay.AnimSequence = RunSequenceAsset;

			IdleSink.Result.AnimNode = &IdlePlay;
			WalkSink.Result.AnimNode = &WalkPlay;
			RunSink.Result.AnimNode = &RunPlay;

			AddState(TEXT("Idle"), IdleSink, 0, TEXT("OnEnterIdle"), TEXT("OnExitIdle"));
			AddState(TEXT("Walk"), WalkSink, 1, TEXT("OnEnterWalk"), TEXT("OnExitWalk"));
			AddState(TEXT("Run"), RunSink, 2, TEXT("OnEnterRun"), TEXT("OnExitRun"));

			Node.StateMachine.InitialState = 0;
		}

		void AddState(const TCHAR* Name, FVoxelAnimNode_Sink& Sink, int32 SinkLinkID, const TCHAR* EnterFunction, const TCHAR* ExitFunction)
		{
			FVoxelAnimStateMachineState State;
			State.Name = FName(Name);
			State.EntrySinkLinkID = SinkLinkID;
			State.EntrySink.AnimNode = &Sink;
			State.OnEnterFunctionName = FName(EnterFunction);
			State.OnExitFunctionName = FName(ExitFunction);
			Node.StateMachine.States.Add(State);
		}

		int32 AddTransition(
			int32 Source,
			int32 Target,
			bool bConduit = false,
			FName ConditionFunction = NAME_None,
			bool bHasCondition = false,
			bool bConditionValue = true,
			int32 Priority = 0,
			FName JumpName = NAME_None)
		{
			FVoxelAnimStateMachineTransition Transition;
			Transition.SourceStateIndex = Source;
			Transition.TargetStateIndex = Target;
			Transition.Priority = Priority;
			Transition.bHasCondition = bHasCondition;
			Transition.ConditionValue = bConditionValue;
			Transition.ConditionFunctionName = ConditionFunction;
			Transition.bIsConduit = bConduit;
			Transition.JumpName = JumpName;
			return Node.StateMachine.Transitions.Add(Transition);
		}

		void Initialize(UVoxelAnimGraphInstance* Instance)
		{
			FVoxelAnimNodeInitContext Context;
			Context.Instance = Instance;
			Node.Initialize(Context);
		}

		FVoxelAnimPlaybackData Tick(UVoxelAnimGraphInstance* Instance, float DeltaTime)
		{
			FVoxelAnimNodeUpdateContext Context;
			Context.Instance = Instance;
			Context.DeltaTime = DeltaTime;
			Node.Update(Context);

			FVoxelAnimPlaybackData Data;
			Node.Evaluate(Data);
			return Data;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphPrimaryEntryTest,
	"VoxelAnim.Graph.PlaybackData.PrimaryEntry",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphPrimaryEntryTest::RunTest(const FString& Parameters)
{
	FVoxelAnimPlaybackData Data;

	FVoxelAnimPlaybackEntry& First = Data.Entries.AddDefaulted_GetRef();
	First.PlaybackTime = 0.25f;
	First.Weight = 0.25f;

	FVoxelAnimPlaybackEntry& Second = Data.Entries.AddDefaulted_GetRef();
	Second.PlaybackTime = 0.75f;
	Second.Weight = 0.75f;

	const FVoxelAnimPlaybackEntry* Primary = Data.GetPrimaryEntry();
	TestNotNull(TEXT("Playback data returns a primary entry"), Primary);
	if (Primary)
	{
		TestEqual(TEXT("The primary entry is the one with the highest weight"), Primary->PlaybackTime, 0.75f);
	}

	Data.Reset();
	TestNull(TEXT("Empty playback data has no primary entry"), Data.GetPrimaryEntry());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphUpdateContextWeightTest,
	"VoxelAnim.Graph.UpdateContext.FractionalWeight",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphUpdateContextWeightTest::RunTest(const FString& Parameters)
{
	FVoxelAnimNodeUpdateContext Context;
	Context.Weight = 0.8f;

	const FVoxelAnimNodeUpdateContext FractionalContext = Context.FractionalWeight(0.5f);
	TestTrue(TEXT("Fractional context scales the effective weight"),
		FMath::IsNearlyEqual(FractionalContext.Weight, 0.4f));
	TestTrue(TEXT("Creating a fractional context leaves its source unchanged"),
		FMath::IsNearlyEqual(Context.Weight, 0.8f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphPlaySequenceAdvancesTest,
	"VoxelAnim.Graph.PlaySequence.AdvancesTime",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphPlaySequenceAdvancesTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = MakeTwoFrameSequence();

	FVoxelAnimNode_PlaySequence Node;
	Node.AnimSequence = Sequence;
	Node.bLoopAnimation = false;
	Node.PlayRate = 1.0f;

	FVoxelAnimNodeInitContext InitContext;
	Node.Initialize(InitContext);

	FVoxelAnimNodeUpdateContext UpdateContext;
	UpdateContext.DeltaTime = 0.25f;
	Node.Update(UpdateContext);

	FVoxelAnimPlaybackData Data;
	Node.Evaluate(Data);

	TestEqual(TEXT("A playing node produces one playback entry"), Data.Entries.Num(), 1);
	const FVoxelAnimPlaybackEntry* Entry = Data.GetPrimaryEntry();
	TestNotNull(TEXT("The playback entry is available"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("The entry references the node sequence"), Entry->Sequence.Get(), Sequence);
		TestTrue(TEXT("Playback time advances by DeltaTime * PlayRate"),
			FMath::IsNearlyEqual(Entry->PlaybackTime, 0.25f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphPlaySequenceLoopsTest,
	"VoxelAnim.Graph.PlaySequence.Loops",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphPlaySequenceLoopsTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = MakeTwoFrameSequence();

	FVoxelAnimNode_PlaySequence Node;
	Node.AnimSequence = Sequence;
	Node.bLoopAnimation = true;
	Node.PlayRate = 1.0f;

	FVoxelAnimNodeInitContext InitContext;
	Node.Initialize(InitContext);

	FVoxelAnimNodeUpdateContext UpdateContext;
	UpdateContext.DeltaTime = 0.75f;
	Node.Update(UpdateContext);
	UpdateContext.DeltaTime = 0.5f;
	Node.Update(UpdateContext);

	FVoxelAnimPlaybackData Data;
	Node.Evaluate(Data);

	const FVoxelAnimPlaybackEntry* Entry = Data.GetPrimaryEntry();
	TestNotNull(TEXT("Looping playback produces an entry"), Entry);
	if (Entry)
	{
		TestTrue(TEXT("Looping playback wraps within the sequence duration"),
			FMath::IsNearlyEqual(Entry->PlaybackTime, 0.25f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphPlaySequenceClampsTest,
	"VoxelAnim.Graph.PlaySequence.ClampsWhenNotLooping",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphPlaySequenceClampsTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = MakeTwoFrameSequence();

	FVoxelAnimNode_PlaySequence Node;
	Node.AnimSequence = Sequence;
	Node.bLoopAnimation = false;
	Node.PlayRate = 1.0f;

	FVoxelAnimNodeInitContext InitContext;
	Node.Initialize(InitContext);

	FVoxelAnimNodeUpdateContext UpdateContext;
	UpdateContext.DeltaTime = 2.0f;
	Node.Update(UpdateContext);

	FVoxelAnimPlaybackData Data;
	Node.Evaluate(Data);

	const FVoxelAnimPlaybackEntry* Entry = Data.GetPrimaryEntry();
	TestNotNull(TEXT("Non-looping playback produces an entry"), Entry);
	if (Entry)
	{
		TestTrue(TEXT("Non-looping playback stops at the sequence duration"),
			FMath::IsNearlyEqual(Entry->PlaybackTime, Sequence->GetTotalDuration()));
		TestFalse(TEXT("The entry reports that it is not looping"), Entry->bLooping);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphPlaySequenceDefaultTest,
	"VoxelAnim.Graph.PlaySequence.UsesInstanceDefaultSequence",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphPlaySequenceDefaultTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = MakeTwoFrameSequence();
	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>();
	Instance->DefaultSequence = Sequence;
	Instance->bDefaultLoop = false;
	Instance->DefaultPlayRate = 2.0f;

	FVoxelAnimNode_PlaySequence Node;
	TestNull(TEXT("The node starts without an explicit sequence"), Node.AnimSequence.Get());

	FVoxelAnimNodeInitContext InitContext;
	InitContext.Instance = Instance;
	Node.Initialize(InitContext);

	FVoxelAnimNodeUpdateContext UpdateContext;
	UpdateContext.Instance = Instance;
	UpdateContext.DeltaTime = 0.25f;
	Node.Update(UpdateContext);

	FVoxelAnimPlaybackData Data;
	Node.Evaluate(Data);

	const FVoxelAnimPlaybackEntry* Entry = Data.GetPrimaryEntry();
	TestNotNull(TEXT("Fallback playback produces an entry"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("The node falls back to the instance default sequence"),
			Entry->Sequence.Get(), Sequence);
		TestTrue(TEXT("The instance default play rate is used"),
			FMath::IsNearlyEqual(Entry->PlaybackTime, 0.5f));
		TestFalse(TEXT("The instance default loop flag is used"), Entry->bLooping);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineTest,
	"VoxelAnim.Graph.StateMachine.SingleState",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachine StateMachine;
	FVoxelAnimStateMachineState State;
	State.Name = FName(TEXT("Idle"));
	State.EntrySinkLinkID = 0;
	StateMachine.States.Add(State);

	FVoxelAnimNode_StateMachine Node;
	Node.StateMachine = StateMachine;
	Node.CurrentStateIndex = StateMachine.InitialState;

	TestEqual(TEXT("The state machine holds the declared state"), StateMachine.States.Num(), 1);
	TestEqual(TEXT("A state machine without transitions declares no transitions"), StateMachine.Transitions.Num(), 0);
	TestEqual(TEXT("The state machine defaults its initial state to the first state"), StateMachine.InitialState, 0);
	TestEqual(TEXT("The state machine node tracks the current state index"), Node.CurrentStateIndex, 0);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineInitialStateTest,
	"VoxelAnim.Graph.StateMachine.InitialState",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineInitialStateTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);

	const FVoxelAnimPlaybackData Data = Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("The machine starts in its initial state"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Idle")));
	TestEqual(TEXT("Entering the initial state dispatches its entry callback"), Instance->EnterIdleCount, 1);
	TestEqual(TEXT("The initial state is not exited"), Instance->ExitIdleCount, 0);

	TestEqual(TEXT("The state machine produces a single active entry"), Data.Entries.Num(), 1);
	const FVoxelAnimPlaybackEntry* Entry = Data.GetPrimaryEntry();
	TestNotNull(TEXT("The initial state produces a playback entry"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("The initial state evaluates its own sink"),
			Entry->Sequence.Get(), Fixture.IdleSequenceAsset);
		TestEqual(TEXT("The active entry has weight 1"), Entry->Weight, 1.0f);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineConstantTransitionTest,
	"VoxelAnim.Graph.StateMachine.ConstantTransition",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineConstantTransitionTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 2, false, NAME_None, true, true);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);

	const FVoxelAnimPlaybackData Data = Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("A satisfied constant transition switches state"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Run")));
	TestEqual(TEXT("Leaving the source state dispatches its exit callback"), Instance->ExitIdleCount, 1);
	TestEqual(TEXT("Entering the target state dispatches its entry callback"), Instance->EnterRunCount, 1);
	TestEqual(TEXT("The transition is recorded once"), Fixture.Node.GetTransitionHistory().Num(), 1);
	if (Fixture.Node.GetTransitionHistory().Num() == 1)
	{
		TestEqual(TEXT("The debug history records source and target"),
			Fixture.Node.GetTransitionHistory()[0].ToString(), FString(TEXT("Idle->Run")));
	}

	const FVoxelAnimPlaybackEntry* Entry = Data.GetPrimaryEntry();
	TestNotNull(TEXT("The target state produces a playback entry"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("The target state's own sink is evaluated"),
			Entry->Sequence.Get(), Fixture.RunSequenceAsset);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachinePriorityTest,
	"VoxelAnim.Graph.StateMachine.Priority",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachinePriorityTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 1, false, NAME_None, true, true, 10);
	Fixture.AddTransition(0, 2, false, NAME_None, true, true, 0);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);
	Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("The lower priority value wins"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Run")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineTieBreakTest,
	"VoxelAnim.Graph.StateMachine.StableTieBreak",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineTieBreakTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 1, false, NAME_None, true, true, 0);
	Fixture.AddTransition(0, 2, false, NAME_None, true, true, 0);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);
	Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("Equal priority keeps declaration order"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Walk")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineDynamicConditionTest,
	"VoxelAnim.Graph.StateMachine.DynamicCondition",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineDynamicConditionTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 2, false, FName(TEXT("ShouldTransition")));

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Instance->bCondition = false;
	Fixture.Initialize(Instance);

	Fixture.Tick(Instance, 0.25f);
	TestEqual(TEXT("An unsatisfied dynamic condition keeps the current state"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Idle")));

	TestEqual(TEXT("The dynamic condition receives the source state context"),
		Instance->LastConditionStateIndex, 0);
	TestTrue(TEXT("The dynamic condition receives the source state frame time"),
		FMath::IsNearlyEqual(Instance->LastConditionStateTime, 0.25f));

	Instance->bCondition = true;
	Fixture.Tick(Instance, 0.25f);
	TestEqual(TEXT("A satisfied dynamic condition switches state"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Run")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineEntrySinkBindingTest,
	"VoxelAnim.Graph.StateMachine.EntrySinkBinding",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineEntrySinkBindingTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 1, false, NAME_None, true, true);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	FVoxelAnimNodeInitContext Context;
	Context.Instance = Instance;
	Fixture.Initialize(Instance);
	Fixture.Tick(Instance, 0.25f);

	// The entered state's sink is bound through its baked EntrySinkLinkID.
	TestEqual(TEXT("The entered state's sink is bound to its entry link"),
		Fixture.Node.StateMachine.States[1].EntrySink.LinkID, 1);

	// An invalid state index must not change the active state.
	Fixture.Node.EnterState(99, Context);
	TestEqual(TEXT("An invalid state index is a no-op"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Walk")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineJumpTest,
	"VoxelAnim.Graph.StateMachine.Jump",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineJumpTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, INDEX_NONE, false, NAME_None, true, true, 0, FName(TEXT("Run")));

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);
	Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("A jump resolves its target by state name"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Run")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineCallbacksTest,
	"VoxelAnim.Graph.StateMachine.EntryExitCallbacks",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineCallbacksTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 1, false, NAME_None, true, true);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);
	Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("The callback log records entry, exit and entry in order"), Instance->CallbackLog.Num(), 3);
	if (Instance->CallbackLog.Num() == 3)
	{
		TestEqual(TEXT("The initial entry callback runs first"), Instance->CallbackLog[0], FString(TEXT("EnterIdle")));
		TestEqual(TEXT("The exit callback runs before the target entry callback"), Instance->CallbackLog[1], FString(TEXT("ExitIdle")));
		TestEqual(TEXT("The target entry callback runs last"), Instance->CallbackLog[2], FString(TEXT("EnterWalk")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineTimeResetTest,
	"VoxelAnim.Graph.StateMachine.TimeResetOnEntry",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineTimeResetTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 2, false, NAME_None, true, true);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);

	// Advance the source state, then transition: the target must restart at frame 0.
	const FVoxelAnimPlaybackData TransitionData = Fixture.Tick(Instance, 0.75f);
	const FVoxelAnimPlaybackEntry* TransitionEntry = TransitionData.GetPrimaryEntry();
	TestNotNull(TEXT("The transition tick produces an entry"), TransitionEntry);
	if (TransitionEntry)
	{
		TestEqual(TEXT("The target state starts at frame 0"), TransitionEntry->PlaybackTime, 0.0f);
	}

	const FVoxelAnimPlaybackData NextData = Fixture.Tick(Instance, 0.25f);
	const FVoxelAnimPlaybackEntry* NextEntry = NextData.GetPrimaryEntry();
	TestNotNull(TEXT("The following tick produces an entry"), NextEntry);
	if (NextEntry)
	{
		TestTrue(TEXT("The target state advances normally after its entry tick"),
			FMath::IsNearlyEqual(NextEntry->PlaybackTime, 0.25f));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineConduitChainTest,
	"VoxelAnim.Graph.StateMachine.ConduitChain",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineConduitChainTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 1, true);
	Fixture.AddTransition(1, 2, true);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);
	const FVoxelAnimPlaybackData Data = Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("A conduit chain reaches the final state in one evaluation"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Run")));
	TestEqual(TEXT("Both conduit transitions are recorded"), Fixture.Node.GetTransitionHistory().Num(), 2);

	const FVoxelAnimPlaybackEntry* Entry = Data.GetPrimaryEntry();
	TestNotNull(TEXT("The final state produces a playback entry"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("The final state's sink is evaluated"),
			Entry->Sequence.Get(), Fixture.RunSequenceAsset);
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineConduitCycleTest,
	"VoxelAnim.Graph.StateMachine.ConduitCyclePrevention",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineConduitCycleTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 2, true);
	Fixture.AddTransition(2, 0, true);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);

	// The test returning at all proves the closed conduit cycle did not hang.
	const FVoxelAnimPlaybackData Data = Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("A closed conduit cycle takes each transition at most once"),
		Fixture.Node.GetTransitionHistory().Num(), 2);
	TestEqual(TEXT("The cycle terminates back in the initial state"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Idle")));
	TestNotNull(TEXT("The terminating state still produces playback"), Data.GetPrimaryEntry());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineMultipleTransitionsTest,
	"VoxelAnim.Graph.StateMachine.MultipleTransitionsSameTick",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineMultipleTransitionsTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 1, false);
	Fixture.AddTransition(1, 2, true);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);
	Fixture.Tick(Instance, 0.25f);

	TestEqual(TEXT("A normal transition followed by a conduit reaches the final state"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Run")));
	TestEqual(TEXT("Both transitions happen in the same tick"),
		Fixture.Node.GetTransitionHistory().Num(), 2);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphStateMachineNormalChainTest,
	"VoxelAnim.Graph.StateMachine.NormalTransitionOncePerTick",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphStateMachineNormalChainTest::RunTest(const FString& Parameters)
{
	FVoxelAnimStateMachineFixture Fixture;
	Fixture.Build();
	Fixture.AddTransition(0, 1, false);
	Fixture.AddTransition(1, 2, false);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Fixture.Initialize(Instance);

	Fixture.Tick(Instance, 0.25f);
	TestEqual(TEXT("The first tick takes only the first normal transition"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Walk")));

	Fixture.Tick(Instance, 0.25f);
	TestEqual(TEXT("The next tick takes the following normal transition"),
		Fixture.Node.GetCurrentStateName().ToString(), FString(TEXT("Run")));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphPlayerPrimarySelectionTest,
	"VoxelAnim.Graph.Player.PrimarySelection",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphPlayerPrimarySelectionTest::RunTest(const FString& Parameters)
{
	FVoxelAnimPlayer Player;
	UVoxelAnimSequence* SequenceA = MakeTwoFrameSequence();
	UVoxelAnimSequence* SequenceB = MakeTwoFrameSequence();

	FVoxelAnimPlaybackData Data;
	FVoxelAnimPlaybackEntry& First = Data.Entries.AddDefaulted_GetRef();
	First.Sequence = SequenceA;
	First.PlaybackTime = 0.25f;
	First.Weight = 0.25f;
	First.bLooping = true;

	FVoxelAnimPlaybackEntry& Second = Data.Entries.AddDefaulted_GetRef();
	Second.Sequence = SequenceB;
	Second.PlaybackTime = 0.75f;
	Second.Weight = 0.75f;
	Second.bLooping = false;

	Player.SetPlaybackData(Data);

	const FVoxelAnimPlaybackEntry* Primary = Player.GetPrimaryEntry();
	TestNotNull(TEXT("The player returns a primary entry"), Primary);
	if (Primary)
	{
		TestEqual(TEXT("The primary entry is the highest weight"), Primary->Weight, 0.75f);
		TestEqual(TEXT("The primary entry references the highest weight sequence"),
			Primary->Sequence.Get(), SequenceB);
		TestEqual(TEXT("The primary entry keeps its own playback time"), Primary->PlaybackTime, 0.75f);
		TestFalse(TEXT("The primary entry keeps its own looping flag"), Primary->bLooping);
	}

	const FVoxelAnimDataSource* DataSource = nullptr;
	const FVoxelPose* Pose = Player.GetCurrentPose(DataSource);
	TestNotNull(TEXT("The player resolved a pose for the primary entry"), Pose);
	TestNotNull(TEXT("The player resolved a voxel data source for the primary entry"), DataSource);

	TestEqual(TEXT("The player frame index follows the primary entry"),
		Player.GetCurrentFrameIndex(), SequenceB->GetFrameIndexAtTime(0.75f));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphSequenceEventDispatchTest,
	"VoxelAnim.Graph.Player.SequenceEventDispatch",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphSequenceEventDispatchTest::RunTest(const FString& Parameters)
{
	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Instance->bHandleEvent = true;

	TestFalse(TEXT("An unknown sequence event does not handle"),
		Instance->HandleSequenceEvent(FName(TEXT("NoSuchEvent")), 0.25f));

	TestTrue(TEXT("A registered sequence event handles the dispatch"),
		Instance->HandleSequenceEvent(FName(TEXT("OnAttack")), 0.25f));
	TestTrue(TEXT("The sequence event received the playback time context"),
		FMath::IsNearlyEqual(Instance->LastEventPlaybackTime, 0.25f));

	Instance->bHandleEvent = false;
	TestFalse(TEXT("A sequence event whose handler declines returns false"),
		Instance->HandleSequenceEvent(FName(TEXT("OnAttack")), 0.25f));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphSequenceNotifyDispatchTest,
	"VoxelAnim.Graph.Player.SequenceNotifyDispatch",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphSequenceNotifyDispatchTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	FVoxelSequenceNotify Notify;
	Notify.Time = 0.5f;
	Notify.NotifyName = FName(TEXT("OnAttack"));
	Sequence->Notifies.Add(Notify);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Instance->bHandleEvent = true;

	FVoxelAnimPlaybackData Data;
	FVoxelAnimPlaybackEntry& Entry = Data.Entries.AddDefaulted_GetRef();
	Entry.Sequence = Sequence;
	Entry.PlaybackTime = 0.75f;
	Entry.Weight = 1.0f;
	Entry.bLooping = true;

	Instance->DispatchSequenceEvents(Data);
	TestEqual(TEXT("The sequence notify fired when its time was reached"), Instance->EventCount, 1);
	TestTrue(TEXT("The sequence notify received its own time context"),
		FMath::IsNearlyEqual(Instance->LastEventPlaybackTime, 0.5f));

	Instance->DispatchSequenceEvents(Data);
	TestEqual(TEXT("The sequence notify does not refire while playback time is unchanged"), Instance->EventCount, 1);

	// Loop wrap: playback goes back before the notify time, then crosses it again.
	Entry.PlaybackTime = 0.25f;
	Instance->DispatchSequenceEvents(Data);
	TestEqual(TEXT("The sequence notify does not refire before its time on the wrapped pass"), Instance->EventCount, 1);

	Entry.PlaybackTime = 0.75f;
	Instance->DispatchSequenceEvents(Data);
	TestEqual(TEXT("The sequence notify refires after the loop wrap"), Instance->EventCount, 2);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphSequenceNotifyReverseDispatchTest,
	"VoxelAnim.Graph.Player.SequenceNotifyReverseDispatch",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphSequenceNotifyReverseDispatchTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	FVoxelSequenceNotify Notify;
	Notify.Time = 0.5f;
	Notify.NotifyName = FName(TEXT("OnAttack"));
	Sequence->Notifies.Add(Notify);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Instance->bHandleEvent = true;

	FVoxelAnimPlaybackData Data;
	FVoxelAnimPlaybackEntry& Entry = Data.Entries.AddDefaulted_GetRef();
	Entry.Sequence = Sequence;
	Entry.PlaybackTime = 0.75f;
	Entry.Weight = 1.0f;
	Entry.bLooping = false;

	Instance->DispatchSequenceEvents(Data);
	TestEqual(TEXT("The sequence notify fires for the first reverse window"), Instance->EventCount, 1);

	Instance->DispatchSequenceEvents(Data);
	TestEqual(TEXT("The sequence notify does not refire without playback movement"), Instance->EventCount, 1);

	// Reverse playback crosses the notify time downwards.
	Entry.PlaybackTime = 0.25f;
	Instance->DispatchSequenceEvents(Data);
	TestEqual(TEXT("The sequence notify fires when reverse playback crosses its time"), Instance->EventCount, 2);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphDurationNotifiesTest,
	"VoxelAnim.Graph.Player.DurationNotifies",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphDurationNotifiesTest::RunTest(const FString& Parameters)
{
	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>();
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelAnimGraphTestInstance* Instance = NewObject<UVoxelAnimGraphTestInstance>();
	Instance->bHandleEvent = true;

	FVoxelAnimPlaybackData Data;
	FVoxelAnimPlaybackEntry& Entry = Data.Entries.AddDefaulted_GetRef();
	Entry.Sequence = Sequence;
	Entry.PlaybackTime = 0.75f;
	Entry.Weight = 1.0f;
	Entry.bLooping = false;

	Instance->DispatchDurationEvents(Data);
	TestEqual(TEXT("The duration notify Begin fired once on sequence start"), Instance->BeginCount, 1);
	TestEqual(TEXT("The duration notify Tick fired for the first playing frame"), Instance->TickCount, 1);
	TestEqual(TEXT("The duration notify End did not fire before the sequence end"), Instance->EndCount, 0);

	Instance->DispatchDurationEvents(Data);
	TestEqual(TEXT("The duration notify Tick did not refire without playback movement"), Instance->TickCount, 1);

	Entry.PlaybackTime = Sequence->GetTotalDuration();
	Instance->DispatchDurationEvents(Data);
	TestEqual(TEXT("The duration notify End fired when playback reached the end"), Instance->EndCount, 1);

	// A looping sequence never reaches its end through the duration End event.
	UVoxelAnimGraphTestInstance* LoopInstance = NewObject<UVoxelAnimGraphTestInstance>();
	LoopInstance->bHandleEvent = true;
	FVoxelAnimPlaybackData LoopData;
	FVoxelAnimPlaybackEntry& LoopEntry = LoopData.Entries.AddDefaulted_GetRef();
	LoopEntry.Sequence = Sequence;
	LoopEntry.PlaybackTime = 0.75f;
	LoopEntry.Weight = 1.0f;
	LoopEntry.bLooping = true;
	LoopInstance->DispatchDurationEvents(LoopData);
	TestEqual(TEXT("The duration notify End did not fire for a looping sequence"), LoopInstance->EndCount, 0);
	TestEqual(TEXT("The duration notify Begin fired for the looping sequence"), LoopInstance->BeginCount, 1);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphPlaybackDataExposureTest,
	"VoxelAnim.Graph.Player.PlaybackData",
	EAutomationTestFlags_ApplicationContextMask | EAutomationTestFlags::ProductFilter)

bool FVoxelAnimGraphPlaybackDataExposureTest::RunTest(const FString& Parameters)
{
	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>();
	FVoxelAnimPlaybackData Data;
	FVoxelAnimPlaybackEntry& Entry = Data.Entries.AddDefaulted_GetRef();
	Entry.PlaybackTime = 0.5f;
	Entry.Weight = 0.25f;
	Entry.bLooping = true;
	Instance->SetPlaybackData(Data);

	const FVoxelAnimPlaybackData& Exposed = Instance->GetPlaybackData();
	TestTrue(TEXT("The instance exposes its playback data"), Exposed.IsValid());
	if (Exposed.IsValid())
	{
		const FVoxelAnimPlaybackEntry* Primary = Exposed.GetPrimaryEntry();
		TestNotNull(TEXT("The exposed playback data has a primary entry"), Primary);
		if (Primary)
		{
			TestEqual(TEXT("The exposed playback data selects the primary entry"), Primary->Weight, 0.25f);
			TestEqual(TEXT("The exposed playback data keeps the playback time"), Primary->PlaybackTime, 0.5f);
		}
	}

	return true;
}

#endif
