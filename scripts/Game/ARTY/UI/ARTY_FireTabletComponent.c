//------------------------------------------------------------------------------------------------
[ComponentEditorProps(category: "ARTY", description: "Tablette PC de tir : permet d'ouvrir l'application (Ctrl+P) quand on l'a dans son inventaire")]
class ARTY_FireTabletComponentClass : ScriptComponentClass
{
}

//------------------------------------------------------------------------------------------------
//! Marqueur : un objet avec ce composant est une tablette PC de tir.
class ARTY_FireTabletComponent : ScriptComponent
{
	//------------------------------------------------------------------------------------------------
	//! Le personnage a-t-il une tablette dans son inventaire (mains, poches, sac...) ?
	static bool HasTablet(IEntity character)
	{
		if (!character)
			return false;

		SCR_InventoryStorageManagerComponent inv = SCR_InventoryStorageManagerComponent.Cast(character.FindComponent(SCR_InventoryStorageManagerComponent));
		if (!inv)
			return false;

		array<typename> query = {ARTY_FireTabletComponent};
		return inv.FindItemWithComponents(query, EStoragePurpose.PURPOSE_ANY) != null;
	}
}
