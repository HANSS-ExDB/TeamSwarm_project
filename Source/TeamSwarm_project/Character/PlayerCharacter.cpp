#include "PlayerCharacter.h"

#include "Camera/CameraComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"

#include "Engine/LocalPlayer.h"					//

#include "EnhancedInputComponent.h"
#include "EnhancedInputSubSystems.h"			//
#include "InputAction.h"
#include "InputMappingContext.h"

APlayerCharacter::APlayerCharacter()
{
	PrimaryActorTick.bCanEverTick = true;

	/* Character Rotation */
	// Controller 회전 시, 캐릭터가 회전하지 않도록 설정
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	/* Character Movement */
	// 캐릭터가 이동방향으로 회전하도록 설정
	GetCharacterMovement()->bOrientRotationToMovement = true;
	
	// 캐릭터 회전 속도 (Yaw 값만 회전)
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

	GetCharacterMovement()->MaxWalkSpeed = 300.0f;
	GetCharacterMovement()->JumpZVelocity = 500.0f;
	GetCharacterMovement()->AirControl = 0.35f;			// 공중상태에서 이동 입력을 얼마나 반영할지 결정하는 값 (0.0 ~ 1.0)

	/* Spring Arm */
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoon"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 350.0f;						// 스프링 암 길이
	CameraBoom->SocketOffset = FVector(0.0f, 50.0f, 60.0f);		// 	카메라 위치 미세조정
	CameraBoom->bDoCollisionTest = true;						// 카메라가 월드에 충돌하도록 설정
	
	/* Camera */
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;			// Controller 회전 시, 카메라가 회전하지 않도록 설정 (SpringArm은 Controller에 의해 회전함)
	FollowCamera->FieldOfView = 90.0f;						// 카메라 시야각 설정 (FOV)
}

void APlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	UE_LOG(LogTemp, Warning, TEXT("[Player] BeginPlay Called"));
	UE_LOG(LogTemp, Warning, TEXT("[Player] Class : %s"), *GetClass()->GetName());
	UE_LOG(LogTemp, Warning, TEXT("[Player] Controller : %s"), *GetNameSafe(GetController()));
}

void APlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	// Mapping Context 초기화 (등록)
	InitializeInputMapping();
}

void APlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent);

	if (!EnhancedInputComponent)
	{
		return;
	}

	/* Action 설정 */
	// Move
	if (MoveAction)
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Move);
	}

	// Look
	if (LookAction)
	{
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APlayerCharacter::Look);
	}

	// Jump (이 액션은 이미 ACharacter 클래스에 구현되어 있다)
	if (JumpAction)
	{
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Triggered, this, &ACharacter::Jump);
		// ETriggerEvent::Completed : 액션이 완료되었을 때 호출 (키를 한번이라도 누르고 뗐을 때)
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		// ETriggerEvent::Canceled : 액션이 1.5초 길이일 때, 1.5초가 지나도 키를 누르고 있으면 호출 or 입력 취소 처리
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
	}
}

void APlayerCharacter::InitializeInputMapping()
{
	// 현재 로컬 플레이어가 직접 Pawn을 컨트롤 하고 있는지 확인
	if (!IsLocallyControlled())
	{
		return;
	}

	// 현재 Pawn을 소유하고 있는 Controller를 가져온다
	APlayerController* PlayerController = Cast<APlayerController>(GetController());

	// Controller가 유효한지 확인
	if (!PlayerController)
	{
		return;
	}

	// 현재 PlayerController의 로컬 플레이어(클라이언트)를 가져온다
	ULocalPlayer* LocalPlayer = PlayerController->GetLocalPlayer();

	// 로컬 플레이어가 맞는지 확인
	if (!LocalPlayer)
	{
		return;
	}

	// 로컬 플레이어의 입력 매핑 서브시스템 가져오기
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);

	// ** DefaultMappingContext를 처음에 어떻게 생성하는지 궁금함 **
	if (!InputSubsystem || !DefaultMappingContext)
	{
		return;
	}

	InputSubsystem->RemoveMappingContext(DefaultMappingContext);

	InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
}

void APlayerCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}

	const FVector2D MovementInput = Value.Get<FVector2D>();					// x, y축으로 이동하는 입력 값
																			// FVector2D : x = Right/Left, y = Forward/Backward
	const FRotator ControlRotation = Controller->GetControlRotation();		// Controller의 회전 입력 값
	const FRotator YawRotation(0.0f, ControlRotation.Yaw, 0.0f);

	const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);	// Forward 방향 벡터
	const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);		// Right 방향 벡터	

	AddMovementInput(ForwardDirection, MovementInput.Y);	// Forward 방향으로 이동 (FVector2D의 y값이 Forward/Backward이다)
	AddMovementInput(RightDirection, MovementInput.X);		// Right 방향으로 이동 (FVector2D의 x값이 Right/Left이다)

	// 로그
	UE_LOG(LogTemp, Warning, TEXT("Move Input : X = %.2f, Y = %.2f"), MovementInput.X, MovementInput.Y);
}

void APlayerCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D LookInput = Value.Get<FVector2D>();

	if (Controller)
	{
		AddControllerYawInput(LookInput.X);			// 마우스 좌우 -> Yaw 회전
		AddControllerPitchInput(LookInput.Y);		// 마우스 상하 -> Pitch 회전	

		UE_LOG(LogTemp, Warning, TEXT("Yaw : %.2f, Pitch : %2.f"), LookInput.X, LookInput.Y);
	}
}