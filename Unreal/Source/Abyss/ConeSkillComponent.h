#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "ConeSkillComponent.generated.h"

class UNiagaraSystem;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnSkillActivatedSignature, float, CooldownDuration);

UCLASS(ClassGroup = (Custom), meta = (BlueprintSpawnableComponent))
class ABYSS_API UConeSkillComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UConeSkillComponent();

	UFUNCTION(BlueprintCallable, Category = "Skill")
	void ActivateConeSkill();

	UFUNCTION(BlueprintPure, Category = "Skill")
	bool CanUseSkill() const { return bCanUseSkill; }

	UFUNCTION(BlueprintPure, Category = "Skill")
	float GetRemainingCooldown() const;

	UPROPERTY(BlueprintAssignable, Category = "Skill|Events")
	FOnSkillActivatedSignature OnSkillActivated;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Combat")
	float SkillRange = 800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Combat", meta = (ClampMin = "10.0", ClampMax = "180.0"))
	float ConeAngleDegrees = 90.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Combat")
	float BaseDamage = 50.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Knockback")
	float MaxKnockbackForce = 1800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Knockback")
	float MinKnockbackForce = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Knockback")
	float UpwardKnockbackBoost = 350.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Knockback")
	float EnemyStunDuration = 0.45f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Cooldown")
	float CooldownDuration = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill|Visuals")
	UNiagaraSystem* ConeWaveEffect;

private:
	bool bCanUseSkill = true;
	FTimerHandle CooldownTimerHandle;

	void ResetCooldown();
};
