#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "BoneParamCopySettings.generated.h"

class USkeleton;

UCLASS()
class UBoneParamCopySettings : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Source")
	TObjectPtr<USkeleton> TemplateSkeleton = nullptr;

	UPROPERTY(EditAnywhere, Category = "Target")
	TArray<TObjectPtr<USkeleton>> TargetSkeletons;

	UPROPERTY(EditAnywhere, Category = "Copy Options")
	bool bCopyBlendMasks = true;

	UPROPERTY(EditAnywhere, Category = "Copy Options", meta = (DisplayName = "Copy Bone Sockets (Skeleton Sockets)"))
	bool bCopyBoneSockets = true;

	UPROPERTY(EditAnywhere, Category = "Copy Options", meta = (DisplayName = "Copy Slot Groups (Skeleton + Montage Slots)"))
	bool bCopySlotGroups = true;

	void ResetTargets()
	{
		TargetSkeletons.Reset();
	}
};
