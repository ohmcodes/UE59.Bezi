#include "Misc/AutomationTest.h"
#include "Proto/ProtoGame.h"

#if WITH_DEV_AUTOMATION_TESTS

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FBeziProtoSolvableTest, "Bezi.Proto.Solvable",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::ClientContext | EAutomationTestFlags::EngineFilter)

bool FBeziProtoSolvableTest::RunTest(const FString& Parameters)
{
	TestEqual(TEXT("ten prototypes"), ProtoLibrary::Num(), 10);
	for (int32 i = 0; i < ProtoLibrary::Num(); ++i)
	{
		TUniquePtr<FProtoGame> G = ProtoLibrary::Create(i);
		if (!TestNotNull(FString::Printf(TEXT("prototype %d exists"), i + 1), G.Get())) continue;
		const FString Name = G->GetName().ToString();

		// Building nothing must not win: the impossible thing has to be built.
		const EProtoState Empty = G->RunToEnd();
		TestNotEqual(FString::Printf(TEXT("P%d %s: not solved with nothing built (%s)"), i + 1, *Name, *G->GetMessage().ToString()),
			(int32)Empty, (int32)EProtoState::Won);
		G->Stop();

		// The reference solution must be legal (tool limits, allowed cells) and must win.
		G->ApplySolution();
		TestTrue(FString::Printf(TEXT("P%d %s: has a reference solution"), i + 1, *Name), G->GetPlaced().Num() > 0);
		for (int32 t = 0; t < G->Tools.Num(); ++t)
		{
			TestTrue(FString::Printf(TEXT("P%d %s: tool %d within limit"), i + 1, *Name, t), G->Remaining(t) >= 0);
		}
		for (const TPair<FIntPoint, int32>& It : G->GetPlaced())
		{
			TestTrue(FString::Printf(TEXT("P%d %s: part at (%d,%d) is on an allowed cell"), i + 1, *Name, It.Key.X, It.Key.Y),
				G->CanPlace(It.Key, It.Value));
		}
		const EProtoState Result = G->RunToEnd();
		TestEqual(FString::Printf(TEXT("P%d %s: reference solution wins (%s, %d steps)"), i + 1, *Name, *G->GetMessage().ToString(), G->GetSteps()),
			(int32)Result, (int32)EProtoState::Won);
	}
	return true;
}

#endif
