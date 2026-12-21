#include "EnemyCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "AIController.h"
#include "TimerManager.h"

AEnemyCharacter::AEnemyCharacter()
{
	PrimaryActorTick.bCanEverTick = false;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
}

void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();

	GetCharacterMovement()->MaxWalkSpeed = MoveSpeed;
	CurrentHealth = MaxHealth;
	TargetPlayer = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);

	if (!bArenaControlled) GetWorldTimerManager().SetTimer(MoveTimerHandle, this, &AEnemyCharacter::MoveToPlayer, 0.25f, true, 0.1f);
}

void AEnemyCharacter::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AEnemyCharacter::MoveToPlayer()
{
	if (bIsKnockedBack) return;

	if (!TargetPlayer)
	{
		TargetPlayer = UGameplayStatics::GetPlayerCharacter(GetWorld(), 0);
		if (!TargetPlayer) return;
	}


	float DistanceToPlayer = FVector::Dist(GetActorLocation(), TargetPlayer->GetActorLocation());

	if (DistanceToPlayer <= AttackRange)
	{
	
		if (AAIController* AIController = Cast<AAIController>(GetController()))
		{
			AIController->StopMovement();
		}

		if (bCanAttack)
		{
			PerformAttack();
		}
	}
	else
	{
	
		if (AAIController* AIController = Cast<AAIController>(GetController()))
		{
			AIController->MoveToActor(TargetPlayer, 50.0f);
		}
	}
}

void AEnemyCharacter::PerformAttack()
{
	if (!TargetPlayer || !bCanAttack) return;

	bCanAttack = false;
	GetWorldTimerManager().SetTimer(AttackCooldownTimerHandle, this, &AEnemyCharacter::ResetAttackCooldown, AttackCooldown, false);

	
	OnEnemyAttackVisual();

	
	UGameplayStatics::ApplyDamage(TargetPlayer, Damage, GetController(), this, UDamageType::StaticClass());
}

void AEnemyCharacter::ResetAttackCooldown()
{
	bCanAttack = true;
}

void AEnemyCharacter::ApplyKnockback(FVector LaunchVelocity, float StunDuration)
{
	bIsKnockedBack = true;

	if (AAIController* AIController = Cast<AAIController>(GetController()))
	{
		AIController->StopMovement();
	}

	LaunchCharacter(LaunchVelocity, true, true);

	GetWorldTimerManager().ClearTimer(KnockbackTimerHandle);
	GetWorldTimerManager().SetTimer(KnockbackTimerHandle, this, &AEnemyCharacter::RecoverFromKnockback, StunDuration, false);
}

void AEnemyCharacter::RecoverFromKnockback()
{
	bIsKnockedBack = false;
}

void AEnemyCharacter::ApplyWaveBuff(float Strength)
{
	MaxHealth *= Strength;
	CurrentHealth = MaxHealth;
	Damage *= Strength;

	float WaveScale = 1.0f + ((Strength - 1) * 0.2f);
	SetActorScale3D(GetActorScale3D() * FMath::Max(1.0f, WaveScale));
}

void AEnemyCharacter::MakeElite()
{
	if (bIsElite) return;
	bIsElite = true;

	MaxHealth *= EliteStrength;
	CurrentHealth = MaxHealth;
	Damage *= EliteStrength;

	SetActorScale3D(GetActorScale3D() * EliteScale);
}

float AEnemyCharacter::TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser)
{
	float ActualDamage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	UE_LOG(LogTemp, Warning, TEXT("Урон прошел: %f"), DamageAmount);
	if (ActualDamage > 0.0f && CurrentHealth > 0)
	{
		CurrentHealth -= ActualDamage;
		if (CurrentHealth <= 0.0f)
		{
			GetWorldTimerManager().ClearTimer(AttackCooldownTimerHandle);
			GetWorldTimerManager().ClearTimer(MoveTimerHandle);
			GetWorldTimerManager().ClearTimer(KnockbackTimerHandle);
			Destroy();
		}
	}
	return ActualDamage;
}

