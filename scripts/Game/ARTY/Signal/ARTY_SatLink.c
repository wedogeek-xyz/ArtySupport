//------------------------------------------------------------------------------------------------
//! CLIENT : transmissions envoyees par ce joueur et pas encore traitees par le serveur (latence satellite).
//! Affichees dans le bandeau de la tablette (« Envoi en cours »). Le serveur previent la fin de chaque
//! transmission (traitee ou echouee) ; securite : oubliee apres TIMEOUT_S secondes.
class ARTY_PendingTransmissions
{
	static const float TIMEOUT_S = 40;

	protected static int s_iNextId = 1;
	protected static ref array<int> s_aIds = {};
	protected static ref array<string> s_aLabels = {};
	protected static ref array<float> s_aStartTimes = {};	// temps du monde (ms)

	//------------------------------------------------------------------------------------------------
	//! Nouvel envoi ; renvoie son identifiant (a transmettre au serveur).
	static int Add(string label)
	{
		int id = s_iNextId;
		s_iNextId++;
		s_aIds.Insert(id);
		s_aLabels.Insert(label);
		s_aStartTimes.Insert(GetNow());
		return id;
	}

	//------------------------------------------------------------------------------------------------
	//! Fin de transmission (message du serveur).
	static void Remove(int id)
	{
		int idx = s_aIds.Find(id);
		if (idx < 0)
			return;
		s_aIds.Remove(idx);
		s_aLabels.Remove(idx);
		s_aStartTimes.Remove(idx);
	}

	//------------------------------------------------------------------------------------------------
	//! Texte du bandeau : une ligne par envoi en cours, avec le temps ecoule. Vide s'il n'y en a pas.
	static string GetText()
	{
		float now = GetNow();
		for (int i = s_aIds.Count() - 1; i >= 0; i--)
		{
			if (now - s_aStartTimes[i] > TIMEOUT_S * 1000 || now < s_aStartTimes[i])
				Remove(s_aIds[i]);
		}

		string txt;
		foreach (int i, string label : s_aLabels)
		{
			if (txt != "")
				txt += "\n";
			txt += string.Format("Envoi en cours : %1 (%2 s)", label, Math.Floor((now - s_aStartTimes[i]) / 1000));
		}
		return txt;
	}

	//------------------------------------------------------------------------------------------------
	protected static float GetNow()
	{
		BaseWorld world = GetGame().GetWorld();
		if (!world)
			return 0;
		return world.GetWorldTime();
	}
}

//------------------------------------------------------------------------------------------------
//! Paliers de la liaison satellite de la tablette.
enum ARTY_ESatLinkTier
{
	NONE,		// aucune liaison
	UNSTABLE,	// instable : grosse latence, un envoi sur deux echoue
	DEGRADED,	// degradee : latence, quelques echecs
	GOOD		// bonne
}

//------------------------------------------------------------------------------------------------
//! Liaison satellite de la tablette (envoi des demandes de tir, reception des donnees des batteries).
//!
//! UNE SEULE fonction calcule la qualite (GetQuality) : brouillage SATELLITE et obstacles (SignalCore
//! facultatif, calcul fait par SignalCore 0.3.0 : satellite fixe au sud a 70 degres, eventail de traits).
//! Valeurs fixees ici (decision du 2026-12-03), a ajuster apres les parties.
class ARTY_SatLink
{
	// Seuils de qualite (0..1) : au-dessus = palier atteint
	static const float GOOD_MIN = 0.7;
	static const float DEGRADED_MIN = 0.4;
	static const float UNSTABLE_MIN = 0.15;

	// Envoi d'une demande (serveur) : latence (s) et probabilite d'echec par palier
	static const float DEGRADED_LATENCY_MIN = 2;
	static const float DEGRADED_LATENCY_MAX = 8;
	static const float DEGRADED_FAIL = 0.2;
	static const float UNSTABLE_LATENCY_MIN = 8;
	static const float UNSTABLE_LATENCY_MAX = 20;
	static const float UNSTABLE_FAIL = 0.5;

	// Reception des donnees (tablette) : intervalle entre deux mises a jour (s), echec = meme probabilite
	static const float GOOD_REFRESH = 0.25;
	static const float NONE_RETRY = 3;

	// Messages
	static const string MSG_NO_LINK_SEND = "Impossible de communiquer avec le serveur de demandes";
	static const string MSG_SEND_FAILED = "Echec de transmission, reessayez";
	static const string MSG_NO_DATA = "Impossible de recuperer les donnees depuis le serveur";

	//------------------------------------------------------------------------------------------------
	//! Qualite de la liaison (0 = aucune, 1 = parfaite) pour le porteur de la tablette : brouillage et,
	//! avec SignalCore 0.3.0, obstacles entre lui et le satellite (toit, mur, relief ; son vehicule ignore).
	//! 1 sans porteur (GM en camera libre).
	static float GetQuality(IEntity bearer)
	{
		return ARTY_SignalLink.GetSignalQuality(bearer, ARTY_SignalLink.SATELLITE);
	}

	//------------------------------------------------------------------------------------------------
	static ARTY_ESatLinkTier GetTier(float quality)
	{
		if (quality >= GOOD_MIN)
			return ARTY_ESatLinkTier.GOOD;
		if (quality >= DEGRADED_MIN)
			return ARTY_ESatLinkTier.DEGRADED;
		if (quality >= UNSTABLE_MIN)
			return ARTY_ESatLinkTier.UNSTABLE;
		return ARTY_ESatLinkTier.NONE;
	}

	//------------------------------------------------------------------------------------------------
	//! Probabilite d'echec d'un echange (envoi ou reception de donnees).
	static float GetFailChance(ARTY_ESatLinkTier tier)
	{
		switch (tier)
		{
			case ARTY_ESatLinkTier.GOOD: return 0;
			case ARTY_ESatLinkTier.DEGRADED: return DEGRADED_FAIL;
			case ARTY_ESatLinkTier.UNSTABLE: return UNSTABLE_FAIL;
		}
		return 1;
	}

	//------------------------------------------------------------------------------------------------
	//! Latence (s) tiree au hasard pour un echange.
	static float RollLatency(ARTY_ESatLinkTier tier)
	{
		switch (tier)
		{
			case ARTY_ESatLinkTier.DEGRADED: return Math.RandomFloat(DEGRADED_LATENCY_MIN, DEGRADED_LATENCY_MAX);
			case ARTY_ESatLinkTier.UNSTABLE: return Math.RandomFloat(UNSTABLE_LATENCY_MIN, UNSTABLE_LATENCY_MAX);
		}
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Delai avant la prochaine mise a jour des donnees de la tablette.
	static float RollRefreshDelay(ARTY_ESatLinkTier tier)
	{
		if (tier == ARTY_ESatLinkTier.GOOD)
			return GOOD_REFRESH;
		if (tier == ARTY_ESatLinkTier.NONE)
			return NONE_RETRY;
		return RollLatency(tier);
	}

	//------------------------------------------------------------------------------------------------
	//! Tire au sort la reussite d'un echange.
	static bool RollSuccess(ARTY_ESatLinkTier tier)
	{
		return Math.RandomFloat01() >= GetFailChance(tier);
	}

	//------------------------------------------------------------------------------------------------
	static string GetTierLabel(ARTY_ESatLinkTier tier)
	{
		switch (tier)
		{
			case ARTY_ESatLinkTier.GOOD: return "Bonne";
			case ARTY_ESatLinkTier.DEGRADED: return "Degradee";
			case ARTY_ESatLinkTier.UNSTABLE: return "Instable";
		}
		return "Aucune liaison";
	}

	//------------------------------------------------------------------------------------------------
	static Color GetTierColor(ARTY_ESatLinkTier tier)
	{
		switch (tier)
		{
			case ARTY_ESatLinkTier.GOOD: return Color.FromRGBA(225, 225, 210, 255);
			case ARTY_ESatLinkTier.DEGRADED: return Color.FromRGBA(240, 200, 60, 255);
			case ARTY_ESatLinkTier.UNSTABLE: return Color.FromRGBA(240, 140, 40, 255);
		}
		return Color.FromRGBA(230, 70, 55, 255);
	}
}
