#include "SkeletonParamCopyToolEditorModule.h"

#include "BoneParamCopySettings.h"
#include "Animation/Skeleton.h"
#include "Framework/Docking/TabManager.h"
#include "Framework/Notifications/NotificationManager.h"
#include "ScopedTransaction.h"
#include "IDetailsView.h"
#include "Modules/ModuleManager.h"
#include "PropertyEditorModule.h"
#include "ToolMenus.h"
#include "UObject/UnrealType.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"
#include "Widgets/Notifications/SNotificationList.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "FSkeletonParamCopyToolEditorModule"

static const FName SkeletonParamCopyToolTabName("SkeletonParamCopyToolTab");

void FSkeletonParamCopyToolEditorModule::StartupModule()
{
	FGlobalTabmanager::Get()->RegisterNomadTabSpawner(
		SkeletonParamCopyToolTabName,
		FOnSpawnTab::CreateRaw(this, &FSkeletonParamCopyToolEditorModule::OnSpawnPluginTab)
	)
	.SetDisplayName(LOCTEXT("TabDisplayName", "Skeleton Param Copy Tool"))
	.SetMenuType(ETabSpawnerMenuType::Hidden);

	UToolMenus::RegisterStartupCallback(
		FSimpleMulticastDelegate::FDelegate::CreateRaw(this, &FSkeletonParamCopyToolEditorModule::RegisterMenus)
	);

	SettingsObject = NewObject<UBoneParamCopySettings>(GetTransientPackage(), NAME_None, RF_Transient);
}

void FSkeletonParamCopyToolEditorModule::ShutdownModule()
{
	UToolMenus::UnRegisterStartupCallback(this);
	UToolMenus::UnregisterOwner(this);
	FGlobalTabmanager::Get()->UnregisterNomadTabSpawner(SkeletonParamCopyToolTabName);
}

void FSkeletonParamCopyToolEditorModule::RegisterMenus()
{
	FToolMenuOwnerScoped OwnerScoped(this);

	UToolMenu* ToolsMenu = UToolMenus::Get()->ExtendMenu("LevelEditor.MainMenu.Tools");
	FToolMenuSection& Section = ToolsMenu->FindOrAddSection("Tools");
	Section.AddMenuEntry(
		"OpenSkeletonParamCopyTool",
		LOCTEXT("MenuLabel", "Skeleton Param Copy Tool"),
		LOCTEXT("MenuTooltip", "Copy blend masks, bone sockets and slot groups from a template skeleton to target skeletons."),
		FSlateIcon(),
		FUIAction(FExecuteAction::CreateRaw(this, &FSkeletonParamCopyToolEditorModule::PluginButtonClicked))
	);
}

TSharedRef<SDockTab> FSkeletonParamCopyToolEditorModule::OnSpawnPluginTab(const FSpawnTabArgs& SpawnTabArgs)
{
	if (!SettingsObject)
	{
		SettingsObject = NewObject<UBoneParamCopySettings>(GetTransientPackage(), NAME_None, RF_Transient);
	}

	if (!DetailsView.IsValid())
	{
		FPropertyEditorModule& PropertyEditorModule = FModuleManager::LoadModuleChecked<FPropertyEditorModule>("PropertyEditor");

		FDetailsViewArgs DetailsViewArgs;
		DetailsViewArgs.bAllowSearch = true;
		DetailsViewArgs.bHideSelectionTip = true;
		DetailsViewArgs.NameAreaSettings = FDetailsViewArgs::HideNameArea;

		DetailsView = PropertyEditorModule.CreateDetailView(DetailsViewArgs);
		DetailsView->SetObject(SettingsObject);
	}

	return SNew(SDockTab)
		.TabRole(ETabRole::NomadTab)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot()
			.FillHeight(1.f)
			.Padding(8.f)
			[
				DetailsView.ToSharedRef()
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(8.f, 2.f)
			[
				SNew(SSeparator)
			]
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(8.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(0.f, 0.f, 8.f, 0.f)
				[
					SNew(SButton)
					.Text(LOCTEXT("ApplyButton", "Copy To Targets"))
					.ToolTipText(LOCTEXT("ApplyButtonTooltip", "Apply selected copy options to all target skeletons."))
					.OnClicked_Raw(this, &FSkeletonParamCopyToolEditorModule::OnApplyButtonClicked)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				[
					SNew(SButton)
					.Text(LOCTEXT("ClearTargetsButton", "Clear Targets"))
					.OnClicked_Raw(this, &FSkeletonParamCopyToolEditorModule::OnClearTargetsClicked)
				]
			]
		];
}

void FSkeletonParamCopyToolEditorModule::PluginButtonClicked()
{
	FGlobalTabmanager::Get()->TryInvokeTab(SkeletonParamCopyToolTabName);
}

FReply FSkeletonParamCopyToolEditorModule::OnApplyButtonClicked()
{
	if (!SettingsObject || !SettingsObject->TemplateSkeleton)
	{
		ShowNotification(TEXT("Please assign a template skeleton first."), false);
		return FReply::Handled();
	}

	if (SettingsObject->TargetSkeletons.Num() == 0)
	{
		ShowNotification(TEXT("Please assign at least one target skeleton."), false);
		return FReply::Handled();
	}

	if (!SettingsObject->bCopyBlendMasks && !SettingsObject->bCopyBoneSockets && !SettingsObject->bCopySlotGroups)
	{
		ShowNotification(TEXT("No copy option is enabled."), false);
		return FReply::Handled();
	}

	int32 SuccessCount = 0;
	int32 FailCount = 0;

	const FScopedTransaction Transaction(LOCTEXT("CopySkeletonParametersTransaction", "Copy Skeleton Parameters"));

	for (USkeleton* TargetSkeleton : SettingsObject->TargetSkeletons)
	{
		if (!TargetSkeleton)
		{
			++FailCount;
			continue;
		}

		if (TargetSkeleton == SettingsObject->TemplateSkeleton)
		{
			++FailCount;
			continue;
		}

		TargetSkeleton->Modify();

		FString ErrorMessage;
		bool bOk = true;

		if (SettingsObject->bCopyBlendMasks)
		{
			bOk &= CopyBlendMasks(SettingsObject->TemplateSkeleton, TargetSkeleton, ErrorMessage);
		}

		if (bOk && SettingsObject->bCopyBoneSockets)
		{
			bOk &= CopyBoneSockets(SettingsObject->TemplateSkeleton, TargetSkeleton, ErrorMessage);
		}

		if (bOk && SettingsObject->bCopySlotGroups)
		{
			bOk &= CopySlotGroups(SettingsObject->TemplateSkeleton, TargetSkeleton, ErrorMessage);
		}

		if (bOk)
		{
			TargetSkeleton->MarkPackageDirty();
			TargetSkeleton->PostEditChange();
			++SuccessCount;
		}
		else
		{
			++FailCount;
		}
	}

	if (FailCount == 0)
	{
		ShowNotification(FString::Printf(TEXT("Copy completed. %d skeleton(s) updated."), SuccessCount), true);
		return FReply::Handled();
	}

	const FString SummaryMessage = FString::Printf(
		TEXT("Copy finished with warnings. Success: %d, Failed: %d."),
		SuccessCount,
		FailCount
	);
	ShowNotification(SummaryMessage, false);

	return FReply::Handled();
}

FReply FSkeletonParamCopyToolEditorModule::OnClearTargetsClicked()
{
	if (SettingsObject)
	{
		SettingsObject->Modify();
		SettingsObject->ResetTargets();
		if (DetailsView.IsValid())
		{
			DetailsView->ForceRefresh();
		}
	}
	return FReply::Handled();
}

bool FSkeletonParamCopyToolEditorModule::CopyBlendMasks(USkeleton* Source, USkeleton* Target, FString& OutError) const
{
	if (!Source || !Target)
	{
		OutError = TEXT("Invalid source or target skeleton.");
		return false;
	}

	const FArrayProperty* BlendProfilesProperty = FindFProperty<FArrayProperty>(USkeleton::StaticClass(), TEXT("BlendProfiles"));
	if (!BlendProfilesProperty)
	{
		OutError = TEXT("Could not find BlendProfiles property on USkeleton.");
		return false;
	}

	const FObjectPropertyBase* InnerObjectProperty = CastField<FObjectPropertyBase>(BlendProfilesProperty->Inner);
	if (!InnerObjectProperty)
	{
		OutError = TEXT("BlendProfiles is not an object array.");
		return false;
	}

	FScriptArrayHelper SourceArray(
		BlendProfilesProperty,
		BlendProfilesProperty->ContainerPtrToValuePtr<void>(Source)
	);

	FScriptArrayHelper TargetArray(
		BlendProfilesProperty,
		BlendProfilesProperty->ContainerPtrToValuePtr<void>(Target)
	);

	TargetArray.EmptyValues();
	TargetArray.AddValues(SourceArray.Num());

	for (int32 Index = 0; Index < SourceArray.Num(); ++Index)
	{
		UObject* SourceProfile = InnerObjectProperty->GetObjectPropertyValue(SourceArray.GetRawPtr(Index));
		UObject* DuplicatedProfile = nullptr;

		if (SourceProfile)
		{
			DuplicatedProfile = DuplicateObject<UObject>(SourceProfile, Target, SourceProfile->GetFName());
			if (!DuplicatedProfile)
			{
				OutError = FString::Printf(TEXT("Failed to duplicate blend profile %s."), *SourceProfile->GetName());
				return false;
			}
		}

		InnerObjectProperty->SetObjectPropertyValue(TargetArray.GetRawPtr(Index), DuplicatedProfile);
	}

	return true;
}

bool FSkeletonParamCopyToolEditorModule::CopyBoneSockets(USkeleton* Source, USkeleton* Target, FString& OutError) const
{
	if (!Source || !Target)
	{
		OutError = TEXT("Invalid source or target skeleton.");
		return false;
	}

	const FArrayProperty* SocketsProperty = FindFProperty<FArrayProperty>(USkeleton::StaticClass(), TEXT("Sockets"));
	if (!SocketsProperty)
	{
		OutError = TEXT("Could not find Sockets property on USkeleton.");
		return false;
	}

	const FObjectPropertyBase* InnerObjectProperty = CastField<FObjectPropertyBase>(SocketsProperty->Inner);
	if (!InnerObjectProperty)
	{
		OutError = TEXT("Sockets is not an object array.");
		return false;
	}

	FScriptArrayHelper SourceArray(
		SocketsProperty,
		SocketsProperty->ContainerPtrToValuePtr<void>(Source)
	);

	FScriptArrayHelper TargetArray(
		SocketsProperty,
		SocketsProperty->ContainerPtrToValuePtr<void>(Target)
	);

	TargetArray.EmptyValues();
	TargetArray.AddValues(SourceArray.Num());

	for (int32 Index = 0; Index < SourceArray.Num(); ++Index)
	{
		UObject* SourceSocket = InnerObjectProperty->GetObjectPropertyValue(SourceArray.GetRawPtr(Index));
		UObject* DuplicatedSocket = nullptr;

		if (SourceSocket)
		{
			DuplicatedSocket = DuplicateObject<UObject>(SourceSocket, Target, SourceSocket->GetFName());
			if (!DuplicatedSocket)
			{
				OutError = FString::Printf(TEXT("Failed to duplicate skeleton socket %s."), *SourceSocket->GetName());
				return false;
			}
		}

		InnerObjectProperty->SetObjectPropertyValue(TargetArray.GetRawPtr(Index), DuplicatedSocket);
	}

	return true;
}

bool FSkeletonParamCopyToolEditorModule::CopySlotGroups(USkeleton* Source, USkeleton* Target, FString& OutError) const
{
	if (!Source || !Target)
	{
		OutError = TEXT("Invalid source or target skeleton.");
		return false;
	}

	const FProperty* SlotGroupsProperty = FindFProperty<FProperty>(USkeleton::StaticClass(), TEXT("SlotGroups"));
	if (!SlotGroupsProperty)
	{
		OutError = TEXT("Could not find SlotGroups property on USkeleton.");
		return false;
	}

	SlotGroupsProperty->CopyCompleteValue_InContainer(Target, Source);
	return true;
}

void FSkeletonParamCopyToolEditorModule::ShowNotification(const FString& Message, bool bSuccess) const
{
	FNotificationInfo Info(FText::FromString(Message));
	Info.ExpireDuration = 4.f;
	Info.bUseSuccessFailIcons = true;

	const TSharedPtr<SNotificationItem> NotificationItem = FSlateNotificationManager::Get().AddNotification(Info);
	if (NotificationItem.IsValid())
	{
		NotificationItem->SetCompletionState(bSuccess ? SNotificationItem::CS_Success : SNotificationItem::CS_Fail);
	}
}

IMPLEMENT_MODULE(FSkeletonParamCopyToolEditorModule, SkeletonParamCopyToolEditor)

#undef LOCTEXT_NAMESPACE
