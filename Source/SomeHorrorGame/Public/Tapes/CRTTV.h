// SomeHorrorGame TM

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/Interactable.h"
#include "CRTTV.generated.h"

UENUM(BlueprintType)
enum class ETVState : uint8
{
	Idle,
	Initializing,
	Playing
};

class AVHSTape;

UCLASS()
class SOMEHORRORGAME_API ACRTTV : public AActor, public IInteractable
{
	GENERATED_BODY()
	
public:	
	// Sets default values for this actor's properties
	ACRTTV();
	
	virtual void Interact_Implementation(AActor* Interactor, UPrimitiveComponent* Component) override;
	virtual bool CanInteract_Implementation(AActor* Interactor, UPrimitiveComponent* Component) const override;
	
	UFUNCTION()
	void OnMediaFinished();
	
	UFUNCTION(BlueprintCallable)
	void EjectTape();
	
	UFUNCTION(BlueprintCallable)
	void InsertTape(AVHSTape* Tape);
public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class USceneComponent> SceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UCameraComponent> ViewCam;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UStaticMeshComponent> TVMesh;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<class UMediaSoundComponent> MediaSoundComponent;
	
	UPROPERTY(BlueprintReadOnly)
	bool bIsZoomed;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<class ASHGPlayer> Player;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<AVHSTape> CurrentTape;
	
	UPROPERTY(BlueprintReadOnly)
	ETVState State;
	
	UPROPERTY(EditAnywhere)
	int ScreenMatIndex = 2;
	
	UPROPERTY(BlueprintReadOnly)
	TObjectPtr<UMaterialInstanceDynamic> ScreenMID;
	
	UPROPERTY(EditAnywhere, Category = "TV|Sound")
	TObjectPtr<USoundMix> FocusSoundMix;
	
	UPROPERTY(EditDefaultsOnly, Category = "TV|Media")
	TObjectPtr<class UMediaPlayer> MediaPlayer;
protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

public:
	// Called every frame
	virtual void Tick(float DeltaTime) override;
	
	virtual void OnItemApply_Implementation(AActor* Interactor, AItem* Item, UPrimitiveComponent* Component) override;
	virtual bool CanApply_Implementation(AActor* Interactor, AItem* Item, UPrimitiveComponent* Component) override;	

	void ResetPlayer();
	
	void ZoomPlayerIn(ASHGPlayer* NewPlayer);
	
	void SetState(ETVState NewState);
	
	UFUNCTION()
	void OnMediaOpened(FString OpenedUrl);
};
