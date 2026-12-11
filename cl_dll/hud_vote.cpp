#include <cstdlib>

#include "hud.h"
#include "cl_util.h"
#include "parsemsg.h"

#include "vgui/bridge.h"

DECLARE_MESSAGE(m_Vote, Vote);

static void VotePanel_Debug()
{
	int status = 1;

	if (gEngfuncs.Cmd_Argc() > 1)
		status = atoi(gEngfuncs.Cmd_Argv(1));

	if (status < 0 || status > 1)
	{
		gEngfuncs.Con_Printf("Usage: aura_vote_debug <0-3>\n");
		return;
	}

	if (status == 0)
	{
		DismissVGUI2Vote();
		return;
	}

	if (!UpdateVGUI2Vote(status, 5, 2, 3, "agmap", "2Fort", "sabian or ryley idk"))
	{
		gEngfuncs.Con_Printf("[AuraVote] VGUI2 viewport unavailable\n");
	}
}

int CHudVote::Init()
{
	HOOK_MESSAGE(Vote);

#ifdef _DEBUG
	gEngfuncs.pfnAddCommand("aura_vote_debug", VotePanel_Debug);
#endif

	m_iFlags = 0;

	status = VoteStatus::HIDDEN;
	draw_until = 0.0;

	m_flVoteDeadline = 0.0;
	m_iPersonalVote = PersonalVote::UNKNOWN;

	count_for = 0;
	count_against = 0;
	count_undecided = 0;

	str1[0] = '\0';
	str2[0] = '\0';
	called_by[0] = '\0';

	gEngfuncs.pfnRegisterVariable("cl_vgui2_vote", "1", FCVAR_ARCHIVE);

	str1[ARRAYSIZE(str1) - 1] = '\0';
	str2[ARRAYSIZE(str2) - 1] = '\0';
	called_by[ARRAYSIZE(called_by) - 1] = '\0';

	gHUD.AddHudElem(this);
	return 0;
}

void CHudVote::ClearVote(bool fade)
{
	status = VoteStatus::HIDDEN;

	draw_until = 0.0;

	m_flVoteDeadline = 0.0;
	m_iPersonalVote = PersonalVote::UNKNOWN;

	count_for = 0;
	count_against = 0;
	count_undecided = 0;

	str1[0] = '\0';
	str2[0] = '\0';
	called_by[0] = '\0';

	m_iFlags &= ~HUD_ACTIVE;
	if (fade)
		DismissVGUI2Vote();
	else
		HideVGUI2Vote();
}

int CHudVote::VidInit()
{
	ClearVote();

	return 1;
}

void CHudVote::UpdateVGUI2()
{
	const bool enabled =
		gEngfuncs.pfnGetCvarFloat(
			"cl_vgui2_vote") != 0.0f;

	if (!enabled)
		HideVGUI2Vote();

	// Don't reset the panel repeatedly while fading out.
	if (status == VoteStatus::HIDDEN)
		return;

	const double currentTime =
		gEngfuncs.GetAbsoluteTime();

	if (currentTime >= draw_until)
	{
		ClearVote(enabled);
		return;
	}

	if (!enabled)
		return;

	UpdateVGUI2Vote(
		static_cast<int>(status),
		count_for,
		count_against,
		count_undecided,
		str1,
		str2,
		called_by,
		m_flVoteDeadline,
		m_iPersonalVote);
}

int CHudVote::Draw(float time)
{
	if (status == VoteStatus::HIDDEN)
		return 0;

	if (gEngfuncs.GetAbsoluteTime() >= draw_until)
	{
		ClearVote(true);
		return 0;
	}

	// do not draw the HUD if the vgui2 version is available.
	if (gEngfuncs.pfnGetCvarFloat("cl_vgui2_vote") != 0.0f)
	{
		if (UpdateVGUI2Vote(static_cast<int>(status), count_for, count_against, count_undecided, str1, str2, called_by, m_flVoteDeadline, m_iPersonalVote))
		{
			return 1;
		}
	}

	int r, g, b;
	UnpackRGB(r, g, b, gHUD.m_iDefaultHUDColor);

	char str[72];
	const int x = ScreenWidth / 20;
	int y = ScreenHeight / 8;

	sprintf(str, "Vote: %s %s", str1, str2);
	gEngfuncs.pfnDrawString(x, y, str, r, g, b);
	y += gHUD.m_scrinfo.iCharHeight;

	sprintf(str, "Called by: %s", called_by);
	gHUD.DrawHudStringWithColorTags(x, y, str, r, g, b);
	y += gHUD.m_scrinfo.iCharHeight * 3 / 2;

	switch (status) {
	case VoteStatus::IN_PROGRESS:
		sprintf(str, "For: %hhu", count_for);
		gEngfuncs.pfnDrawString(x, y, str, r, g, b);
		y += gHUD.m_scrinfo.iCharHeight;

		sprintf(str, "Against: %hhu", count_against);
		gEngfuncs.pfnDrawString(x, y, str, r, g, b);
		y += gHUD.m_scrinfo.iCharHeight;

		sprintf(str, "Undecided: %hhu", count_undecided);
		gEngfuncs.pfnDrawString(x, y, str, r, g, b);
		return 0;

	case VoteStatus::ACCEPTED:
		sprintf(str, "Accepted!");
		break;

	case VoteStatus::DENIED:
		sprintf(str, "Denied!");
		break;

	default:
		return 0;
	}

	gEngfuncs.pfnDrawString(x, y, str, r, g, b);

	return 0;
}

int CHudVote::MsgFunc_Vote(const char* name, int size, void* buf)
{
	BEGIN_READ(buf, size);

	status = static_cast<VoteStatus>(READ_BYTE());

	count_for = READ_BYTE();
	count_against = READ_BYTE();
	count_undecided = READ_BYTE();

	strncpy(str1, READ_STRING(), ARRAYSIZE(str1) - 1);
	strncpy(str2, READ_STRING(), ARRAYSIZE(str2) - 1);
	strncpy(called_by, READ_STRING(), ARRAYSIZE(called_by) - 1);

	str1[ARRAYSIZE(str1) - 1] = '\0';
	str2[ARRAYSIZE(str2) - 1] = '\0';
	called_by[ARRAYSIZE(called_by) - 1] = '\0';

	// default to legacy server behaviour
	m_flVoteDeadline = 0.0;
	m_iPersonalVote = PersonalVote::UNKNOWN;

	if (!READ_OK())
	{
		ClearVote();
		return 1;
	}

	// extended voting data (AURA 3.5+)
	const int remainingMs = READ_SHORT();
	const int personalVote = READ_BYTE();

	if (READ_OK() && remainingMs >= 0 && remainingMs <= 30000 && personalVote >= 0 && personalVote <= 2)
	{
		m_iPersonalVote = personalVote;
		if (status == VoteStatus::IN_PROGRESS)
		{
			m_flVoteDeadline = gEngfuncs.GetAbsoluteTime() + remainingMs / 1000.0;
		}
	}

	// reject hidden or unknown vote states
	if (status != VoteStatus::IN_PROGRESS && status != VoteStatus::ACCEPTED && status != VoteStatus::DENIED)
	{
		ClearVote(status == VoteStatus::HIDDEN);
		return 1;
	}

	draw_until = gEngfuncs.GetAbsoluteTime() + 4.0;

	m_iFlags |= HUD_ACTIVE;

	// immediately update the vgui2 panel
	UpdateVGUI2();

	return 1;
}
