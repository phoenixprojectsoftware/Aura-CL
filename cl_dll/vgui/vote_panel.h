/****
*
* Copyright (c) 2021-2026 The Phoenix Project Software. Some Rights Reserved.
*
* AURA
*
* New voting panel in vgui2
*
*
****/

#pragma once

#include <vgui_controls/Panel.h>

class CVotePanel final : public vgui2::Panel
{
	DECLARE_CLASS_SIMPLE(CVotePanel, vgui2::Panel);

public:
	explicit CVotePanel(vgui2::Panel* parent);

	void UpdateVote(int status, int countFor, int countAgainst, int countUndecided, const char* command, const char* argument, const char* caller, double deadline, int personalVote);
	void PlayVoteSound(int status);

	void Reset();
	void Dismiss();

protected:
	void ApplySchemeSettings(vgui2::IScheme* scheme) override;

	void PerformLayout() override;
	void Paint() override;

	void OnThink() override;

private:
	int Scale(int value) const;

	void DrawCountdown(int y);

	void DrawTextLine(int x, int y, vgui2::HFont font, Color color, const char* text);

	void DrawVoteBar(int x, int y, int wide, int tall);

	void DrawBindingRow(int y, const char* command, const char* label, int count, Color color);

	int m_iStatus;

	int m_iCountFor;
	int m_iCountAgainst;
	int m_iCountUndecided;

	char m_szCommand[32];
	char m_szArgument[32];
	char m_szCaller[32];

	vgui2::HFont m_hTitleFont;
	vgui2::HFont m_hTextFont;

	Color m_BackgroundColor;
	Color m_TitleColor;
	Color m_TextColor;
	Color m_YesColor;
	Color m_NoColor;
	Color m_UndecidedColor;
	Color FadeColor(Color color) const;

	// animation state
	bool m_bClosing = false;

	float m_flOpacity = 0.0f;

	double m_flLastThink = 0.0;
	double m_flBarStart = 0.0;
	double m_flResultStart = 0.0;

	// animated vote bar fractions
	float m_flDisplayYes = 0.0f;
	float m_flDisplayNo = 0.0f;

	float m_flStartYes = 0.0f;
	float m_flStartNo = 0.0f;

	float m_flTargetYes = 0.0f;
	float m_flTargetNo = 0.0f;

	vgui2::HFont m_hBindingFont = vgui2::INVALID_FONT;

	double m_flVoteDeadline = 0.0;
	int m_iPersonalVote = -1;
};
