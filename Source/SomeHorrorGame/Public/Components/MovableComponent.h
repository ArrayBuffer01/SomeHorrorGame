// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "MovableComponent.generated.h"


UENUM(BlueprintType)
enum class EMovableState : uint8
{
	Closed,
	Open,
	Opening,
	Closing
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnMovableStateChanged, EMovableState, NewState);

/**
 * 
 */
UCLASS(ClassGroup=(Custom), meta = (BlueprintSpawnableComponent))
class SOMEHORRORGAME_API UMovableComponent : public UStaticMeshComponent
{
	GENERATED_BODY()
	UMovableComponent();
protected:
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
public:
	UFUNCTION(BlueprintCallable)
	void Open();
	UFUNCTION(BlueprintCallable)
	void Close();
	UFUNCTION(BlueprintCallable)
	void Toggle();
public:

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FTransform ClosedTransform;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	FTransform OpenTransform;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float MoveDuration;

	UPROPERTY(EditAnywhere, Category = "Movement")
	float EaseExponent;
	
	UPROPERTY(BlueprintReadOnly)
	EMovableState State;
	
	UPROPERTY(BlueprintAssignable)
	FOnMovableStateChanged OnMovableStateChanged;
private:
	float Alpha = 0.f;
	float TargetAlpha = 0.f;
};
