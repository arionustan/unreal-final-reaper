#include "EndtermTools.h"

#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/BTCompositeNode.h"
#include "BehaviorTree/BTDecorator.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "GameFramework/Actor.h"

namespace
{
	bool HasKey(const UBlackboardData* BB, FName Name)
	{
		for (const FBlackboardEntry& E : BB->Keys) if (E.EntryName == Name) return true;
		return false;
	}

	template <typename T>
	T* AddKey(UBlackboardData* BB, FName Name, int32& Added)
	{
		if (HasKey(BB, Name)) return nullptr;
		FBlackboardEntry E;
		E.EntryName = Name;
		T* Type = NewObject<T>(BB);
		E.KeyType = Type;
		BB->Keys.Add(E);
		++Added;
		return Type;
	}

	void Describe(const UBTCompositeNode* N, int32 Depth, FString& Out)
	{
		if (!N) return;
		Out += FString::ChrN(Depth * 2, ' ') + N->GetNodeName() + TEXT("\n");
		for (const FBTCompositeChild& C : N->Children)
		{
			for (const UBTDecorator* D : C.Decorators) if (D) Out += FString::ChrN(Depth * 2 + 2, ' ') + TEXT("[dec] ") + D->GetNodeName() + TEXT("\n");
			if (C.ChildComposite) Describe(C.ChildComposite, Depth + 1, Out);
			else if (C.ChildTask) Out += FString::ChrN(Depth * 2 + 2, ' ') + C.ChildTask->GetNodeName() + TEXT("\n");
		}
		for (const UBTService* S : N->Services) if (S) Out += FString::ChrN(Depth * 2 + 2, ' ') + TEXT("[svc] ") + S->GetNodeName() + TEXT("\n");
	}
}

int32 UEndtermTools::SetupEnemyBlackboard(UBlackboardData* BB)
{
	if (!BB) return -1;
	int32 Added = 0;
	if (UBlackboardKeyType_Object* O = AddKey<UBlackboardKeyType_Object>(BB, TEXT("TargetActor"), Added)) O->BaseClass = AActor::StaticClass();
	AddKey<UBlackboardKeyType_Vector>(BB, TEXT("HomeLocation"), Added);
	AddKey<UBlackboardKeyType_Vector>(BB, TEXT("MoveLocation"), Added);
	AddKey<UBlackboardKeyType_Float>(BB, TEXT("DistanceToTarget"), Added);
	BB->MarkPackageDirty();
	return Added;
}

bool UEndtermTools::AssignBlackboard(UBehaviorTree* BT, UBlackboardData* BB)
{
	if (!BT || !BB) return false;
	BT->BlackboardAsset = BB;
	BT->MarkPackageDirty();
	return true;
}

FString UEndtermTools::DescribeTree(UBehaviorTree* BT)
{
	if (!BT) return TEXT("null");
	FString Out = FString::Printf(TEXT("BB=%s\n"), BT->BlackboardAsset ? *BT->BlackboardAsset->GetName() : TEXT("none"));
	Describe(BT->RootNode, 0, Out);
	return Out;
}
