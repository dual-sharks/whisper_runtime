#pragma once
#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "MyGameInstance.generated.h"

class UWhisperManager;

UCLASS()
class MYPROJECT_API UMyGameInstance : public UGameInstance
{
	GENERATED_BODY()
public:
	virtual void Init() override;
	virtual void Shutdown() override;

private:
	UPROPERTY()
	UWhisperManager* WhisperMgr = nullptr;

	UFUNCTION()
	void OnPartial(const FString& Text);

	UFUNCTION()
	void OnFinal(const FString& Text, float StartTimeSec);
};


