// SomeHorrorGame TM


#include "Tapes/CRTTV.h"
#include "Camera/CameraComponent.h"
#include "MediaSoundComponent.h"
#include "Tapes/VHSTape.h"
#include "Interaction/Item.h"
#include "FileMediaSource.h"
#include "MediaPlayer.h"
#include "Kismet/GameplayStatics.h"
#include "Player/SHGPlayer.h"

// Sets default values
ACRTTV::ACRTTV()
{
 	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;
	
	SceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SceneComponent"));
	
	SetRootComponent(SceneComponent);
	
	ViewCam = CreateDefaultSubobject<UCameraComponent>(TEXT("ViewCam"));
	ViewCam->SetupAttachment(RootComponent);
	
	ViewCam->SetFieldOfView(50.f);
	
	TVMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("TVMesh"));
	TVMesh->SetupAttachment(RootComponent);
	
	MediaSoundComponent = CreateDefaultSubobject<UMediaSoundComponent>(TEXT("MediaSoundComponent"));
	MediaSoundComponent->SetupAttachment(RootComponent);
	
	MediaSoundComponent->Channels = EMediaSoundChannels::Mono;
	MediaSoundComponent->bAllowSpatialization = true;
	MediaSoundComponent->bOverrideAttenuation = true;
}

// Called when the game starts or when spawned
void ACRTTV::BeginPlay()
{
	Super::BeginPlay();
	
	ScreenMID = TVMesh->CreateDynamicMaterialInstance(ScreenMatIndex);
	
	if (IsValid(MediaPlayer))
	{
		MediaPlayer->PlayOnOpen = false;
		MediaPlayer->OnEndReached.AddDynamic(this, &ACRTTV::OnMediaFinished);
		MediaPlayer->OnMediaOpened.AddDynamic(this, &ACRTTV::OnMediaOpened);
	}
	
	SetState(ETVState::Idle);
}

void ACRTTV::OnMediaFinished()
{
	EjectTape();
}

void ACRTTV::EjectTape()
{
	if (IsValid(MediaPlayer))
	{
		MediaPlayer->Close();
	}
	
	if (IsValid(Player))
	{
		ResetPlayer();
	}
	
	CurrentTape = nullptr;
	SetState(ETVState::Idle);
}

// Called every frame
void ACRTTV::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void ACRTTV::InsertTape(AVHSTape* Tape)
{
	if (!IsValid(CurrentTape) && IsValid(Tape) && IsValid(Tape->TapeVideoSource))
	{
		CurrentTape = Tape;
		MediaPlayer->OpenSource(CurrentTape->TapeVideoSource);
		SetState(ETVState::Initializing);
	}
}

void ACRTTV::Interact_Implementation(AActor* Interactor, UPrimitiveComponent* Component)
{
	/*if (ASHGPlayer* TargetPlayer = Cast<ASHGPlayer>(Interactor))
	{
		if (!bIsZoomed)
		{
			ZoomPlayerIn(TargetPlayer);
		}
		else
		{
			ResetPlayer();
		}
	}*/
}

bool ACRTTV::CanInteract_Implementation(AActor* Interactor, UPrimitiveComponent* Component) const
{
	return true;
}

void ACRTTV::OnItemApply_Implementation(AActor* Interactor, AItem* Item, UPrimitiveComponent* Component)
{
	if (ASHGPlayer* TargetPlayer = Cast<ASHGPlayer>(Interactor))
	{
		if (AVHSTape* Tape = Cast<AVHSTape>(Item))
		{
			InsertTape(Tape);
			ZoomPlayerIn(TargetPlayer);
		}
	}
}

void ACRTTV::ResetPlayer()
{
	bIsZoomed = false;
	
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		PC->SetViewTargetWithBlend(PC->GetPawn(), 1.f, VTBlend_EaseInOut, 2.f);
	}
	
	if (FocusSoundMix)
	{
		UGameplayStatics::PopSoundMixModifier(this, FocusSoundMix);
	}
	
	Player->EnableMovementCompletely();
	Player->ShowCrosshair();
	
	Player = nullptr;
}

void ACRTTV::ZoomPlayerIn(ASHGPlayer* NewPlayer)
{
	if (bIsZoomed)
		return;
	
	bIsZoomed = true;
	Player = NewPlayer;
	
	if (APlayerController* PC = Cast<APlayerController>(Player->GetController()))
	{
		PC->SetViewTargetWithBlend(this, 1.f, VTBlend_EaseInOut, 2.f);
	}
	
	if (FocusSoundMix)
	{
		UGameplayStatics::PushSoundMixModifier(this, FocusSoundMix);
	}
	
	Player->DisableMovementCompletely();
	Player->HideCrosshair();
}

bool ACRTTV::CanApply_Implementation(AActor* Interactor, AItem* Item, UPrimitiveComponent* Component)
{
	return Item->IsA(AVHSTape::StaticClass());
}

void ACRTTV::SetState(ETVState NewState)
{
	State = NewState;
	
	if (ScreenMID)
	{
		ScreenMID->SetScalarParameterValue(TEXT("VideoAlpha"), State == ETVState::Playing ? 1.f : 0.f);
	}
}

void ACRTTV::OnMediaOpened(FString OpenedUrl)
{
	if (State == ETVState::Initializing)
	{
		MediaPlayer->Play();
		SetState(ETVState::Playing);
	}
}
