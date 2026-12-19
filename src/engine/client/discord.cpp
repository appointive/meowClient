#include "discord_activity.h"

#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/discord.h>
#include <engine/shared/config.h>

#if defined(CONF_DISCORD)
#if defined(CONF_FAMILY_WINDOWS)
// The SDK includes DXGI, whose COM IStorage conflicts with the engine interface.
#define IStorage DiscordWindowsIStorage
#endif
#include <discord_game_sdk.h>
#if defined(CONF_FAMILY_WINDOWS)
#undef IStorage
#endif

typedef enum EDiscordResult(DISCORD_API *FDiscordCreate)(DiscordVersion, struct DiscordCreateParams *, struct IDiscordCore **);

#if defined(CONF_DISCORD_DYNAMIC)
#include <dlfcn.h>
static FDiscordCreate GetDiscordCreate()
{
	void *pSdk = dlopen("discord_game_sdk.so", RTLD_NOW);
	if(!pSdk)
	{
		return nullptr;
	}
	return (FDiscordCreate)dlsym(pSdk, "DiscordCreate");
}
#else
static FDiscordCreate GetDiscordCreate()
{
	return DiscordCreate;
}
#endif

class CDiscord : public IDiscord
{
	using EActivity = MeowPresence::EActivity;
	FDiscordCreate m_pfnCreate;
	IDiscordCore *m_pCore = nullptr;
	IDiscordActivityManager *m_pManager = nullptr;
	IClient *m_pClient = nullptr;

	EStatus m_Status = EStatus::OFF;
	EActivity m_Activity = EActivity::MENU;
	int64_t m_AppId = 0;
	int64_t m_Since = 0;
	int64_t m_NextUpdate = 0;
	int64_t m_NextConnection = 0;
	bool m_Dirty = true;
	bool m_Arcade = false;
	bool m_Playing = false;
	bool m_Public = false;
	bool m_ShareMap = false;
	char m_aMap[MAX_MAP_LENGTH] = {};
	int m_Players = 0;

	bool Connect()
	{
		DiscordCreateParams Params;
		DiscordCreateParamsSetDefault(&Params);
		Params.client_id = m_AppId;
		Params.flags = DiscordCreateFlags_NoRequireDiscord;
		const EDiscordResult Result = m_pfnCreate(DISCORD_VERSION, &Params, &m_pCore);
		if(Result != DiscordResult_Ok)
		{
			m_pCore = nullptr;
			return false;
		}
		m_pManager = m_pCore->get_activity_manager(m_pCore);
		m_Status = EStatus::CONNECTING;
		m_Dirty = true;
		return true;
	}

	void Disconnect()
	{
		if(m_pCore)
		{
			m_pManager->clear_activity(m_pManager, nullptr, nullptr);
			m_pCore->run_callbacks(m_pCore);
			m_pCore->destroy(m_pCore);
			m_pCore = nullptr;
			m_pManager = nullptr;
		}
		m_NextConnection = 0;
		m_NextUpdate = 0;
		m_Status = EStatus::OFF;
	}

	static void DISCORD_CALLBACK OnPublished(void *pData, EDiscordResult Result)
	{
		auto *pSelf = static_cast<CDiscord *>(pData);
		if(Result == DiscordResult_Ok)
			pSelf->m_Status = EStatus::ACTIVE;
		else
		{
			pSelf->m_Status = EStatus::RETRYING;
			pSelf->m_Dirty = true;
		}
	}

	void Publish()
	{
		DiscordActivity Activity{};
		Activity.type = DiscordActivityType_Playing;
		str_copy(Activity.details, "MeowClient");
		MeowPresence::FormatState(Activity.state, m_Activity, m_Public, m_ShareMap, m_aMap, m_Players);
		Activity.timestamps.start = m_Since;
		str_copy(Activity.assets.large_image, m_AppId == MeowPresence::DDNET_ID ? "ddnet_logo" : "meow_logo");
		str_copy(Activity.assets.large_text, "MeowClient");
		m_pManager->update_activity(m_pManager, &Activity, this, OnPublished);
	}

public:
	explicit CDiscord(FDiscordCreate pfnCreate) :
		m_pfnCreate(pfnCreate) {}
	~CDiscord() override { Disconnect(); }

	EStatus Status() const override { return m_Status; }
	void SetArcade(bool Active) override { m_Arcade = Active; }

	void Update() override
	{
		// The engine creates this interface before the user config is loaded.
		// Only initialize Discord after an explicit opt-in.
		if(!g_Config.m_MeowDiscord)
		{
			if(m_Status != EStatus::OFF)
				Disconnect();
			return;
		}
		const int64_t Id = MeowPresence::ApplicationId(g_Config.m_MeowDiscordAppId);
		if(Id != m_AppId)
		{
			Disconnect();
			m_AppId = Id;
		}
		if(!Id)
		{
			m_Status = EStatus::INVALID_ID;
			return;
		}

		const int64_t Now = time_get();
		if(Now < m_NextConnection)
			return;
		if((!m_pCore && !Connect()) || m_pCore->run_callbacks(m_pCore) != DiscordResult_Ok)
		{
			Disconnect();
			m_NextConnection = Now + time_freq() * 15;
			m_Status = EStatus::RETRYING;
			return;
		}

		if(!m_pClient)
			m_pClient = Kernel()->RequestInterface<IClient>();
		const EActivity Activity = g_Config.m_ClEditor                               ? EActivity::EDITOR :
					   m_pClient->State() == IClient::STATE_DEMOPLAYBACK ? EActivity::DEMO :
					   m_Playing                                         ? EActivity::PLAYING :
					   m_Arcade                                          ? EActivity::ARCADE :
											       EActivity::MENU;
		if(m_Activity != Activity || m_Since == 0)
		{
			m_Activity = Activity;
			m_Since = time_timestamp();
			m_Dirty = true;
		}
		if(m_ShareMap != (g_Config.m_MeowDiscordMap != 0))
		{
			m_ShareMap = g_Config.m_MeowDiscordMap != 0;
			m_Dirty = true;
		}
		if(m_Dirty && Now >= m_NextUpdate)
		{
			m_Dirty = false;
			m_NextUpdate = Now + time_freq() * 5;
			Publish();
		}
	}

	void ClearGameInfo() override
	{
		m_Playing = false;
		m_Public = false;
		m_aMap[0] = '\0';
		m_Players = 0;
		m_Dirty = true;
	}

	void SetGameInfo(const CServerInfo &ServerInfo, bool Registered) override
	{
		ClearGameInfo();
		m_Playing = true;
		m_Public = Registered;
		UpdateServerInfo(ServerInfo);
		UpdatePlayerCount(ServerInfo.m_NumPlayers);
		m_Since = time_timestamp();
	}

	void UpdateServerInfo(const CServerInfo &ServerInfo) override
	{
		if(!m_Playing || !m_Public || str_comp(m_aMap, ServerInfo.m_aMap) == 0)
			return;
		str_copy(m_aMap, ServerInfo.m_aMap);
		m_Dirty |= m_ShareMap;
	}

	void UpdatePlayerCount(int Count) override
	{
		if(!m_Playing || !m_Public || Count == m_Players)
			return;
		m_Players = Count;
		m_Dirty |= m_ShareMap;
	}
};

static IDiscord *CreateDiscordImpl()
{
	FDiscordCreate pfnCreate = GetDiscordCreate();
	return pfnCreate ? new CDiscord(pfnCreate) : nullptr;
}
#else
static IDiscord *CreateDiscordImpl()
{
	return nullptr;
}
#endif

class CDiscordStub : public IDiscord
{
	void Update() override {}
	void ClearGameInfo() override {}
	void SetGameInfo(const CServerInfo &ServerInfo, bool Registered) override {}
	void UpdateServerInfo(const CServerInfo &ServerInfo) override {}
	void UpdatePlayerCount(int Count) override {}
};

IDiscord *CreateDiscord()
{
	IDiscord *pDiscord = CreateDiscordImpl();
	if(pDiscord)
	{
		return pDiscord;
	}
	return new CDiscordStub();
}
