// SomeHorrorGame TM

#include "Tapes/VHSTape.h"

AVHSTape::AVHSTape()
{
	VHSTapeMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("VHSTapeMesh"));
	VHSTapeMesh->SetupAttachment(RootComponent);
	
	ItemData.ItemName = "VHS Tape";
	ItemData.ItemDescription = "To be played on a CRT TV.";
}

void AVHSTape::BeginPlay()
{
	Super::BeginPlay();
}

void AVHSTape::PickupItem_Implementation()
{
	VHSTapeMesh->SetSimulatePhysics(false);
}

void AVHSTape::ReleaseItem_Implementation()
{
	VHSTapeMesh->SetSimulatePhysics(true);
}
