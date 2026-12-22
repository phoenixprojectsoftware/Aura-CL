#include <KeyValues.h>
#include <IEngineVGui.h>

#include <vgui/ISurface.h>
#include <vgui_controls/AnimationController.h>

#include "client_viewport.h"
#include "score_panel.h"
#include "chat_panel.h"
#include "vote_panel.h"

#include "bridge.h"

#include "../client_vgui.h"
#include "../hud.h"

CClientViewport* g_pViewport = nullptr;

CClientViewport::CClientViewport()
	: BaseClass(nullptr, "CClientViewport"),
	m_pScorePanel(nullptr),
	m_pChatPanel(nullptr),
	m_pVotePanel(nullptr)
{
	Assert(!g_pViewport);
	g_pViewport = this;

	SetParent(g_pEngineVGui->GetPanel(PANEL_CLIENTDLL));

	SetKeyBoardInputEnabled(false);
	SetMouseInputEnabled(false);

	ReloadScheme("ui/resource/ClientScheme.res");
	InvalidateLayout(true, true);

	m_pScorePanel = new CScorePanel(this);
	m_pChatPanel = new CChatPanel(this);
	m_pVotePanel = new CVotePanel(this);

	m_pVotePanel->SetParent(g_pEngineVGui->GetPanel(PANEL_ROOT));
	m_pVotePanel->SetZPos(100);
	m_pVotePanel->InvalidateLayout(true, true);

	PerformLayout();
	HideClientUI();
}

CClientViewport::~CClientViewport()
{
	if (m_pVotePanel)
	{
		delete m_pVotePanel;
		m_pVotePanel = nullptr;
	}

	if (g_pViewport == this)
	{
		g_pViewport = nullptr;
	}
}

void CClientViewport::Start()
{
	// The scoreboard is created in the constructor.
	//
	// We retain this function because Start() is part of the normal
	// IClientVGUI lifecycle and may be useful for future panels.
}

void CClientViewport::VidInit()
{
	InvalidateLayout(true, true);

	if (m_pScorePanel)
		m_pScorePanel->Reset();

	if (m_pVotePanel)
		m_pVotePanel->Reset();
}

void CClientViewport::ReloadScheme(const char* fromFile)
{
	if (fromFile != nullptr)
	{
		vgui2::HScheme scheme =
			vgui2::scheme()->LoadSchemeFromFile(fromFile, "HudScheme");

		SetScheme(scheme);
		SetProportional(true);
	}
}

void CClientViewport::ActivateClientUI()
{
	SetVisible(true);
}

void CClientViewport::HideClientUI()
{
	HideScoreBoard();
	SetVisible(false);
}

bool CClientViewport::IsScoreBoardVisible() const
{
	return m_pScorePanel && m_pScorePanel->IsVisible();
}

void CClientViewport::ShowScoreBoard()
{
	// The parent viewport must be visible or its visible children will not draw.
	SetVisible(true);

	// remain passive until the first click activates interaction
	SetMouseInputEnabled(false);

	if (m_pScorePanel)
		m_pScorePanel->ShowPanel(true);
}

void CClientViewport::HideScoreBoard()
{
	// the intermission scoreboard remains on-screen until we leave
	if (gHUD.m_iIntermission)
		return;

	SetMouseInputEnabled(false);

	if (m_pScorePanel)
		m_pScorePanel->ShowPanel(false);
}

void CClientViewport::PerformLayout()
{
	BaseClass::PerformLayout();

	int wide = 640;
	int tall = 480;

	vgui2::surface()->GetScreenSize(wide, tall);

	// Previously the viewport was only 10x10 pixels. A full-screen parent is
	// required for centrally positioned HUD panels.
	SetBounds(0, 0, wide, tall);

	if (m_pScorePanel)
		m_pScorePanel->InvalidateLayout(true);

	if (m_pVotePanel)
		m_pVotePanel->InvalidateLayout(true);
}

void CClientViewport::StartChatMessageMode(int messageMode)
{
	if (!IsChatEnabled())
		return;

	if (m_pScorePanel && m_pScorePanel->IsVisible())
	{
		HideScoreBoard();
	}

	ActivateClientUI();

	SetVisible(true);
	SetKeyBoardInputEnabled(true);

	if (m_pChatPanel)
	{
		m_pChatPanel->StartMessageMode(messageMode);
	}
}

void CClientViewport::StopChatMessageMode()
{
	if (m_pChatPanel)
	{
		m_pChatPanel->StopMessageMode();
	}

	SetKeyBoardInputEnabled(false);

	SetMouseInputEnabled(false);
}

void CClientViewport::PrintChat(const char* text, int clientIndex)
{
	if (!IsChatEnabled())
		return;

	SetVisible(true);

	if (m_pChatPanel)
	{
		m_pChatPanel->Print(text, clientIndex);
	}
}

// Bridge functions

bool VGUI2ViewportAvailable()
{
	return g_pViewport != nullptr;
}

void ShowVGUI2ScoreBoard()
{
	if (IsVGUI2ChatActive())
		return;

	if (g_pViewport)
		g_pViewport->ShowScoreBoard();
}

void HideVGUI2ScoreBoard()
{
	if (g_pViewport)
		g_pViewport->HideScoreBoard();
}

bool IsVGUI2ScoreBoardMouseActive()
{
	return g_pViewport && g_pViewport->GetScoreboard() && g_pViewport->GetScoreboard()->IsMousePointerEnabled();
}

bool IsVGUI2ScoreBoardVisible()
{
	return g_pViewport && g_pViewport->IsScoreBoardVisible();
}

void ActivateScoreBoardMouse()
{
	if (!g_pViewport ||
		!g_pViewport->IsScoreBoardVisible())
	{
		return;
	}

	g_pViewport->SetMouseInputEnabled(true);

	CScorePanel* scoreBoard =
		g_pViewport->GetScoreboard();

	if (scoreBoard)
		scoreBoard->EnableMousePointer(true);
}

bool IsChatEnabled()
{
	return gEngfuncs.pfnGetCvarFloat("cl_chat_enabled") != 0.0f;
}

bool IsVGUI2ChatActive()
{
	if (!g_pViewport)
		return false;

	CChatPanel* chat = g_pViewport->GetChatPanel();

	return chat && chat->GetMessageMode() != MM_NONE;
}

void PrintVGUI2Chat(const char* text, int clientIndex)
{
	if (g_pViewport)
		g_pViewport->PrintChat(text, clientIndex);
}

void StartVGUI2ChatMessageMode(int messageMode)
{
	if (g_pViewport)
	{
		g_pViewport->StartChatMessageMode(messageMode);
	}
}

void StopVGUI2ChatMessageMode()
{
	if (g_pViewport)
	{
		g_pViewport->StopChatMessageMode();
	}
}

void ClientViewport_VidInit()
{
	if (g_pViewport)
	{
		g_pViewport->VidInit();
	}
}

bool UpdateVGUI2Vote(int status, int countFor, int countAgainst, int countUndecided, const char* command, const char* argument, const char* caller, double deadline, int personalVote)
{
	if (!g_pViewport)
		return false;

	CVotePanel* panel = g_pViewport->GetVotePanel();

	if (!panel)
		return false;

	// g_pViewport->ActivateClientUI();

	panel->UpdateVote(status, countFor, countAgainst, countUndecided, command, argument, caller, deadline, personalVote);

	return true;
}

void HideVGUI2Vote()
{
	if (!g_pViewport)
		return;

	CVotePanel* panel = g_pViewport->GetVotePanel();

	if (panel)
		panel->Reset();
}

void DismissVGUI2Vote()
{
	if (!g_pViewport)
		return;

	CVotePanel* panel = g_pViewport->GetVotePanel();

	if (panel)
		panel->Dismiss();
}
