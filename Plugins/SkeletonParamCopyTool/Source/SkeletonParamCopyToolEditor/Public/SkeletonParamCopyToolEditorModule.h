#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class SDockTab;
class IDetailsView;
class UBoneParamCopySettings;
class FReply;

class FSkeletonParamCopyToolEditorModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;

private:
	void RegisterMenus();
	TSharedRef<SDockTab> OnSpawnPluginTab(const class FSpawnTabArgs& SpawnTabArgs);
	void PluginButtonClicked();
	FReply OnApplyButtonClicked();
	FReply OnClearTargetsClicked();

	bool CopyBlendMasks(class USkeleton* Source, class USkeleton* Target, FString& OutError) const;
	bool CopyBoneSockets(class USkeleton* Source, class USkeleton* Target, FString& OutError) const;
	bool CopySlotGroups(class USkeleton* Source, class USkeleton* Target, FString& OutError) const;
	void ShowNotification(const FString& Message, bool bSuccess) const;

private:
	TObjectPtr<UBoneParamCopySettings> SettingsObject = nullptr;
	TSharedPtr<IDetailsView> DetailsView;
};
