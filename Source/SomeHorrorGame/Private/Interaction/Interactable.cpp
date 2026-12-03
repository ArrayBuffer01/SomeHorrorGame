// Fill out your copyright notice in the Description page of Project Settings.

#include "Interaction/Interactable.h"

// Add default functionality here for any IInteractable functions that are not pure virtual.

void IInteractable::Interact_Implementation(AActor* Interactor, UPrimitiveComponent* Component)
{}

bool IInteractable::CanInteract_Implementation(AActor * Interactor, UPrimitiveComponent * Component) const
{
	return true;
}

void IInteractable::OnFocusStart_Implementation(AActor* Interactor, UPrimitiveComponent* Component)
{}

void IInteractable::OnFocusEnd_Implementation(AActor * Interactor, UPrimitiveComponent * Component)
{}

void IInteractable::OnItemApply_Implementation(AActor* Interactor, AItem* Item, UPrimitiveComponent* Component)
{
	
}

bool IInteractable::CanApply_Implementation(AActor* Interactor, AItem* Item, UPrimitiveComponent* Component)
{
	return false;
}
