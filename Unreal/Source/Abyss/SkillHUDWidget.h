#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SkillHUDWidget.generated.h"

class UImage;
class UProgressBar;
class UTextBlock;
class USkillManager;

UCLASS()
class ABYSS_API USkillHUDWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;


	UPROPERTY(meta = (BindWidget))
	UProgressBar* PlayerHealthBar;


	//Конус
	UPROPERTY(meta = (BindWidget))
	UImage* ConeIconImage;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* ConeCooldownBar;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* ConeKeyText;

	//Бумеранг
	UPROPERTY(meta = (BindWidget))
	UImage* BoomerangIconImage;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* BoomerangCooldownBar;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* BoomerangKeyText;

	//Семя порчи
	UPROPERTY(meta = (BindWidget))
	UImage* SeedIconImage;

	UPROPERTY(meta = (BindWidget))
	UProgressBar* SeedCooldownBar;

	UPROPERTY(meta = (BindWidget))
	UTextBlock* SeedKeyText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill UI")
	FText ConeDisplayKey = FText::FromString(TEXT("E"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill UI")
	FText BoomerangDisplayKey = FText::FromString(TEXT("Q"));

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skill UI")
	FText SeedDisplayKey = FText::FromString(TEXT("C"));

private:

	UFUNCTION()
	void HandlePlayerHealthChanged(float CurrentHealth, float MaxHealth);


	UPROPERTY()
	USkillManager* LinkedSkillManager;

	float ConeTotalCooldown = 1.0f;
	float BoomerangTotalCooldown = 1.0f;
	float SeedTotalCooldown = 1.0f;

	UFUNCTION()
	void HandleConeActivated(float CooldownDuration);

	UFUNCTION()
	void HandleBoomerangActivated(float CooldownDuration);

	UFUNCTION()
	void HandleSeedActivated(float CooldownDuration);
};
