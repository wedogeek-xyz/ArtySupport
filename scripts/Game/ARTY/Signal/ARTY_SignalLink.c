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


	protected static const string MANAGER_CLASS = "SIG_JammingManager";
	protected static const string MANAGER_METHOD = "GetJamming";

	protected static bool s_bChecked;
	protected static bool s_bGpsApiWarned;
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
	//! Position GPS a la vraie position truePos. Renvoie false s'il n'y a plus de signal GPS.
	//! Le calcul (decalage, perte du signal) est fait par SignalCore (API 2) : la fausse position est la
	//! meme que dans les autres mods. Sans SignalCore (ou version trop ancienne) : la vraie position.
	//! \param seed Identifiant stable du joueur (id joueur) : fixe la direction du decalage.
	static bool GetGpsPosition(vector truePos, int seed, out vector gpsPos)
	{
		gpsPos = truePos;
		Init();
		if (!s_Manager)
			return true;

		ScriptModule module = GetGame().GetScriptModule();
		bool hasSignal = true;
		if (!module.Call(s_Manager, "HasGpsSignal", false, hasSignal, truePos))
		{
			if (!s_bGpsApiWarned)
			{
				s_bGpsApiWarned = true;
				Print("[ARTY] SignalCore trop ancien (API GPS absente) : GPS non brouille", LogLevel.WARNING);
			}
			return true;
		}

		if (!hasSignal)
			return false;

		// Retours float par reflexion (valides) plutot qu'un vector
		float x = truePos[0];
		float z = truePos[2];
		module.Call(s_Manager, "GetGpsPositionX", false, x, truePos, seed);
		module.Call(s_Manager, "GetGpsPositionZ", false, z, truePos, seed);
		gpsPos[0] = x;
		gpsPos[2] = z;
		gpsPos[1] = GetGame().GetWorld().GetSurfaceY(x, z);
		return true;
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
