#include "MyGameInstance.h"
#include "WhisperManager.h"
#include "Misc/Paths.h"
#include "HAL/PlatformFilemanager.h"

void UMyGameInstance::Init()
{
	Super::Init();

	WhisperMgr = NewObject<UWhisperManager>(this);
	if (!WhisperMgr || !WhisperMgr->Initialize()) return;

	const FString ModelPath = TEXT("/Users/kerimtricic/Documents/Unreal Projects/MyProject/Saved/Whisper/Models/ggml-base.en.bin");

	WhisperMgr->RegisterModel(EWhisperModelKind::Base, ModelPath, 6);
	WhisperMgr->SetActiveModel(EWhisperModelKind::Base);
	WhisperMgr->SetLanguageAutoDetect(false);
	WhisperMgr->SetLanguage(TEXT("en"));
	WhisperMgr->SetVadEnabled(true, 0.02f);

	WhisperMgr->OnPartialTranscript.AddDynamic(this, &UMyGameInstance::OnPartial);
	WhisperMgr->OnFinalTranscript.AddDynamic(this, &UMyGameInstance::OnFinal);

	WhisperMgr->StartTranscription(-1);
}

void UMyGameInstance::Shutdown()
{
	if (WhisperMgr)
	{
		WhisperMgr->StopTranscription();
	}
	Super::Shutdown();
}

void UMyGameInstance::OnPartial(const FString& Text)
{
	UE_LOG(LogTemp, Log, TEXT("Partial: %s"), *Text);
}

void UMyGameInstance::OnFinal(const FString& Text, float StartTimeSec)
{
	UE_LOG(LogTemp, Log, TEXT("Final [%.2fs]: %s"), StartTimeSec, *Text);
}


