//------------------------------------------------------------------------------------------------
//! Liaison FACULTATIVE avec le mod SignalCore (brouillage GPS / satellite).
//!
//! ArtySupport ne depend PAS de SignalCore : aucune classe SIG_ n'est citee dans le code (sinon le mod
//! ne compilerait plus sans SignalCore). On cherche la classe par son NOM au premier appel ; si elle
//! existe, on appelle SIG_JammingManager.GetJamming(pos, type) par reflexion (ScriptModule.Call).
//! Sans SignalCore (ou sans brouilleur pose), l'intensite vaut toujours 0 : tout marche comme avant.
class ARTY_SignalLink
{
	// Types de signaux de SignalCore (memes identifiants texte que SIG_SignalTypes)
	static const string GPS = "GPS";
	static const string SATELLITE = "SATELLITE";

	//! GPS : au-dela de cette intensite, plus de signal.
	static const float GPS_NO_SIGNAL = 0.8;
	//! GPS : decalage maximal de la position affichee (m), multiplie par l'intensite.
	static const float GPS_MAX_DRIFT = 300;
	//! Satellite : au-dela de cette intensite, les demandes de tir sont refusees.
	static const float SATELLITE_BLOCKED = 0.5;

	protected static const string MANAGER_CLASS = "SIG_JammingManager";
	protected static const string MANAGER_METHOD = "GetJamming";

	protected static bool s_bChecked;
	protected static ref Managed s_Manager;   // instance de SIG_JammingManager (methodes statiques appelees par son biais)

	//------------------------------------------------------------------------------------------------
	//! SignalCore est-il charge ?
	static bool IsAvailable()
	{
		Init();
		return s_Manager != null;
	}

	//------------------------------------------------------------------------------------------------
	//! Intensite du brouillage (0 = libre, 1 = brouille) d'un type de signal a une position.
	//! 0 si SignalCore n'est pas charge.
	static float GetJamming(vector pos, string signalType)
	{
		Init();
		if (!s_Manager)
			return 0;

		float jamming = 0;
		GetGame().GetScriptModule().Call(s_Manager, MANAGER_METHOD, false, jamming, pos, signalType);
		return Math.Clamp(jamming, 0, 1);
	}

	//------------------------------------------------------------------------------------------------
	protected static void Init()
	{
		if (s_bChecked)
			return;
		s_bChecked = true;

		typename managerType = MANAGER_CLASS.ToType();
		if (!managerType)
		{
			Print("[ARTY] SignalCore absent : pas de brouillage GPS / satellite", LogLevel.NORMAL);
			return;
		}

		s_Manager = Managed.Cast(managerType.Spawn());
		if (s_Manager)
			Print("[ARTY] SignalCore detecte : brouillage GPS / satellite actif", LogLevel.NORMAL);
		else
			Print("[ARTY] SignalCore detecte mais impossible a utiliser", LogLevel.WARNING);
	}
}
