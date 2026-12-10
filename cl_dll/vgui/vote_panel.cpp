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

#include <cstdio>
#include <cstring>
#include <cwchar>

#include <windows.h>

#include <vgui/IScheme.h>
#include <vgui/ISurface.h>

#include "vote_panel.h"
#include "input_glyphs.h"

#include "../color_tags.h"

namespace
{
	enum VotePanelStatus
	{
		VOTE_HIDDEN = 0,
		VOTE_IN_PROGRESS,
		VOTE_ACCEPTED,
		VOTE_DENIED
	};
}

// colossal constructor.
CVotePanel::CVotePanel(vgui2::Panel* parent)
    : BaseClass(parent, "VotePanel"),
    m_iStatus(VOTE_HIDDEN),
    m_iCountFor(0),
    m_iCountAgainst(0),
    m_iCountUndecided(0),
    m_hTitleFont(vgui2::INVALID_FONT),
    m_hTextFont(vgui2::INVALID_FONT),
    m_BackgroundColor(24, 26, 24, 220),
    m_TitleColor(240, 230, 205, 255),
    m_TextColor(220, 218, 207, 255),
    m_YesColor(160, 195, 130, 255),
    m_NoColor(215, 130, 120, 255),
    m_UndecidedColor(100, 100, 95, 255)
{
    SetScheme(parent->GetScheme());
    SetProportional(true);

    SetPaintEnabled(true);
    SetPaintBackgroundEnabled(false);
    SetPaintBorderEnabled(false);

    SetMouseInputEnabled(false);
    SetKeyBoardInputEnabled(false);

    SetZPos(10);

    Reset();
}

void CVotePanel::Reset()
{
    m_iStatus = VOTE_HIDDEN;

    m_iCountFor = 0;
    m_iCountAgainst = 0;
    m_iCountUndecided = 0;

    m_szCommand[0] = '\0';
    m_szArgument[0] = '\0';
    m_szCaller[0] = '\0';

    SetVisible(false);
}

int CVotePanel::Scale(int value) const
{
    return vgui2::scheme()->
        GetProportionalScaledValue(value);
}

void CVotePanel::ApplySchemeSettings(
    vgui2::IScheme* scheme)
{
    BaseClass::ApplySchemeSettings(scheme);

    if (!scheme)
        return;

    m_hTitleFont = scheme->GetFont(
        "ScoreboardHeader", true);

    m_hTextFont = scheme->GetFont(
        "ScoreboardPlayer", true);

    m_BackgroundColor = scheme->GetColor(
        "VotePanel.Background",
        Color(24, 26, 24, 220));

    m_TitleColor = scheme->GetColor(
        "VotePanel.Title",
        Color(255,255,255, 255));

    m_TextColor = scheme->GetColor(
        "VotePanel.Text",
        Color(255,255,255, 255));

    m_YesColor = scheme->GetColor(
        "VotePanel.Yes",
        Color(160, 195, 130, 255));

    m_NoColor = scheme->GetColor(
        "VotePanel.No",
        Color(215, 130, 120, 255));

    m_UndecidedColor = scheme->GetColor(
        "VotePanel.Undecided",
        Color(100, 100, 95, 255));
}

void CVotePanel::PerformLayout()
{
    BaseClass::PerformLayout();

    int screenWide;
    int screenTall;

    vgui2::surface()->GetScreenSize(
        screenWide,
        screenTall);

    SetBounds(
        Scale(12),
        screenTall / 4,
        Scale(270),
        Scale(124));
}

void CVotePanel::UpdateVote(
    int status,
    int countFor,
    int countAgainst,
    int countUndecided,
    const char* command,
    const char* argument,
    const char* caller)
{
    if (status == VOTE_HIDDEN)
    {
        Reset();
        return;
    }

    m_iStatus = status;

    m_iCountFor = countFor;
    m_iCountAgainst = countAgainst;
    m_iCountUndecided = countUndecided;

    snprintf(
        m_szCommand,
        sizeof(m_szCommand),
        "%s",
        command ? command : "");

    snprintf(
        m_szArgument,
        sizeof(m_szArgument),
        "%s",
        argument ? argument : "");

    color_tags::strip_color_tags(
        m_szCaller,
        caller ? caller : "",
        sizeof(m_szCaller));

    m_szCaller[sizeof(m_szCaller) - 1] = '\0';

    SetVisible(true);

    Repaint();
}

void CVotePanel::DrawTextLine(
    int x,
    int y,
    vgui2::HFont font,
    Color color,
    const char* text)
{
    if (!text || font == vgui2::INVALID_FONT)
        return;

    wchar_t unicode[256] = {};

    if (!MultiByteToWideChar(
        CP_UTF8,
        MB_ERR_INVALID_CHARS,
        text,
        -1,
        unicode,
        256))
    {
        if (!MultiByteToWideChar(
            CP_ACP,
            0,
            text,
            -1,
            unicode,
            256))
        {
            return;
        }
    }

    unicode[255] = L'\0';

    vgui2::surface()->DrawSetTextFont(font);
    vgui2::surface()->DrawSetTextColor(color);
    vgui2::surface()->DrawSetTextPos(x, y);

    vgui2::surface()->DrawPrintText(
        unicode,
        static_cast<int>(wcslen(unicode)));
}

void CVotePanel::DrawVoteBar(
    int x,
    int y,
    int wide,
    int tall)
{
    const int total =
        m_iCountFor +
        m_iCountAgainst +
        m_iCountUndecided;

    // Undecided/background portion.
    vgui2::surface()->DrawSetColor(
        m_UndecidedColor);

    vgui2::surface()->DrawFilledRect(
        x,
        y,
        x + wide,
        y + tall);

    if (total <= 0)
        return;

    const int yesWidth =
        wide * m_iCountFor / total;

    const int noWidth =
        wide * m_iCountAgainst / total;

    // Votes for.
    vgui2::surface()->DrawSetColor(
        m_YesColor);

    vgui2::surface()->DrawFilledRect(
        x,
        y,
        x + yesWidth,
        y + tall);

    // Votes against.
    vgui2::surface()->DrawSetColor(
        m_NoColor);

    vgui2::surface()->DrawFilledRect(
        x + yesWidth,
        y,
        x + yesWidth + noWidth,
        y + tall);
}

void CVotePanel::Paint()
{
    if (m_iStatus == VOTE_HIDDEN)
        return;

    const int wide = GetWide();
    const int tall = GetTall();
    const int padding = Scale(8);

    // Background.
    vgui2::surface()->DrawSetColor(
        m_BackgroundColor);

    vgui2::surface()->DrawFilledRect(
        0, 0, wide, tall);

    // Determine header.
    const char* title = "Vote in progress";
    Color titleColor = m_TitleColor;

    switch (m_iStatus)
    {
    case VOTE_ACCEPTED:
        title = "Vote passed";
        titleColor = m_YesColor;
        break;

    case VOTE_DENIED:
        title = "Vote failed";
        titleColor = m_NoColor;
        break;
    }

    DrawTextLine(
        padding,
        Scale(6),
        m_hTitleFont,
        titleColor,
        title);

    // Header separator.
    vgui2::surface()->DrawSetColor(
        100, 100, 95, 160);

    vgui2::surface()->DrawFilledRect(
        padding,
        Scale(24),
        wide - padding,
        Scale(25));

    // Caller.
    char caller[96];

    snprintf(
        caller,
        sizeof(caller),
        "Called by %s",
        m_szCaller);

    DrawTextLine(
        padding,
        Scale(29),
        m_hTextFont,
        m_TextColor,
        caller);

    // Vote description.
    char question[128];

    if (!strcmp(m_szCommand, "agmap"))
    {
        snprintf(
            question,
            sizeof(question),
            "Change map to %s?",
            m_szArgument);
    }
    else if (!strcmp(m_szCommand, "agnextmap"))
    {
        snprintf(
            question,
            sizeof(question),
            "Set next map to %s?",
            m_szArgument);
    }
    else if (!strcmp(m_szCommand, "agkick"))
    {
        snprintf(
            question,
            sizeof(question),
            "Kick %s?",
            m_szArgument);
    }
    else if (!strcmp(m_szCommand, "agstart"))
    {
        snprintf(
            question,
            sizeof(question),
            "Start the match?");
    }
    else if (!strcmp(m_szCommand, "agabort"))
    {
        snprintf(
            question,
            sizeof(question),
            "Abort the match?");
    }
    else
    {
        snprintf(
            question,
            sizeof(question),
            "%s %s",
            m_szCommand,
            m_szArgument);
    }

    DrawTextLine(
        padding,
        Scale(43),
        m_hTitleFont,
        m_TitleColor,
        question);

    // Voting instructions.
    if (m_iStatus == VOTE_IN_PROGRESS)
    {
        char yesBinding[64];
        char noBinding[64];

        char yesText[128];
        char noText[128];

        if (AuraInput::GetBindingDisplayName(
            "yes", yesBinding, sizeof(yesBinding)))
        {
            snprintf(
                yesText,
                sizeof(yesText),
                "Press \"%s\" to vote Yes",
                yesBinding);
        }
        else
        {
            snprintf(
                yesText,
                sizeof(yesText),
                "Type yes in console");
        }

        if (AuraInput::GetBindingDisplayName(
            "no", noBinding, sizeof(noBinding)))
        {
            snprintf(
                noText,
                sizeof(noText),
                "Press \"%s\" to vote No",
                noBinding);
        }
        else
        {
            snprintf(
                noText,
                sizeof(noText),
                "Type no in console");
        }

        DrawTextLine(
            padding,
            Scale(65),
            m_hTextFont,
            m_YesColor,
            yesText);

        DrawTextLine(
            padding,
            Scale(80),
            m_hTextFont,
            m_NoColor,
            noText);
    }
    else
    {
        DrawTextLine(
            padding,
            Scale(65),
            m_hTextFont,
            titleColor,
            m_iStatus == VOTE_ACCEPTED
            ? "The vote was accepted."
            : "The vote was rejected.");
    }

    // Vote totals.
    char counts[96];

    snprintf(
        counts,
        sizeof(counts),
        "Yes: %d    No: %d    Undecided: %d",
        m_iCountFor,
        m_iCountAgainst,
        m_iCountUndecided);

    DrawTextLine(
        padding,
        Scale(96),
        m_hTextFont,
        m_TextColor,
        counts);

    // Progress bar.
    DrawVoteBar(
        padding,
        Scale(113),
        wide - padding * 2,
        Scale(5));
}
