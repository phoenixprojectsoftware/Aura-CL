#ifndef VGUI_CLIENT_VIEWPORT_H
#define VGUI_CLIENT_VIEWPORT_H
#include <vgui_controls/EditablePanel.h>

class CScorePanel;
class CChatPanel;
class CVotePanel;

class CClientViewport : public vgui2::EditablePanel {
	DECLARE_CLASS_SIMPLE(CClientViewport, vgui2::EditablePanel);

public:
	CClientViewport();
	~CClientViewport() override;

	void Start();
	void VidInit();

	void ReloadScheme(const char* fromFile);

	void ActivateClientUI();
	void HideClientUI();

	bool IsScoreBoardVisible() const;
	void ShowScoreBoard();
	void HideScoreBoard();

	CScorePanel* GetScoreboard() const
	{
		return m_pScorePanel;
	}

	CChatPanel* GetChatPanel() const
	{
		return m_pChatPanel;
	}

	CVotePanel* GetVotePanel() const
	{
		return m_pVotePanel;
	}

	void PrintChat(const char* text, int clientIndex);

	void StartChatMessageMode(int messageMode);
	void StopChatMessageMode();

protected:
	void PerformLayout() override;

private:
	CScorePanel* m_pScorePanel;
	CChatPanel* m_pChatPanel;
	CVotePanel* m_pVotePanel;
};

extern CClientViewport* g_pViewport;

#endif // VGUI_CLIENT_VIEWPORT_H
