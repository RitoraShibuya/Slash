// Fill out your copyright notice in the Description page of Project Settings.


#include "SlashAnimInstance.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

void USlashAnimInstance::NativeInitializeAnimation() {
    Super::NativeInitializeAnimation();

    OwnerCharacter = Cast<ACharacter>(GetOwningActor());

    if (OwnerCharacter)
    {
        OwnerMovement = OwnerCharacter->GetCharacterMovement();
    }
}

void USlashAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
    Super::NativeUpdateAnimation(DeltaSeconds);

    if (!OwnerCharacter ||!OwnerMovement)
    {
        return;
    }

    Velocity = OwnerCharacter->GetVelocity();

    Speed = Velocity.Size();

    if (Speed > 100.0f) {
        bIsMoving = true;
    }
    else {
        bIsMoving = false;
    }

    bIsInAir = OwnerMovement->IsFalling();
}