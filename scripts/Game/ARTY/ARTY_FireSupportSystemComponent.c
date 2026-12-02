//------------------------------------------------------------------------------------------------
enum ARTY_EAmmoType
{
	HE_MORTAR,
	HE_155,
	SMOKE,
	ILLUM,
	CLUSTER
}

//------------------------------------------------------------------------------------------------
//! Un stock d'obus d'un type donne, configurable dans l'editeur.
[BaseContainerProps(), SCR_BaseContainerCustomTitleEnum(ARTY_EAmmoType, "m_eType")]
class ARTY_AmmoStock
{
	[Attribute("0", UIWidgets.ComboBox, "Type d'obus", "", ParamEnumArray.FromEnum(ARTY_EAmmoType))]
	ARTY_EAmmoType m_eType;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Prefab du projectile a faire tomber", "et")]
	ResourceName m_sProjectilePrefab;

	[Attribute("20", UIWidgets.EditBox, "Nombre d'obus en stock")]
	int m_iCount;

	[Attribute("200", UIWidgets.EditBox, "Vitesse moyenne simulee (m/s) pour le temps de vol")]
	float m_fAvgSpeed;

	// --- Sous-munitions (type CLUSTER uniquement) ---
	[Attribute("50", UIWidgets.EditBox, "CLUSTER / ILLUM : hauteur d'ouverture par defaut (m). Pour ILLUM, le prefab projectile doit etre la fusee (FlareEffect_...).", category: "Sous-munitions")]
	float m_fBurstHeight;

	[Attribute("1.5", UIWidgets.EditBox, "CLUSTER : rayon au sol = hauteur x ce facteur", category: "Sous-munitions")]
	float m_fRadiusPerHeight;

	[Attribute("20", UIWidgets.EditBox, "CLUSTER : nombre de sous-munitions par obus", category: "Sous-munitions")]
	int m_iSubmunitions;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "CLUSTER : prefab de la sous-munition (projectile)", "et", category: "Sous-munitions")]
	ResourceName m_sSubmunitionPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "CLUSTER : effet a l'ouverture en l'air - prefab de charge declenchee (optionnel, degats sans visuel)", "et", category: "Sous-munitions")]
	ResourceName m_sBurstEffectPrefab;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "CLUSTER : particule jouee chez tous les joueurs a l'ouverture en l'air (optionnel)", "ptc", category: "Sous-munitions")]
	ResourceName m_sBurstParticle;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "CLUSTER (mode charge) : particule d'explosion de chaque sous-munition, jouee chez tous les joueurs", "ptc", category: "Sous-munitions")]
	ResourceName m_sSubmunitionParticle;

	[Attribute("SOUND_EXPLOSION", UIWidgets.EditBox, "CLUSTER (mode charge) : evenement sonore de chaque sous-munition (SoundComponent de la batterie)", category: "Sous-munitions")]
	string m_sSubmunitionSoundEvent;

	[Attribute("20", UIWidgets.EditBox, "CLUSTER : hauteur de chute simulee des sous-munitions (m) - mode projectile", category: "Sous-munitions")]
	float m_fSubmunitionDropHeight;

	[Attribute("0", UIWidgets.CheckBox, "CLUSTER : la sous-munition est une CHARGE (warhead) qu'on fait exploser directement au-dessus du sol, au lieu d'un projectile qu'on lache", category: "Sous-munitions")]
	bool m_bSubmunitionAsWarhead;

	[Attribute("0.8", UIWidgets.EditBox, "CLUSTER : hauteur d'explosion des sous-munitions au-dessus du sol (m) - mode charge. Evite que la moitie des eclats parte dans le sol.", category: "Sous-munitions")]
	float m_fSubmunitionBurstHeight;

	//------------------------------------------------------------------------------------------------
	bool IsCluster()
	{
		return m_eType == ARTY_EAmmoType.CLUSTER;
	}

	//------------------------------------------------------------------------------------------------
	//! Le stock a-t-il le prefab necessaire pour tirer ?
	bool IsUsable()
	{
		if (IsCluster())
			return !m_sSubmunitionPrefab.IsEmpty();
		return !m_sProjectilePrefab.IsEmpty();
	}
}

//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "ARTY", description: "Systeme d'artillerie simule (batterie)")]
class ARTY_FireSupportSystemComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Batterie d'artillerie simulee. La position de l'entite sert de position de tir.
//! Toute la logique de tir tourne cote serveur ; les obus spawnes sont replicates par le jeu.
class ARTY_FireSupportSystemComponent : ScriptComponent
{
	// Indicatifs disponibles (alphabet OTAN). Le nom affiche est "Batterie <Indicatif>".
	static const ref array<string> CALLSIGNS = {
		"Alpha", "Bravo", "Charlie", "Delta", "Echo", "Foxtrot", "Golf", "Hotel", "India", "Juliett",
		"Kilo", "Lima", "Mike", "November", "Oscar", "Papa", "Quebec", "Romeo", "Sierra", "Tango",
		"Uniform", "Victor", "Whiskey", "X-ray", "Yankee", "Zulu"
	};

	[Attribute("0", UIWidgets.EditBox, "Indicatif par defaut (index : 0 = Alpha, 1 = Bravo...). Si deja pris, le premier libre est choisi.")]
	protected int m_iCallsign;

	[Attribute("Mortier", UIWidgets.EditBox, "Type de batterie affiche dans l'application (Mortier, 155 mm...)")]
	protected string m_sType;

	[Attribute("", UIWidgets.ResourcePickerThumbnail, "Icone du type de batterie affichee dans l'application (liste et detail)", "edds imageset")]
	protected ResourceName m_sTypeIcon;

	[Attribute("3", UIWidgets.EditBox, "Nombre de pieces (= obus par salve)")]
	protected int m_iPieces;

	[Attribute("100", UIWidgets.EditBox, "Portee minimale de la batterie (m), quelle que soit la munition")]
	protected float m_fMinRange;

	[Attribute("4000", UIWidgets.EditBox, "Portee maximale de la batterie (m), quelle que soit la munition")]
	protected float m_fMaxRange;

	[Attribute("6", UIWidgets.EditBox, "Temps entre deux salves (s)")]
	protected float m_fReloadTime;

	[Attribute("SOUND_SHOT", UIWidgets.EditBox, "Evenement sonore joue au depart de chaque obus (SoundComponent de la batterie)")]
	protected string m_sShotSoundEvent;

	// --- Derive due au vent (erreur commune a toute la mission) ---
	[Attribute("0.5", UIWidgets.EditBox, "Sensibilite au vent (0 a 1) : derive = vitesse du vent x temps de vol x sensibilite", category: "Vent")]
	protected float m_fWindSensitivity;

	[Attribute("0", UIWidgets.CheckBox, "Inverser la direction du vent du jeu (si la derive part a l'oppose du vent observe en test)", category: "Vent")]
	protected bool m_bInvertWindDirection;

	// --- File de missions ---
	[Attribute("5", UIWidgets.EditBox, "Delai d'analyse d'une demande (s) : simulation du calcul de tir", category: "Missions")]
	protected float m_fAnalysisDelay;

	[Attribute("6", UIWidgets.EditBox, "Delai de preparation des pieces avant la 1re salve (s)", category: "Missions")]
	protected float m_fPrepDelay;

	[Attribute("5", UIWidgets.EditBox, "Reorganisation entre deux missions : minimum (s)", category: "Missions")]
	protected float m_fReorgMin;

	[Attribute("10", UIWidgets.EditBox, "Reorganisation entre deux missions : maximum (s)", category: "Missions")]
	protected float m_fReorgMax;

	[Attribute("5", UIWidgets.EditBox, "Nombre maximum de missions en attente", category: "Missions")]
	protected int m_iMaxQueued;

	[Attribute("20", UIWidgets.EditBox, "Taille de l'historique (missions terminees / annulees / refusees conservees)", category: "Missions")]
	protected int m_iHistorySize;

	[Attribute("1.0", UIWidgets.EditBox, "Decalage max entre les pieces d'une meme salve (s). Chaque piece part entre 0 et cette valeur.")]
	protected float m_fSalvoSpread;

	[Attribute("0.5", UIWidgets.EditBox, "Erreur de tir en % de la distance (ecart-type dans l'axe)")]
	protected float m_fErrorPercent;

	[Attribute("150", UIWidgets.EditBox, "Hauteur d'apparition des obus au-dessus du sol (m)")]
	protected float m_fSpawnHeight;

	[Attribute("", UIWidgets.Object, "Stocks d'obus")]
	protected ref array<ref ARTY_AmmoStock> m_aStocks;

	// --- Test (preuve de concept) ---
	[Attribute("0", UIWidgets.CheckBox, "TEST : tirer automatiquement au lancement")]
	protected bool m_bTestFireOnStart;

	[Attribute("", UIWidgets.EditBox, "TEST : grille cible (8 ou 10 chiffres)")]
	protected string m_sTestGrid;

	[Attribute("6", UIWidgets.EditBox, "TEST : nombre d'obus")]
	protected int m_iTestRounds;

	[Attribute("50", UIWidgets.EditBox, "TEST : rayon de zone (m)")]
	protected float m_fTestAreaRadius;

	[Attribute("0", UIWidgets.ComboBox, "TEST : type d'obus", "", ParamEnumArray.FromEnum(ARTY_EAmmoType))]
	protected ARTY_EAmmoType m_eTestAmmoType;

	[Attribute("-1", UIWidgets.EditBox, "TEST : hauteur d'ouverture CLUSTER (m, -1 = valeur du stock)")]
	protected float m_fTestBurstHeight;

	[Attribute("0", UIWidgets.CheckBox, "TEST : tirer TOUS les types en sequence (cibles decalees de 150 m vers le nord, 25 s d'intervalle)")]
	protected bool m_bTestAllTypes;

	// Registre de toutes les batteries presentes (pour la liste dans l'appli)
	protected static ref array<ARTY_FireSupportSystemComponent> s_aSystems = {};

	// --- Etat replique vers les clients (pour l'application) ---
	[RplProp()]
	protected int m_iRplState; // ARTY_EBatteryState

	[RplProp()]
	protected ref array<string> m_aRplMissions = {}; // une chaine par mission (ARTY_Mission.Encode)

	[RplProp()]
	protected int m_iRplPieces;

	[RplProp()]
	protected int m_iRplCallsign;

	[RplProp()]
	protected float m_fRplWindSensitivity;

	[RplProp()]
	protected bool m_bRplInvertWind;

	[RplProp()]
	protected float m_fRplMinRange;

	[RplProp()]
	protected float m_fRplMaxRange;

	[RplProp()]
	protected ref array<int> m_aRplCounts = {}; // meme ordre que m_aStocks

	// --- Debug : marqueur de carte sur la cible pendant la mission (reglable en GM) ---
	[Attribute("0", UIWidgets.CheckBox, "Debug : poser un marqueur de carte sur la cible pendant chaque mission")]
	protected bool m_bDebugMarker;

	protected ref array<ref SCR_MapMarkerBase> m_aDebugMarkers = {}; // marqueurs de debug, toutes missions
	protected ref array<int> m_aDebugMarkerMissions = {};             // mission de chaque marqueur
	static const int DEBUG_MARKER_KEEP_MS = 60000;                    // duree d affichage apres la fin du tir

	// --- Etat serveur des missions ---
	protected ref array<ref ARTY_Mission> m_aMissions = {}; // historique + file, dans l'ordre d'arrivee
	protected int m_iNextMissionId = 1;
	protected int m_iFiringMissionId;   // mission en preparation / en tir (0 = aucune)
	protected int m_iShooterPlayerId;   // joueur demandeur de la derniere mission tiree (tireur des obus)
	protected ARTY_EBatteryState m_eState = ARTY_EBatteryState.IDLE;

	//------------------------------------------------------------------------------------------------
	static array<ARTY_FireSupportSystemComponent> GetAllSystems()
	{
		return s_aSystems;
	}

	//------------------------------------------------------------------------------------------------
	//! "Batterie Echo" (valeur repliquee, lisible sur client)
	string GetName() { return "Batterie " + GetCallsignName(m_iRplCallsign); }
	string GetType() { return m_sType; }
	ResourceName GetTypeIcon() { return m_sTypeIcon; }
	int GetCallsign() { return m_iRplCallsign; }

	//------------------------------------------------------------------------------------------------
	static string GetCallsignName(int index)
	{
		if (CALLSIGNS.IsIndexValid(index))
			return CALLSIGNS[index];
		return "?";
	}

	//------------------------------------------------------------------------------------------------
	//! Change l'indicatif (attribut GM). SERVEUR.
	void SetCallsign(int index)
	{
		if (!CALLSIGNS.IsIndexValid(index))
			return;
		m_iCallsign = index;
		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	//! A la pose : si l'indicatif est deja pris par une autre batterie, prend le premier libre. SERVEUR.
	protected void AssignFreeCallsign()
	{
		array<int> used = {};
		foreach (ARTY_FireSupportSystemComponent other : s_aSystems)
		{
			if (other && other != this)
				used.Insert(other.m_iCallsign);
		}

		if (!used.Contains(m_iCallsign))
			return;

		for (int i = 0; i < CALLSIGNS.Count(); i++)
		{
			if (!used.Contains(i))
			{
				m_iCallsign = i;
				return;
			}
		}
	}
	ARTY_EBatteryState GetState() { return m_iRplState; }
	bool IsBusy() { return m_iRplState != ARTY_EBatteryState.IDLE; }
	int GetPieces() { return m_iRplPieces; }

	//------------------------------------------------------------------------------------------------
	//! Liste des missions (historique + file), lisible sur client comme sur serveur.
	//! Retourne le nombre de missions.
	int GetMissions(notnull array<ref ARTY_Mission> outMissions)
	{
		outMissions.Clear();
		foreach (string data : m_aRplMissions)
		{
			ARTY_Mission m = ARTY_Mission.Decode(data);
			if (m)
				outMissions.Insert(m);
		}
		return outMissions.Count();
	}

	//------------------------------------------------------------------------------------------------
	//! Nombre de missions en analyse ou en attente (lisible sur client).
	int GetPendingCount()
	{
		int n;
		array<ref ARTY_Mission> missions = {};
		GetMissions(missions);
		foreach (ARTY_Mission m : missions)
		{
			if (m.m_eStatus == ARTY_EMissionStatus.ANALYSIS || m.m_eStatus == ARTY_EMissionStatus.QUEUED)
				n++;
		}
		return n;
	}

	//------------------------------------------------------------------------------------------------
	static string GetStateLabel(ARTY_EBatteryState state)
	{
		switch (state)
		{
			case ARTY_EBatteryState.IDLE: return "Disponible";
			case ARTY_EBatteryState.BUSY: return "Mission en cours";
			case ARTY_EBatteryState.REORGANIZING: return "En reorganisation";
		}
		return "?";
	}

	//------------------------------------------------------------------------------------------------
	// Delais (attributs GM). SERVEUR.
	float GetAnalysisDelay() { return m_fAnalysisDelay; }
	float GetPrepDelay() { return m_fPrepDelay; }
	float GetReorgMin() { return m_fReorgMin; }
	float GetReorgMax() { return m_fReorgMax; }
	void SetAnalysisDelay(float v) { m_fAnalysisDelay = Math.Max(v, 0); }
	void SetPrepDelay(float v) { m_fPrepDelay = Math.Max(v, 0); }
	void SetReorgMin(float v) { m_fReorgMin = Math.Max(v, 0); if (m_fReorgMax < m_fReorgMin) m_fReorgMax = m_fReorgMin; }
	void SetReorgMax(float v) { m_fReorgMax = Math.Max(v, 0); if (m_fReorgMin > m_fReorgMax) m_fReorgMin = m_fReorgMax; }
	float GetMinRange() { return m_fRplMinRange; }
	float GetMaxRange() { return m_fRplMaxRange; }

	//------------------------------------------------------------------------------------------------
	//! Modifie la portee min ou max (attributs GM). SERVEUR.
	//! Si min depasse max, l'autre borne est ajustee pour rester coherente.
	void SetRange(float minRange, float maxRange)
	{
		m_fMinRange = Math.Max(minRange, 0);
		m_fMaxRange = Math.Max(maxRange, 0);
		if (m_fMinRange > m_fMaxRange)
			m_fMaxRange = m_fMinRange;
		SyncState();
	}

	void SetMinRange(float value) { SetRange(value, Math.Max(m_fMaxRange, value)); }
	void SetMaxRange(float value) { SetRange(Math.Min(m_fMinRange, value), value); }
	int GetStockTotal() { return m_aStocks.Count(); }
	ARTY_AmmoStock GetStockAt(int i) { return m_aStocks[i]; }

	//------------------------------------------------------------------------------------------------
	//! Quantite d'un stock, lisible sur client comme sur serveur (valeur repliquee).
	int GetStockCountAt(int i)
	{
		if (m_aRplCounts.IsIndexValid(i))
			return m_aRplCounts[i];
		return 0;
	}

	//------------------------------------------------------------------------------------------------
	//! Identifiant reseau de la batterie (pour les demandes client -> serveur).
	RplId GetRplId()
	{
		RplComponent rpl = RplComponent.Cast(GetOwner().FindComponent(RplComponent));
		if (!rpl)
			return RplId.Invalid();
		return rpl.Id();
	}

	//------------------------------------------------------------------------------------------------
	static ARTY_FireSupportSystemComponent FindByRplId(RplId id)
	{
		RplComponent rpl = RplComponent.Cast(Replication.FindItem(id));
		if (!rpl)
			return null;
		IEntity ent = rpl.GetEntity();
		if (!ent)
			return null;
		return ARTY_FireSupportSystemComponent.Cast(ent.FindComponent(ARTY_FireSupportSystemComponent));
	}

	//------------------------------------------------------------------------------------------------
	//! Temps de vol simule vers une cible (s). -1 si type inconnu.
	float ComputeFlightTime(vector target, ARTY_EAmmoType type)
	{
		ARTY_AmmoStock stock = GetStock(type);
		if (!stock)
			return -1;
		return vector.DistanceXZ(GetOwner().GetOrigin(), target) / Math.Max(stock.m_fAvgSpeed, 1);
	}

	//------------------------------------------------------------------------------------------------
	// Vent (attribut GM). Lecture : client et serveur. Ecriture : SERVEUR.
	float GetWindSensitivity() { return m_fRplWindSensitivity; }
	bool GetInvertWind() { return m_bRplInvertWind; }
	void SetInvertWind(bool v) { m_bInvertWindDirection = v; SyncState(); }
	void SetWindSensitivity(float v) { m_fWindSensitivity = Math.Clamp(v, 0, 1); SyncState(); }

	//------------------------------------------------------------------------------------------------
	//! Vent actuel du jeu : vitesse (m/s) et cap VERS lequel il souffle (degres, 0 = Nord, 90 = Est).
	//! Retourne false si le scenario n'a pas de gestionnaire meteo.
	bool GetWind(out float speed, out float towardsDeg)
	{
		ChimeraWorld world = ChimeraWorld.CastFrom(GetGame().GetWorld());
		if (!world)
			return false;
		TimeAndWeatherManagerEntity weather = world.GetTimeAndWeatherManager();
		if (!weather)
			return false;

		speed = weather.GetWindSpeed();
		towardsDeg = weather.GetWindDirection();
		if (m_bRplInvertWind)
			towardsDeg += 180;
		towardsDeg = Math.Repeat(towardsDeg, 360);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Derive commune de la mission due au vent, pour un temps de vol donne (vecteur horizontal, m).
	vector ComputeWindDrift(float flightTime)
	{
		float speed, towardsDeg;
		if (!GetWind(speed, towardsDeg))
			return vector.Zero;

		float rad = towardsDeg * Math.DEG2RAD;
		float drift = speed * Math.Max(flightTime, 0) * GetWindSensitivity();
		return Vector(Math.Sin(rad) * drift, 0, Math.Cos(rad) * drift);
	}

	//------------------------------------------------------------------------------------------------
	//! "NE", "S"... a partir d'un cap en degres.
	static string HeadingToCompass(float deg)
	{
		array<string> names = {"N", "NE", "E", "SE", "S", "SO", "O", "NO"};
		int idx = Math.Round(Math.Repeat(deg, 360) / 45.0);
		return names[idx % 8];
	}

	//------------------------------------------------------------------------------------------------
	//! Recopie l'etat serveur dans les proprietes repliquees. SERVEUR.
	protected void SyncState()
	{
		if (!Replication.IsServer())
			return;

		m_iRplPieces = m_iPieces;
		m_iRplCallsign = m_iCallsign;
		m_fRplWindSensitivity = m_fWindSensitivity;
		m_bRplInvertWind = m_bInvertWindDirection;
		m_fRplMinRange = m_fMinRange;
		m_fRplMaxRange = m_fMaxRange;
		m_aRplCounts.Clear();
		foreach (ARTY_AmmoStock stock : m_aStocks)
			m_aRplCounts.Insert(stock.m_iCount);

		m_iRplState = m_eState;
		m_aRplMissions.Clear();
		foreach (ARTY_Mission m : m_aMissions)
			m_aRplMissions.Insert(m.Encode());

		Replication.BumpMe();
	}

	//------------------------------------------------------------------------------------------------
	//! Modifie le nombre de pieces (attribut GM). SERVEUR.
	void SetPieces(int pieces)
	{
		m_iPieces = Math.Max(pieces, 1);
		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	//! Modifie le stock d'un type d'obus (ravitaillement GM). SERVEUR.
	void SetStockCount(ARTY_EAmmoType type, int count)
	{
		ARTY_AmmoStock stock = GetStock(type);
		if (stock)
			stock.m_iCount = Math.Max(count, 0);
		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	bool GetDebugMarker() { return m_bDebugMarker; }

	//------------------------------------------------------------------------------------------------
	//! Active / desactive le marqueur de debug (attribut GM). SERVEUR.
	void SetDebugMarker(bool enabled)
	{
		m_bDebugMarker = enabled;
		if (!enabled)
			RemoveDebugMarker();
	}

	//------------------------------------------------------------------------------------------------
	//! Marqueurs de debug d'une mission : croix BLEUE sur la cible demandee, croix ROUGE sur le point
	//! d'impact vise (cible + derive du vent). Visibles par tous. SERVEUR.
	protected void PlaceDebugMarkers(int missionId, vector target, vector impact, string targetText, string impactText)
	{
		if (!m_bDebugMarker)
			return;

		SCR_MapMarkerManagerComponent mgr = SCR_MapMarkerManagerComponent.GetInstance();
		if (!mgr)
		{
			Print("[ARTY] Pas de gestionnaire de marqueurs dans ce scenario : marqueur de debug impossible", LogLevel.WARNING);
			return;
		}

		AddDebugMarker(mgr, missionId, target, SCR_EScenarioFrameworkMarkerCustomColor.BLUE, targetText);
		AddDebugMarker(mgr, missionId, impact, SCR_EScenarioFrameworkMarkerCustomColor.RED, impactText);
	}

	//------------------------------------------------------------------------------------------------
	protected void AddDebugMarker(SCR_MapMarkerManagerComponent mgr, int missionId, vector pos, SCR_EScenarioFrameworkMarkerCustomColor color, string text)
	{
		SCR_MapMarkerBase marker = new SCR_MapMarkerBase();
		marker.SetType(SCR_EMapMarkerType.PLACED_CUSTOM);
		marker.SetIconEntry(SCR_EScenarioFrameworkMarkerCustom.CROSS);
		marker.SetColorEntry(color);
		marker.SetCustomText(text);
		marker.SetWorldPos(pos[0], pos[2]);
		mgr.InsertStaticMarker(marker, false, true); // marqueur serveur, synchronise

		m_aDebugMarkers.Insert(marker);
		m_aDebugMarkerMissions.Insert(missionId);
	}

	//------------------------------------------------------------------------------------------------
	//! Retire les marqueurs d'une mission (missionId <= 0 : tous). SERVEUR.
	protected void RemoveDebugMarkersOfMission(int missionId)
	{
		SCR_MapMarkerManagerComponent mgr = SCR_MapMarkerManagerComponent.GetInstance();
		for (int i = m_aDebugMarkers.Count() - 1; i >= 0; i--)
		{
			if (missionId > 0 && m_aDebugMarkerMissions[i] != missionId)
				continue;
			if (mgr && m_aDebugMarkers[i])
				mgr.RemoveStaticMarker(m_aDebugMarkers[i]);
			m_aDebugMarkers.Remove(i);
			m_aDebugMarkerMissions.Remove(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RemoveDebugMarker()
	{
		RemoveDebugMarkersOfMission(0);
	}

	//------------------------------------------------------------------------------------------------
	//! Envoie un message au joueur qui a demande la mission (et aux GM). SERVEUR.
	protected void NotifyRequester(ARTY_Mission mission, string msg)
	{
		string full = string.Format("#%1 %2", mission.m_iId, msg);
		Print("[ARTY] " + GetName() + " : " + full, LogLevel.NORMAL);
		SendToRequesterAndGms(mission.m_iRequesterId, GetName(), full);
	}

	//------------------------------------------------------------------------------------------------
	//! Message au demandeur (playerId > 0) et a tous les Game Masters (titre suivi du nom du demandeur). SERVEUR.
	static void SendToRequesterAndGms(int requesterId, string title, string msg)
	{
		PlayerManager players = GetGame().GetPlayerManager();

		// 1) Le demandeur
		if (requesterId > 0)
		{
			SCR_PlayerController pc = SCR_PlayerController.Cast(players.GetPlayerController(requesterId));
			if (pc)
				pc.ARTY_SendFeedback(title, msg);
		}

		// 2) Les Game Masters (editeur non limite), sauf le demandeur deja prevenu
		SCR_EditorManagerCore core = SCR_EditorManagerCore.Cast(SCR_EditorManagerCore.GetInstance(SCR_EditorManagerCore));
		if (!core)
			return;

		string requesterName = "GM / test";
		if (requesterId > 0)
			requesterName = players.GetPlayerName(requesterId);

		array<int> playerIds = {};
		players.GetPlayers(playerIds);
		foreach (int playerId : playerIds)
		{
			if (playerId == requesterId)
				continue;

			SCR_EditorManagerEntity editor = core.GetEditorManager(playerId);
			if (!editor || editor.IsLimited())
				continue; // pas GM

			SCR_PlayerController gmPc = SCR_PlayerController.Cast(players.GetPlayerController(playerId));
			if (gmPc)
				gmPc.ARTY_SendFeedback(string.Format("%1 (%2)", title, requesterName), msg);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected ARTY_Mission FindMission(int id)
	{
		foreach (ARTY_Mission m : m_aMissions)
		{
			if (m.m_iId == id)
				return m;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Garde les missions actives + les N dernieres terminees / annulees / refusees. SERVEUR.
	protected void TrimHistory()
	{
		int finished;
		for (int i = m_aMissions.Count() - 1; i >= 0; i--)
		{
			if (m_aMissions[i].IsActive())
				continue;
			finished++;
			if (finished > m_iHistorySize)
				m_aMissions.RemoveOrdered(i);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Rend au stock les obus reserves et non tires d'une mission. SERVEUR.
	protected int RefundMission(ARTY_Mission mission)
	{
		if (!mission.m_bReserved || mission.m_iPendingRounds <= 0)
			return 0;

		ARTY_AmmoStock stock = GetStock(mission.m_eType);
		if (stock)
			stock.m_iCount += mission.m_iPendingRounds;

		int refunded = mission.m_iPendingRounds;
		mission.m_iPendingRounds = 0;
		return refunded;
	}

	//------------------------------------------------------------------------------------------------
	//! Annule une mission (en analyse, en attente, en preparation ou en tir). SERVEUR.
	//! Les obus non tires sont rendus au stock. Retourne "" si ok, sinon un message d'erreur.
	string CancelMission(int missionId, int playerId = 0)
	{
		if (!Replication.IsServer())
			return "Appel hors serveur";

		ARTY_Mission mission = FindMission(missionId);
		if (!mission)
			return "Mission #" + missionId + " introuvable";
		if (!mission.CanBeCancelled())
			return "Mission #" + missionId + " deja " + ARTY_Mission.GetStatusLabel(mission.m_eStatus);

		bool wasFiring = (mission.m_iId == m_iFiringMissionId);
		int refunded = RefundMission(mission);
		mission.m_eStatus = ARTY_EMissionStatus.CANCELLED;

		string who = "";
		if (playerId > 0)
			who = " par " + GetGame().GetPlayerManager().GetPlayerName(playerId);
		NotifyRequester(mission, string.Format("Mission annulee%1 (%2 obus rendus au stock)", who, refunded));

		if (wasFiring)
		{
			// Les salves programmees verifient m_iFiringMissionId : elles seront ignorees
			m_iFiringMissionId = 0;
			// Des obus deja partis peuvent encore tomber : on garde ses marqueurs 60 s
			GetGame().GetCallqueue().CallLater(RemoveDebugMarkersOfMission, DEBUG_MARKER_KEEP_MS, false, mission.m_iId);
			StartReorganization();
		}

		TrimHistory();
		SyncState();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Id de la mission en preparation / en tir, sinon de la premiere en attente (0 si aucune). Client et serveur.
	int GetCurrentMissionId()
	{
		array<ref ARTY_Mission> missions = {};
		GetMissions(missions);
		int queued;
		foreach (ARTY_Mission m : missions)
		{
			if (m.m_eStatus == ARTY_EMissionStatus.PREPARING || m.m_eStatus == ARTY_EMissionStatus.FIRING)
				return m.m_iId;
			if (!queued && (m.m_eStatus == ARTY_EMissionStatus.QUEUED || m.m_eStatus == ARTY_EMissionStatus.ANALYSIS))
				queued = m.m_iId;
		}
		return queued;
	}

	//------------------------------------------------------------------------------------------------
	override void OnPostInit(IEntity owner)
	{
		SetEventMask(owner, EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	override void EOnInit(IEntity owner)
	{
		// Ignore les copies hors du monde de jeu (apercu du prefab ouvert dans l'editeur du Workbench,
		// a la position 0 0 0) : sinon une batterie fantome apparait dans la liste.
		if (!GetGame().GetWorld() || owner.GetWorld() != GetGame().GetWorld())
			return;

		if (Replication.IsServer())
			AssignFreeCallsign();
		s_aSystems.Insert(this);
		SyncState();

		if (m_bTestFireOnStart && Replication.IsServer())
			GetGame().GetCallqueue().CallLater(TestFire, 10000, false); // 10 s apres le lancement
	}

	//------------------------------------------------------------------------------------------------
	override void OnDelete(IEntity owner)
	{
		s_aSystems.RemoveItem(this);
		GetGame().GetCallqueue().Remove(FireSalvo);
		GetGame().GetCallqueue().Remove(AnalyzeMission);
		GetGame().GetCallqueue().Remove(StartFiring);
		GetGame().GetCallqueue().Remove(EndReorganization);
		GetGame().GetCallqueue().Remove(DepartSalvo);
		GetGame().GetCallqueue().Remove(BroadcastShotSound);
		GetGame().GetCallqueue().Remove(TestFire);
		GetGame().GetCallqueue().Remove(TestFireType);
		GetGame().GetCallqueue().Remove(SpawnShell);
		GetGame().GetCallqueue().Remove(ClusterBurst);
		GetGame().GetCallqueue().Remove(SpawnEffect);
		GetGame().GetCallqueue().Remove(SpawnAndDetonate);
		GetGame().GetCallqueue().Remove(DetonateSubmunition);
		GetGame().GetCallqueue().Remove(RemoveDebugMarkersOfMission);
		if (Replication.IsServer())
			RemoveDebugMarker();
	}

	//------------------------------------------------------------------------------------------------
	protected void TestFire()
	{
		vector target;
		if (!ARTY_GridHelper.GridToWorld(m_sTestGrid, target))
		{
			Print("[ARTY] Grille de test invalide : '" + m_sTestGrid + "'", LogLevel.ERROR);
			return;
		}
		if (!m_bTestAllTypes)
		{
			TestFireType(target, m_eTestAmmoType);
			return;
		}

		// Un stock = une mission, cibles decalees vers le nord, 25 s entre chaque
		for (int i = 0; i < m_aStocks.Count(); i++)
		{
			vector t = target + Vector(0, 0, 150 * i);
			t[1] = GetGame().GetWorld().GetSurfaceY(t[0], t[2]);
			GetGame().GetCallqueue().CallLater(TestFireType, 25000 * i + 1, false, t, m_aStocks[i].m_eType);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void TestFireType(vector target, ARTY_EAmmoType type)
	{
		Print("[ARTY] TEST type " + typename.EnumToString(ARTY_EAmmoType, type) + " sur " + ARTY_GridHelper.WorldToGrid(target), LogLevel.NORMAL);
		string err = RequestFireMission(target, type, m_iTestRounds, m_fTestAreaRadius, m_fTestBurstHeight);
		if (err != "")
			Print("[ARTY] Mission refusee : " + err, LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	ARTY_AmmoStock GetStock(ARTY_EAmmoType type)
	{
		foreach (ARTY_AmmoStock stock : m_aStocks)
		{
			if (stock.m_eType == type)
				return stock;
		}
		return null;
	}

	//------------------------------------------------------------------------------------------------
	//! Point d'entree d'une demande de mission. SERVEUR UNIQUEMENT.
	//! La demande est enregistree "en analyse" puis acceptee ou refusee apres le delai d'analyse.
	//! Retourne "" si la demande est enregistree, sinon un motif de refus immediat (parametres invalides).
	//! burstHeight : hauteur d'ouverture CLUSTER / ILLUM (-1 = valeur par defaut du stock).
	//! requesterId : joueur a prevenir, 0 = personne.
	string RequestFireMission(vector target, ARTY_EAmmoType type, int rounds, float areaRadius, float burstHeight = -1, int requesterId = 0)
	{
		if (!Replication.IsServer())
			return "Appel hors serveur";
		if (rounds <= 0)
			return "Nombre d'obus invalide";

		ARTY_Mission mission = new ARTY_Mission();
		mission.m_iId = m_iNextMissionId++;
		mission.m_eStatus = ARTY_EMissionStatus.ANALYSIS;
		mission.m_eType = type;
		mission.m_iRounds = rounds;
		mission.m_vTarget = target;
		mission.m_fRadius = Math.Max(areaRadius, 0);
		mission.m_fBurstHeight = burstHeight;
		mission.m_iRequesterId = requesterId;
		m_aMissions.Insert(mission);

		NotifyRequester(mission, string.Format("Demande recue (%1), analyse en cours...", mission.GetSummary()));
		GetGame().GetCallqueue().CallLater(AnalyzeMission, Math.Max(m_fAnalysisDelay * 1000, 1), false, mission.m_iId);

		TrimHistory();
		SyncState();
		return "";
	}

	//------------------------------------------------------------------------------------------------
	//! Fin de l'analyse : faisable (stock, portee, file) ? -> en attente (obus reserves) ou refusee. SERVEUR.
	protected void AnalyzeMission(int missionId)
	{
		ARTY_Mission mission = FindMission(missionId);
		if (!mission || mission.m_eStatus != ARTY_EMissionStatus.ANALYSIS)
			return; // annulee pendant l'analyse

		string reason = CheckFeasibility(mission);
		if (reason != "")
		{
			mission.m_eStatus = ARTY_EMissionStatus.REFUSED;
			mission.m_sReason = reason;
			NotifyRequester(mission, "Mission REFUSEE : " + reason);
			TrimHistory();
			SyncState();
			return;
		}

		// Acceptee : on reserve les obus tout de suite
		ARTY_AmmoStock stock = GetStock(mission.m_eType);
		stock.m_iCount -= mission.m_iRounds;
		mission.m_bReserved = true;
		mission.m_iPendingRounds = mission.m_iRounds;
		mission.m_eStatus = ARTY_EMissionStatus.QUEUED;

		int position = CountQueued();
		NotifyRequester(mission, string.Format("Mission ACCEPTEE - position %1 dans la file", position));

		SyncState();
		TryStartNextMission();
	}

	//------------------------------------------------------------------------------------------------
	//! "" si la mission est faisable, sinon le motif. SERVEUR.
	protected string CheckFeasibility(ARTY_Mission mission)
	{
		ARTY_AmmoStock stock = GetStock(mission.m_eType);
		if (!stock || !stock.IsUsable())
			return "munition non disponible";
		if (stock.m_iCount < mission.m_iRounds)
			return string.Format("stock insuffisant (%1 disponibles)", stock.m_iCount);

		float dist = vector.DistanceXZ(GetOwner().GetOrigin(), mission.m_vTarget);
		if (dist > m_fMaxRange)
			return string.Format("hors de portee (%1 m > max %2 m)", Math.Round(dist), Math.Round(m_fMaxRange));
		if (dist < m_fMinRange)
			return string.Format("trop pres (%1 m < min %2 m)", Math.Round(dist), Math.Round(m_fMinRange));

		if (CountQueued() >= m_iMaxQueued)
			return string.Format("file pleine (%1 missions en attente)", m_iMaxQueued);

		return "";
	}

	//------------------------------------------------------------------------------------------------
	protected int CountQueued()
	{
		int n;
		foreach (ARTY_Mission m : m_aMissions)
		{
			if (m.m_eStatus == ARTY_EMissionStatus.QUEUED)
				n++;
		}
		return n;
	}

	//------------------------------------------------------------------------------------------------
	//! Si la batterie est disponible, lance la premiere mission en attente. SERVEUR.
	protected void TryStartNextMission()
	{
		if (m_eState != ARTY_EBatteryState.IDLE)
			return;

		foreach (ARTY_Mission m : m_aMissions)
		{
			if (m.m_eStatus != ARTY_EMissionStatus.QUEUED)
				continue;

			m.m_eStatus = ARTY_EMissionStatus.PREPARING;
			m_iFiringMissionId = m.m_iId;
			m_eState = ARTY_EBatteryState.BUSY;
			NotifyRequester(m, string.Format("Preparation des pieces (%1 s)...", Math.Round(m_fPrepDelay)));
			GetGame().GetCallqueue().CallLater(StartFiring, Math.Max(m_fPrepDelay * 1000, 1), false, m.m_iId);
			SyncState();
			return;
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Fin de la preparation : programme les salves. SERVEUR.
	protected void StartFiring(int missionId)
	{
		if (missionId != m_iFiringMissionId)
			return; // annulee pendant la preparation

		ARTY_Mission mission = FindMission(missionId);
		ARTY_AmmoStock stock;
		if (mission)
			stock = GetStock(mission.m_eType);
		if (!mission || !stock)
		{
			m_iFiringMissionId = 0;
			StartReorganization();
			return;
		}

		mission.m_eStatus = ARTY_EMissionStatus.FIRING;
		m_iShooterPlayerId = mission.m_iRequesterId; // le demandeur devient le tireur des obus
		if (mission.m_fBurstHeight <= 0)
			mission.m_fBurstHeight = stock.m_fBurstHeight;

		float dist = vector.DistanceXZ(GetOwner().GetOrigin(), mission.m_vTarget);
		float flightTime = dist / Math.Max(stock.m_fAvgSpeed, 1);
		int salvos = Math.Ceil(mission.m_iRounds / (float)Math.Max(m_iPieces, 1));

		// Erreur commune a toute la mission : derive due au vent au moment du tir
		vector drift = ComputeWindDrift(flightTime);
		mission.m_vAimPoint = mission.m_vTarget + drift;
		mission.m_vAimPoint[1] = GetGame().GetWorld().GetSurfaceY(mission.m_vAimPoint[0], mission.m_vAimPoint[2]);

		NotifyRequester(mission, string.Format("SHOT - %1, distance %2 m, temps de vol %3 s",
			mission.GetSummary(), Math.Round(dist), Math.Round(flightTime)));

		// Debug : croix bleue sur la cible, croix rouge sur le point d'impact vise (cible + derive du vent)
		float missionDuration = flightTime + (salvos - 1) * m_fReloadTime;
		string targetText = string.Format("CIBLE %1 #%2 | %3", GetName(), mission.m_iId, mission.GetGrid());
		string impactText = string.Format("IMPACT #%1 | derive %2 m vers %3 | ~%4 s",
			mission.m_iId, Math.Round(drift.Length()),
			HeadingToCompass(Math.Atan2(drift[0], drift[2]) * Math.RAD2DEG), Math.Round(missionDuration));
		PlaceDebugMarkers(mission.m_iId, mission.m_vTarget, mission.m_vAimPoint, targetText, impactText);

		int remaining = mission.m_iRounds;
		for (int s = 0; s < salvos; s++)
		{
			int count = Math.Min(m_iPieces, remaining);
			remaining -= count;

			// Depart de la salve (son des tirs a la batterie)
			int departMs = s * m_fReloadTime * 1000;
			GetGame().GetCallqueue().CallLater(DepartSalvo, Math.Max(departMs, 1), false, missionId, count);

			// Arrivee de la salve (impacts) apres le temps de vol
			int delayMs = (flightTime + s * m_fReloadTime) * 1000;
			bool last = (s == salvos - 1);
			GetGame().GetCallqueue().CallLater(FireSalvo, Math.Max(delayMs, 1), false, missionId, count, last);
		}

		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	protected void FireSalvo(int missionId, int count, bool lastSalvo)
	{
		// Mission annulee entre-temps : on ignore cette salve
		if (missionId != m_iFiringMissionId)
			return;

		ARTY_Mission mission = FindMission(missionId);
		if (!mission)
			return;

		mission.m_iPendingRounds -= count;
		if (!mission.m_bSplashSent)
		{
			mission.m_bSplashSent = true;
			NotifyRequester(mission, "SPLASH - impacts imminents");
		}

		ARTY_AmmoStock stock = GetStock(mission.m_eType);
		if (stock)
		{
			for (int i = 0; i < count; i++)
			{
				// Chaque piece tire avec un petit decalage aleatoire
				int jitterMs = Math.RandomFloat(0, m_fSalvoSpread) * 1000;
				vector impact = ComputeImpactPoint(mission.m_vAimPoint, mission.m_fRadius);
				if (stock.m_eType == ARTY_EAmmoType.ILLUM)
				{
					// Eclairant : on fait apparaitre directement la fusee sous parachute en altitude
					vector flarePos = impact + vector.Up * mission.m_fBurstHeight;
					GetGame().GetCallqueue().CallLater(SpawnEffect, Math.Max(jitterMs, 1), false, stock.m_sProjectilePrefab, flarePos);
				}
				else if (stock.IsCluster())
				{
					// impact = centre de la zone couverte par les sous-munitions
					GetGame().GetCallqueue().CallLater(ClusterBurst, Math.Max(jitterMs, 1), false, mission.m_eType, impact, mission.m_fBurstHeight);
				}
				else if (jitterMs <= 0)
				{
					SpawnShell(stock.m_sProjectilePrefab, impact, m_fSpawnHeight);
				}
				else
				{
					GetGame().GetCallqueue().CallLater(SpawnShell, jitterMs, false, stock.m_sProjectilePrefab, impact, m_fSpawnHeight);
				}
			}
		}

		if (lastSalvo)
		{
			mission.m_eStatus = ARTY_EMissionStatus.DONE;
			mission.m_iPendingRounds = 0;
			m_iFiringMissionId = 0;
			NotifyRequester(mission, "Fin de mission");

			// Les marqueurs restent encore 60 s apres la derniere salve
			GetGame().GetCallqueue().CallLater(RemoveDebugMarkersOfMission, DEBUG_MARKER_KEEP_MS, false, missionId);

			StartReorganization();
			TrimHistory();
		}

		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	//! Depart d'une salve : un coup de canon par piece, legerement decales. SERVEUR.
	protected void DepartSalvo(int missionId, int count)
	{
		if (missionId != m_iFiringMissionId)
			return; // annulee

		for (int i = 0; i < count; i++)
		{
			int jitterMs = Math.RandomFloat(0, m_fSalvoSpread) * 1000;
			GetGame().GetCallqueue().CallLater(BroadcastShotSound, Math.Max(jitterMs, 1), false);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Fait entendre un tir a tous les joueurs (le serveur joue aussi s'il a un joueur local). SERVEUR.
	protected void BroadcastShotSound()
	{
		RpcDo_PlayShotSound();
		Rpc(RpcDo_PlayShotSound);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayShotSound()
	{
		if (System.IsConsoleApp())
			return; // serveur dedie : pas d'audio

		SoundComponent sound = SoundComponent.Cast(GetOwner().FindComponent(SoundComponent));
		if (sound && m_sShotSoundEvent != "")
			sound.SoundEvent(m_sShotSoundEvent);
	}

	//------------------------------------------------------------------------------------------------
	//! Pause entre deux missions (duree aleatoire entre min et max). SERVEUR.
	protected void StartReorganization()
	{
		m_eState = ARTY_EBatteryState.REORGANIZING;
		float duration = Math.RandomFloat(m_fReorgMin, Math.Max(m_fReorgMin, m_fReorgMax));
		GetGame().GetCallqueue().Remove(EndReorganization);
		GetGame().GetCallqueue().CallLater(EndReorganization, Math.Max(duration * 1000, 1), false);
		SyncState();
	}

	//------------------------------------------------------------------------------------------------
	protected void EndReorganization()
	{
		m_eState = ARTY_EBatteryState.IDLE;
		SyncState();
		TryStartNextMission();
	}

	//------------------------------------------------------------------------------------------------
	//! Obus a sous-munitions : ouverture en l'air a burstHeight au-dessus de center,
	//! puis N sous-munitions qui tombent dans un rayon = burstHeight x facteur.
	protected void ClusterBurst(ARTY_EAmmoType type, vector center, float burstHeight)
	{
		ARTY_AmmoStock stock = GetStock(type);
		if (!stock)
			return;

		// Effet visuel de l'ouverture (particule jouee chez tous les joueurs)
		if (!stock.m_sBurstParticle.IsEmpty())
		{
			vector burstPos = center + vector.Up * burstHeight;
			RpcDo_PlayBurstParticle(type, burstPos);
			Rpc(RpcDo_PlayBurstParticle, type, burstPos);
		}

		// Charge declenchee a l'ouverture (optionnel)
		if (!stock.m_sBurstEffectPrefab.IsEmpty())
			SpawnAndDetonate(stock.m_sBurstEffectPrefab, center + vector.Up * burstHeight);

		float radius = burstHeight * stock.m_fRadiusPerHeight;
		for (int i = 0; i < stock.m_iSubmunitions; i++)
		{
			float r = radius * Math.Sqrt(Math.RandomFloat01());
			float a = Math.RandomFloat(0, Math.PI2);
			vector p = center + Vector(Math.Cos(a) * r, 0, Math.Sin(a) * r);
			p[1] = GetGame().GetWorld().GetSurfaceY(p[0], p[2]);

			if (stock.m_bSubmunitionAsWarhead)
			{
				// Charge a fragmentation qui explose juste au-dessus du sol, apres le temps de chute depuis l'ouverture
				float fallTime = Math.Sqrt(2 * Math.Max(burstHeight, 0) / 9.81);
				int warheadMs = (fallTime + Math.RandomFloat(0, 0.6)) * 1000;
				vector burstPos = p + vector.Up * stock.m_fSubmunitionBurstHeight;
				GetGame().GetCallqueue().CallLater(DetonateSubmunition, Math.Max(warheadMs, 1), false, type, burstPos);
			}
			else
			{
				// petit etalement dans le temps pour eviter un "flash" unique
				int delayMs = Math.RandomFloat(0, 0.6) * 1000;
				GetGame().GetCallqueue().CallLater(SpawnShell, Math.Max(delayMs, 1), false, stock.m_sSubmunitionPrefab, p, stock.m_fSubmunitionDropHeight);
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Fait apparaitre un prefab (effet) a une position, sans le lancer.
	protected void SpawnEffect(ResourceName prefab, vector pos)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print("[ARTY] Prefab d'effet invalide : " + prefab, LogLevel.ERROR);
			return;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = pos;
		GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
	}

	//------------------------------------------------------------------------------------------------
	//! Une sous-munition (mode charge) : degats cote serveur + effets (particule, son) chez tous les joueurs. SERVEUR.
	protected void DetonateSubmunition(int ammoType, vector pos)
	{
		ARTY_AmmoStock stock = GetStock(ammoType);
		if (!stock)
			return;

		SpawnAndDetonate(stock.m_sSubmunitionPrefab, pos);
		RpcDo_PlaySubmunitionFx(ammoType, pos);
		Rpc(RpcDo_PlaySubmunitionFx, ammoType, pos);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_PlaySubmunitionFx(int ammoType, vector pos)
	{
		if (System.IsConsoleApp())
			return; // serveur dedie : ni rendu ni audio

		ARTY_AmmoStock stock = GetStock(ammoType);
		if (!stock)
			return;

		if (!stock.m_sSubmunitionParticle.IsEmpty())
		{
			ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
			params.Transform[3] = pos;
			ParticleEffectEntity.SpawnParticleEffect(stock.m_sSubmunitionParticle, params);
		}

		SoundComponent sound = SoundComponent.Cast(GetOwner().FindComponent(SoundComponent));
		if (sound && stock.m_sSubmunitionSoundEvent != "")
		{
			vector transform[4];
			Math3D.MatrixIdentity4(transform);
			transform[3] = pos;
			sound.SoundEventTransform(stock.m_sSubmunitionSoundEvent, transform);
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Particule d'ouverture en l'air (sous-munitions), jouee localement chez chaque joueur.
	[RplRpc(RplChannel.Unreliable, RplRcver.Broadcast)]
	protected void RpcDo_PlayBurstParticle(int ammoType, vector pos)
	{
		if (System.IsConsoleApp())
			return; // serveur dedie : pas de rendu

		ARTY_AmmoStock stock = GetStock(ammoType);
		if (!stock || stock.m_sBurstParticle.IsEmpty())
			return;

		ParticleEffectEntitySpawnParams params = new ParticleEffectEntitySpawnParams();
		params.Transform[3] = pos;
		ParticleEffectEntity.SpawnParticleEffect(stock.m_sBurstParticle, params);
	}

	//------------------------------------------------------------------------------------------------
	//! Fait apparaitre une CHARGE (warhead) et la fait exploser immediatement.
	//! Une charge qu'on fait seulement apparaitre n'explose pas : il faut appeler son declencheur
	//! (comme SCR_ExplosionGenerator du jeu).
	protected void SpawnAndDetonate(ResourceName prefab, vector pos)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print("[ARTY] Prefab de charge invalide : " + prefab, LogLevel.ERROR);
			return;
		}

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.MatrixIdentity4(params.Transform);
		params.Transform[3] = pos;
		IEntity warhead = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!warhead)
			return;

		BaseTriggerComponent trigger = BaseTriggerComponent.Cast(warhead.FindComponent(BaseTriggerComponent));
		IEntity shooter = GetCurrentShooter();
		if (trigger && shooter)
			trigger.OnUserTriggerOverrideInstigator(warhead, Instigator.CreateInstigator(shooter));
		else if (trigger)
			trigger.OnUserTrigger(warhead);
		else
			Print("[ARTY] La charge n'a pas de BaseTriggerComponent : " + prefab, LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! Zone choisie (uniforme dans un disque) + erreur de tir (ellipse allongee dans l'axe du tir).
	protected vector ComputeImpactPoint(vector target, float areaRadius)
	{
		vector origin = GetOwner().GetOrigin();
		vector axis = target - origin;
		axis[1] = 0;
		float dist = axis.Length();
		if (dist < 1)
			axis = vector.Forward;
		else
			axis = axis / dist;
		vector side = Vector(axis[2], 0, -axis[0]);

		// 1) zone a couvrir : point uniforme dans un disque
		float r = areaRadius * Math.Sqrt(Math.RandomFloat01());
		float a = Math.RandomFloat(0, Math.PI2);
		vector p = target + Vector(Math.Cos(a) * r, 0, Math.Sin(a) * r);

		// 2) erreur de tir : gaussienne, 3x plus forte en portee qu'en direction
		float sigmaRange = dist * m_fErrorPercent / 100.0;
		float sigmaSide = sigmaRange / 3.0;
		p = p + axis * (Gauss() * sigmaRange) + side * (Gauss() * sigmaSide);

		p[1] = GetGame().GetWorld().GetSurfaceY(p[0], p[2]);
		return p;
	}

	//------------------------------------------------------------------------------------------------
	//! Approximation d'une loi normale (ecart-type 1) par somme de 3 uniformes.
	protected float Gauss()
	{
		return (Math.RandomFloat01() + Math.RandomFloat01() + Math.RandomFloat01() - 1.5) * 2.0;
	}

	//------------------------------------------------------------------------------------------------
	//! Fait apparaitre un vrai projectile au-dessus du point d'impact et le lance vers le bas.
	protected void SpawnShell(ResourceName prefab, vector impact, float height)
	{
		Resource res = Resource.Load(prefab);
		if (!res || !res.IsValid())
		{
			Print("[ARTY] Prefab invalide : " + prefab, LogLevel.ERROR);
			return;
		}

		vector dir = -vector.Up;
		vector spawnPos = impact + vector.Up * height;

		EntitySpawnParams params = new EntitySpawnParams();
		params.TransformMode = ETransformMode.WORLD;
		Math3D.AnglesToMatrix(dir.VectorToAngles(), params.Transform);
		params.Transform[3] = spawnPos;

		IEntity shell = GetGame().SpawnEntityPrefab(res, GetGame().GetWorld(), params);
		if (!shell)
			return;

		// Tireur = joueur qui a demande la mission : l'IA reconnait alors des explosions ENNEMIES
		// (sinon elle les ignore), et les degats lui sont attribues.
		IEntity shooter = GetCurrentShooter();
		if (shooter)
		{
			BaseProjectileComponent projectile = BaseProjectileComponent.Cast(shell.FindComponent(BaseProjectileComponent));
			if (projectile)
				projectile.SetInstigator(Instigator.CreateInstigator(shooter));
		}

		ProjectileMoveComponent move = ProjectileMoveComponent.Cast(shell.FindComponent(ProjectileMoveComponent));
		if (move)
			move.Launch(dir, vector.Zero, 1.0, shell, shooter, null, null, null);
		else
			Print("[ARTY] Le prefab n'a pas de ProjectileMoveComponent : " + prefab, LogLevel.WARNING);
	}

	//------------------------------------------------------------------------------------------------
	//! Personnage du joueur qui a demande la mission en cours de tir (null si aucun / mort / test GM). SERVEUR.
	protected IEntity GetCurrentShooter()
	{
		if (m_iShooterPlayerId <= 0)
			return null;
		return GetGame().GetPlayerManager().GetPlayerControlledEntity(m_iShooterPlayerId);
	}
}
