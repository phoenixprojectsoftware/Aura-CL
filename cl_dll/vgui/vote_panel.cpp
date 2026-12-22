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

#include <cmath>
#include <cstdio>
#include <cstring>
#include <cwchar>

#include "../../common/winsani_in.h"
#include <windows.h>
#include "../../common/winsani_out.h"

#include <vgui/IScheme.h>
#include <vgui/ISurface.h>

#include "vote_panel.h"
#include "input_glyphs.h"

#include "../color_tags.h"
#include "../hud.h"
#include "../cl_util.h"

namespace
{
	enum VotePanelStatus
	{
		VOTE_HIDDEN = 0,
		VOTE_IN_PROGRESS,
		VOTE_ACCEPTED,
		VOTE_DENIED
	};

    constexpr float VOTE_FADE_IN = 0.15f;
    constexpr float VOTE_FADE_OUT = 0.30f;
    constexpr float VOTE_BAR_DURATION = 0.20f;
    constexpr float VOTE_RESULT_DURATION = 0.25f;

    float Clamp01(float value)
    {
        if (value < 0.0f)
            return 0.0f;
        if (value > 1.0f)
            return 1.0f;

        return value;
    }

    float Lerp(float from, float to, float fraction)
    {
        return from + (to - from) * fraction;
    }

    float SmoothStep(float value)
    {
        value = Clamp01(value);

        return value * value * (3.0f - 2.0f * value);
    }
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

    m_bClosing = false;

    m_flOpacity = 0.0f;
    m_flLastThink = 0.0;
    m_flBarStart = 0.0;
    m_flResultStart = 0.0;

    m_flDisplayYes = 0.0f;
    m_flDisplayNo = 0.0f;

    m_flStartYes = 0.0f;
    m_flStartNo = 0.0f;

    m_flTargetYes = 0.0f;
    m_flTargetNo = 0.0f;

    m_flVoteDeadline = 0.0;
    m_iPersonalVote = -1;

    SetVisible(false);
}

void CVotePanel::Dismiss()
{
    if (m_iStatus == VOTE_HIDDEN || m_bClosing)
        return;

    m_bClosing = true;

    m_flLastThink = gEngfuncs.GetAbsoluteTime();
}

void CVotePanel::OnThink()
{
    BaseClass::OnThink();

    if (m_iStatus == VOTE_HIDDEN)
        return;

    const double now = gEngfuncs.GetAbsoluteTime();

    float dt = static_cast<float>(now - m_flLastThink);

    m_flLastThink = now;

    if (dt < 0.0f)
        dt = 0.0f;

    // panel opacity math
    if (m_bClosing)
    {
        m_flOpacity -= dt / VOTE_FADE_OUT;

        if (m_flOpacity <= 0.0f)
        {
            Reset();
            return;
        }
    }
    else
    {
        m_flOpacity += dt / VOTE_FADE_IN;
    }

    m_flOpacity = Clamp01(m_flOpacity);

    // progress bar animation
    const float fraction = SmoothStep(static_cast<float>(now - m_flBarStart) / VOTE_BAR_DURATION);

    m_flDisplayYes = Lerp(m_flStartYes, m_flTargetYes, fraction);
    m_flDisplayNo = Lerp(m_flStartNo, m_flTargetNo, fraction);

    Repaint();
}

Color CVotePanel::FadeColor(Color color) const
{
    return Color(color.r(), color.g(), color.b(), static_cast<int>(color.a() * m_flOpacity));
}

void CVotePanel::DrawBindingRow(
    int y,
    const char* command,
    const char* label,
    int count,
    Color color)
{
    const int padding = Scale(8);
    const int height = Scale(19);
    const int keyWidth = Scale(76);

    const bool isYes = strcmp(command, "yes") == 0;

    const bool selected = (isYes && m_iPersonalVote == 2) || (!isYes && m_iPersonalVote == 1);
    const Color textColour = selected ? Color(255, 255, 255, 255) : color;

    if (selected)
    {
        vgui2::surface()->DrawSetColor(FadeColor(Color(color.r() / 4, color.g() / 4, color.b() / 4, 200)));
        vgui2::surface()->DrawFilledRect(padding - Scale(3), y - Scale(2), GetWide() - padding + Scale(3), y + height + Scale(2));

        vgui2::surface()->DrawSetColor(FadeColor(color));

        vgui2::surface()->DrawFilledRect(padding - Scale(3), y - Scale(2), padding - Scale(1), y + height + Scale(2));
    }

    char binding[64];

    const bool bound =
        AuraInput::GetBindingDisplayName(
            command,
            binding,
            sizeof(binding));

    // Vote count on the right.
    char countText[16];

    snprintf(
        countText,
        sizeof(countText),
        "%d",
        count);

    wchar_t countWide[16] = {};

    MultiByteToWideChar(
        CP_ACP,
        0,
        countText,
        -1,
        countWide,
        16);

    int countWidth = 0;
    int countHeight = 0;

    vgui2::surface()->GetTextSize(
        m_hTitleFont,
        countWide,
        countWidth,
        countHeight);

    const int countX =
        GetWide() - padding - countWidth;

    DrawTextLine(
        countX,
        y + Scale(2),
        m_hTitleFont,
        color,
        countText);

    if (!bound)
    {
        char fallback[64];

        if (selected)
        {
            snprintf(fallback, sizeof(fallback), "%s", isYes ? "You voted yes" : "You voted no");
        }
        else
        {
            snprintf(fallback, sizeof(fallback), "Type %s in console", command);
        }

        DrawTextLine(padding, y + Scale(3), selected ? m_hBindingFont : m_hTextFont, textColour, fallback);

        return;
    }

    // Keycap background.
    vgui2::surface()->DrawSetColor(
        FadeColor(Color(65, 68, 60, 220)));

    vgui2::surface()->DrawFilledRect(
        padding,
        y,
        padding + keyWidth,
        y + height);

    // Keycap outline.
    vgui2::surface()->DrawSetColor(
        FadeColor(Color(125, 130, 115, 230)));

    vgui2::surface()->DrawOutlinedRect(
        padding,
        y,
        padding + keyWidth,
        y + height);

    // Convert the binding to a wide string.
    wchar_t keyText[64] = {};

    MultiByteToWideChar(
        CP_ACP,
        0,
        binding,
        -1,
        keyText,
        64);

    int textWide = 0;
    int textTall = 0;

    vgui2::surface()->GetTextSize(
        m_hBindingFont,
        keyText,
        textWide,
        textTall);

    // Fit the binding inside its keycap.
    int length =
        static_cast<int>(wcslen(keyText));

    while (textWide > keyWidth - Scale(6) &&
        length > 0)
    {
        keyText[--length] = L'\0';

        vgui2::surface()->GetTextSize(
            m_hBindingFont,
            keyText,
            textWide,
            textTall);
    }

    const int textX =
        padding + (keyWidth - textWide) / 2;

    const int textY =
        y + (height - textTall) / 2;

    vgui2::surface()->DrawSetTextFont(
        m_hBindingFont);

    vgui2::surface()->DrawSetTextColor(
        FadeColor(m_TitleColor));

    vgui2::surface()->DrawSetTextPos(
        textX, textY);

    vgui2::surface()->DrawPrintText(
        keyText,
        static_cast<int>(wcslen(keyText)));

    // Instruction beside the keycap.
    const char* instruction = label;

    if (selected)
    {
        instruction = isYes ? "You voted yes" : "You voted no";
    }
    DrawTextLine(padding + keyWidth + Scale(8), y + Scale(3), selected ? m_hBindingFont : m_hTextFont, color, instruction);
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
        "VoteTitle", true);

    m_hTextFont = scheme->GetFont(
        "VoteText", true);

    m_hBindingFont = scheme->GetFont(
        "VoteBinding", true);

    // Fall back to existing fonts if necessary.
    if (m_hTitleFont == vgui2::INVALID_FONT)
    {
        m_hTitleFont = scheme->GetFont(
            "ScoreboardHeader", true);
    }

    if (m_hTextFont == vgui2::INVALID_FONT)
    {
        m_hTextFont = scheme->GetFont(
            "ScoreboardPlayer", true);
    }

    if (m_hBindingFont == vgui2::INVALID_FONT)
    {
        m_hBindingFont = m_hTextFont;
    }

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
        Scale(142));
}

void CVotePanel::UpdateVote(
    int status,
    int countFor,
    int countAgainst,
    int countUndecided,
    const char* command,
    const char* argument,
    const char* caller,
    double deadline,
    int personalVote)
{
    if (status == VOTE_HIDDEN)
    {
        Dismiss();
        return;
    }

    const double now =
        gEngfuncs.GetAbsoluteTime();

    char cleanCaller[sizeof(m_szCaller)] = {};

    color_tags::strip_color_tags(
        cleanCaller,
        caller ? caller : "",
        sizeof(cleanCaller));

    cleanCaller[sizeof(cleanCaller) - 1] = '\0';

    // Capture the previous state before updating it.
    const int previousStatus = m_iStatus;

    const bool newVote =
        previousStatus == VOTE_HIDDEN ||
        strcmp(m_szCommand, command ? command : "") != 0 ||
        strcmp(m_szArgument, argument ? argument : "") != 0 ||
        strcmp(m_szCaller, cleanCaller) != 0 ||
        (status == VOTE_IN_PROGRESS &&
            previousStatus != VOTE_IN_PROGRESS);

    const bool statusChanged =
        previousStatus != status;

    const bool countsChanged =
        countFor != m_iCountFor ||
        countAgainst != m_iCountAgainst ||
        countUndecided != m_iCountUndecided;

    const bool wasClosing = m_bClosing;

    // Cancel an outgoing fade if fresh vote data arrives.
    m_bClosing = false;

    if (newVote || wasClosing || !IsVisible())
    {
        m_flLastThink = now;
        SetVisible(true);
    }

    if (newVote)
    {
        m_flDisplayYes = 0.0f;
        m_flDisplayNo = 0.0f;
    }

    // Store the new vote information.
    m_iStatus = status;

    m_flVoteDeadline = deadline;
    m_iPersonalVote = personalVote;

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

    snprintf(
        m_szCaller,
        sizeof(m_szCaller),
        "%s",
        cleanCaller);

    // Only restart the bar animation when necessary.
    if (newVote || countsChanged)
    {
        const int total =
            m_iCountFor +
            m_iCountAgainst +
            m_iCountUndecided;

        m_flStartYes = m_flDisplayYes;
        m_flStartNo = m_flDisplayNo;

        if (total > 0)
        {
            m_flTargetYes =
                static_cast<float>(m_iCountFor) / total;

            m_flTargetNo =
                static_cast<float>(m_iCountAgainst) / total;
        }
        else
        {
            m_flTargetYes = 0.0f;
            m_flTargetNo = 0.0f;
        }

        m_flBarStart = now;
    }

    // Result colour animation.
    if (newVote || statusChanged)
    {
        m_flResultStart = now;
    }

    // Play notification sounds only on state transitions.
    if (newVote || statusChanged)
    {
        PlayVoteSound(status);
    }

    Repaint();
}

void CVotePanel::PlayVoteSound(int status)
{
    switch (status)
    {
    case VOTE_IN_PROGRESS:
        gEngfuncs.pfnPlaySoundByName("misc/teleport_ready.wav", 1);
        break;
    case VOTE_ACCEPTED:
        gEngfuncs.pfnPlaySoundByName("misc/talk6.wav", 1);
        break;
    case VOTE_DENIED:
        gEngfuncs.pfnPlaySoundByName("misc/r_tele3.wav", 1);
        break;
    default:
        break;
    }
}

void CVotePanel::DrawCountdown(int y)
{
    if (m_iStatus != VOTE_IN_PROGRESS)
    {
        return;
    }

    if (m_flVoteDeadline <= 0.0)
        return;

    double remaining = m_flVoteDeadline - gEngfuncs.GetAbsoluteTime();

    if (remaining < 0.0)
        remaining = 0.0;

    const int seconds = static_cast<int>(std::ceil(remaining));

    char timer[16];

    snprintf(timer, sizeof(timer), "%02d:%02d", seconds / 60, seconds % 60);

    wchar_t timerWide[16] = {};

    MultiByteToWideChar(CP_ACP, 0, timer, -1, timerWide, 16);

    int textWide = 0;
    int textTall = 0;

    vgui2::surface()->GetTextSize(m_hTitleFont, timerWide, textWide, textTall);

    Color timerColour = m_TitleColor;

    if (seconds <= 5)
        timerColour = m_NoColor;
    else if (seconds <= 10)
        timerColour = Color(230, 190, 100, 255);

    const int x = GetWide() - Scale(8) - textWide;

    vgui2::surface()->DrawSetTextFont(m_hTitleFont);

    vgui2::surface()->DrawSetTextColor(FadeColor(timerColour));

    vgui2::surface()->DrawSetTextPos(x, y);

    vgui2::surface()->DrawPrintText(timerWide, static_cast<int>(wcslen(timerWide)));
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

    const int maxWidth =
        GetWide() - x - Scale(8);

    if (maxWidth <= 0)
        return;

    int textWide = 0;
    int textTall = 0;

    vgui2::surface()->GetTextSize(
        font,
        unicode,
        textWide,
        textTall);

    // Truncate text that exceeds the panel width.
    if (textWide > maxWidth + 1)
    {
        wchar_t shortened[256] = {};
        int length =
            static_cast<int>(wcslen(unicode));

        bool fitted = false;

        while (length > 0)
        {
            --length;

            wmemcpy(
                shortened,
                unicode,
                length);

            shortened[length] = L'\0';

            wcscat_s(
                shortened,
                256,
                L"...");

            vgui2::surface()->GetTextSize(
                font,
                shortened,
                textWide,
                textTall);

            if (textWide <= maxWidth)
            {
                wcscpy_s(
                    unicode,
                    256,
                    shortened);

                fitted = true;
                break;
            }
        }

        if (!fitted)
            return;
    }

    vgui2::surface()->DrawSetTextFont(font);

    vgui2::surface()->DrawSetTextColor(
        FadeColor(color));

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
    const int yesWidth = static_cast<int>(
        wide * Clamp01(m_flDisplayYes));

    int noWidth = static_cast<int>(
        wide * Clamp01(m_flDisplayNo));

    if (yesWidth + noWidth > wide)
        noWidth = wide - yesWidth;

    // Undecided portion.
    vgui2::surface()->DrawSetColor(
        FadeColor(m_UndecidedColor));

    vgui2::surface()->DrawFilledRect(
        x,
        y,
        x + wide,
        y + tall);

    // Yes portion.
    vgui2::surface()->DrawSetColor(
        FadeColor(m_YesColor));

    vgui2::surface()->DrawFilledRect(
        x,
        y,
        x + yesWidth,
        y + tall);

    // No portion.
    vgui2::surface()->DrawSetColor(
        FadeColor(m_NoColor));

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
        FadeColor(m_BackgroundColor));

    vgui2::surface()->DrawFilledRect(
        0, 0, wide, tall);

    // Determine header.
    const char* title = "Vote in progress";
    Color targetColor = m_TitleColor;

    switch (m_iStatus)
    {
    case VOTE_ACCEPTED:
        title = "Vote passed!";
        targetColor = m_YesColor;
        break;
    case VOTE_DENIED:
        title = "Vote failed.";
        targetColor = m_NoColor;
        break;
    }

    const double now = gEngfuncs.GetAbsoluteTime();

    const float resultFraction = SmoothStep(static_cast<float>(now - m_flResultStart) / VOTE_RESULT_DURATION);

    Color titleColor(
        static_cast<int>(Lerp(
            m_TitleColor.r(),
            targetColor.r(),
            resultFraction)),

        static_cast<int>(Lerp(
            m_TitleColor.g(),
            targetColor.g(),
            resultFraction)),

        static_cast<int>(Lerp(
            m_TitleColor.b(),
            targetColor.b(),
            resultFraction)),

        255);

    DrawTextLine(
        padding,
        Scale(6),
        m_hTitleFont,
        titleColor,
        title);

    DrawCountdown(Scale(6));

    // Header separator.
    vgui2::surface()->DrawSetColor(
        FadeColor(Color(100, 100, 95, 160)));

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
        DrawBindingRow(
            Scale(65),
            "yes",
            "Press to vote Yes",
            m_iCountFor,
            m_YesColor);

        DrawBindingRow(
            Scale(88),
            "no",
            "Press to vote No",
            m_iCountAgainst,
            m_NoColor);
    }
    else
    {
        DrawTextLine(
            padding,
            Scale(70),
            m_hTextFont,
            titleColor,
            m_iStatus == VOTE_ACCEPTED
            ? "The vote was accepted."
            : "The vote was rejected.");

        char finalCounts[64];

        snprintf(
            finalCounts,
            sizeof(finalCounts),
            "Yes: %d    No: %d",
            m_iCountFor,
            m_iCountAgainst);

        DrawTextLine(
            padding,
            Scale(89),
            m_hTextFont,
            m_TextColor,
            finalCounts);
    }

    // Vote totals.
    // Undecided players.
    char counts[64];

    snprintf(
        counts,
        sizeof(counts),
        "%d %s undecided",
        m_iCountUndecided,
        m_iCountUndecided == 1
        ? "player"
        : "players");

    DrawTextLine(
        padding,
        Scale(113),
        m_hTextFont,
        m_TextColor,
        counts);

    // Animated progress bar.
    DrawVoteBar(
        padding,
        Scale(130),
        wide - padding * 2,
        Scale(5));
}
