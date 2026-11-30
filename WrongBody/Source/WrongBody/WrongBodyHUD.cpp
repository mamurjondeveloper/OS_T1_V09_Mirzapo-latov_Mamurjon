#include "WrongBodyHUD.h"
#include "WrongBodyGameState.h"
#include "WrongBodyGameInstance.h"
#include "WrongBodyPlayerState.h"
#include "WrongBodyPlayerController.h"
#include "WrongBodyCharacter.h"
#include "WrongBodyCarryItem.h"
#include "Engine/Canvas.h"
#include "Engine/Font.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void AWrongBodyHUD::DrawHUD()
{
	Super::DrawHUD();

	if (!Canvas || !GetWorld())
	{
		return;
	}

	const AWrongBodyGameState* GS = GetWorld()->GetGameState<AWrongBodyGameState>();
	if (!GS)
	{
		return;
	}

	UFont* Font = GEngine->GetLargeFont();
	const float CenterX = Canvas->ClipX * 0.5f;

	auto DrawCenteredShadowText = [this, Font](const FString& Text, const FLinearColor& Color, float TargetCenterX, float TopY, float Scale)
	{
		float TextW = 0.0f;
		float TextH = 0.0f;
		GetTextSize(Text, TextW, TextH, Font, Scale);
		const float X = TargetCenterX - (TextW * 0.5f);
		DrawText(Text, FLinearColor(0.0f, 0.0f, 0.0f, 0.75f), X + 1.5f, TopY + 1.5f, Font, Scale, false);
		DrawText(Text, Color, X, TopY, Font, Scale, false);
	};

	// 1. Top-center Swap Countdown Bar (hidden during free-roam map building)
	if (GS->bEnableBodySwap)
	{
		const float BarWidth = 360.0f;
		const float BarHeight = 28.0f;
		const float BarX = CenterX - (BarWidth * 0.5f);
		const float BarY = 22.0f;

		const float Ratio = (GS->SwapInterval > 0.0f) ? FMath::Clamp(GS->SwapTimeRemaining / GS->SwapInterval, 0.0f, 1.0f) : 0.0f;
		FLinearColor BarColor = FLinearColor(0.15f, 0.80f, 0.45f, 0.90f);
		if (GS->SwapTimeRemaining <= 3.5f)
		{
			BarColor = FLinearColor(0.95f, 0.22f, 0.22f, 0.95f);
		}
		else if (GS->SwapTimeRemaining <= 10.0f)
		{
			BarColor = FLinearColor(0.95f, 0.72f, 0.15f, 0.90f);
		}

		DrawRect(FLinearColor(0.04f, 0.05f, 0.09f, 0.82f), BarX - 3.0f, BarY - 3.0f, BarWidth + 6.0f, BarHeight + 6.0f);
		DrawRect(BarColor, BarX, BarY, BarWidth * Ratio, BarHeight);

		const FString TimerText = FString::Printf(TEXT("SWAP IN: %.1fs  |  SWAPS: %d"), GS->SwapTimeRemaining, GS->TotalSwaps);
		DrawCenteredShadowText(TimerText, FLinearColor::White, CenterX, BarY + 5.0f, 1.0f);
	}

	// 2. Top-left Stage, Orders & Recipe Guide Panel (hidden when kitchen missions are disabled)
	if (GS->bEnableKitchenMissions)
	{
		const float PanelH = GS->bHasStageTimeLimit ? 116.0f : 90.0f;
		DrawRect(FLinearColor(0.04f, 0.05f, 0.09f, 0.82f), 20.0f, 20.0f, 320.0f, PanelH);
		const FString StageText = FString::Printf(TEXT("STAGE %d"), GS->CurrentStage);
		const FString OrderText = FString::Printf(TEXT("ORDERS: %d / %d"), GS->OrdersCompleted, GS->TargetOrders);
		DrawText(StageText, FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), 32.0f, 28.0f, Font, 1.1f, false);
		DrawText(OrderText, FLinearColor::White, 32.0f, 54.0f, Font, 1.05f, false);
		DrawText(TEXT("1.Grab [E] -> 2.OVEN -> 3.DELIVER"), FLinearColor(0.70f, 0.95f, 0.75f, 1.0f), 32.0f, 78.0f, Font, 0.90f, false);

		if (GS->bHasStageTimeLimit)
		{
			const int32 TotalSec = FMath::Max(0, FMath::CeilToInt(GS->StageTimeRemaining));
			const int32 Min = TotalSec / 60;
			const int32 Sec = TotalSec % 60;
			const FString RoundTimeText = FString::Printf(TEXT("TIME: %02d:%02d"), Min, Sec);
			const FLinearColor TimeColor = (TotalSec <= 20) ? FLinearColor(1.0f, 0.3f, 0.2f, 1.0f) : FLinearColor(0.75f, 0.92f, 1.0f, 1.0f);
			DrawText(RoundTimeText, TimeColor, 32.0f, 102.0f, Font, 1.05f, false);
		}
	}

	// 3. Stage Completed / Failed Banner & 3-2-1 Countdown Tick + Edge Pulse
	if (GS->bEnableKitchenMissions && GS->bStageCompleted)
	{
		const FString WinText = (GS->CurrentStage >= 4)
			? TEXT("ALL STAGES COMPLETE! RETURNING TO MENU...")
			: TEXT("STAGE COMPLETE! ALL ORDERS DELIVERED!");
		float WinW = 0.0f, WinH = 0.0f;
		GetTextSize(WinText, WinW, WinH, Font, 1.2f);
		const float BoxW = FMath::Max(440.0f, WinW + 64.0f);
		DrawRect(FLinearColor(0.08f, 0.62f, 0.24f, 0.92f), CenterX - BoxW * 0.5f, 102.0f, BoxW, 46.0f);
		DrawCenteredShadowText(WinText, FLinearColor::White, CenterX, 114.0f, 1.2f);
	}
	else if (GS->bEnableKitchenMissions && GS->bStageFailed)
	{
		const FString FailText = TEXT("TIME'S UP! RETRYING STAGE...");
		float FailW = 0.0f, FailH = 0.0f;
		GetTextSize(FailText, FailW, FailH, Font, 1.2f);
		const float BoxW = FMath::Max(380.0f, FailW + 64.0f);
		DrawRect(FLinearColor(0.82f, 0.14f, 0.14f, 0.92f), CenterX - BoxW * 0.5f, 102.0f, BoxW, 46.0f);
		DrawCenteredShadowText(FailText, FLinearColor::White, CenterX, 114.0f, 1.2f);
	}
	else if (GS->bEnableBodySwap && GS->SwapTimeRemaining <= 3.0f && GS->SwapTimeRemaining > 0.05f)
	{
		const int32 Sec = FMath::CeilToInt(GS->SwapTimeRemaining);
		if (Sec != LastWarnSecond)
		{
			LastWarnSecond = Sec;
			if (USoundBase* TickSfx = LoadObject<USoundBase>(nullptr, TEXT("/Game/StarterContent/Audio/Light02_Cue.Light02_Cue")))
			{
				UGameplayStatics::PlaySound2D(this, TickSfx, 0.6f, 0.9f + (3 - Sec) * 0.15f);
			}
		}

		// Subtle pulsing red screen-edge vignette during final 3 seconds
		const float Pulse = 0.18f + 0.18f * FMath::Abs(FMath::Sin(GetWorld()->GetTimeSeconds() * 9.0f));
		const FLinearColor EdgeColor(0.95f, 0.15f, 0.12f, Pulse);
		const float EdgeT = 6.0f;
		DrawRect(EdgeColor, 0.0f, 0.0f, Canvas->ClipX, EdgeT);
		DrawRect(EdgeColor, 0.0f, Canvas->ClipY - EdgeT, Canvas->ClipX, EdgeT);
		DrawRect(EdgeColor, 0.0f, EdgeT, EdgeT, Canvas->ClipY - 2.0f * EdgeT);
		DrawRect(EdgeColor, Canvas->ClipX - EdgeT, EdgeT, EdgeT, Canvas->ClipY - 2.0f * EdgeT);

		const FString WarnText = FString::Printf(TEXT("GET READY! SWAP IN %d..."), Sec);
		DrawCenteredShadowText(WarnText, FLinearColor(1.0f, 0.32f, 0.22f, 1.0f), CenterX, 62.0f, 1.25f);
	}
	else
	{
		LastWarnSecond = -1;
	}

	// 4. Recent Swap Flash
	if (GS->bEnableBodySwap)
	{
		const float TimeSinceSwap = GetWorld()->GetTimeSeconds() - GS->LastSwapWorldTime;
		if (TimeSinceSwap >= 0.0f && TimeSinceSwap < 2.2f && GS->TotalSwaps > 0)
		{
			const FString SwapMsg = TEXT("BODY SWAPPED! KEEP MOVING!");
			float MsgW = 0.0f, MsgH = 0.0f;
			GetTextSize(SwapMsg, MsgW, MsgH, Font, 1.2f);
			const float BoxW = FMath::Max(340.0f, MsgW + 56.0f);
			const float BannerY = Canvas->ClipY * 0.24f;
			DrawRect(FLinearColor(0.95f, 0.35f, 0.1f, 0.88f), CenterX - BoxW * 0.5f, BannerY, BoxW, 44.0f);
			DrawCenteredShadowText(SwapMsg, FLinearColor::White, CenterX, BannerY + 11.0f, 1.2f);
		}
	}

	// 5. Bottom-center Held Item & Controls (reflecting custom keybinds)
	if (const AWrongBodyCharacter* MyChar = Cast<AWrongBodyCharacter>(GetOwningPawn()))
	{
		FString KInteract = TEXT("E");
		FString KThrow = TEXT("F");
		FString KJump = TEXT("Space");
		FString KScore = TEXT("Tab");
		FString KMenu = TEXT("Esc");
		if (const UWrongBodyGameInstance* GI = GetGameInstance<UWrongBodyGameInstance>())
		{
			KInteract = GI->InteractKey.GetDisplayName(false).ToString();
			KThrow = GI->ThrowKey.GetDisplayName(false).ToString();
			KJump = GI->JumpKey.GetDisplayName(false).ToString();
			KScore = GI->ScoreboardKey.GetDisplayName(false).ToString();
			KMenu = GI->PauseKey.GetDisplayName(false).ToString();
		}

		const bool bShowMissionControls = (GS->bEnableKitchenMissions || GS->bEnableBodySwap);
		FString HintText;
		if (bShowMissionControls)
		{
			const FString ItemName = MyChar->HeldItem ? MyChar->HeldItem->ItemName : TEXT("Empty Hands");
			HintText = MyChar->HeldItem
				? FString::Printf(TEXT("Carrying: %s  |  [%s] Deliver/Drop  |  [RMB/%s] Throw  |  [%s] Menu"), *ItemName, *KInteract, *KThrow, *KMenu)
				: FString::Printf(TEXT("[%s] Pick Up  |  [RMB/%s] Throw  |  [%s] Jump  |  [%s] Score  |  [%s] Menu"), *KInteract, *KThrow, *KJump, *KScore, *KMenu);
		}
		else
		{
			HintText = FString::Printf(TEXT("[WASD] Move  |  [Mouse] Look  |  [%s] Jump  |  [%s] Menu"), *KJump, *KMenu);
		}

		float HintW = 0.0f, HintH = 0.0f;
		GetTextSize(HintText, HintW, HintH, Font, 1.0f);
		const float HintBoxW = FMath::Max(420.0f, HintW + 48.0f);
		DrawRect(FLinearColor(0.04f, 0.05f, 0.09f, 0.78f), CenterX - HintBoxW * 0.5f, Canvas->ClipY - 56.0f, HintBoxW, 34.0f);
		DrawCenteredShadowText(HintText, FLinearColor::White, CenterX, Canvas->ClipY - 48.0f, 1.0f);
	}

	// 6. Gameplay Center Crosshair Dot + Tab Scoreboard Overlay
	if (const AWrongBodyPlayerController* PC = Cast<AWrongBodyPlayerController>(GetOwningPlayerController()))
	{
		const bool bMissionHUD = (GS->bEnableKitchenMissions || GS->bEnableBodySwap);
		if (!PC->IsPaused() && (!bMissionHUD || !PC->bShowScoreboard) && !GS->bStageCompleted)
		{
			const float CenterY = Canvas->ClipY * 0.5f;
			DrawRect(FLinearColor(0.0f, 0.0f, 0.0f, 0.65f), CenterX - 3.0f, CenterY - 3.0f, 6.0f, 6.0f);
			DrawRect(FLinearColor(1.0f, 1.0f, 1.0f, 0.92f), CenterX - 2.0f, CenterY - 2.0f, 4.0f, 4.0f);
		}
		if (PC->bShowScoreboard && bMissionHUD)
		{
			const float BoxW = 520.0f;
			const float RowH = 30.0f;
			const float BoxH = 70.0f + GS->PlayerArray.Num() * RowH;
			const float BoxX = CenterX - BoxW * 0.5f;
			const float BoxY = Canvas->ClipY * 0.30f;

			DrawRect(FLinearColor(0.04f, 0.05f, 0.09f, 0.90f), BoxX, BoxY, BoxW, BoxH);
			DrawText(TEXT("PLAYER"), FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), BoxX + 24.0f, BoxY + 18.0f, Font, 1.05f, false);
			DrawText(TEXT("ORDERS"), FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), BoxX + 270.0f, BoxY + 18.0f, Font, 1.05f, false);
			DrawText(TEXT("SWAPS"), FLinearColor(1.0f, 0.85f, 0.2f, 1.0f), BoxX + 400.0f, BoxY + 18.0f, Font, 1.05f, false);
			DrawRect(FLinearColor(1.0f, 0.85f, 0.2f, 0.35f), BoxX + 20.0f, BoxY + 42.0f, BoxW - 40.0f, 2.0f);

			float CurY = BoxY + 54.0f;
			for (APlayerState* PSBase : GS->PlayerArray)
			{
				if (const AWrongBodyPlayerState* WBPS = Cast<AWrongBodyPlayerState>(PSBase))
				{
					const FString PName = WBPS->GetPlayerName().IsEmpty() ? TEXT("Chef") : WBPS->GetPlayerName().Left(18);
					DrawText(PName, FLinearColor::White, BoxX + 24.0f, CurY, Font, 1.0f, false);
					DrawText(FString::FromInt(WBPS->OrdersDeliveredCount), FLinearColor(0.65f, 0.95f, 0.72f, 1.0f), BoxX + 290.0f, CurY, Font, 1.0f, false);
					DrawText(FString::FromInt(WBPS->TimesSwapped), FLinearColor(0.75f, 0.88f, 1.0f, 1.0f), BoxX + 418.0f, CurY, Font, 1.0f, false);
					CurY += RowH;
				}
			}
		}
	}
}
