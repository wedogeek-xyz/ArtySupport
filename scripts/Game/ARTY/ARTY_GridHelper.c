//------------------------------------------------------------------------------------------------
//! Conversion grille <-> position monde.
//! Sur les cartes Reforger, X = Est (m), Z = Nord (m), origine en bas a gauche.
//! "0123405678" (10 chiffres) -> precision 1 m
//! "01230567"   (8 chiffres)  -> precision 10 m (on vise le centre du carre)
//! Les espaces sont ignores : "01234 05678" est accepte.
class ARTY_GridHelper
{
	//------------------------------------------------------------------------------------------------
	//! Retourne false si la grille est invalide.
	static bool GridToWorld(string grid, out vector worldPos)
	{
		string digits = "";
		for (int i = 0; i < grid.Length(); i++)
		{
			string c = grid.Get(i);
			if (c == " ")
				continue;
			if (c.ToAscii() < 48 || c.ToAscii() > 57) // pas un chiffre
				return false;
			digits += c;
		}

		int len = digits.Length();
		if (len != 8 && len != 10)
			return false;

		int half = len / 2;
		float x = digits.Substring(0, half).ToInt();
		float z = digits.Substring(half, half).ToInt();

		if (len == 8)
		{
			x = x * 10 + 5;
			z = z * 10 + 5;
		}

		BaseWorld world = GetGame().GetWorld();
		float y = 0;
		if (world)
			y = world.GetSurfaceY(x, z);

		worldPos = Vector(x, y, z);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Position monde -> grille 10 chiffres "XXXXX ZZZZZ" (pour les messages / debug)
	static string WorldToGrid(vector pos)
	{
		return Pad5(Math.Round(pos[0])) + " " + Pad5(Math.Round(pos[2]));
	}

	//------------------------------------------------------------------------------------------------
	//! Entier sur 5 chiffres avec des zeros devant (1438 -> "01438")
	protected static string Pad5(int value)
	{
		value = Math.Clamp(value, 0, 99999);
		string s = value.ToString();
		while (s.Length() < 5)
			s = "0" + s;
		return s;
	}
}
