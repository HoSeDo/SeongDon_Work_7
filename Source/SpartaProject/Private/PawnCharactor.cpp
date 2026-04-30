#include "PawnCharactor.h"
#include "GameFramework/Pawn.h"
#include "Components/InputComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"

APawnCharactor::APawnCharactor()
{
	PrimaryActorTick.bCanEverTick = true;

    // 1. 충돌체 생성 및 루트 설정
    CapsuleComp = CreateDefaultSubobject<UCapsuleComponent>(TEXT("CapsuleComp"));
    SetRootComponent(CapsuleComp);
    CapsuleComp->SetCapsuleHalfHeight(88.0f);
    CapsuleComp->SetCapsuleRadius(34.0f);

    // [Physics 설정] 물리 시뮬레이션 비활성화
    CapsuleComp->SetSimulatePhysics(false);

    // 2. 메시 생성 및 부착
    MeshComp = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("MeshComp"));
    MeshComp->SetupAttachment(CapsuleComp);
    MeshComp->SetSimulatePhysics(false); // 메시도 물리 끔

    // 3. 스프링 암 생성 및 부착
    SpringArmComp = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArmComp"));
    SpringArmComp->SetupAttachment(CapsuleComp);
    SpringArmComp->TargetArmLength = 400.0f; // 카메라 거리
    SpringArmComp->bUsePawnControlRotation = true; // 컨트롤러 회전에 따라 카메라 회전

    // 4. 카메라 생성 및 스프링 암 끝에 부착
    CameraComp = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComp"));
    CameraComp->SetupAttachment(SpringArmComp, USpringArmComponent::SocketName);

    DirectionArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("DirectionArrow"));
    DirectionArrow->SetupAttachment(CapsuleComp); // 캡슐에 부착
}

void APawnCharactor::BeginPlay()
{
    Super::BeginPlay();

    // 1. Enhanced Input Subsystem에 IMC 등록
    if (APlayerController* PC = Cast<APlayerController>(GetController()))
    {
        if (UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
        {
            Subsystem->AddMappingContext(DefaultContext, 0);
        }
    }
}

void APawnCharactor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
}

void APawnCharactor::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{

    APawn::SetupPlayerInputComponent(PlayerInputComponent);

    // 2. 입력 액션과 함수 바인딩
    if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
    {
        // MoveAction과 LookAction이 헤더에 선언되어 있어야 합니다.
        if (MoveAction)
        {
            EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &APawnCharactor::Move);
        }

        if (LookAction)
        {
            EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &APawnCharactor::Look);
        }
    }
}

void APawnCharactor::Move(const FInputActionValue& Value)
{
    UWorld* World = GetWorld();
    if (World == nullptr)
    {
        return;
    }

    FVector2D MovementVector = Value.Get<FVector2D>();
    float DeltaTime = World->GetDeltaSeconds();

    if (Controller != nullptr)
    {
        const FVector Forward = GetActorForwardVector();
        const FVector Right = GetActorRightVector();

        FVector Direction = (Forward * MovementVector.X) + (Right * MovementVector.Y);

        AddActorWorldOffset(Direction * MoveSpeed * DeltaTime, true);
    }
}

void APawnCharactor::Look(const FInputActionValue& Value)
{
    FVector2D LookAxisVector = Value.Get<FVector2D>();
    float DeltaTime = GetWorld()->GetDeltaSeconds();

    if (Controller != nullptr)
    {
        float NewYaw = LookAxisVector.X * RotationSpeed * DeltaTime;
        AddActorLocalRotation(FRotator(0.0f, NewYaw, 0.0f));

        float NewPitch = -LookAxisVector.Y * RotationSpeed * DeltaTime;

        FRotator CurrentArmRotation = SpringArmComp->GetRelativeRotation();
        CurrentArmRotation.Pitch = FMath::Clamp(CurrentArmRotation.Pitch + NewPitch, -60.0f, 60.0f); 

        SpringArmComp->SetRelativeRotation(FRotator(CurrentArmRotation.Pitch, 0.0f, 0.0f));
    }
}

