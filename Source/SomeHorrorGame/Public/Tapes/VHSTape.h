// SomeHorrorGame TM

#pragma once

#include "CoreMinimal.h"
#include "Interaction/Item.h"
#include "VHSTape.generated.h"

/**
 * 
 */
UCLASS()
class SOMEHORRORGAME_API AVHSTape : public AItem
{
	GENERATED_BODY()
public:
	AVHSTape();
public:
	virtual void BeginPlay() override;
	
	void PickupItem_Implementation() override;
    void ReleaseItem_Implementation() override;
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "VHS Tape")
	UStaticMeshComponent* VHSTapeMesh;
	
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "VHS Tape")
	TObjectPtr<class UFileMediaSource> TapeVideoSource;
};
