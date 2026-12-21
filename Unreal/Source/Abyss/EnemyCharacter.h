#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "EnemyCharacter.generated.h"

UCLASS()
class ABYSS_API AEnemyCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AEnemyCharacter();
	bool bArenaControlled = false;
    int32 ArenaRank = 0, ArenaKind = 0;

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaTime) override;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackRange = 130.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackCooldown = 1.2f; 

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float CurrentHealth;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Damage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MoveSpeed = 300.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elite")
	float EliteStrength = 1.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elite")
	float EliteScale = 1.25f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Elite")
	bool bIsElite = false;

public:
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnEnemyAttackVisual();

	UFUNCTION(BlueprintCallable, Category = "All_Stats")
	void ApplyWaveBuff(float Strength);

	UFUNCTION(BlueprintCallable, Category = "All_Stats")
	void MakeElite();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ApplyKnockback(FVector LaunchVelocity, float StunDuration = 0.45f);

	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

private:
	bool bCanAttack = true;
	FTimerHandle AttackCooldownTimerHandle;

	void PerformAttack();
	void ResetAttackCooldown();

	UPROPERTY()
	class ACharacter* TargetPlayer;

	FTimerHandle MoveTimerHandle;
	FTimerHandle KnockbackTimerHandle;
	bool bIsKnockedBack = false;

	void MoveToPlayer();
	void RecoverFromKnockback();
};


