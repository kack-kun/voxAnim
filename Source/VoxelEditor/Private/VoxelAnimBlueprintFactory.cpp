// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.

#include "VoxelAnimBlueprintFactory.h"

#include "VoxelAnimBlueprint.h"
#include "VoxelAnimGeneratedClass.h"
#include "VoxelAnimGraph.h"
#include "VoxelAnimGraphInstance.h"
#include "VoxelAnimGraphNode_PlaySequence.h"
#include "VoxelAnimGraphNode_Sink.h"
#include "VoxelAnimGraphSchema.h"
#include "EdGraph/EdGraph.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"

namespace
{
	void CreateDefaultAnimationGraph(UVoxelAnimBlueprint* Blueprint)
	{
		if (!Blueprint || Blueprint->AnimationGraph)
		{
			return;
		}

		UEdGraph* Graph = FBlueprintEditorUtils::CreateNewGraph(
			Blueprint,
			TEXT("AnimGraph"),
			UVoxelAnimGraph::StaticClass(),
			UVoxelAnimGraphSchema::StaticClass());

		if (!Graph)
		{
			return;
		}

		Blueprint->AnimationGraph = Graph;

		// Add to UbergraphPages so the graph shows up in the Blueprint editor's graph tabs
		Blueprint->UbergraphPages.Add(Graph);

		Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);

		FGraphNodeCreator<UVoxelAnimGraphNode_PlaySequence> NodeCreator(*Graph);
		UVoxelAnimGraphNode_PlaySequence* PlayNode = NodeCreator.CreateNode();
		PlayNode->NodePosX = 0;
		PlayNode->NodePosY = 0;
		NodeCreator.Finalize();

		UVoxelAnimGraphNode_Sink* SinkNode = nullptr;
		for (UEdGraphNode* GraphNode : Graph->Nodes)
		{
			SinkNode = Cast<UVoxelAnimGraphNode_Sink>(GraphNode);
			if (SinkNode)
			{
				break;
			}
		}

		if (SinkNode && SinkNode->GetInputPin() && PlayNode->GetOutputPin())
		{
			SinkNode->GetInputPin()->MakeLinkTo(PlayNode->GetOutputPin());
		}

		FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
	}
}

UVoxelAnimBlueprintFactory::UVoxelAnimBlueprintFactory(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bCreateNew = true;
	bEditAfterNew = false;
	SupportedClass = UVoxelAnimBlueprint::StaticClass();
}

UObject* UVoxelAnimBlueprintFactory::FactoryCreateNew(
	UClass* Class,
	UObject* InParent,
	FName Name,
	EObjectFlags Flags,
	UObject* Context,
	FFeedbackContext* Warn)
{
	UVoxelAnimBlueprint* NewBlueprint = CastChecked<UVoxelAnimBlueprint>(
		FKismetEditorUtilities::CreateBlueprint(
			UVoxelAnimGraphInstance::StaticClass(),
			InParent,
			Name,
			BPTYPE_Normal,
			UVoxelAnimBlueprint::StaticClass(),
			UVoxelAnimGeneratedClass::StaticClass()));

	CreateDefaultAnimationGraph(NewBlueprint);
	return NewBlueprint;
}
