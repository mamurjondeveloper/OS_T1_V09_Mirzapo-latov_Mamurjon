#include "WrongBodyGameState.h"
#include "Net/UnrealNetwork.h"

AWrongBodyGameState::AWrongBodyGameState()
{
	bReplicates = true;
}

void AWrongBodyGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AWrongBodyGameState, SwapTimeRemaining);
	DOREPLIFETIME(AWrongBodyGameState, SwapInterval);
	DOREPLIFETIME(AWrongBodyGameState, TotalSwaps);
	DOREPLIFETIME(AWrongBodyGameState, OrdersCompleted);
	DOREPLIFETIME(AWrongBodyGameState, TargetOrders);
	DOREPLIFETIME(AWrongBodyGameState, CurrentStage);
	DOREPLIFETIME(AWrongBodyGameState, bStageCompleted);
	DOREPLIFETIME(AWrongBodyGameState, bStageFailed);
	DOREPLIFETIME(AWrongBodyGameState, StageTimeRemaining);
	DOREPLIFETIME(AWrongBodyGameState, bHasStageTimeLimit);
	DOREPLIFETIME(AWrongBodyGameState, bEnableBodySwap);
	DOREPLIFETIME(AWrongBodyGameState, bEnableKitchenMissions);
}

void AWrongBodyGameState::OnRep_TotalSwaps()
{
	if (GetWorld())
	{
		LastSwapWorldTime = GetWorld()->GetTimeSeconds();
	}
	OnBodySwapped.Broadcast(TotalSwaps);
}

void AWrongBodyGameState::OnRep_OrdersCompleted()
{
	OnOrdersChanged.Broadcast(OrdersCompleted, TargetOrders);
}
