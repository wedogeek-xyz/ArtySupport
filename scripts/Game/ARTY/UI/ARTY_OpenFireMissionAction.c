//------------------------------------------------------------------------------------------------
//! Action "Ouvrir le PC de tir" sur la batterie : ouvre l'application localement.
class ARTY_OpenFireMissionAction : ScriptedUserAction
{
	//------------------------------------------------------------------------------------------------
	override void PerformAction(IEntity pOwnerEntity, IEntity pUserEntity)
	{
		// Seul le joueur qui fait l'action ouvre la fenetre
		if (pUserEntity != SCR_PlayerController.GetLocalControlledEntity())
			return;

		ARTY_FireSupportSystemComponent battery = ARTY_FireSupportSystemComponent.Cast(pOwnerEntity.FindComponent(ARTY_FireSupportSystemComponent));
		ARTY_FireMissionDialog.Open(battery);
	}

	//------------------------------------------------------------------------------------------------
	override bool GetActionNameScript(out string outName)
	{
		outName = "Ouvrir le PC de tir";
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! L'effet est purement local (ouvrir une fenetre) : pas besoin de passer par le serveur.
	override bool HasLocalEffectOnlyScript()
	{
		return true;
	}
}
