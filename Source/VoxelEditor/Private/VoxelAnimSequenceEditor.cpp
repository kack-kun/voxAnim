// Copyright (c) 2026 VoxAnim contributors. Licensed under the MIT License.
// See THIRD_PARTY_NOTICES.txt for third-party attributions.
#include "VoxelAnimSequenceEditor.h"

#include "AdvancedPreviewScene.h"
#include "EditorModeManager.h"
#include "EditorViewportClient.h"
#include "Editor/UnrealEdTypes.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "HitProxies.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PrimitiveDrawingUtils.h"
#include "PropertyEditorModule.h"
#include "ScopedTransaction.h"
#include "SEditorViewport.h"
#include "SnappingUtils.h"
#include "SlateOptMacros.h"
#include "UnrealWidget.h"
#include "VoxelAnimAssets.h"
#include "VoxelMeshComponent.h"
#include "Widgets/Input/SComboButton.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SCompoundWidget.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/SOverlay.h"
#include "UObject/UnrealType.h"

#define LOCTEXT_NAMESPACE "VoxelAnimSequenceEditor"

namespace
{
	const FName PreviewTabId(TEXT("VoxelAnim.Sequence.Preview"));
	const FName DetailsTabId(TEXT("VoxelAnim.Sequence.Details"));

	struct HVoxelSocketHitProxy final : public HHitProxy
	{
		DECLARE_HIT_PROXY();

		explicit HVoxelSocketHitProxy(int32 InSocketIndex)
			: HHitProxy(HPP_World)
			, SocketIndex(InSocketIndex)
		{
		}

		int32 SocketIndex;
	};

	IMPLEMENT_HIT_PROXY(HVoxelSocketHitProxy, HHitProxy);

	int32 GetPreviewFrameIndex(const UVoxelAnimSequence* Sequence, float Time)
	{
		if (!Sequence || Sequence->GetNumberOfFrames() <= 0)
		{
			return INDEX_NONE;
		}

		return Time >= Sequence->GetTotalDuration()
			? Sequence->GetNumberOfFrames() - 1
			: Sequence->GetFrameIndexAtTime(Time);
	}

	class FVoxelAnimSequenceViewportClient final : public FEditorViewportClient
	{
	public:
		FVoxelAnimSequenceViewportClient(
			FPreviewScene* InPreviewScene,
			const TSharedRef<SEditorViewport>& InViewportWidget,
			UVoxelAnimSequence* InSequence)
			: FEditorViewportClient(nullptr, InPreviewScene, InViewportWidget)
			, Sequence(InSequence)
		{
		}

		void SetSelectedSocketIndex(int32 InSocketIndex)
		{
			const UVoxelAnimSequence* CurrentSequence = Sequence.Get();
			SelectedSocketIndex = CurrentSequence
				&& CurrentSequence->Sockets.IsValidIndex(InSocketIndex)
				&& IsSocketActive(CurrentSequence->Sockets[InSocketIndex])
				? InSocketIndex
				: INDEX_NONE;
			SetWidgetMode(SelectedSocketIndex != INDEX_NONE ? SelectedWidgetMode : UE::Widget::WM_None);
			Invalidate();
		}

		void SetCurrentFrameIndex(int32 InFrameIndex)
		{
			CurrentFrameIndex = InFrameIndex;
			if (Sequence.IsValid()
				&& Sequence->Sockets.IsValidIndex(SelectedSocketIndex)
				&& !IsSocketActive(Sequence->Sockets[SelectedSocketIndex]))
			{
				SetSelectedSocketIndex(INDEX_NONE);
			}
			Invalidate();
		}

		void SetSocketWidgetMode(UE::Widget::EWidgetMode InWidgetMode)
		{
			SelectedWidgetMode = InWidgetMode;
			SetWidgetMode(SelectedSocketIndex != INDEX_NONE ? SelectedWidgetMode : UE::Widget::WM_None);
			Invalidate();
		}

		virtual FVector GetWidgetLocation() const override
		{
			return GetSelectedSocketTransform().GetLocation();
		}

		virtual FMatrix GetWidgetCoordSystem() const override
		{
			const FQuat Rotation = Sequence.IsValid()
				? Sequence->AnimDataTransform.GetRotation()
				: FQuat::Identity;
			return FTransform(Rotation, FVector::ZeroVector).ToMatrixNoScale();
		}

		virtual FMatrix GetLocalCoordinateSystem() const override
		{
			return GetWidgetCoordSystem();
		}

		virtual void Draw(const FSceneView* View, FPrimitiveDrawInterface* PDI) override
		{
			DrawSocketMarkers(PDI);
			FEditorViewportClient::Draw(View, PDI);
		}

		virtual void ProcessClick(FSceneView& View, HHitProxy* HitProxy, FKey Key, EInputEvent Event, uint32 HitX, uint32 HitY) override
		{
			if (HitProxy && HitProxy->IsA(HVoxelSocketHitProxy::StaticGetType()))
			{
				SetSelectedSocketIndex(static_cast<HVoxelSocketHitProxy*>(HitProxy)->SocketIndex);
				return;
			}

			if (HitProxy && HitProxy->IsA(HWidgetAxis::StaticGetType()))
			{
				FEditorViewportClient::ProcessClick(View, HitProxy, Key, Event, HitX, HitY);
				return;
			}

			if (Key == EKeys::LeftMouseButton && Event == IE_Pressed)
			{
				SetSelectedSocketIndex(INDEX_NONE);
			}
			FEditorViewportClient::ProcessClick(View, HitProxy, Key, Event, HitX, HitY);
		}

		virtual bool InputWidgetDelta(FViewport* InViewport, EAxisList::Type CurrentAxis, FVector& Drag, FRotator& Rot, FVector& Scale) override
		{
			UVoxelAnimSequence* CurrentSequence = Sequence.Get();
			if (!CurrentSequence
				|| !CurrentSequence->Sockets.IsValidIndex(SelectedSocketIndex)
				|| !IsSocketActive(CurrentSequence->Sockets[SelectedSocketIndex])
				|| CurrentAxis == EAxisList::None)
			{
				return false;
			}

			CurrentSequence->Modify();
			FVoxelSequenceSocket& Socket = CurrentSequence->Sockets[SelectedSocketIndex];
			switch (GetWidgetMode())
			{
			case UE::Widget::WM_Translate:
				Socket.LocalTransform.AddToTranslation(Drag);
				break;
			case UE::Widget::WM_Rotate:
				Socket.LocalTransform.ConcatenateRotation(Rot.Quaternion());
				Socket.LocalTransform.NormalizeRotation();
				break;
			case UE::Widget::WM_Scale:
			{
				FVector ScaleDelta = Scale;
				if (!ScaleDelta.IsNearlyZero())
				{
					FSnappingUtils::AdjustPercentageBasedScale(ScaleDelta);
				}
				FVector NewScale = Socket.LocalTransform.GetScale3D() + ScaleDelta;
				NewScale.X = FMath::Max(NewScale.X, 0.01f);
				NewScale.Y = FMath::Max(NewScale.Y, 0.01f);
				NewScale.Z = FMath::Max(NewScale.Z, 0.01f);
				Socket.LocalTransform.SetScale3D(NewScale);
				break;
			}
			default:
				return false;
			}

			CurrentSequence->MarkPackageDirty();
			if (FProperty* SocketsProperty = FindFProperty<FProperty>(
				UVoxelAnimSequence::StaticClass(),
				GET_MEMBER_NAME_CHECKED(UVoxelAnimSequence, Sockets)))
			{
				FPropertyChangedEvent ChangeEvent(SocketsProperty, EPropertyChangeType::ValueSet);
				CurrentSequence->PostEditChangeProperty(ChangeEvent);
			}
			Invalidate();
			return true;
		}

		virtual void TrackingStarted(const FInputEventState& InInputState, bool bIsDraggingWidget, bool bNudge) override
		{
			FEditorViewportClient::TrackingStarted(InInputState, bIsDraggingWidget, bNudge);
			if (bIsDraggingWidget && Sequence.IsValid() && SelectedSocketIndex != INDEX_NONE)
			{
				Transaction = MakeUnique<FScopedTransaction>(LOCTEXT("EditVoxelSocket", "Edit Voxel Socket"));
				Sequence->Modify();
			}
		}

		virtual void TrackingStopped() override
		{
			FEditorViewportClient::TrackingStopped();
			Transaction.Reset();
		}

	private:
		bool IsSocketActive(const FVoxelSequenceSocket& Socket) const
		{
			return CurrentFrameIndex + 1 >= FMath::Max(Socket.StartFrame, 1);
		}

		FTransform GetSelectedSocketTransform() const
		{
			const UVoxelAnimSequence* CurrentSequence = Sequence.Get();
			if (!CurrentSequence
				|| !CurrentSequence->Sockets.IsValidIndex(SelectedSocketIndex)
				|| !IsSocketActive(CurrentSequence->Sockets[SelectedSocketIndex]))
			{
				return FTransform::Identity;
			}

			const FVoxelSequenceSocket& Socket = CurrentSequence->Sockets[SelectedSocketIndex];
			const FTransform DataTransform = CurrentSequence->AnimDataTransform;
			FTransform Result;
			Result.SetLocation(DataTransform.TransformPosition(Socket.LocalTransform.GetLocation()));
			Result.SetRotation(DataTransform.GetRotation() * Socket.LocalTransform.GetRotation());
			Result.SetScale3D(DataTransform.GetScale3D() * Socket.LocalTransform.GetScale3D());
			return Result;
		}

		void DrawSocketMarkers(FPrimitiveDrawInterface* PDI) const
		{
			const UVoxelAnimSequence* CurrentSequence = Sequence.Get();
			if (!CurrentSequence)
			{
				return;
			}

			for (int32 SocketIndex = 0; SocketIndex < CurrentSequence->Sockets.Num(); ++SocketIndex)
			{
				const FVoxelSequenceSocket& Socket = CurrentSequence->Sockets[SocketIndex];
				if (!IsSocketActive(Socket))
				{
					continue;
				}

				const FTransform DataTransform = CurrentSequence->AnimDataTransform;
				const FVector Location = DataTransform.TransformPosition(Socket.LocalTransform.GetLocation());
				const FQuat Rotation = DataTransform.GetRotation() * Socket.LocalTransform.GetRotation();
				const bool bSelected = SocketIndex == SelectedSocketIndex;
				const FLinearColor Color = bSelected ? FLinearColor::Yellow : FLinearColor(0.1f, 0.8f, 1.0f);

				PDI->SetHitProxy(new HVoxelSocketHitProxy(SocketIndex));
				DrawWireSphere(PDI, Location, Color, 6.0, 12, SDPG_Foreground, 1.5f);
				PDI->SetHitProxy(nullptr);

				if (bSelected)
				{
					DrawCoordinateSystem(PDI, Location, Rotation.Rotator(), 18.0f, SDPG_Foreground, 1.5f);
				}
			}
		}

		TWeakObjectPtr<UVoxelAnimSequence> Sequence;
		TUniquePtr<FScopedTransaction> Transaction;
		int32 SelectedSocketIndex = INDEX_NONE;
		int32 CurrentFrameIndex = 0;
		UE::Widget::EWidgetMode SelectedWidgetMode = UE::Widget::WM_Translate;
	};

	class SVoxelAnimSequencePreviewViewport final : public SEditorViewport, public FGCObject
	{
	public:
		SLATE_BEGIN_ARGS(SVoxelAnimSequencePreviewViewport) {}
			SLATE_ARGUMENT(UVoxelAnimSequence*, Sequence)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Sequence = Args._Sequence;
			PreviewScene = MakeShared<FAdvancedPreviewScene>(FPreviewScene::ConstructionValues());
			PreviewComponent = NewObject<UVoxelMeshComponent>(GetTransientPackage(), NAME_None, RF_Transient);
			PreviewScene->AddComponent(PreviewComponent, FTransform::Identity);
			SEditorViewport::Construct(SEditorViewport::FArguments());
			UpdatePreview(0.0f);
		}

		void SetTime(float InTime)
		{
			UpdatePreview(InTime);
			Invalidate();
		}

		FText GetViewLabel() const
		{
			if (!ViewportClient.IsValid())
			{
				return LOCTEXT("PerspectiveView", "Perspective");
			}

			switch (ViewportClient->GetViewportType())
			{
			case LVT_OrthoTop: return LOCTEXT("TopView", "Top");
			case LVT_OrthoBottom: return LOCTEXT("BottomView", "Bottom");
			case LVT_OrthoLeft: return LOCTEXT("LeftView", "Left");
			case LVT_OrthoRight: return LOCTEXT("RightView", "Right");
			case LVT_OrthoFront: return LOCTEXT("FrontView", "Front");
			case LVT_OrthoBack: return LOCTEXT("BackView", "Back");
			default: return LOCTEXT("PerspectiveView", "Perspective");
			}
		}

		bool IsViewType(ELevelViewportType ViewType) const
		{
			return ViewportClient.IsValid() && ViewportClient->GetViewportType() == ViewType;
		}

		void SetViewType(ELevelViewportType ViewType)
		{
			if (!ViewportClient.IsValid())
			{
				return;
			}

			const FVoxelPose* Pose = Sequence ? Sequence->GetPoseAtIndex(0) : nullptr;
			const FTransform DataTransform = Sequence ? Sequence->AnimDataTransform : FTransform::Identity;
			const FVector DataScale = DataTransform.GetScale3D().GetAbs();
			const float ModelHeight = Pose ? Pose->SizeZ * 4.0f : 32.0f;
			const float MaxDimension = Pose
				? FMath::Max3(Pose->SizeX, Pose->SizeY, Pose->SizeZ) * 4.0f * FMath::Max3(DataScale.X, DataScale.Y, DataScale.Z)
				: 64.0f;
			const FVector Focus = DataTransform.TransformPosition(FVector(0.0f, 0.0f, ModelHeight * 0.5f));
			const float Distance = FMath::Max(200.0f, MaxDimension * 2.5f);
			const float OrthoZoom = FMath::Max(1000.0f, MaxDimension * 30.0f);

			FRotator Rotation(-15.0f, -45.0f, 0.0f);
			switch (ViewType)
			{
			case LVT_OrthoTop: Rotation = FRotator(-90.0f, 0.0f, 0.0f); break;
			case LVT_OrthoBottom: Rotation = FRotator(90.0f, 0.0f, 0.0f); break;
			case LVT_OrthoLeft: Rotation = FRotator(0.0f, 90.0f, 0.0f); break;
			case LVT_OrthoRight: Rotation = FRotator(0.0f, -90.0f, 0.0f); break;
			case LVT_OrthoFront: Rotation = FRotator::ZeroRotator; break;
			case LVT_OrthoBack: Rotation = FRotator(0.0f, 180.0f, 0.0f); break;
			default: break;
			}

			ViewportClient->SetViewportType(ViewType);
			ViewportClient->SetInitialViewTransform(
				ViewType,
				Focus - Rotation.Vector() * Distance,
				Rotation,
				ViewType == LVT_Perspective ? Distance : OrthoZoom);
			ViewportClient->SetLookAtLocation(Focus);
			ViewportClient->Invalidate();
		}

		void SetSocketWidgetMode(UE::Widget::EWidgetMode WidgetMode)
		{
			if (ViewportClient.IsValid())
			{
				ViewportClient->SetSocketWidgetMode(WidgetMode);
			}
		}

		virtual void AddReferencedObjects(FReferenceCollector& Collector) override
		{
			Collector.AddReferencedObject(Sequence);
			Collector.AddReferencedObject(PreviewComponent);
		}

		virtual FString GetReferencerName() const override
		{
			return TEXT("SVoxelAnimSequencePreviewViewport");
		}

	protected:
		virtual TSharedRef<FEditorViewportClient> MakeEditorViewportClient() override
		{
			ViewportClient = MakeShared<FVoxelAnimSequenceViewportClient>(
				PreviewScene.Get(),
				StaticCastSharedRef<SEditorViewport>(SharedThis(this)),
				Sequence);
			ViewportClient->GetModeTools()->SetSupportsViewportITF(false);
			ViewportClient->SetWidgetCoordSystemSpace(COORD_Local);
			ViewportClient->SetViewMode(VMI_Lit);
			ViewportClient->SetRealtime(true);
			SetViewType(LVT_Perspective);
			return ViewportClient.ToSharedRef();
		}

	public:
		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float DeltaTime) override
		{
			SEditorViewport::Tick(AllottedGeometry, InCurrentTime, DeltaTime);
			if (PreviewScene.IsValid() && PreviewScene->GetWorld())
			{
				PreviewScene->GetWorld()->Tick(LEVELTICK_All, DeltaTime);
			}
		}

	private:
		void UpdatePreview(float Time)
		{
			if (!Sequence || !PreviewComponent)
			{
				return;
			}

			const int32 FrameIndex = GetPreviewFrameIndex(Sequence, Time);
			const FVoxelPose* Pose = Sequence->GetPoseAtIndex(FrameIndex);
			const FVoxelAnimDataSource* Data = Sequence->GetVoxelData(0);
			if (ViewportClient.IsValid())
			{
				ViewportClient->SetCurrentFrameIndex(FrameIndex);
			}
			if (Pose && Data)
			{
				PreviewComponent->SetVoxelPose(*Pose, Data->Palette, 4.0f, nullptr, Sequence->AnimDataTransform);
			}
		}

		TObjectPtr<UVoxelAnimSequence> Sequence;
		TObjectPtr<UVoxelMeshComponent> PreviewComponent;
		TSharedPtr<FAdvancedPreviewScene> PreviewScene;
		TSharedPtr<FVoxelAnimSequenceViewportClient> ViewportClient;
	};

	class SVoxelAnimSequenceEditorView final : public SCompoundWidget
	{
	public:
		SLATE_BEGIN_ARGS(SVoxelAnimSequenceEditorView) {}
			SLATE_ARGUMENT(UVoxelAnimSequence*, Sequence)
		SLATE_END_ARGS()

		void Construct(const FArguments& Args)
		{
			Sequence = Args._Sequence;
			CurrentTime = 0.0f;
			bPlaying = false;

			ChildSlot
			[
				SNew(SOverlay)
				+ SOverlay::Slot()
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().FillHeight(1.0f)
					[
						SAssignNew(Viewport, SVoxelAnimSequencePreviewViewport)
						.Sequence(Sequence)
					]
					+ SVerticalBox::Slot().AutoHeight().Padding(8.0f)
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SButton)
							.Text(LOCTEXT("PreviousFrame", "Prev"))
							.ToolTipText(LOCTEXT("PreviousFrameTooltip", "Go to the previous animation frame"))
							.OnClicked_Lambda([this]()
							{
								StepFrame(-1);
								return FReply::Handled();
							})
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SButton)
							.Text_Lambda([this]() { return bPlaying ? LOCTEXT("Pause", "Pause") : LOCTEXT("Play", "Play"); })
							.OnClicked_Lambda([this]()
							{
								bPlaying = !bPlaying;
								return FReply::Handled();
							})
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(SButton)
							.Text(LOCTEXT("NextFrame", "Next"))
							.ToolTipText(LOCTEXT("NextFrameTooltip", "Go to the next animation frame"))
							.OnClicked_Lambda([this]()
							{
								StepFrame(1);
								return FReply::Handled();
							})
						]
						+ SHorizontalBox::Slot().FillWidth(1.0f).Padding(8.0f, 0.0f).VAlign(VAlign_Center)
						[
							SNew(SSlider)
							.Value(this, &SVoxelAnimSequenceEditorView::GetSliderValue)
							.OnValueChanged(this, &SVoxelAnimSequenceEditorView::OnSliderChanged)
						]
						+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
						[
							SNew(STextBlock).Text(this, &SVoxelAnimSequenceEditorView::GetFrameLabel)
						]
					]
				]
				+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Top).Padding(8.0f)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(0.0f, 0.0f, 4.0f, 0.0f)
					[
						SNew(SComboButton)
						.ContentPadding(FMargin(6.0f, 3.0f))
						.ButtonContent()
						[
							SNew(STextBlock).Text_Lambda([this]() { return Viewport->GetViewLabel(); })
						]
						.OnGetMenuContent(this, &SVoxelAnimSequenceEditorView::MakeViewMenu)
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("MoveSocket", "Move"))
						.OnClicked_Lambda([this]()
						{
							Viewport->SetSocketWidgetMode(UE::Widget::WM_Translate);
							return FReply::Handled();
						})
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("RotateSocket", "Rotate"))
						.OnClicked_Lambda([this]()
						{
							Viewport->SetSocketWidgetMode(UE::Widget::WM_Rotate);
							return FReply::Handled();
						})
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(2.0f, 0.0f)
					[
						SNew(SButton)
						.Text(LOCTEXT("ScaleSocket", "Scale"))
						.OnClicked_Lambda([this]()
						{
							Viewport->SetSocketWidgetMode(UE::Widget::WM_Scale);
							return FReply::Handled();
						})
					]
				]
			];
		}

		virtual void Tick(const FGeometry& AllottedGeometry, const double InCurrentTime, const float DeltaTime) override
		{
			SCompoundWidget::Tick(AllottedGeometry, InCurrentTime, DeltaTime);
			const float Duration = Sequence ? Sequence->GetTotalDuration() : 0.0f;
			if (Duration <= 0.0f)
			{
				return;
			}
			if (bPlaying)
			{
				CurrentTime = FMath::Fmod(CurrentTime + DeltaTime, Duration);
			}
			Viewport->SetTime(CurrentTime);
		}

	private:
		TSharedRef<SWidget> MakeViewMenu()
		{
			FMenuBuilder MenuBuilder(true, nullptr);
			auto AddViewEntry = [this, &MenuBuilder](const FText& Label, ELevelViewportType ViewType)
			{
				MenuBuilder.AddMenuEntry(
					Label,
					FText::GetEmpty(),
					FSlateIcon(),
					FUIAction(
						FExecuteAction::CreateSP(Viewport.ToSharedRef(), &SVoxelAnimSequencePreviewViewport::SetViewType, ViewType),
						FCanExecuteAction(),
						FIsActionChecked::CreateSP(Viewport.ToSharedRef(), &SVoxelAnimSequencePreviewViewport::IsViewType, ViewType)),
					NAME_None,
					EUserInterfaceActionType::RadioButton);
			};

			AddViewEntry(LOCTEXT("PerspectiveView", "Perspective"), LVT_Perspective);
			AddViewEntry(LOCTEXT("TopView", "Top"), LVT_OrthoTop);
			AddViewEntry(LOCTEXT("BottomView", "Bottom"), LVT_OrthoBottom);
			AddViewEntry(LOCTEXT("LeftView", "Left"), LVT_OrthoLeft);
			AddViewEntry(LOCTEXT("RightView", "Right"), LVT_OrthoRight);
			AddViewEntry(LOCTEXT("FrontView", "Front"), LVT_OrthoFront);
			AddViewEntry(LOCTEXT("BackView", "Back"), LVT_OrthoBack);
			return MenuBuilder.MakeWidget();
		}

		float GetSliderValue() const
		{
			const float Duration = Sequence ? Sequence->GetTotalDuration() : 0.0f;
			return Duration > 0.0f ? FMath::Clamp(CurrentTime / Duration, 0.0f, 1.0f) : 0.0f;
		}

		void StepFrame(int32 Direction)
		{
			const int32 NumFrames = Sequence ? Sequence->GetNumberOfFrames() : 0;
			const float FrameRate = Sequence ? Sequence->GetFramesPerSecond() : 0.0f;
			if (NumFrames <= 0 || FrameRate <= 0.0f)
			{
				return;
			}

			const int32 CurrentFrameIndex = GetPreviewFrameIndex(Sequence, CurrentTime);
			const int32 NewFrameIndex = FMath::Clamp(
				(CurrentFrameIndex == INDEX_NONE ? 0 : CurrentFrameIndex) + Direction,
				0,
				NumFrames - 1);
			CurrentTime = static_cast<float>(NewFrameIndex) / FrameRate;
			bPlaying = false;
			Viewport->SetTime(CurrentTime);
		}

		void OnSliderChanged(float Value)
		{
			const float Duration = Sequence ? Sequence->GetTotalDuration() : 0.0f;
			CurrentTime = Value * Duration;
			Viewport->SetTime(CurrentTime);
		}

		FText GetFrameLabel() const
		{
			const int32 NumFrames = Sequence ? Sequence->GetNumberOfFrames() : 0;
			const int32 FrameIndex = GetPreviewFrameIndex(Sequence, CurrentTime);
			return FText::Format(
				LOCTEXT("FrameLabel", "Frame {0} / {1}"),
				FrameIndex >= 0 ? FrameIndex + 1 : 0,
				NumFrames);
		}

		TObjectPtr<UVoxelAnimSequence> Sequence;
		TSharedPtr<SVoxelAnimSequencePreviewViewport> Viewport;
		float CurrentTime = 0.0f;
		bool bPlaying = false;
	};
}

void FVoxelAnimSequenceEditor::Init(UVoxelAnimSequence* InSequence, const TSharedPtr<IToolkitHost>& InToolkitHost)
{
	Sequence = InSequence;
	FPropertyEditorModule& PropertyEditor = FModuleManager::LoadModuleChecked<FPropertyEditorModule>(TEXT("PropertyEditor"));
	FDetailsViewArgs DetailArgs;
	DetailArgs.bAllowSearch = true;
	DetailArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;
	DetailsView = PropertyEditor.CreateDetailView(DetailArgs);
	DetailsView->SetObject(Sequence);

	const TSharedRef<FTabManager::FLayout> Layout = FTabManager::NewLayout(TEXT("VoxelAnim_SequenceEditorLayout_v2"))
		->AddArea(FTabManager::NewPrimaryArea()->SetOrientation(Orient_Horizontal)
			->Split(FTabManager::NewStack()->SetSizeCoefficient(0.72f)->AddTab(PreviewTabId, ETabState::OpenedTab))
			->Split(FTabManager::NewStack()->SetSizeCoefficient(0.28f)->AddTab(DetailsTabId, ETabState::OpenedTab)));

	InitAssetEditor(EToolkitMode::Standalone, InToolkitHost, FName(TEXT("VoxelAnimSequenceEditor")), Layout, true, true, Sequence);
	RegenerateMenusAndToolbars();
}

FName FVoxelAnimSequenceEditor::GetToolkitFName() const { return FName(TEXT("VoxelAnimSequenceEditor")); }
FText FVoxelAnimSequenceEditor::GetBaseToolkitName() const { return LOCTEXT("ToolkitName", "Voxel Animation Sequence"); }
FString FVoxelAnimSequenceEditor::GetWorldCentricTabPrefix() const { return TEXT("Voxel Sequence"); }
FLinearColor FVoxelAnimSequenceEditor::GetWorldCentricTabColorScale() const { return FLinearColor(0.15f, 0.45f, 0.75f, 1.0f); }

void FVoxelAnimSequenceEditor::RegisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	FAssetEditorToolkit::RegisterTabSpawners(InTabManager);
	InTabManager->RegisterTabSpawner(PreviewTabId, FOnSpawnTab::CreateSP(this, &FVoxelAnimSequenceEditor::SpawnPreviewTab))
		.SetDisplayName(LOCTEXT("PreviewTab", "Preview"));
	InTabManager->RegisterTabSpawner(DetailsTabId, FOnSpawnTab::CreateSP(this, &FVoxelAnimSequenceEditor::SpawnDetailsTab))
		.SetDisplayName(LOCTEXT("DetailsTab", "Sequence Details"));
}

void FVoxelAnimSequenceEditor::UnregisterTabSpawners(const TSharedRef<FTabManager>& InTabManager)
{
	InTabManager->UnregisterTabSpawner(PreviewTabId);
	InTabManager->UnregisterTabSpawner(DetailsTabId);
	FAssetEditorToolkit::UnregisterTabSpawners(InTabManager);
}

void FVoxelAnimSequenceEditor::AddReferencedObjects(FReferenceCollector& Collector)
{
	Collector.AddReferencedObject(Sequence);
}

FString FVoxelAnimSequenceEditor::GetReferencerName() const { return TEXT("FVoxelAnimSequenceEditor"); }

TSharedRef<SDockTab> FVoxelAnimSequenceEditor::SpawnPreviewTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab).Label(LOCTEXT("PreviewTabLabel", "Preview"))
		[
			SNew(SVoxelAnimSequenceEditorView).Sequence(Sequence)
		];
}

TSharedRef<SDockTab> FVoxelAnimSequenceEditor::SpawnDetailsTab(const FSpawnTabArgs& Args)
{
	return SNew(SDockTab).Label(LOCTEXT("DetailsTabLabel", "Sequence Details"))[DetailsView.ToSharedRef()];
}

#undef LOCTEXT_NAMESPACE
