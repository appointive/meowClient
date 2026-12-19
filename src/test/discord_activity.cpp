#include <engine/client/discord_activity.h>

#include <gtest/gtest.h>

TEST(MeowPresence, ApplicationId)
{
	using namespace MeowPresence;
	EXPECT_EQ(ApplicationId(""), DDNET_ID);
	EXPECT_EQ(ApplicationId("1234567890123456789"), 1234567890123456789LL);
	for(const char *pInvalid : {"0", "-1", "123xyz", "9223372036854775808"})
		EXPECT_EQ(ApplicationId(pInvalid), 0);
}

TEST(MeowPresence, PublicMapRequiresConsent)
{
	using namespace MeowPresence;
	char aState[128];
	FormatState(aState, EActivity::PLAYING, false, true, "Private map", 12);
	EXPECT_STREQ(aState, "In game");
	FormatState(aState, EActivity::PLAYING, true, false, "Public map", 12);
	EXPECT_STREQ(aState, "In game");
	FormatState(aState, EActivity::PLAYING, true, true, "Sakura", 12);
	EXPECT_STREQ(aState, "Sakura · 12 players");
	FormatState(aState, EActivity::PLAYING, true, true, "Frost", 1);
	EXPECT_STREQ(aState, "Frost · 1 player");
	FormatState(aState, EActivity::MENU, true, true, "Previous map", 12);
	EXPECT_STREQ(aState, "In the menus");
	FormatState(aState, EActivity::ARCADE, false, false, "", 0);
	EXPECT_STREQ(aState, "Playing Starfall");
}
