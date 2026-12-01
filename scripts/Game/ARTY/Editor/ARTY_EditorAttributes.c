//------------------------------------------------------------------------------------------------
//! Attributs Game Master de la batterie d'artillerie.
//! Ils n'apparaissent que sur les entites qui ont un ARTY_FireSupportSystemComponent
//! (ReadVariable retourne null sinon, ce qui masque l'attribut).
//! Lecture/ecriture cote serveur (m_bIsServer = true par defaut).

//------------------------------------------------------------------------------------------------
//! Utilitaire : retrouve le composant batterie depuis l'element edite par le GM.
class ARTY_EditorAttributeHelper
{
	static ARTY_FireSupportSystemComponent GetSystem(Managed item)
	{
		SCR_EditableEntityComponent editableEntity = SCR_EditableEntityComponent.Cast(item);
		if (!editableEntity)
			return null;

		IEntity owner = editableEntity.GetOwner();
		if (!owner)
			return null;

		return ARTY_FireSupportSystemComponent.Cast(owner.FindComponent(ARTY_FireSupportSystemComponent));
	}
}

//------------------------------------------------------------------------------------------------
//! Curseur : nombre de pieces de la batterie.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_PiecesEditorAttribute : SCR_BaseValueListEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;

		return SCR_BaseEditorAttributeVar.CreateInt(system.GetPieces());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (system)
			system.SetPieces(var.GetInt());
	}
}

//------------------------------------------------------------------------------------------------
//! Liste deroulante (spinbox) : indicatif de la batterie (Alpha, Bravo...).
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_CallsignEditorAttribute : SCR_BaseFloatValueHolderEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	//! Les valeurs viennent de ARTY_FireSupportSystemComponent.CALLSIGNS (pas besoin de les saisir dans la config).
	protected void FillValues()
	{
		if (!m_aValues)
			m_aValues = {};
		if (m_aValues.Count() == ARTY_FireSupportSystemComponent.CALLSIGNS.Count())
			return;

		m_aValues.Clear();
		foreach (int i, string callsign : ARTY_FireSupportSystemComponent.CALLSIGNS)
		{
			SCR_EditorAttributeFloatStringValueHolder value = new SCR_EditorAttributeFloatStringValueHolder();
			value.SetName(callsign);
			value.SetFloatValue(i);
			m_aValues.Insert(value);
		}
	}

	//------------------------------------------------------------------------------------------------
	override int GetEntries(notnull array<ref SCR_BaseEditorAttributeEntry> outEntries)
	{
		FillValues();
		return super.GetEntries(outEntries);
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;

		return SCR_BaseEditorAttributeVar.CreateInt(system.GetCallsign());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (system)
			system.SetCallsign(var.GetInt());
	}
}

//------------------------------------------------------------------------------------------------
//! Curseur : portee minimale OU maximale de la batterie (choisi dans la config).
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_RangeEditorAttribute : SCR_BaseValueListEditorAttribute
{
	[Attribute("1", UIWidgets.CheckBox, "Coche = portee maximale, decoche = portee minimale")]
	protected bool m_bIsMax;

	//------------------------------------------------------------------------------------------------
	//! Deux instances (min et max) de cette classe dans la liste.
	override bool BoolAllowDuplicate()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;

		if (m_bIsMax)
			return SCR_BaseEditorAttributeVar.CreateFloat(system.GetMaxRange());
		return SCR_BaseEditorAttributeVar.CreateFloat(system.GetMinRange());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return;

		if (m_bIsMax)
			system.SetMaxRange(var.GetFloat());
		else
			system.SetMinRange(var.GetFloat());
	}
}

//------------------------------------------------------------------------------------------------
enum ARTY_EDelayKind
{
	ANALYSIS,
	PREPARATION,
	REORG_MIN,
	REORG_MAX
}

//------------------------------------------------------------------------------------------------
//! Curseur : un des delais de la file de missions (choisi dans la config).
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_DelayEditorAttribute : SCR_BaseValueListEditorAttribute
{
	[Attribute("0", UIWidgets.ComboBox, "Delai gere par cet attribut", "", ParamEnumArray.FromEnum(ARTY_EDelayKind))]
	protected ARTY_EDelayKind m_eKind;

	//------------------------------------------------------------------------------------------------
	override bool BoolAllowDuplicate()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;

		float value;
		switch (m_eKind)
		{
			case ARTY_EDelayKind.ANALYSIS: value = system.GetAnalysisDelay(); break;
			case ARTY_EDelayKind.PREPARATION: value = system.GetPrepDelay(); break;
			case ARTY_EDelayKind.REORG_MIN: value = system.GetReorgMin(); break;
			case ARTY_EDelayKind.REORG_MAX: value = system.GetReorgMax(); break;
		}
		return SCR_BaseEditorAttributeVar.CreateFloat(value);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return;

		switch (m_eKind)
		{
			case ARTY_EDelayKind.ANALYSIS: system.SetAnalysisDelay(var.GetFloat()); break;
			case ARTY_EDelayKind.PREPARATION: system.SetPrepDelay(var.GetFloat()); break;
			case ARTY_EDelayKind.REORG_MIN: system.SetReorgMin(var.GetFloat()); break;
			case ARTY_EDelayKind.REORG_MAX: system.SetReorgMax(var.GetFloat()); break;
		}
	}
}

//------------------------------------------------------------------------------------------------
//! Curseur : sensibilite au vent de la batterie, en % (0 = pas de derive, 100 = derive maximale).
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_WindSensitivityEditorAttribute : SCR_BaseValueListEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;

		return SCR_BaseEditorAttributeVar.CreateFloat(Math.Round(system.GetWindSensitivity() * 100));
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (system)
			system.SetWindSensitivity(var.GetFloat() / 100.0);
	}
}

//------------------------------------------------------------------------------------------------
//! Separateur visuel (titre + trait) dans la fenetre d'attributs. Aucune valeur : il n'apparait
//! que sur une batterie, et sa mise en page (ARTY_Separator_*.layout) porte le titre en dur.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_SeparatorEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override bool BoolAllowDuplicate()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override bool IsSerializable()
	{
		return false;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		if (!ARTY_EditorAttributeHelper.GetSystem(item))
			return null;
		return SCR_BaseEditorAttributeVar.CreateBool(false);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
	}
}

//------------------------------------------------------------------------------------------------
//! Case a cocher : inverser la direction du vent du jeu (si la derive part du mauvais cote).
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_InvertWindEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;
		return SCR_BaseEditorAttributeVar.CreateBool(system.GetInvertWind());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (system)
			system.SetInvertWind(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
//! Case a cocher : marqueur de debug sur la carte a chaque mission.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_DebugMarkerEditorAttribute : SCR_BaseEditorAttribute
{
	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;

		return SCR_BaseEditorAttributeVar.CreateBool(system.GetDebugMarker());
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (system)
			system.SetDebugMarker(var.GetBool());
	}
}

//------------------------------------------------------------------------------------------------
//! Curseur : stock d'un type d'obus. Une entree par type dans la liste d'attributs
//! (on choisit le type dans la config). L'attribut n'apparait que si la batterie possede ce stock.
[BaseContainerProps(), SCR_BaseEditorAttributeCustomTitle()]
class ARTY_AmmoStockEditorAttribute : SCR_BaseValueListEditorAttribute
{
	[Attribute("0", UIWidgets.ComboBox, "Type d'obus gere par cet attribut", "", ParamEnumArray.FromEnum(ARTY_EAmmoType))]
	protected ARTY_EAmmoType m_eAmmoType;

	//------------------------------------------------------------------------------------------------
	//! Plusieurs instances de cette classe (une par type d'obus) : il faut autoriser les doublons,
	//! sinon le GM n'affiche que la premiere.
	override bool BoolAllowDuplicate()
	{
		return true;
	}

	//------------------------------------------------------------------------------------------------
	override SCR_BaseEditorAttributeVar ReadVariable(Managed item, SCR_AttributesManagerEditorComponent manager)
	{
		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (!system)
			return null;

		ARTY_AmmoStock stock = system.GetStock(m_eAmmoType);
		if (!stock)
			return null;

		return SCR_BaseEditorAttributeVar.CreateInt(stock.m_iCount);
	}

	//------------------------------------------------------------------------------------------------
	override void WriteVariable(Managed item, SCR_BaseEditorAttributeVar var, SCR_AttributesManagerEditorComponent manager, int playerID)
	{
		if (!var)
			return;

		ARTY_FireSupportSystemComponent system = ARTY_EditorAttributeHelper.GetSystem(item);
		if (system)
			system.SetStockCount(m_eAmmoType, var.GetInt());
	}
}
