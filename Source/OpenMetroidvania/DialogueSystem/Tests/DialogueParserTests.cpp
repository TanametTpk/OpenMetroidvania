#if WITH_DEV_AUTOMATION_TESTS

#include "DialogueParser.h"
#include "Misc/AutomationTest.h"
#include "Containers/StringConv.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDialogueParserValidTest,
	"OpenMetroidvania.Dialogue.Parser.ValidScripts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDialogueParserValidTest::RunTest(const FString& Parameters)
{
	const FString Source = TEXT("\n Perica : \"Question: \\\"something\\\"\"\r\n\r\nEndmin: \"คำตอบ\\\\done\"\n");
	TArray<FDialogueLine> Lines;
	FString Error;
	TestTrue(TEXT("Valid script parses"), FDialogueParser::Parse(Source, Lines, Error));
	TestEqual(TEXT("Blank lines are ignored"), Lines.Num(), 2);
	if (Lines.Num() == 2)
	{
		TestEqual(TEXT("Speaker is trimmed"), Lines[0].Speaker.ToString(), FString(TEXT("Perica")));
		TestEqual(TEXT("Colon and escaped quote are preserved"), Lines[0].Text.ToString(), FString(TEXT("Question: \"something\"")));
		TestEqual(TEXT("Unicode and escaped slash are preserved"), Lines[1].Text.ToString(), FString(TEXT("คำตอบ\\done")));
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDialogueParserInvalidTest,
	"OpenMetroidvania.Dialogue.Parser.InvalidScripts",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDialogueParserInvalidTest::RunTest(const FString& Parameters)
{
	const TArray<FString> InvalidScripts = {
		TEXT(""),
		TEXT("No colon"),
		TEXT(": \"No speaker\""),
		TEXT("Speaker: No quote"),
		TEXT("Speaker: \"No closing quote"),
		TEXT("Speaker: \"Text\" trailing"),
		TEXT("Speaker: \"Bad\\nEscape\"")
	};

	for (int32 Index = 0; Index < InvalidScripts.Num(); ++Index)
	{
		TArray<FDialogueLine> Lines;
		FString Error;
		TestFalse(*FString::Printf(TEXT("Invalid script %d is rejected"), Index), FDialogueParser::Parse(InvalidScripts[Index], Lines, Error));
		TestTrue(*FString::Printf(TEXT("Invalid script %d reports an error"), Index), !Error.IsEmpty());
		TestTrue(*FString::Printf(TEXT("Invalid script %d leaves no partial lines"), Index), Lines.IsEmpty());
	}
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDialoguePathNormalizationTest,
	"OpenMetroidvania.Dialogue.Paths.Normalization",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDialoguePathNormalizationTest::RunTest(const FString& Parameters)
{
	FString DialogueId;
	FString Error;
	TestTrue(TEXT("Extensionless ID is accepted"), FDialogueParser::NormalizeDialogueId(TEXT("story_1/a"), DialogueId, Error));
	TestEqual(TEXT("Extensionless ID is unchanged"), DialogueId, FString(TEXT("story_1/a")));
	TestTrue(TEXT("Explicit extension is accepted"), FDialogueParser::NormalizeDialogueId(TEXT("story_1\\a.TXT"), DialogueId, Error));
	TestEqual(TEXT("Extension and separators are normalized"), DialogueId, FString(TEXT("story_1/a")));
	TestFalse(TEXT("Traversal is rejected"), FDialogueParser::NormalizeDialogueId(TEXT("../a"), DialogueId, Error));
	TestFalse(TEXT("Nested traversal is rejected"), FDialogueParser::NormalizeDialogueId(TEXT("story/../a"), DialogueId, Error));
	TestFalse(TEXT("Absolute drive path is rejected"), FDialogueParser::NormalizeDialogueId(TEXT("C:/Dialogues/a"), DialogueId, Error));
	TestFalse(TEXT("Empty ID is rejected"), FDialogueParser::NormalizeDialogueId(TEXT("  "), DialogueId, Error));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(
	FDialogueUtf8ValidationTest,
	"OpenMetroidvania.Dialogue.Parser.StrictUtf8",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FDialogueUtf8ValidationTest::RunTest(const FString& Parameters)
{
	const FString Expected = TEXT("Perica: \"สวัสดี\"");
	FTCHARToUTF8 Converter(*Expected);
	TArray<uint8> ValidBytes;
	ValidBytes.Append(reinterpret_cast<const uint8*>(Converter.Get()), Converter.Length());

	FString Decoded;
	FString Error;
	TestTrue(TEXT("Valid UTF-8 decodes"), FDialogueParser::DecodeUtf8(ValidBytes, Decoded, Error));
	TestEqual(TEXT("UTF-8 round-trips"), Decoded, Expected);

	const TArray<uint8> InvalidBytes = { 0xE0, 0x80, 0x80 };
	TestFalse(TEXT("Overlong UTF-8 is rejected"), FDialogueParser::DecodeUtf8(InvalidBytes, Decoded, Error));
	return true;
}

#endif
