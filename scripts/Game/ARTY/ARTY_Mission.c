//------------------------------------------------------------------------------------------------
//! Etat d'une demande de mission.
enum ARTY_EMissionStatus
{
	ANALYSIS,    // recue, en cours d'analyse (simulation du calcul)
	QUEUED,      // acceptee, obus reserves, en attente dans la file
	PREPARING,   // la batterie prepare les pieces
	FIRING,      // salves en cours
	DONE,        // terminee
	CANCELLED,   // annulee (obus non tires rendus)
	REFUSED      // refusee (motif dans m_sReason)
}

//------------------------------------------------------------------------------------------------
//! Etat de la batterie.
enum ARTY_EBatteryState
{
	IDLE,        // disponible
	BUSY,        // mission en preparation ou en tir
	REORGANIZING // pause entre deux missions
}

//------------------------------------------------------------------------------------------------
//! Une demande de mission. Cote serveur : donnees completes.
//! Cote client : reconstruite a partir d'une chaine repliquee (Encode / Decode).
class ARTY_Mission
{
	int m_iId;
	ARTY_EMissionStatus m_eStatus;
	ARTY_EAmmoType m_eType;
	int m_iRounds;
	vector m_vTarget;
	float m_fRadius;
	float m_fBurstHeight;
	int m_iRequesterId;
	string m_sReason;

	// Serveur uniquement
	int m_iPendingRounds;  // obus pas encore partis (rembourses en cas d'annulation)
	vector m_vAimPoint;    // point vise reel = cible + derive du vent (calcule au debut du tir)
	bool m_bReserved;      // obus retires du stock a l'acceptation
	bool m_bSplashSent;

	static const string SEP = "|";

	//------------------------------------------------------------------------------------------------
	bool IsActive()
	{
		return m_eStatus == ARTY_EMissionStatus.ANALYSIS || m_eStatus == ARTY_EMissionStatus.QUEUED
			|| m_eStatus == ARTY_EMissionStatus.PREPARING || m_eStatus == ARTY_EMissionStatus.FIRING;
	}

	//------------------------------------------------------------------------------------------------
	bool CanBeCancelled()
	{
		return IsActive();
	}

	//------------------------------------------------------------------------------------------------
	string GetGrid()
	{
		return ARTY_GridHelper.WorldToGrid(m_vTarget);
	}

	//------------------------------------------------------------------------------------------------
	//! "12 HE mortier sur 01250 04800"
	string GetSummary()
	{
		return string.Format("%1 %2 sur %3", m_iRounds, ARTY_Mission.GetAmmoLabel(m_eType), GetGrid());
	}

	//------------------------------------------------------------------------------------------------
	static string GetAmmoLabel(ARTY_EAmmoType type)
	{
		switch (type)
		{
			case ARTY_EAmmoType.HE_MORTAR: return "HE mortier";
			case ARTY_EAmmoType.HE_155: return "HE 155 mm";
			case ARTY_EAmmoType.SMOKE: return "Fumigene";
			case ARTY_EAmmoType.ILLUM: return "Eclairant";
			case ARTY_EAmmoType.CLUSTER: return "Sous-munitions";
		}
		return "?";
	}

	//------------------------------------------------------------------------------------------------
	static string GetStatusLabel(ARTY_EMissionStatus status)
	{
		switch (status)
		{
			case ARTY_EMissionStatus.ANALYSIS: return "En analyse";
			case ARTY_EMissionStatus.QUEUED: return "En attente";
			case ARTY_EMissionStatus.PREPARING: return "Preparation";
			case ARTY_EMissionStatus.FIRING: return "En cours";
			case ARTY_EMissionStatus.DONE: return "Terminee";
			case ARTY_EMissionStatus.CANCELLED: return "Annulee";
			case ARTY_EMissionStatus.REFUSED: return "Refusee";
		}
		return "?";
	}

	//------------------------------------------------------------------------------------------------
	//! Serialisation pour la replication (une chaine par mission).
	string Encode()
	{
		string reason = m_sReason;
		reason.Replace(SEP, "/");
		return string.Format("%1|%2|%3|%4|%5|%6|%7|%8|%9",
			m_iId, m_eStatus, m_eType, m_iRounds,
			Math.Round(m_vTarget[0]), Math.Round(m_vTarget[2]), m_fRadius, m_fBurstHeight, reason);
	}

	//------------------------------------------------------------------------------------------------
	static ARTY_Mission Decode(string data)
	{
		array<string> parts = {};
		data.Split(SEP, parts, false);
		if (parts.Count() < 9)
			return null;

		ARTY_Mission m = new ARTY_Mission();
		m.m_iId = parts[0].ToInt();
		m.m_eStatus = parts[1].ToInt();
		m.m_eType = parts[2].ToInt();
		m.m_iRounds = parts[3].ToInt();
		m.m_vTarget = Vector(parts[4].ToFloat(), 0, parts[5].ToFloat());
		m.m_fRadius = parts[6].ToFloat();
		m.m_fBurstHeight = parts[7].ToFloat();
		m.m_sReason = parts[8];
		return m;
	}
}
