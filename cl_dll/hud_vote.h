#pragma once
#include <cstdint>

class CHudVote : public CHudBase
{
	enum class VoteStatus : uint8_t
	{
		HIDDEN = 0,

		IN_PROGRESS = 1,
		ACCEPTED = 2,
		DENIED = 3
	};

	enum PersonalVote
	{
		UNKNOWN = -1,
		UNDECIDED,
		NO,
		YES
	};

	double draw_until;

	double m_flVoteDeadline = 0.0;

	int m_iPersonalVote = PersonalVote::UNKNOWN;

	VoteStatus status;
	uint8_t count_for;
	uint8_t count_against;
	uint8_t count_undecided;

	char str1[32];
	char str2[32];
	char called_by[32];

public:
	virtual int Init();
	virtual int VidInit();
	virtual int Draw(float time);
	void UpdateVGUI2();
	void ClearVote(bool fade = false);

	int MsgFunc_Vote(const char* name, int size, void* buf);
};
