#ifndef VGUI_BRIDGE_H
#define VGUI_BRIDGE_H

// init
void ClientViewport_VidInit();
void ClientVGUI_RestoreProportionalBaseCallback();

// Scoreboard
bool VGUI2ViewportAvailable();
void ShowVGUI2ScoreBoard();
void HideVGUI2ScoreBoard();
bool IsVGUI2ScoreBoardMouseActive();
bool IsVGUI2ScoreBoardVisible();
void ActivateScoreBoardMouse();

// Chat
bool IsChatEnabled();
bool IsVGUI2ChatActive();
void PrintVGUI2Chat(const char* text, int clientIndex);
void StartVGUI2ChatMessageMode(int messageMode);
void StopVGUI2ChatMessageMode();
void PreventGameUIEscape(bool prevent);

// Vote panel
bool UpdateVGUI2Vote(int status, int countFor, int countAgainst, int countUndecided, const char* command, const char* argument, const char* caller, double deadline = 0.0, int personalVote = -1);
void HideVGUI2Vote();
void DismissVGUI2Vote();

extern char gServerName[128];

#endif
