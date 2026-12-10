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

	void UpdateVote(int status, int countFor, int countAgainst, int countUndecided, const char* command, const char* argument, const char* caller);

	void Reset();

protected:
	void ApplySchemeSettings(vgui2::IScheme* scheme) override;

	void PerformLayout() override;
	void Paint() override;

private:
	int Scale(int value) const;

	void DrawTextLine(int x, int y, vgui2::HFont font, Color color, const char* text);

	void DrawVoteBar(int x, int y, int wide, int tall);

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
};
