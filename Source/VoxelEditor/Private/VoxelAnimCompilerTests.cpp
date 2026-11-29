// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimAssets.h"
#include "VoxelAnimBlueprint.h"
#include "VoxelAnimBlueprintFactory.h"
#include "VoxelAnimCompilerTestInstance.h"
#include "VoxelAnimGeneratedClass.h"
#include "VoxelAnimGraph.h"
#include "VoxelAnimGraphInstance.h"
#include "VoxelAnimGraphNode_PlaySequence.h"
#include "VoxelAnimGraphNode_Sink.h"
#include "VoxelAnimGraphNode_StateMachine.h"
#include "VoxelAnimStateMachineGraph.h"
#include "VoxelAnimStateMachineGraphNode_Entry.h"
#include "VoxelAnimStateMachineGraphSchema.h"
#include "VoxelAnimNode_PlaySequence.h"
#include "VoxelAnimNode_Sink.h"
#include "VoxelAnimNode_StateMachine.h"
#include "VoxelAnimStateMachine.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "EdGraphSchema_K2.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/AutomationTest.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"
#include "PackageTools.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/IAssetRegistry.h"
#include "UObject/SavePackage.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileTest,
	"VoxelAnim.Graph.Compile.Linear",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompile_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint)
	{
		return false;
	}

	TestNotNull(TEXT("The factory creates the animation graph"), Blueprint->AnimationGraph.Get());
	if (!Blueprint->AnimationGraph)
	{
		return false;
	}

	TestEqual(TEXT("The default graph has a Sink and a PlaySequence node"),
		Blueprint->AnimationGraph->Nodes.Num(), 2);

	UVoxelAnimGraphNode_Sink* SourceSink = nullptr;
	for (UEdGraphNode* GraphNode : Blueprint->AnimationGraph->Nodes)
	{
		SourceSink = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
		if (SourceSink)
		{
			break;
		}
	}

	TestNotNull(TEXT("The default graph contains a sink node"), SourceSink);
	if (!SourceSink)
	{
		return false;
	}

	UEdGraphPin* SinkInputPin = SourceSink->GetInputPin();
	TestNotNull(TEXT("The sink exposes an input pin"), SinkInputPin);
	if (!SinkInputPin)
	{
		return false;
	}

	TestEqual(TEXT("The sink input pin is linked to the PlaySequence node"),
		SinkInputPin->LinkedTo.Num(), 1);
	if (SinkInputPin->LinkedTo.Num() != 1)
	{
		return false;
	}

	TestTrue(TEXT("The linked pin belongs to a PlaySequence node"),
		Cast<UVoxelAnimGraphNode_PlaySequence>(SinkInputPin->LinkedTo[0]->GetOwningNode()) != nullptr);

	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("Compilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	TestEqual(TEXT("Both runtime nodes are baked into the generated class"),
		GeneratedClass->GetAnimNodeProperties().Num(), 2);

	UObject* DefaultObject = GeneratedClass->GetDefaultObject();
	FVoxelAnimNode_Sink* Sink = GeneratedClass->GetRootNode(DefaultObject);
	TestNotNull(TEXT("The generated class exposes its root sink"), Sink);
	if (!Sink)
	{
		return false;
	}

	TestTrue(TEXT("The sink has a valid pose link"), Sink->Result.LinkID != INDEX_NONE);
	TestTrue(TEXT("The sink link points at a valid node property"),
		GeneratedClass->GetAnimNodeProperties().IsValidIndex(Sink->Result.LinkID));
	TestTrue(TEXT("The sink link records its source node"), Sink->Result.SourceLinkID != INDEX_NONE);
	TestTrue(TEXT("The source ID resolves back to the sink node"),
		GeneratedClass->GetAnimNodeByLinkID(DefaultObject, Sink->Result.SourceLinkID)
			== static_cast<FVoxelAnimNode_Base*>(Sink));
	if (!GeneratedClass->GetAnimNodeProperties().IsValidIndex(Sink->Result.LinkID))
	{
		return false;
	}

	TestTrue(TEXT("The sink is linked to the PlaySequence node"),
		GeneratedClass->GetAnimNodeProperties()[Sink->Result.LinkID]->Struct
			== FVoxelAnimNode_PlaySequence::StaticStruct());

	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>(Package);
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelAnimGraphInstance* ClassDefaultInstance = Cast<UVoxelAnimGraphInstance>(DefaultObject);
	TestNotNull(TEXT("The generated class default object is a graph instance"), ClassDefaultInstance);
	if (!ClassDefaultInstance)
	{
		return false;
	}

	ClassDefaultInstance->DefaultSequence = Sequence;
	ClassDefaultInstance->bDefaultLoop = false;
	ClassDefaultInstance->DefaultPlayRate = 1.0f;

	// The CDO was changed after compilation. Refresh the list of inherited
	// native properties that UBlueprintGeneratedClass copies to instances.
	GeneratedClass->UpdateCustomPropertyListForPostConstruction();

	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>(
		GetTransientPackage(),
		GeneratedClass);
	TestNotNull(TEXT("A runtime graph instance can be created"), Instance);
	if (!Instance)
	{
		return false;
	}

	Instance->Initialize(nullptr);
	Instance->TickAnimation(0.25f);

	const FVoxelAnimPlaybackEntry* Entry = Instance->GetPrimaryPlaybackEntry();
	TestNotNull(TEXT("Evaluating the compiled graph produces playback data"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("The graph uses the instance default sequence"), Entry->Sequence.Get(), Sequence);
		TestTrue(TEXT("The graph advances the playback time"),
			FMath::IsNearlyEqual(Entry->PlaybackTime, 0.25f));
	}

	const FVoxelPose* Pose = nullptr;
	const FVoxelAnimDataSource* Data = nullptr;
	TestTrue(TEXT("The graph resolves a renderable pose"), Instance->GetCurrentPose(Pose, Data));
	TestNotNull(TEXT("The resolved pose is valid"), Pose);
	TestNotNull(TEXT("The resolved pose has animation data"), Data);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompilePlaySequenceSettingsTest,
	"VoxelAnim.Graph.Compile.PlaySequenceSettings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompilePlaySequenceSettingsTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphPlaySequence_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestPlaySequenceAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		AddError(TEXT("The factory creates a Voxel Animation Blueprint with an animation graph."));
		return false;
	}

	UVoxelAnimGraphNode_PlaySequence* PlayNode = nullptr;
	for (UEdGraphNode* GraphNode : Blueprint->AnimationGraph->Nodes)
	{
		PlayNode = Cast<UVoxelAnimGraphNode_PlaySequence>(GraphNode);
		if (PlayNode)
		{
			break;
		}
	}
	if (!PlayNode)
	{
		AddError(TEXT("The default animation graph contains a Play Sequence node."));
		return false;
	}

	UVoxelAnimSequence* Sequence = NewObject<UVoxelAnimSequence>(Package);
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	Sequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	PlayNode->Sequence = Sequence;
	PlayNode->bLoop = false;
	PlayNode->PlayRate = 2.0f;
	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	if (!GeneratedClass)
	{
		AddError(TEXT("Compilation generates a VoxelAnimGeneratedClass."));
		return false;
	}

	UObject* DefaultObject = GeneratedClass->GetDefaultObject();
	FVoxelAnimNode_PlaySequence* BakedPlayNode = nullptr;
	for (FStructProperty* Property : GeneratedClass->GetAnimNodeProperties())
	{
		if (Property && Property->Struct == FVoxelAnimNode_PlaySequence::StaticStruct())
		{
			BakedPlayNode = Property->ContainerPtrToValuePtr<FVoxelAnimNode_PlaySequence>(DefaultObject);
			break;
		}
	}

	TestNotNull(TEXT("The generated class contains the compiled Play Sequence node"), BakedPlayNode);
	if (!BakedPlayNode)
	{
		return false;
	}

	TestEqual(TEXT("The graph node's sequence is copied into runtime data"), BakedPlayNode->AnimSequence.Get(), Sequence);
	TestFalse(TEXT("The graph node's loop setting is copied into runtime data"), BakedPlayNode->bLoopAnimation);
	TestEqual(TEXT("The graph node's play rate is copied into runtime data"), BakedPlayNode->PlayRate, 2.0f);

	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>(GetTransientPackage(), GeneratedClass);
	TestNotNull(TEXT("A runtime graph instance can be created"), Instance);
	if (!Instance)
	{
		return false;
	}

	Instance->Initialize(nullptr);
	Instance->TickAnimation(0.25f);

	const FVoxelAnimPlaybackEntry* Entry = Instance->GetPrimaryPlaybackEntry();
	TestNotNull(TEXT("The compiled Play Sequence node produces playback data"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("Runtime playback uses the sequence selected in the editor"), Entry->Sequence.Get(), Sequence);
		TestFalse(TEXT("Runtime playback preserves the non-looping setting"), Entry->bLooping);
		TestTrue(TEXT("Runtime playback uses the selected play rate"),
			FMath::IsNearlyEqual(Entry->PlaybackTime, 0.5f));
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileStateMachineConstantTest,
	"VoxelAnim.Graph.Compile.StateMachineConstant",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileStateMachineConstantTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSM_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestStateMachineAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	UEdGraph* Graph = Blueprint->AnimationGraph;

	UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
	UVoxelAnimGraphNode_PlaySequence* IdleContent = nullptr;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		if (!SinkNode)
		{
			SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
		}

		if (!IdleContent)
		{
			IdleContent = Cast<UVoxelAnimGraphNode_PlaySequence>(GraphNode);
		}
	}

	TestNotNull(TEXT("The default graph contains a sink node"), SinkNode);
	TestNotNull(TEXT("The default graph contains a PlaySequence node"), IdleContent);
	if (!SinkNode || !IdleContent || !SinkNode->GetInputPin() || !IdleContent->GetOutputPin())
	{
		return false;
	}

	// Second state content: the Walk state plays its own sequence.
	FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> WalkCreator(*Graph);
	UVoxelAnimGraphNode_PlaySequence* WalkContent = WalkCreator.CreateNode();
	WalkContent->NodePosX = -200;
	WalkContent->NodePosY = 180;
	WalkCreator.Finalize();

	FGraphNodeCreator<UVoxelAnimGraphNode_StateMachine> StateMachineCreator(*Graph);
	UVoxelAnimGraphNode_StateMachine* StateMachineNode = StateMachineCreator.CreateNode();
	StateMachineNode->NodePosX = 80;
	StateMachineNode->NodePosY = 0;
	StateMachineCreator.Finalize();

	FVoxelAnimStateMachine& Machine = StateMachineNode->AnimNode.StateMachine;
	Machine.InitialState = 0;

	FVoxelAnimStateMachineState IdleState;
	IdleState.Name = FName(TEXT("Idle"));
	Machine.States.Add(IdleState);

	FVoxelAnimStateMachineState WalkState;
	WalkState.Name = FName(TEXT("Walk"));
	Machine.States.Add(WalkState);

	FVoxelAnimStateMachineTransition Transition;
	Transition.SourceStateIndex = 0;
	Transition.TargetStateIndex = 1;
	Transition.Priority = 0;
	Transition.bHasCondition = true;
	Transition.ConditionValue = true;
	Machine.Transitions.Add(Transition);

	// State pins depend on the configured state list.
	StateMachineNode->ReconstructNode();

	UEdGraphPin* IdleStatePin = StateMachineNode->GetStatePin(0);
	UEdGraphPin* WalkStatePin = StateMachineNode->GetStatePin(1);
	TestNotNull(TEXT("The state machine exposes an Idle state pin"), IdleStatePin);
	TestNotNull(TEXT("The state machine exposes a Walk state pin"), WalkStatePin);
	if (!IdleStatePin || !WalkStatePin || !WalkContent->GetOutputPin() || !StateMachineNode->GetOutputPin())
	{
		return false;
	}

	IdleStatePin->MakeLinkTo(IdleContent->GetOutputPin());
	WalkStatePin->MakeLinkTo(WalkContent->GetOutputPin());

	UEdGraphPin* SinkInputPin = SinkNode->GetInputPin();
	SinkInputPin->BreakAllPinLinks();
	SinkInputPin->MakeLinkTo(StateMachineNode->GetOutputPin());

	UVoxelAnimSequence* IdleSequence = NewObject<UVoxelAnimSequence>(Package);
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	IdleSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelAnimSequence* WalkSequence = NewObject<UVoxelAnimSequence>(Package);
	WalkSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	IdleContent->AnimNode.AnimSequence = IdleSequence;
	WalkContent->AnimNode.AnimSequence = WalkSequence;

	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("Compilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	TestEqual(TEXT("The sink, the state machine and both state contents are baked"),
		GeneratedClass->GetAnimNodeProperties().Num(), 4);

	FStructProperty* StateMachineProperty = nullptr;
	for (FStructProperty* Property : GeneratedClass->GetAnimNodeProperties())
	{
		if (Property && Property->Struct == FVoxelAnimNode_StateMachine::StaticStruct())
		{
			StateMachineProperty = Property;
			break;
		}
	}

	TestNotNull(TEXT("The generated class bakes a state machine node"), StateMachineProperty);
	if (!StateMachineProperty)
	{
		return false;
	}

	UObject* DefaultObject = GeneratedClass->GetDefaultObject();
	FVoxelAnimNode_StateMachine* BakedMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(DefaultObject);
	const TArray<FVoxelAnimNode_StateMachine*> StateMachineNodes =
		GeneratedClass->GetStateMachineNodes(DefaultObject);

	TestEqual(TEXT("The generated class exposes its compiled state machine nodes"),
		StateMachineNodes.Num(), 1);
	TestTrue(TEXT("The exposed state machine node points to the baked property"),
		StateMachineNodes.Num() == 1 && StateMachineNodes[0] == BakedMachine);
	TestEqual(TEXT("Both states are baked"), BakedMachine->StateMachine.States.Num(), 2);
	TestEqual(TEXT("The initial state is baked"), BakedMachine->StateMachine.InitialState, 0);
	TestEqual(TEXT("The constant transition is baked"), BakedMachine->StateMachine.Transitions.Num(), 1);

	if (BakedMachine->StateMachine.States.Num() == 2 && BakedMachine->StateMachine.Transitions.Num() == 1)
	{
		TestEqual(TEXT("The Idle state keeps its name"),
			BakedMachine->StateMachine.States[0].Name.ToString(), FString(TEXT("Idle")));
		TestEqual(TEXT("The Walk state keeps its name"),
			BakedMachine->StateMachine.States[1].Name.ToString(), FString(TEXT("Walk")));

		const int32 IdleLinkID = BakedMachine->StateMachine.States[0].EntrySinkLinkID;
		const int32 WalkLinkID = BakedMachine->StateMachine.States[1].EntrySinkLinkID;

		TestTrue(TEXT("The Idle state links a valid baked node"),
			GeneratedClass->GetAnimNodeProperties().IsValidIndex(IdleLinkID));
		TestTrue(TEXT("The Walk state links a valid baked node"),
			GeneratedClass->GetAnimNodeProperties().IsValidIndex(WalkLinkID));

		if (GeneratedClass->GetAnimNodeProperties().IsValidIndex(IdleLinkID)
			&& GeneratedClass->GetAnimNodeProperties().IsValidIndex(WalkLinkID))
		{
			FStructProperty* IdleProperty = GeneratedClass->GetAnimNodeProperties()[IdleLinkID];
			FStructProperty* WalkProperty = GeneratedClass->GetAnimNodeProperties()[WalkLinkID];

			TestTrue(TEXT("The Idle state links a PlaySequence node"),
				IdleProperty->Struct == FVoxelAnimNode_PlaySequence::StaticStruct());
			TestTrue(TEXT("The Walk state links a PlaySequence node"),
				WalkProperty->Struct == FVoxelAnimNode_PlaySequence::StaticStruct());

			if (IdleProperty->Struct == FVoxelAnimNode_PlaySequence::StaticStruct()
				&& WalkProperty->Struct == FVoxelAnimNode_PlaySequence::StaticStruct())
			{
				const FVoxelAnimNode_PlaySequence* BakedIdle =
					IdleProperty->ContainerPtrToValuePtr<FVoxelAnimNode_PlaySequence>(DefaultObject);
				const FVoxelAnimNode_PlaySequence* BakedWalk =
					WalkProperty->ContainerPtrToValuePtr<FVoxelAnimNode_PlaySequence>(DefaultObject);

				TestEqual(TEXT("The Idle state links its own sequence"),
					BakedIdle->AnimSequence.Get(), IdleSequence);
				TestEqual(TEXT("The Walk state links its own sequence"),
					BakedWalk->AnimSequence.Get(), WalkSequence);
			}
		}

		int32 StateMachineIndex = INDEX_NONE;
		FStructProperty* SinkProperty = nullptr;
		for (int32 Index = 0; Index < GeneratedClass->GetAnimNodeProperties().Num(); ++Index)
		{
			FStructProperty* Property = GeneratedClass->GetAnimNodeProperties()[Index];
			if (Property == StateMachineProperty)
			{
				StateMachineIndex = Index;
			}

			if (!SinkProperty && Property && Property->Struct == FVoxelAnimNode_Sink::StaticStruct())
			{
				SinkProperty = Property;
			}
		}

		TestNotNull(TEXT("The generated class bakes a sink node"), SinkProperty);
		if (SinkProperty && StateMachineIndex != INDEX_NONE)
		{
			const FVoxelAnimNode_Sink* BakedSink =
				SinkProperty->ContainerPtrToValuePtr<FVoxelAnimNode_Sink>(DefaultObject);

			TestEqual(TEXT("The sink links the compiled state machine"),
				BakedSink->Result.LinkID, StateMachineIndex);
		}

		TestEqual(TEXT("The constant transition starts at Idle"),
			BakedMachine->StateMachine.Transitions[0].SourceStateIndex, 0);
		TestEqual(TEXT("The constant transition targets Walk"),
			BakedMachine->StateMachine.Transitions[0].TargetStateIndex, 1);
	}

	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>(
		GetTransientPackage(),
		GeneratedClass);
	TestNotNull(TEXT("A runtime graph instance can be created"), Instance);
	if (!Instance)
	{
		return false;
	}

	Instance->Initialize(nullptr);

	FVoxelAnimNode_StateMachine* RuntimeMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(Instance);

	TestEqual(TEXT("Initialization enters the initial state"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Idle")));

	Instance->TickAnimation(0.25f);

	TestEqual(TEXT("The baked constant transition switches to Walk"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Walk")));

	const FVoxelAnimPlaybackEntry* Entry = Instance->GetPrimaryPlaybackEntry();
	TestNotNull(TEXT("The compiled state machine produces playback data"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("Playback follows the Walk state content"),
			Entry->Sequence.Get(), WalkSequence);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileStateMachineDynamicConditionTest,
	"VoxelAnim.Graph.Compile.StateMachineDynamicCondition",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileStateMachineDynamicConditionTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSMDynamic_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestDynamicStateMachineAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	// The generated class must inherit the UFunction used by the transition.
	Blueprint->ParentClass = UVoxelAnimCompilerTestInstance::StaticClass();

	UEdGraph* Graph = Blueprint->AnimationGraph;

	UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
	UVoxelAnimGraphNode_PlaySequence* IdleContent = nullptr;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		if (!SinkNode)
		{
			SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
		}

		if (!IdleContent)
		{
			IdleContent = Cast<UVoxelAnimGraphNode_PlaySequence>(GraphNode);
		}
	}

	TestNotNull(TEXT("The default graph contains a sink node"), SinkNode);
	TestNotNull(TEXT("The default graph contains a PlaySequence node"), IdleContent);
	if (!SinkNode || !IdleContent || !SinkNode->GetInputPin() || !IdleContent->GetOutputPin())
	{
		return false;
	}

	FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> WalkCreator(*Graph);
	UVoxelAnimGraphNode_PlaySequence* WalkContent = WalkCreator.CreateNode();
	WalkContent->NodePosX = -200;
	WalkContent->NodePosY = 180;
	WalkCreator.Finalize();

	FGraphNodeCreator<UVoxelAnimGraphNode_StateMachine> StateMachineCreator(*Graph);
	UVoxelAnimGraphNode_StateMachine* StateMachineNode = StateMachineCreator.CreateNode();
	StateMachineNode->NodePosX = 80;
	StateMachineNode->NodePosY = 0;
	StateMachineCreator.Finalize();

	FVoxelAnimStateMachine& Machine = StateMachineNode->AnimNode.StateMachine;
	Machine.InitialState = 0;

	FVoxelAnimStateMachineState IdleState;
	IdleState.Name = FName(TEXT("Idle"));
	Machine.States.Add(IdleState);

	FVoxelAnimStateMachineState WalkState;
	WalkState.Name = FName(TEXT("Walk"));
	Machine.States.Add(WalkState);

	FVoxelAnimStateMachineTransition Transition;
	Transition.SourceStateIndex = 0;
	Transition.TargetStateIndex = 1;
	Transition.Priority = 0;
	// The constant is false on purpose: the dynamic function must take precedence.
	Transition.bHasCondition = true;
	Transition.ConditionValue = false;
	Transition.ConditionFunctionName = FName(TEXT("ShouldTransition"));
	Machine.Transitions.Add(Transition);

	StateMachineNode->ReconstructNode();

	UEdGraphPin* IdleStatePin = StateMachineNode->GetStatePin(0);
	UEdGraphPin* WalkStatePin = StateMachineNode->GetStatePin(1);
	TestNotNull(TEXT("The state machine exposes an Idle state pin"), IdleStatePin);
	TestNotNull(TEXT("The state machine exposes a Walk state pin"), WalkStatePin);
	if (!IdleStatePin || !WalkStatePin || !WalkContent->GetOutputPin() || !StateMachineNode->GetOutputPin())
	{
		return false;
	}

	IdleStatePin->MakeLinkTo(IdleContent->GetOutputPin());
	WalkStatePin->MakeLinkTo(WalkContent->GetOutputPin());

	UEdGraphPin* SinkInputPin = SinkNode->GetInputPin();
	SinkInputPin->BreakAllPinLinks();
	SinkInputPin->MakeLinkTo(StateMachineNode->GetOutputPin());

	UVoxelAnimSequence* IdleSequence = NewObject<UVoxelAnimSequence>(Package);
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	IdleSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelAnimSequence* WalkSequence = NewObject<UVoxelAnimSequence>(Package);
	WalkSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	IdleContent->AnimNode.AnimSequence = IdleSequence;
	WalkContent->AnimNode.AnimSequence = WalkSequence;

	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	TestEqual(TEXT("A valid dynamic condition compiles without errors"),
		static_cast<int32>(Blueprint->Status), static_cast<int32>(BS_UpToDate));

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("Compilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	FStructProperty* StateMachineProperty = nullptr;
	for (FStructProperty* Property : GeneratedClass->GetAnimNodeProperties())
	{
		if (Property && Property->Struct == FVoxelAnimNode_StateMachine::StaticStruct())
		{
			StateMachineProperty = Property;
			break;
		}
	}

	TestNotNull(TEXT("The generated class bakes a state machine node"), StateMachineProperty);
	if (!StateMachineProperty)
	{
		return false;
	}

	UObject* DefaultObject = GeneratedClass->GetDefaultObject();
	FVoxelAnimNode_StateMachine* BakedMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(DefaultObject);

	TestEqual(TEXT("The dynamic transition is baked"), BakedMachine->StateMachine.Transitions.Num(), 1);
	if (BakedMachine->StateMachine.Transitions.Num() == 1)
	{
		TestEqual(TEXT("The condition function name is baked"),
			BakedMachine->StateMachine.Transitions[0].ConditionFunctionName.ToString(),
			FString(TEXT("ShouldTransition")));
	}

	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>(
		GetTransientPackage(),
		GeneratedClass);
	TestNotNull(TEXT("A runtime graph instance can be created"), Instance);
	UVoxelAnimCompilerTestInstance* TestInstance = Cast<UVoxelAnimCompilerTestInstance>(Instance);
	TestNotNull(TEXT("The instance inherits the test condition function"), TestInstance);
	if (!Instance || !TestInstance)
	{
		return false;
	}

	TestInstance->bCondition = false;
	Instance->Initialize(nullptr);

	FVoxelAnimNode_StateMachine* RuntimeMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(Instance);

	TestEqual(TEXT("Initialization enters the initial state"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Idle")));

	Instance->TickAnimation(0.25f);

	TestEqual(TEXT("An unsatisfied dynamic condition keeps the state"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Idle")));
	TestEqual(TEXT("The dynamic condition receives the source state index"),
		TestInstance->LastConditionStateIndex, 0);
	TestTrue(TEXT("The dynamic condition receives the source state time"),
		FMath::IsNearlyEqual(TestInstance->LastConditionStateTime, 0.25f));

	TestInstance->bCondition = true;
	Instance->TickAnimation(0.25f);

	TestEqual(TEXT("A satisfied dynamic condition switches to Walk"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Walk")));

	const FVoxelAnimPlaybackEntry* Entry = Instance->GetPrimaryPlaybackEntry();
	TestNotNull(TEXT("The compiled state machine produces playback data"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("Playback follows the Walk state content"),
			Entry->Sequence.Get(), WalkSequence);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileInvalidConditionFunctionTest,
	"VoxelAnim.Graph.Compile.InvalidConditionFunction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileInvalidConditionFunctionTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSMInvalid_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestInvalidConditionAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	Blueprint->ParentClass = UVoxelAnimCompilerTestInstance::StaticClass();

	UEdGraph* Graph = Blueprint->AnimationGraph;

	FGraphNodeCreator<UVoxelAnimGraphNode_StateMachine> StateMachineCreator(*Graph);
	UVoxelAnimGraphNode_StateMachine* StateMachineNode = StateMachineCreator.CreateNode();
	StateMachineNode->NodePosX = 80;
	StateMachineNode->NodePosY = 0;
	StateMachineCreator.Finalize();

	FVoxelAnimStateMachine& Machine = StateMachineNode->AnimNode.StateMachine;

	FVoxelAnimStateMachineState IdleState;
	IdleState.Name = FName(TEXT("Idle"));
	Machine.States.Add(IdleState);

	FVoxelAnimStateMachineState WalkState;
	WalkState.Name = FName(TEXT("Walk"));
	Machine.States.Add(WalkState);

	FVoxelAnimStateMachineTransition Transition;
	Transition.SourceStateIndex = 0;
	Transition.TargetStateIndex = 1;
	Transition.bHasCondition = true;
	Transition.ConditionValue = true;
	Transition.ConditionFunctionName = FName(TEXT("MissingConditionFunction"));
	Machine.Transitions.Add(Transition);

	StateMachineNode->ReconstructNode();

	AddExpectedError(TEXT("references unknown transition condition function"), EAutomationExpectedErrorFlags::Contains, 1);

	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	TestEqual(TEXT("An unknown condition function fails the compile"),
		static_cast<int32>(Blueprint->Status), static_cast<int32>(BS_Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileStateMachineConduitsAndJumpsTest,
	"VoxelAnim.Graph.Compile.StateMachineConduitsAndJumps",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileStateMachineConduitsAndJumpsTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSMConduits_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestConduitsJumpsAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	UEdGraph* Graph = Blueprint->AnimationGraph;

	UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
	UVoxelAnimGraphNode_PlaySequence* IdleContent = nullptr;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		if (!SinkNode)
		{
			SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
		}

		if (!IdleContent)
		{
			IdleContent = Cast<UVoxelAnimGraphNode_PlaySequence>(GraphNode);
		}
	}

	TestNotNull(TEXT("The default graph contains a sink node"), SinkNode);
	TestNotNull(TEXT("The default graph contains a PlaySequence node"), IdleContent);
	if (!SinkNode || !IdleContent || !SinkNode->GetInputPin() || !IdleContent->GetOutputPin())
	{
		return false;
	}

	// Create state content nodes
	FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> WalkCreator(*Graph);
	UVoxelAnimGraphNode_PlaySequence* WalkContent = WalkCreator.CreateNode();
	WalkContent->NodePosX = -200;
	WalkContent->NodePosY = 180;
	WalkCreator.Finalize();

	FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> RunCreator(*Graph);
	UVoxelAnimGraphNode_PlaySequence* RunContent = RunCreator.CreateNode();
	RunContent->NodePosX = -200;
	RunContent->NodePosY = 360;
	RunCreator.Finalize();

	// Create state machine
	FGraphNodeCreator<UVoxelAnimGraphNode_StateMachine> StateMachineCreator(*Graph);
	UVoxelAnimGraphNode_StateMachine* StateMachineNode = StateMachineCreator.CreateNode();
	StateMachineNode->NodePosX = 80;
	StateMachineNode->NodePosY = 0;
	StateMachineCreator.Finalize();

	FVoxelAnimStateMachine& Machine = StateMachineNode->AnimNode.StateMachine;
	Machine.InitialState = 0;

	// Idle state (index 0)
	FVoxelAnimStateMachineState IdleState;
	IdleState.Name = FName(TEXT("Idle"));
	Machine.States.Add(IdleState);

	// Walk state (index 1)
	FVoxelAnimStateMachineState WalkState;
	WalkState.Name = FName(TEXT("Walk"));
	Machine.States.Add(WalkState);

	// Run state (index 2)
	FVoxelAnimStateMachineState RunState;
	RunState.Name = FName(TEXT("Run"));
	Machine.States.Add(RunState);

	// Conduit transition: Idle -> Walk (always fires, bIsConduit = true)
	FVoxelAnimStateMachineTransition ConduitTransition;
	ConduitTransition.SourceStateIndex = 0;
	ConduitTransition.TargetStateIndex = 1;
	ConduitTransition.Priority = 0;
	ConduitTransition.bIsConduit = true;
	Machine.Transitions.Add(ConduitTransition);

	// Jump transition: Walk -> Run (uses JumpName instead of TargetStateIndex)
	FVoxelAnimStateMachineTransition JumpTransition;
	JumpTransition.SourceStateIndex = 1;
	JumpTransition.TargetStateIndex = INDEX_NONE; // Ignored when JumpName is set
	JumpTransition.Priority = 0;
	JumpTransition.JumpName = FName(TEXT("Run"));
	Machine.Transitions.Add(JumpTransition);

	StateMachineNode->ReconstructNode();

	UEdGraphPin* IdleStatePin = StateMachineNode->GetStatePin(0);
	UEdGraphPin* WalkStatePin = StateMachineNode->GetStatePin(1);
	UEdGraphPin* RunStatePin = StateMachineNode->GetStatePin(2);
	TestNotNull(TEXT("The state machine exposes an Idle state pin"), IdleStatePin);
	TestNotNull(TEXT("The state machine exposes a Walk state pin"), WalkStatePin);
	TestNotNull(TEXT("The state machine exposes a Run state pin"), RunStatePin);
	if (!IdleStatePin || !WalkStatePin || !RunStatePin || !WalkContent->GetOutputPin() || !RunContent->GetOutputPin() || !IdleContent->GetOutputPin() || !StateMachineNode->GetOutputPin())
	{
		return false;
	}

	IdleStatePin->MakeLinkTo(IdleContent->GetOutputPin());
	WalkStatePin->MakeLinkTo(WalkContent->GetOutputPin());
	RunStatePin->MakeLinkTo(RunContent->GetOutputPin());

	UEdGraphPin* SinkInputPin = SinkNode->GetInputPin();
	SinkInputPin->BreakAllPinLinks();
	SinkInputPin->MakeLinkTo(StateMachineNode->GetOutputPin());

	UVoxelAnimSequence* IdleSequence = NewObject<UVoxelAnimSequence>(Package);
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	IdleSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelAnimSequence* WalkSequence = NewObject<UVoxelAnimSequence>(Package);
	WalkSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelAnimSequence* RunSequence = NewObject<UVoxelAnimSequence>(Package);
	RunSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	IdleContent->AnimNode.AnimSequence = IdleSequence;
	WalkContent->AnimNode.AnimSequence = WalkSequence;
	RunContent->AnimNode.AnimSequence = RunSequence;

	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	TestEqual(TEXT("A state machine with conduits and jumps compiles without errors"),
		static_cast<int32>(Blueprint->Status), static_cast<int32>(BS_UpToDate));

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("Compilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	FStructProperty* StateMachineProperty = nullptr;
	for (FStructProperty* Property : GeneratedClass->GetAnimNodeProperties())
	{
		if (Property && Property->Struct == FVoxelAnimNode_StateMachine::StaticStruct())
		{
			StateMachineProperty = Property;
			break;
		}
	}

	TestNotNull(TEXT("The generated class bakes a state machine node"), StateMachineProperty);
	if (!StateMachineProperty)
	{
		return false;
	}

	UObject* DefaultObject = GeneratedClass->GetDefaultObject();
	FVoxelAnimNode_StateMachine* BakedMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(DefaultObject);

	TestEqual(TEXT("All three states are baked"), BakedMachine->StateMachine.States.Num(), 3);
	TestEqual(TEXT("Both transitions are baked"), BakedMachine->StateMachine.Transitions.Num(), 2);

	if (BakedMachine->StateMachine.Transitions.Num() == 2)
	{
		// Find the conduit transition (bIsConduit = true)
		bool bFoundConduit = false;
		bool bFoundJump = false;
		for (const FVoxelAnimStateMachineTransition& BakedTransition : BakedMachine->StateMachine.Transitions)
		{
			if (BakedTransition.bIsConduit)
			{
				bFoundConduit = true;
				TestEqual(TEXT("Conduit goes from Idle to Walk"), BakedTransition.SourceStateIndex, 0);
				TestEqual(TEXT("Conduit targets Walk"), BakedTransition.TargetStateIndex, 1);
			}
			else if (!BakedTransition.JumpName.IsNone())
			{
				bFoundJump = true;
				TestEqual(TEXT("Jump goes from Walk"), BakedTransition.SourceStateIndex, 1);
				TestEqual(TEXT("Jump targets Run by name"), BakedTransition.JumpName.ToString(), FString(TEXT("Run")));
			}
		}
		TestTrue(TEXT("Conduit transition is baked"), bFoundConduit);
		TestTrue(TEXT("Jump transition is baked"), bFoundJump);
	}

	// Runtime test: verify conduit chaining and jump target resolution
	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>(
		GetTransientPackage(),
		GeneratedClass);
	TestNotNull(TEXT("A runtime graph instance can be created"), Instance);
	if (!Instance)
	{
		return false;
	}

	Instance->Initialize(nullptr);

	FVoxelAnimNode_StateMachine* RuntimeMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(Instance);

	TestEqual(TEXT("Initialization enters the initial state (Idle)"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Idle")));

	// Conduit Idle->Walk fires immediately on first tick (no condition)
	Instance->TickAnimation(0.01f);

	TestEqual(TEXT("Conduit transition fires from Idle to Walk"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Walk")));

	// Jump Walk->Run fires on next tick (no condition, uses JumpName)
	Instance->TickAnimation(0.01f);

	TestEqual(TEXT("Jump transition fires from Walk to Run (resolved by name)"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Run")));

	// Verify Run sequence is playing
	const FVoxelAnimPlaybackEntry* Entry = Instance->GetPrimaryPlaybackEntry();
	TestNotNull(TEXT("The compiled state machine produces playback data"), Entry);
	if (Entry)
	{
		TestEqual(TEXT("Playback follows the Run state content"),
			Entry->Sequence.Get(), RunSequence);
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileStateMachineCallbacksTest,
	"VoxelAnim.Graph.Compile.StateMachineCallbacks",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileStateMachineCallbacksTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSMCallbacks_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestCallbacksAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	// The generated class must inherit the UFunctions used by state callbacks.
	Blueprint->ParentClass = UVoxelAnimCompilerTestInstance::StaticClass();

	UEdGraph* Graph = Blueprint->AnimationGraph;

	UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
	UVoxelAnimGraphNode_PlaySequence* IdleContent = nullptr;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		if (!SinkNode)
		{
			SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
		}

		if (!IdleContent)
		{
			IdleContent = Cast<UVoxelAnimGraphNode_PlaySequence>(GraphNode);
		}
	}

	TestNotNull(TEXT("The default graph contains a sink node"), SinkNode);
	TestNotNull(TEXT("The default graph contains a PlaySequence node"), IdleContent);
	if (!SinkNode || !IdleContent || !SinkNode->GetInputPin() || !IdleContent->GetOutputPin())
	{
		return false;
	}

	FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> WalkCreator(*Graph);
	UVoxelAnimGraphNode_PlaySequence* WalkContent = WalkCreator.CreateNode();
	WalkContent->NodePosX = -200;
	WalkContent->NodePosY = 180;
	WalkCreator.Finalize();

	FGraphNodeCreator<UVoxelAnimGraphNode_StateMachine> StateMachineCreator(*Graph);
	UVoxelAnimGraphNode_StateMachine* StateMachineNode = StateMachineCreator.CreateNode();
	StateMachineNode->NodePosX = 80;
	StateMachineNode->NodePosY = 0;
	StateMachineCreator.Finalize();

	FVoxelAnimStateMachine& Machine = StateMachineNode->AnimNode.StateMachine;
	Machine.InitialState = 0;

	// Idle state with OnEnter and OnExit callbacks
	FVoxelAnimStateMachineState IdleState;
	IdleState.Name = FName(TEXT("Idle"));
	IdleState.OnEnterFunctionName = FName(TEXT("OnEnterState"));
	IdleState.OnExitFunctionName = FName(TEXT("OnExitState"));
	Machine.States.Add(IdleState);

	// Walk state with OnEnter and OnExit callbacks
	FVoxelAnimStateMachineState WalkState;
	WalkState.Name = FName(TEXT("Walk"));
	WalkState.OnEnterFunctionName = FName(TEXT("OnEnterState"));
	WalkState.OnExitFunctionName = FName(TEXT("OnExitState"));
	Machine.States.Add(WalkState);

	// Transition: Idle -> Walk (constant condition = true)
	FVoxelAnimStateMachineTransition Transition;
	Transition.SourceStateIndex = 0;
	Transition.TargetStateIndex = 1;
	Transition.Priority = 0;
	Transition.bHasCondition = true;
	Transition.ConditionValue = true;
	Machine.Transitions.Add(Transition);

	StateMachineNode->ReconstructNode();

	UEdGraphPin* IdleStatePin = StateMachineNode->GetStatePin(0);
	UEdGraphPin* WalkStatePin = StateMachineNode->GetStatePin(1);
	TestNotNull(TEXT("The state machine exposes an Idle state pin"), IdleStatePin);
	TestNotNull(TEXT("The state machine exposes a Walk state pin"), WalkStatePin);
	if (!IdleStatePin || !WalkStatePin || !WalkContent->GetOutputPin() || !IdleContent->GetOutputPin() || !StateMachineNode->GetOutputPin())
	{
		return false;
	}

	IdleStatePin->MakeLinkTo(IdleContent->GetOutputPin());
	WalkStatePin->MakeLinkTo(WalkContent->GetOutputPin());

	UEdGraphPin* SinkInputPin = SinkNode->GetInputPin();
	SinkInputPin->BreakAllPinLinks();
	SinkInputPin->MakeLinkTo(StateMachineNode->GetOutputPin());

	UVoxelAnimSequence* IdleSequence = NewObject<UVoxelAnimSequence>(Package);
	TArray<FVoxelPose> Frames;
	Frames.AddDefaulted(2);
	IdleSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	UVoxelAnimSequence* WalkSequence = NewObject<UVoxelAnimSequence>(Package);
	WalkSequence->SetAnimationData(Frames, TArray<FColor>(), 2.0f);

	IdleContent->AnimNode.AnimSequence = IdleSequence;
	WalkContent->AnimNode.AnimSequence = WalkSequence;

	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	TestEqual(TEXT("A valid state callback compiles without errors"),
		static_cast<int32>(Blueprint->Status), static_cast<int32>(BS_UpToDate));

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("Compilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	FStructProperty* StateMachineProperty = nullptr;
	for (FStructProperty* Property : GeneratedClass->GetAnimNodeProperties())
	{
		if (Property && Property->Struct == FVoxelAnimNode_StateMachine::StaticStruct())
		{
			StateMachineProperty = Property;
			break;
		}
	}

	TestNotNull(TEXT("The generated class bakes a state machine node"), StateMachineProperty);
	if (!StateMachineProperty)
	{
		return false;
	}

	UObject* DefaultObject = GeneratedClass->GetDefaultObject();
	FVoxelAnimNode_StateMachine* BakedMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(DefaultObject);

	TestEqual(TEXT("Both states are baked"), BakedMachine->StateMachine.States.Num(), 2);
	if (BakedMachine->StateMachine.States.Num() == 2)
	{
		TestEqual(TEXT("Idle state OnEnter callback is baked"),
			BakedMachine->StateMachine.States[0].OnEnterFunctionName.ToString(), FString(TEXT("OnEnterState")));
		TestEqual(TEXT("Idle state OnExit callback is baked"),
			BakedMachine->StateMachine.States[0].OnExitFunctionName.ToString(), FString(TEXT("OnExitState")));

		TestEqual(TEXT("Walk state OnEnter callback is baked"),
			BakedMachine->StateMachine.States[1].OnEnterFunctionName.ToString(), FString(TEXT("OnEnterState")));
		TestEqual(TEXT("Walk state OnExit callback is baked"),
			BakedMachine->StateMachine.States[1].OnExitFunctionName.ToString(), FString(TEXT("OnExitState")));
	}

	// Runtime test: verify callback invocation
	UVoxelAnimGraphInstance* Instance = NewObject<UVoxelAnimGraphInstance>(
		GetTransientPackage(),
		GeneratedClass);
	TestNotNull(TEXT("A runtime graph instance can be created"), Instance);
	UVoxelAnimCompilerTestInstance* TestInstance = Cast<UVoxelAnimCompilerTestInstance>(Instance);
	TestNotNull(TEXT("The instance inherits the test callback functions"), TestInstance);
	if (!Instance || !TestInstance)
	{
		return false;
	}

	// Verify the callback UFunctions are accessible on the instance
	UFunction* OnEnterFunc = Instance->FindFunction(FName(TEXT("OnEnterState")));
	UFunction* OnExitFunc = Instance->FindFunction(FName(TEXT("OnExitState")));
	TestNotNull(TEXT("OnEnterState UFunction found on instance"), OnEnterFunc);
	TestNotNull(TEXT("OnExitState UFunction found on instance"), OnExitFunc);
	if (!OnEnterFunc || !OnExitFunc)
	{
		return false;
	}

	Instance->Initialize(nullptr);

	FVoxelAnimNode_StateMachine* RuntimeMachine =
		StateMachineProperty->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(Instance);

	TestEqual(TEXT("Initialization enters the initial state (Idle)"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Idle")));

	// OnEnter for Idle should have been called during initialization
	TestEqual(TEXT("OnEnterState called for Idle on initialization"),
		TestInstance->EnteredStates.Num(), 1);
	TestEqual(TEXT("Entered state is Idle"), TestInstance->EnteredStates[0].ToString(), FString(TEXT("Idle")));

	// Transition to Walk (constant condition true)
	Instance->TickAnimation(0.25f);

	TestEqual(TEXT("Constant transition switches to Walk"),
		RuntimeMachine->GetCurrentStateName().ToString(), FString(TEXT("Walk")));

	// OnExit for Idle + OnEnter for Walk should have been called
	TestEqual(TEXT("OnExitState called for Idle on transition"),
		TestInstance->ExitedStates.Num(), 1);
	TestEqual(TEXT("Exited state is Idle"), TestInstance->ExitedStates[0].ToString(), FString(TEXT("Idle")));

	TestEqual(TEXT("OnEnterState called for Walk on transition"),
		TestInstance->EnteredStates.Num(), 2);
	TestEqual(TEXT("Second entered state is Walk"), TestInstance->EnteredStates[1].ToString(), FString(TEXT("Walk")));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileInvalidCallbackFunctionTest,
	"VoxelAnim.Graph.Compile.InvalidCallbackFunction",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileInvalidCallbackFunctionTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSMInvalidCallback_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestInvalidCallbackAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	Blueprint->ParentClass = UVoxelAnimCompilerTestInstance::StaticClass();

	UEdGraph* Graph = Blueprint->AnimationGraph;

	FGraphNodeCreator<UVoxelAnimGraphNode_StateMachine> StateMachineCreator(*Graph);
	UVoxelAnimGraphNode_StateMachine* StateMachineNode = StateMachineCreator.CreateNode();
	StateMachineNode->NodePosX = 80;
	StateMachineNode->NodePosY = 0;
	StateMachineCreator.Finalize();

	FVoxelAnimStateMachine& Machine = StateMachineNode->AnimNode.StateMachine;

	FVoxelAnimStateMachineState IdleState;
	IdleState.Name = FName(TEXT("Idle"));
	IdleState.OnEnterFunctionName = FName(TEXT("MissingCallbackFunction"));
	Machine.States.Add(IdleState);

	StateMachineNode->ReconstructNode();

	AddExpectedError(TEXT("references unknown state callback function"), EAutomationExpectedErrorFlags::Contains, 1);

	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	TestEqual(TEXT("An unknown callback function fails the compile"),
		static_cast<int32>(Blueprint->Status), static_cast<int32>(BS_Error));

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileRecompileTest,
	"VoxelAnim.Graph.Compile.Recompile",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileRecompileTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileRecompile_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestRecompileAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	UEdGraph* Graph = Blueprint->AnimationGraph;

	// Initial graph: Sink -> PlaySequence (already created by factory)
	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("First compilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	// Initial compilation should have 2 nodes: Sink + PlaySequence
	TestEqual(TEXT("Initial compilation bakes 2 nodes"),
		GeneratedClass->GetAnimNodeProperties().Num(), 2);

	// Modify graph: add a second PlaySequence and rewire Sink to it
	FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> PlayCreator2(*Graph);
	UVoxelAnimGraphNode_PlaySequence* PlayNode2 = PlayCreator2.CreateNode();
	PlayNode2->NodePosX = 200;
	PlayNode2->NodePosY = 0;
	PlayCreator2.Finalize();

	UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
		if (SinkNode)
		{
			break;
		}
	}
	TestNotNull(TEXT("Sink node found"), SinkNode);
	if (!SinkNode)
	{
		return false;
	}

	// Rewire Sink to new PlaySequence
	SinkNode->GetInputPin()->BreakAllPinLinks();
	SinkNode->GetInputPin()->MakeLinkTo(PlayNode2->GetOutputPin());

	// Recompile
	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("Recompilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	// Should still have 3 nodes: Sink + 2 PlaySequence (no duplication, no loss)
	TestEqual(TEXT("Recompilation bakes 3 nodes (Sink + 2 PlaySequence)"),
		GeneratedClass->GetAnimNodeProperties().Num(), 3);

	// Verify the Sink now points to the new PlaySequence
	UObject* DefaultObject = GeneratedClass->GetDefaultObject();
	FVoxelAnimNode_Sink* Sink = GeneratedClass->GetRootNode(DefaultObject);
	TestNotNull(TEXT("Root sink exists"), Sink);
	if (!Sink)
	{
		return false;
	}

	TestTrue(TEXT("Sink has valid link"), Sink->Result.LinkID != INDEX_NONE);
	if (GeneratedClass->GetAnimNodeProperties().IsValidIndex(Sink->Result.LinkID))
	{
		TestTrue(TEXT("Sink links to a PlaySequence node"),
			GeneratedClass->GetAnimNodeProperties()[Sink->Result.LinkID]->Struct
				== FVoxelAnimNode_PlaySequence::StaticStruct());
	}

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimGraphCompileSaveLoadTest,
	"VoxelAnim.Graph.Compile.SaveLoad",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimGraphCompileSaveLoadTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSaveLoad_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestSaveLoadAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));

	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	// Use test instance parent class for callbacks
	Blueprint->ParentClass = UVoxelAnimCompilerTestInstance::StaticClass();

	UEdGraph* Graph = Blueprint->AnimationGraph;

	// Build a state machine with callbacks
	FGraphNodeCreator<UVoxelAnimGraphNode_StateMachine> StateMachineCreator(*Graph);
	UVoxelAnimGraphNode_StateMachine* StateMachineNode = StateMachineCreator.CreateNode();
	StateMachineNode->NodePosX = 80;
	StateMachineNode->NodePosY = 0;
	StateMachineCreator.Finalize();

	FVoxelAnimStateMachine& Machine = StateMachineNode->AnimNode.StateMachine;
	Machine.InitialState = 0;

	// Idle state with OnEnter/OnExit callbacks
	FVoxelAnimStateMachineState IdleState;
	IdleState.Name = FName(TEXT("Idle"));
	IdleState.OnEnterFunctionName = FName(TEXT("OnEnterState"));
	IdleState.OnExitFunctionName = FName(TEXT("OnExitState"));
	Machine.States.Add(IdleState);

	// Walk state with OnEnter/OnExit callbacks
	FVoxelAnimStateMachineState WalkState;
	WalkState.Name = FName(TEXT("Walk"));
	WalkState.OnEnterFunctionName = FName(TEXT("OnEnterState"));
	WalkState.OnExitFunctionName = FName(TEXT("OnExitState"));
	Machine.States.Add(WalkState);

	// Transition: Idle -> Walk (constant condition = true)
	FVoxelAnimStateMachineTransition Transition;
	Transition.SourceStateIndex = 0;
	Transition.TargetStateIndex = 1;
	Transition.Priority = 0;
	Transition.bHasCondition = true;
	Transition.ConditionValue = true;
	Machine.Transitions.Add(Transition);

	StateMachineNode->ReconstructNode();

	// Create state content nodes (factory only creates one by default)
	FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> WalkCreator(*Graph);
	UVoxelAnimGraphNode_PlaySequence* WalkContent = WalkCreator.CreateNode();
	WalkContent->NodePosX = -200;
	WalkContent->NodePosY = 180;
	WalkCreator.Finalize();

	// Wire state machine - find the existing Idle content (created by factory)
	UVoxelAnimGraphNode_PlaySequence* IdleContent = nullptr;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		if (UVoxelAnimGraphNode_PlaySequence* PlayNode = Cast<UVoxelAnimGraphNode_PlaySequence>(GraphNode))
		{
			if (!IdleContent)
			{
				IdleContent = PlayNode;
			}
		}
	}
	TestNotNull(TEXT("Idle content node found"), IdleContent);
	TestNotNull(TEXT("Walk content node found"), WalkContent);
	if (!IdleContent || !WalkContent)
	{
		return false;
	}

	UEdGraphPin* IdleStatePin = StateMachineNode->GetStatePin(0);
	UEdGraphPin* WalkStatePin = StateMachineNode->GetStatePin(1);
	TestNotNull(TEXT("Idle state pin found"), IdleStatePin);
	TestNotNull(TEXT("Walk state pin found"), WalkStatePin);
	if (!IdleStatePin || !WalkStatePin)
	{
		return false;
	}

	IdleStatePin->MakeLinkTo(IdleContent->GetOutputPin());
	WalkStatePin->MakeLinkTo(WalkContent->GetOutputPin());

	UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
	for (UEdGraphNode* GraphNode : Graph->Nodes)
	{
		SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
		if (SinkNode)
		{
			break;
		}
	}
	TestNotNull(TEXT("Sink node found"), SinkNode);
	if (!SinkNode)
	{
		return false;
	}

	SinkNode->GetInputPin()->BreakAllPinLinks();
	SinkNode->GetInputPin()->MakeLinkTo(StateMachineNode->GetOutputPin());

	// Compile
	FKismetEditorUtilities::CompileBlueprint(Blueprint);

	UVoxelAnimGeneratedClass* GeneratedClass = Cast<UVoxelAnimGeneratedClass>(Blueprint->GeneratedClass);
	TestNotNull(TEXT("Compilation generates a VoxelAnimGeneratedClass"), GeneratedClass);
	if (!GeneratedClass)
	{
		return false;
	}

	// Run runtime test BEFORE save to capture expected behavior
	UVoxelAnimGraphInstance* InstanceBefore = NewObject<UVoxelAnimGraphInstance>(
		GetTransientPackage(),
		GeneratedClass);
	TestNotNull(TEXT("Runtime instance created"), InstanceBefore);
	if (!InstanceBefore)
	{
		return false;
	}

	UVoxelAnimCompilerTestInstance* TestInstanceBefore = Cast<UVoxelAnimCompilerTestInstance>(InstanceBefore);
	TestNotNull(TEXT("Test instance cast"), TestInstanceBefore);
	if (!TestInstanceBefore)
	{
		return false;
	}

	InstanceBefore->Initialize(nullptr);

	// Find state machine via property iteration
	FVoxelAnimNode_StateMachine* StateMachineBefore = nullptr;
	for (FStructProperty* Prop : GeneratedClass->GetAnimNodeProperties())
	{
		if (Prop->Struct == FVoxelAnimNode_StateMachine::StaticStruct())
		{
			StateMachineBefore = Prop->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(InstanceBefore);
			break;
		}
	}
	TestNotNull(TEXT("State machine found before save"), StateMachineBefore);
	if (!StateMachineBefore)
	{
		return false;
	}

	TestEqual(TEXT("Initial state is Idle (before save)"),
		StateMachineBefore->GetCurrentStateName().ToString(), FString(TEXT("Idle")));

	// Transition
	InstanceBefore->TickAnimation(0.25f);

	TestEqual(TEXT("Transitioned to Walk (before save)"),
		StateMachineBefore->GetCurrentStateName().ToString(), FString(TEXT("Walk")));

	const int32 EnteredBefore = TestInstanceBefore->EnteredStates.Num();
	const int32 ExitedBefore = TestInstanceBefore->ExitedStates.Num();
	const FName LastEnteredBefore = TestInstanceBefore->EnteredStates.IsValidIndex(EnteredBefore - 1)
		? TestInstanceBefore->EnteredStates[EnteredBefore - 1] : NAME_None;
	const FName LastExitedBefore = TestInstanceBefore->ExitedStates.IsValidIndex(ExitedBefore - 1)
		? TestInstanceBefore->ExitedStates[ExitedBefore - 1] : NAME_None;

	TestEqual(TEXT("OnEnter called for Idle then Walk (before save)"), EnteredBefore, 2);
	TestEqual(TEXT("Last entered is Walk (before save)"), LastEnteredBefore.ToString(), FString(TEXT("Walk")));
	TestEqual(TEXT("OnExit called for Idle (before save)"), ExitedBefore, 1);
	TestEqual(TEXT("Last exited is Idle (before save)"), LastExitedBefore.ToString(), FString(TEXT("Idle")));

	// Save the package
	const FString SavedPackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimGraphCompileSaveLoadSaved_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* SavedPackage = CreatePackage(*SavedPackageName);
	Blueprint->Rename(*FPaths::GetBaseFilename(SavedPackageName), SavedPackage);
	// AnimationGraph must have a different name to avoid conflict with the blueprint
	Blueprint->AnimationGraph->Rename(TEXT("AnimGraph"), SavedPackage);

	const FString SaveFilename = FPackageName::LongPackageNameToFilename(SavedPackageName, FPackageName::GetAssetPackageExtension());

	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = RF_Public | RF_Standalone;
	SaveArgs.SaveFlags = SAVE_None;

	bool bSaved = UPackage::SavePackage(SavedPackage, Blueprint, *SaveFilename, SaveArgs);
	TestTrue(TEXT("Package saved successfully"), bSaved);
	if (!bSaved)
	{
		return false;
	}

	// Load the package in a fresh context
	UPackage* LoadedPackage = LoadPackage(nullptr, *SavedPackageName, LOAD_None);
	TestNotNull(TEXT("Package loaded successfully"), LoadedPackage);
	if (!LoadedPackage)
	{
		return false;
	}

	// Find the loaded blueprint by iterating objects in the package
	UVoxelAnimBlueprint* LoadedBlueprint = nullptr;
	for (TObjectIterator<UVoxelAnimBlueprint> It; It; ++It)
	{
		if (It->GetOutermost() == LoadedPackage)
		{
			LoadedBlueprint = *It;
			break;
		}
	}
	TestNotNull(TEXT("Blueprint loaded from package"), LoadedBlueprint);
	if (!LoadedBlueprint)
	{
		return false;
	}

	// Recompile loaded blueprint
	FKismetEditorUtilities::CompileBlueprint(LoadedBlueprint);

	UVoxelAnimGeneratedClass* LoadedGeneratedClass = Cast<UVoxelAnimGeneratedClass>(LoadedBlueprint->GeneratedClass);
	TestNotNull(TEXT("Loaded blueprint compiles"), LoadedGeneratedClass);
	if (!LoadedGeneratedClass)
	{
		return false;
	}

	// Run runtime test AFTER load
	UVoxelAnimGraphInstance* InstanceAfter = NewObject<UVoxelAnimGraphInstance>(
		GetTransientPackage(),
		LoadedGeneratedClass);
	TestNotNull(TEXT("Runtime instance created after load"), InstanceAfter);
	if (!InstanceAfter)
	{
		return false;
	}

	UVoxelAnimCompilerTestInstance* TestInstanceAfter = Cast<UVoxelAnimCompilerTestInstance>(InstanceAfter);
	TestNotNull(TEXT("Test instance cast after load"), TestInstanceAfter);
	if (!TestInstanceAfter)
	{
		return false;
	}

	InstanceAfter->Initialize(nullptr);

	FVoxelAnimNode_StateMachine* StateMachineAfter = nullptr;
	for (FStructProperty* Prop : LoadedGeneratedClass->GetAnimNodeProperties())
	{
		if (Prop->Struct == FVoxelAnimNode_StateMachine::StaticStruct())
		{
			StateMachineAfter = Prop->ContainerPtrToValuePtr<FVoxelAnimNode_StateMachine>(InstanceAfter);
			break;
		}
	}
	TestNotNull(TEXT("State machine found after load"), StateMachineAfter);
	if (!StateMachineAfter)
	{
		return false;
	}

	TestEqual(TEXT("Initial state is Idle (after load)"),
		StateMachineAfter->GetCurrentStateName().ToString(), FString(TEXT("Idle")));

	// Transition
	InstanceAfter->TickAnimation(0.25f);

	TestEqual(TEXT("Transitioned to Walk (after load)"),
		StateMachineAfter->GetCurrentStateName().ToString(), FString(TEXT("Walk")));

	const int32 EnteredAfter = TestInstanceAfter->EnteredStates.Num();
	const int32 ExitedAfter = TestInstanceAfter->ExitedStates.Num();
	const FName LastEnteredAfter = TestInstanceAfter->EnteredStates.IsValidIndex(EnteredAfter - 1)
		? TestInstanceAfter->EnteredStates[EnteredAfter - 1] : NAME_None;
	const FName LastExitedAfter = TestInstanceAfter->ExitedStates.IsValidIndex(ExitedAfter - 1)
		? TestInstanceAfter->ExitedStates[ExitedAfter - 1] : NAME_None;

	TestEqual(TEXT("OnEnter called for Idle then Walk (after load)"), EnteredAfter, 2);
	TestEqual(TEXT("Last entered is Walk (after load)"), LastEnteredAfter.ToString(), FString(TEXT("Walk")));
	TestEqual(TEXT("OnExit called for Idle (after load)"), ExitedAfter, 1);
	TestEqual(TEXT("Last exited is Idle (after load)"), LastExitedAfter.ToString(), FString(TEXT("Idle")));

	// Verify behavior matches
	TestEqual(TEXT("Entered states count matches before/after load"), EnteredAfter, EnteredBefore);
	TestEqual(TEXT("Exited states count matches before/after load"), ExitedAfter, ExitedBefore);
	TestEqual(TEXT("Last entered state matches before/after load"), LastEnteredAfter, LastEnteredBefore);
	TestEqual(TEXT("Last exited state matches before/after load"), LastExitedAfter, LastExitedBefore);

	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FVoxelAnimStateMachineEditorGraphTest,
	"VoxelAnim.Graph.StateMachine.EditorGraph",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FVoxelAnimStateMachineEditorGraphTest::RunTest(const FString& Parameters)
{
	const FString PackageName = FString::Printf(
		TEXT("/Temp/VoxelAnimStateMachineEditorGraph_%s"),
		*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	UPackage* Package = CreatePackage(*PackageName);

	UVoxelAnimBlueprintFactory* Factory = NewObject<UVoxelAnimBlueprintFactory>();
	UVoxelAnimBlueprint* Blueprint = Cast<UVoxelAnimBlueprint>(Factory->FactoryCreateNew(
		UVoxelAnimBlueprint::StaticClass(),
		Package,
		TEXT("TestAnimBP"),
		RF_Public | RF_Standalone | RF_Transactional,
		nullptr,
		nullptr));
	TestNotNull(TEXT("The factory creates a Voxel Animation Blueprint"), Blueprint);
	if (!Blueprint || !Blueprint->AnimationGraph)
	{
		return false;
	}

	UEdGraph* Graph = Blueprint->AnimationGraph.Get();
	UVoxelAnimGraphNode_StateMachine* StateMachineNode =
		NewObject<UVoxelAnimGraphNode_StateMachine>(Graph);
	Graph->AddNode(StateMachineNode, true, true);
	StateMachineNode->CreateNewGuid();
	StateMachineNode->PostPlacedNewNode();
	StateMachineNode->AllocateDefaultPins();

	UVoxelAnimStateMachineGraph* StateMachineGraph = StateMachineNode->EnsureStateMachineGraph();
	TestNotNull(TEXT("The state machine owns an editor sub-graph"), StateMachineGraph);
	if (!StateMachineGraph)
	{
		return false;
	}

	TestFalse(
		TEXT("The state machine sub-graph uses a non-K2 schema for its UEdGraphNode nodes"),
		StateMachineGraph->GetSchema()->IsA<UEdGraphSchema_K2>());

	UVoxelAnimStateMachineGraphNode_Entry* EntryNode = nullptr;
	for (UEdGraphNode* Node : StateMachineGraph->Nodes)
	{
		EntryNode = Cast<UVoxelAnimStateMachineGraphNode_Entry>(Node);
		if (EntryNode)
		{
			break;
		}
	}
	TestNotNull(TEXT("The state machine sub-graph contains its Entry node"), EntryNode);

	UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
	for (UEdGraphNode* Node : Graph->Nodes)
	{
		SinkNode = Cast<UVoxelAnimGraphNode_Sink>(Node);
		if (SinkNode)
		{
			break;
		}
	}
	TestNotNull(TEXT("The animation graph contains its output node"), SinkNode);
	if (!EntryNode || !SinkNode || !StateMachineNode->GetOutputPin() || !SinkNode->GetInputPin())
	{
		return false;
	}

	UEdGraphPin* SinkInputPin = SinkNode->GetInputPin();
	SinkInputPin->BreakAllPinLinks();
	TestTrue(
		TEXT("The animation graph schema creates the state-machine-to-output link"),
		Graph->GetSchema()->TryCreateConnection(StateMachineNode->GetOutputPin(), SinkInputPin));
	TestTrue(
		TEXT("The output input pin is linked to the state machine"),
		SinkInputPin->LinkedTo.Contains(StateMachineNode->GetOutputPin()));

	return true;
}

#endif
