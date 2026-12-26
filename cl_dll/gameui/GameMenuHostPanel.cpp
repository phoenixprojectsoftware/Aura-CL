#include "../menu/GameMenu.h"

#include "GameMenuHostPanel.h"

#include <vgui/ISurface.h>
#include <vgui/IVGui.h>

using namespace vgui2;

CGameMenuHostPanel::CGameMenuHostPanel(VPANEL parent) : BaseClass(nullptr, "AuraRmlGameMenuHost")
{
	SetVisible(false);
	SetEnabled(true);

	SetPaintBackgroundEnabled(false);
	SetPaintBorderEnabled(false);

	SetMouseInputEnabled(true);
	SetKeyBoardInputEnabled(true);

	ivgui()->AddTickSignal(GetVPanel(), 0);
}

CGameMenuHostPanel::~CGameMenuHostPanel() {}

void CGameMenuHostPanel::Activate()
{
	if (!g_GameMenu.Init())
	{
		Deactivate();
		return;
	}

	SetVisible(true);
	SetEnabled(true);
	SetPaintEnabled(true);
	SetMouseInputEnabled(true);
	SetKeyBoardInputEnabled(true);

	UpdateSize();

	MakePopup(false, false);
	SetZPos(-100);
	MoveToFront();
	RequestFocus();

	if (g_GameMenu.HasContext() && !g_GameMenu.Show())
	{
		Deactivate();
		return;
	}
}

void CGameMenuHostPanel::Deactivate()
{
	g_GameMenu.Hide();

	SetVisible(false);
	SetEnabled(false);
}

void CGameMenuHostPanel::OnTick()
{
	BaseClass::OnTick();

	if (!IsVisible())
		return;

	if (!UpdateSize())
		return;

	if (!g_GameMenu.HasContext())
		return;

	if (!g_GameMenu.IsVisible())
	{
		if (!g_GameMenu.Show())
		{
			Deactivate();
			return;
		}
	}

	g_GameMenu.Update();
}

void CGameMenuHostPanel::PerformLayout()
{
	BaseClass::PerformLayout();
	UpdateSize();
}

void CGameMenuHostPanel::Paint()
{
	BaseClass::Paint();

	if (!IsVisible())
		return;

	g_GameMenu.Render();
}

bool CGameMenuHostPanel::UpdateSize()
{
	int wide = 0;
	int tall = 0;

	vgui2::surface()->GetScreenSize(wide, tall);

	if (wide <= 0 || tall <= 0)
	{
		Msg("CGameMenuHostPanel: screen size not ready yet (%d x %d)\n", wide, tall);
		return false;
	}

	if (GetWide() != wide || GetTall() != tall)
		SetBounds(0, 0, wide, tall);

	g_GameMenu.SetViewportSize(wide, tall);

	return true;
}

void CGameMenuHostPanel::OnCursorMoved(int x, int y)
{
	BaseClass::OnCursorMoved(x, y);
	g_GameMenu.OnMouseMove(x, y);
}

void CGameMenuHostPanel::OnMousePressed(vgui2::MouseCode code)
{
	BaseClass::OnMousePressed(code);

	RequestFocus();
	g_GameMenu.OnMousePressed(code);
}

void CGameMenuHostPanel::OnMouseReleased(vgui2::MouseCode code)
{
	BaseClass::OnMouseReleased(code);
	g_GameMenu.OnMouseReleased(code);
}

void CGameMenuHostPanel::OnMouseWheeled(int delta)
{
	BaseClass::OnMouseWheeled(delta);
	g_GameMenu.OnMouseWheeled(delta);
}

void CGameMenuHostPanel::OnKeyCodePressed(vgui2::KeyCode code)
{
	BaseClass::OnKeyCodePressed(code);

	if (code == vgui2::KEY_ESCAPE)
	{
		Deactivate();
		return;
	}

	g_GameMenu.OnKeyCodePressed(code);
}

void CGameMenuHostPanel::OnKeyCodeReleased(vgui2::KeyCode code)
{
	BaseClass::OnKeyCodeReleased(code);
	g_GameMenu.OnKeyCodeReleased(code);
}

void CGameMenuHostPanel::OnKeyTyped(wchar_t unichar)
{
	BaseClass::OnKeyTyped(unichar);
	g_GameMenu.OnTextInput(unichar);
}
