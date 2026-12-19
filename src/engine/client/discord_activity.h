#ifndef ENGINE_CLIENT_DISCORD_ACTIVITY_H
#define ENGINE_CLIENT_DISCORD_ACTIVITY_H

#include <base/str.h>

#include <charconv>
#include <cstdint>

namespace MeowPresence
{
	constexpr int64_t DDNET_ID = 752165779117441075;

	inline int64_t ApplicationId(const char *pText)
	{
		if(!pText[0])
			return DDNET_ID;
		int64_t Id = 0;
		const char *pEnd = pText + str_length(pText);
		const auto Result = std::from_chars(pText, pEnd, Id);
		return Result.ec == std::errc{} && Result.ptr == pEnd && Id > 0 ? Id : 0;
	}

	enum class EActivity
	{
		MENU,
		ARCADE,
		EDITOR,
		DEMO,
		PLAYING
	};

	// Only public map information can be added to the status. Server names,
	// addresses, invite secrets and player identities stay out of this API.
	inline void FormatState(char (&aState)[128], EActivity Activity, bool Public, bool ShareMap, const char *pMap, int Count)
	{
		switch(Activity)
		{
		case EActivity::ARCADE:
			str_copy(aState, "Playing Starfall");
			break;
		case EActivity::EDITOR:
			str_copy(aState, "Editing a map");
			break;
		case EActivity::DEMO:
			str_copy(aState, "Watching a demo");
			break;
		case EActivity::PLAYING:
			if(Public && ShareMap && pMap[0] && str_utf8_check(pMap))
			{
				if(Count > 0)
					str_format(aState, sizeof(aState), "%s · %d %s", pMap, Count, Count == 1 ? "player" : "players");
				else
					str_copy(aState, pMap);
				str_sanitize_cc(aState);
			}
			else
				str_copy(aState, "In game");
			break;
		case EActivity::MENU:
			str_copy(aState, "In the menus");
			break;
		}
	}
}

#endif
