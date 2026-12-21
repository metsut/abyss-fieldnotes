#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "SkillManager.generated.h"

class UNiagaraSystem;
class AABoomerangP;
class ASeedShrapnelProjectile;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAbilityUsedSignature, float, CooldownDuration);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ABYSS_API USkillManager : public UActorComponent
{
	GENERATED_BODY()

public:
	USkillManager();


	UFUNCTION(BlueprintCallable, Category = "Skills|BasicAttack")
	void PerformBasicAttack();

	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnAbilityUsedSignature OnBasicAttackPerformed;
	
	UFUNCTION(BlueprintCallable, Category = "Skills|Cone")
	void ActivateConeSkill();

	UFUNCTION(BlueprintCallable, Category = "Skills|Boomerang")
	void ThrowBoomerang();

	UFUNCTION(BlueprintCallable, Category = "Skills|CorruptionSeed")
	void CastCorruptionSeed();

	
	UFUNCTION(BlueprintCallable, Category = "Skills|Upgrades")
	void UpgradeSeedShrapnelCount(int32 BonusCount = 1);

	UFUNCTION(BlueprintPure, Category = "Skills|CorruptionSeed")
	int32 GetCurrentSeedShrapnelCount() const { return SeedMaxSecondaryTargets; }

	
	UFUNCTION(BlueprintPure, Category = "Skills|Cone")
	bool CanUseConeSkill() const { return bCanUseCone; }

	UFUNCTION(BlueprintPure, Category = "Skills|Cone")
	float GetConeRemainingCooldown() const;

	UFUNCTION(BlueprintPure, Category = "Skills|Boomerang")
	bool CanUseBoomerang() const { return bCanUseBoomerang; }

	UFUNCTION(BlueprintPure, Category = "Skills|Boomerang")
	float GetBoomerangRemainingCooldown() const;

	UFUNCTION(BlueprintPure, Category = "Skills|CorruptionSeed")
	bool CanUseSeedSkill() const { return bCanUseSeed; }

	UFUNCTION(BlueprintPure, Category = "Skills|CorruptionSeed")
	float GetSeedRemainingCooldown() const;

	UFUNCTION(BlueprintPure, Category = "Skills|Global")
	bool IsGlobalCooldownActive() const { return bIsOnGlobalCooldown; }

	UFUNCTION(BlueprintPure, Category = "Skills|Global")
	float GetGlobalRemainingCooldown() const;

	UFUNCTION(BlueprintPure, Category = "Skills|Global")
	float GetGlobalCooldownDuration() const { return GlobalCooldownDuration; }


	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnAbilityUsedSignature OnConeSkillActivated;

	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnAbilityUsedSignature OnBoomerangActivated;

	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnAbilityUsedSignature OnSeedSkillActivated;

	UPROPERTY(BlueprintAssignable, Category = "Skills|Events")
	FOnAbilityUsedSignature OnGlobalCooldownStarted;

protected:
	


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|BasicAttack")
	float BasicAttackRange = 250.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|BasicAttack")
	float BasicAttackRadius = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|BasicAttack")
	float BasicAttackDamage = 25.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|BasicAttack")
	float BasicAttackCooldown = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Global")
	float GlobalCooldownDuration = 1.0f;

	// Настройки конусной волны
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	float ConeRange = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone", meta = (ClampMin = "10.0", ClampMax = "180.0"))
	float ConeAngleDegrees = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	float ConeDamage = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	float MaxKnockbackForce = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	float MinKnockbackForce = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	float UpwardKnockbackBoost = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	float EnemyStunDuration = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	float ConeCooldown = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Cone")
	UNiagaraSystem* ConeWaveEffect;

	// Настройки бумеранга
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Boomerang")
	TSubclassOf<AABoomerangP> BoomerangClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Boomerang")
	float BoomerangDamage = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Boomerang")
	float BoomerangMaxDistance = 1200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Boomerang")
	float BoomerangSpeed = 1600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|Boomerang")
	float BoomerangCooldown = 4.0f;

	// Настройки Семени порчи
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedCastRange = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedInitialDamage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedBaseExplosionDamage = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float SeedDamageAccumulationPercent = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedDuration = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedExplosionRadius = 600.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedSecondaryDamage = 45.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	int32 SeedMaxSecondaryTargets = 3;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedShrapnelSpeed = 900.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	TSubclassOf<ASeedShrapnelProjectile> SeedShrapnelClass;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedFlightSpeed = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	float SeedCooldown = 8.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	UNiagaraSystem* SeedAttachEffect;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skills|CorruptionSeed")
	UNiagaraSystem* SeedExplosionEffect;

private:

	bool bCanBasicAttack = true;
	FTimerHandle BasicAttackTimerHandle;
	void ResetBasicAttackCooldown();


	bool bCanUseCone = true;
	bool bCanUseBoomerang = true;
	bool bCanUseSeed = true;
	bool bIsOnGlobalCooldown = false;

	FTimerHandle ConeTimerHandle;
	FTimerHandle BoomerangTimerHandle;
	FTimerHandle SeedTimerHandle;
	FTimerHandle GlobalCooldownTimerHandle;

	void ResetConeCooldown();
	void ResetBoomerangCooldown();
	void ResetSeedCooldown();
	void TriggerGlobalCooldown();
	void ResetGlobalCooldown();
};
