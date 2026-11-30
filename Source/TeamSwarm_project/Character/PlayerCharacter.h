// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "../Core/HBCharacterBase.h"
#include "PlayerCharacter.generated.h"

// 컴포넌트 클래스 선언
class USpringArmComponent;
class UCameraComponent;
class UInputMappingContext;
class UInputAction;

// Enhanced Input 구조체 선언
struct FInputActionValue;

UCLASS()
class TEAMSWARM_PROJECT_API APlayerCharacter : public AHBCharacterBase
{
	GENERATED_BODY()
	
public:
	APlayerCharacter();

protected:
	virtual void BeginPlay() override;
	virtual void PawnClientRestart() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	// 입력 함수 선언
	void Move(const FInputActionValue& Value);		// 이동 처리 (WASD)
	void Look(const FInputActionValue& Value);		// 시점 처리 (마우스 이동)

	void InitializeInputMapping();
private:
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	// 카메라 컴포넌트
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	// Enhanced Input
	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;
};
