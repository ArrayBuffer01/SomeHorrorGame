	// Fill out your copyright notice in the Description page of Project Settings.

#include "Player/SHGPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/InventoryComponent.h"
#include "Player/SHGPlayerController.h"
#include "Game/SHGGameInstance.h"
#include "Interaction/Item.h"
#include "Interaction/Interactable.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Perception/AISense_Hearing.h"

// Sets default values
ASHGPlayer::ASHGPlayer()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	// Create camera component and attach it to the root component and position it at the player's head
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetRelativeLocation(FVector(20.f, 0.f, 70.f));

	// Setup inventory
	InventoryComponent = CreateDefaultSubobject<UInventoryComponent>(TEXT("InventoryComponent"));
	ItemHolderComponent = CreateDefaultSubobject<USceneComponent>(TEXT("ItemHolderComponent"));

	ItemHolderComponent->SetupAttachment(Camera);

	// Set camera properties
	Camera->bUsePawnControlRotation = true;

	// Set default speed values
	WalkSpeed = 350.f;
	RunSpeed = 700.f;
	CrouchSpeed = 175.f;

	// Movement flags
	bCanJump = true;
	bCanSprint = true;
	bCanLook = true;
	bCanMove = true;
	bCanCrouch = true;
	bInteractionEnabled = true;

	// Set default movement properties
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
	GetCharacterMovement()->MaxWalkSpeedCrouched = CrouchSpeed;
	GetCharacterMovement()->NavAgentProps.bCanCrouch = true;
	
	GetCharacterMovement()->MaxAcceleration = 1200.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1400.f;
	GetCharacterMovement()->GroundFriction = 6.f;
	
	
	
	// Initialize default headbob values
	BobAmplitude = 3.5f;
	StepDistance = 150.f;
	StrafeRollDegrees = 1.5f;
	SprintFOVBonus = 6.f;
	CrouchCameraInterpSpeed = 10.f;
	
	BaseFOV = Camera->FieldOfView;
	BobPhase = 0.f;
	BobBlend = 0.f;
	CurrentRoll = 0.f;
	CrouchCameraOffset = 0.f;
}

// Called when the game starts or when spawned
void ASHGPlayer::BeginPlay()
{
	Super::BeginPlay();

	BaseCameraLocation = Camera->GetRelativeLocation();
	BaseFOV = Camera->FieldOfView;
	
	if (StarterItem)
	{
		const bool bSuccess = AddItem(StarterItem);
		if (bSuccess)
		{
			StarterItem->PickupItem();
			SelectItem(StarterItem);
		}
	}

	// Init GI
	GameInstance = GetGameInstance<USHGGameInstance>();

	OnPlayerInitialized();
}

bool ASHGPlayer::AddItem(AItem* Item)
{
	if (!Item) return false;

	int Index = InventoryComponent->AddItem(Item);

	if (Index != INDEX_NONE)
	{
		Item->SetActorEnableCollision(false);
		Item->SetActorHiddenInGame(true);

		Item->AttachToComponent(ItemHolderComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

		Item->SetActorRelativeTransform(Item->ItemData.HandOffset);
	}

	return Index != INDEX_NONE;
}


void ASHGPlayer::SelectItem(AItem* Item)
{
	if (!Item) return;

	if (InventoryComponent->CurrentItem && InventoryComponent->CurrentItem != Item)
	{
		InventoryComponent->CurrentItem->SetActorHiddenInGame(true);
	}
	
	const bool bSuccess = InventoryComponent->SelectItem(Item);

	if (bSuccess)
	{
		Item->SetActorHiddenInGame(false);
	}
}

void ASHGPlayer::DropItem(const FInputActionValue& Value)
{
	if (!bInteractionEnabled)
		return;
	
	AItem* CurrItem = InventoryComponent->CurrentItem;
	
	if (CurrItem)
	{
		InventoryComponent->RemoveItem(CurrItem);
		const FDetachmentTransformRules DetachmentRules(
			EDetachmentRule::KeepWorld,
			EDetachmentRule::KeepWorld,
			EDetachmentRule::KeepWorld,
			true
		);
		
		CurrItem->DetachFromActor(DetachmentRules);
		CurrItem->SetActorEnableCollision(true);
		
		if (UPrimitiveComponent* ItemRoot = Cast<UPrimitiveComponent>(CurrItem->GetRootComponent()))
		{
			ItemRoot->IgnoreActorWhenMoving(this, true);
			CurrItem->SetActorLocation(Camera->GetComponentLocation(), false, nullptr, ETeleportType::TeleportPhysics);
			CurrItem->SetActorLocation(ItemHolderComponent->GetComponentLocation(), true);
			ItemRoot->IgnoreActorWhenMoving(this, false);
		}
		
		CurrItem->ReleaseItem();
	}
}

// Called every frame
void ASHGPlayer::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	
	if (bInteractionEnabled)
		CheckInteractable();
	
	UpdateCameraJuice(DeltaTime);
}

// Called to bind functionality to input
void ASHGPlayer::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (MoveAction)
		{
			EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASHGPlayer::Move);
		}

		if (JumpAction)
		{
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ASHGPlayer::Jump);
			EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ASHGPlayer::StopJumping);
		}

		if (SprintAction)
		{
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Started, this, &ASHGPlayer::StartSprint);
			EnhancedInputComponent->BindAction(SprintAction, ETriggerEvent::Completed, this, &ASHGPlayer::EndSprint);
		}

		if (LookAction)
		{
			EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &ASHGPlayer::Look);
		}

		if (CrouchAction)
		{
			EnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &ASHGPlayer::StartCrouch);
			//enhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &ASHGPlayer::EndCrouch);
		}

		if (InteractAction)
		{
			EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Started, this, &ASHGPlayer::Interact);
			//enhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &ASHGPlayer::EndCrouch);
		}

		if (PickupAction)
		{
			EnhancedInputComponent->BindAction(PickupAction, ETriggerEvent::Started, this, &ASHGPlayer::Pickup);
		}

		if (UseItemAction)
		{
			EnhancedInputComponent->BindAction(UseItemAction, ETriggerEvent::Started, this, &ASHGPlayer::UseItem);
		}

		if (DropItemAction)
		{
			EnhancedInputComponent->BindAction(DropItemAction, ETriggerEvent::Started, this, &ASHGPlayer::DropItem);
		}

		if (MoveVerticalAction)
		{
			EnhancedInputComponent->BindAction(MoveVerticalAction, ETriggerEvent::Triggered, this, &ASHGPlayer::MoveVertical);
		}
	}
}

// Input handling actions
void ASHGPlayer::Move(const FInputActionValue& Value)
{
	if (!bCanMove) return;

	FVector2D inputVector = Value.Get<FVector2D>();

	AddMovementInput(GetActorForwardVector(), inputVector.Y);
	AddMovementInput(GetActorRightVector(), inputVector.X);
}

void ASHGPlayer::MoveVertical(const FInputActionValue& Value)
{
	if (GetCharacterMovement()->IsFlying())
	{
		const float VerticalValue = Value.Get<float>();
		AddMovementInput(FVector::UpVector, VerticalValue);
	}
}

void ASHGPlayer::Jump()
{
	if (bCanJump)
		Super::Jump();
}

void ASHGPlayer::Look(const FInputActionValue& Value)
{
	if (!bCanLook) return;

	FVector2D inputVector = Value.Get<FVector2D>() * GameInstance->Settings->SettingsData.ControlsSettings.MouseSensitivity;

	if (GameInstance->Settings->SettingsData.ControlsSettings.bInvertMouse)
	{
		inputVector.Y *= -1.f;
	}

	AddControllerYawInput(inputVector.X);
	AddControllerPitchInput(inputVector.Y);
}

void ASHGPlayer::StartCrouch(const FInputActionValue& Value)
{
	if (!bCanCrouch) return;
	IsCrouched() ? UnCrouch() : Crouch();
}

void ASHGPlayer::EndCrouch(const FInputActionValue& Value)
{
	UnCrouch();
}

void ASHGPlayer::Pickup(const FInputActionValue& Value)
{
	if (IsValid(CurrentInteractable))
	{
		if (AItem* Item = Cast<AItem>(CurrentInteractable))
		{
			Item->PickupItem();

			bool bSuccess = AddItem(Item);

			if (bSuccess)
			{
				SelectItem(Item);
			}
		}
	}
}

void ASHGPlayer::UseItem(const FInputActionValue& Value)
{
	if (InventoryComponent->CurrentItem)
	{
		if (CurrentInteractable && IInteractable::Execute_CanApply(CurrentInteractable, this, InventoryComponent->CurrentItem, CurrentInteractableComponent))
		{
			IInteractable::Execute_OnItemApply(CurrentInteractable, this, InventoryComponent->CurrentItem, CurrentInteractableComponent);
		}
		else
		{
			InventoryComponent->CurrentItem->Use(this);
		}
	}
}

void ASHGPlayer::StartSprint(const FInputActionValue& Value)
{
	if (!bCanSprint) return;

	bIsSprinting = true;
	GetCharacterMovement()->MaxWalkSpeed = RunSpeed;
}

void ASHGPlayer::EndSprint(const FInputActionValue & Value)
{
	bIsSprinting = false;
	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void ASHGPlayer::Interact(const FInputActionValue& Value)
{
	if (IsValid(CurrentInteractable) && bInteractionEnabled)
	{
		IInteractable::Execute_Interact(CurrentInteractable, this, CurrentInteractableComponent);
	}
}

void ASHGPlayer::CheckInteractable()
{
	FVector Start = Camera->GetComponentLocation();
	FVector End = Start + Camera->GetForwardVector() * 300;

	FHitResult Hit;

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params
	);
	
	AActor* newInteractable = nullptr;
	CurrentInteractableComponent = Hit.GetComponent();

	if (bHit)
	{
		if (AActor* HitActor = Hit.GetActor())
		{
			if (HitActor->GetClass()->ImplementsInterface(UInteractable::StaticClass()) && IInteractable::Execute_CanInteract(HitActor, this, CurrentInteractableComponent))
			{
				newInteractable = HitActor;
			}
		}
	}

	if (CurrentInteractable != newInteractable)
	{
		if (IsValid(CurrentInteractable))
		{
			IInteractable::Execute_OnFocusEnd(CurrentInteractable, this, CurrentInteractableComponent);
		}

		CurrentInteractable = newInteractable;

		if (IsValid(CurrentInteractable))
		{
			IInteractable::Execute_OnFocusStart(CurrentInteractable, this, CurrentInteractableComponent);
		}

		OnInteractableFocusChanged(CurrentInteractable);
	}
}

void ASHGPlayer::DisableMovementCompletely()
{
	bCanMove = false;
	bCanLook = false;
	bInteractionEnabled = false;
	bCanJump = false;
}

void ASHGPlayer::EnableMovementCompletely()
{
	bCanMove = true;
	bCanLook = true;
	bInteractionEnabled = true;
	bCanJump = true;
}

void ASHGPlayer::UpdateCameraJuice(float DeltaTime)
{
	const float Speed2D = GetVelocity().Size2D();
	const bool bGrounded = GetCharacterMovement()->IsMovingOnGround();

	BobBlend = FMath::FInterpTo(BobBlend, (bGrounded && Speed2D > 10.f) ? 1.f : 0.f, DeltaTime, 8.f);
	BobPhase += (Speed2D * DeltaTime / StepDistance) * PI;

	const float Amp = BobAmplitude * BobBlend * (bIsCrouched ? 0.5f : 1.f) * (bIsSprinting ? 1.6f : 1.f);
	const FVector BobOffset(0.f,
							FMath::Sin(BobPhase) * Amp * 0.6f,
						   -FMath::Abs(FMath::Sin(BobPhase)) * Amp);

	CrouchCameraOffset = FMath::FInterpTo(CrouchCameraOffset, 0.f, DeltaTime, CrouchCameraInterpSpeed);
	Camera->SetRelativeLocation(BaseCameraLocation + BobOffset + FVector(0.f, 0.f, CrouchCameraOffset));

	const float RightSpeed = FVector::DotProduct(GetVelocity(), GetActorRightVector());
	CurrentRoll = FMath::FInterpTo(CurrentRoll, (RightSpeed / RunSpeed) * StrafeRollDegrees, DeltaTime, 6.f);
	if (Controller)
	{
		FRotator ControlRot = Controller->GetControlRotation();
		ControlRot.Roll = CurrentRoll;
		Controller->SetControlRotation(ControlRot);
	}

	const bool bReallySprinting = bIsSprinting && Speed2D > WalkSpeed * 1.1f;
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView,
						   BaseFOV + (bReallySprinting ? SprintFOVBonus : 0.f), DeltaTime, 6.f));
}

void ASHGPlayer::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	CrouchCameraOffset += ScaledHalfHeightAdjust;
}

void ASHGPlayer::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);
	CrouchCameraOffset -= ScaledHalfHeightAdjust;
}