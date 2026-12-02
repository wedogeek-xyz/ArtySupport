//------------------------------------------------------------------------------------------------
//! Passerelle reseau de l'application de tir.
//! Le client ne possede pas la batterie : il passe par SON PlayerController
//! (qu'il possede) pour envoyer la demande au serveur, et le serveur lui repond par le meme chemin.
modded class SCR_PlayerController
{
	// --- Raccourci clavier Ctrl+P (action ajoutee a CharacterGeneralContext dans chimeraInputCommon.conf, comme MedicalMenu) ---
	static const string ARTY_INPUT_OPEN = "ARTY_OpenFireMission";
	protected bool m_bARTY_InputRegistered;

	//------------------------------------------------------------------------------------------------
	override void OnUpdate(float timeSlice)
	{
		super.OnUpdate(timeSlice);

		// Uniquement pour le joueur local
		if (GetGame().GetPlayerController() != this)
			return;

		InputManager input = GetGame().GetInputManager();
		if (!input)
			return;

		if (!m_bARTY_InputRegistered)
		{
			input.RemoveActionListener(ARTY_INPUT_OPEN, EActionTrigger.DOWN, ARTY_OnOpenShortcut);
			input.AddActionListener(ARTY_INPUT_OPEN, EActionTrigger.DOWN, ARTY_OnOpenShortcut);
			m_bARTY_InputRegistered = true;
		}

	}

	//------------------------------------------------------------------------------------------------
	//! Ctrl+P : ouvre l'application si le joueur porte une tablette PC de tir.
	protected void ARTY_OnOpenShortcut(float value = 0, EActionTrigger trigger = 0)
	{
		IEntity character = GetControlledEntity();
		if (!character)
			return;

		// Pas pendant qu'un menu ou une boite de dialogue est deja ouvert
		if (GetGame().GetMenuManager().IsAnyDialogOpen())
			return;

		if (!ARTY_FireTabletComponent.HasTablet(character))
		{
			SCR_HintManagerComponent.ShowCustomHint("Il faut une tablette PC de tir dans l'inventaire.", "Appui feu", 3);
			return;
		}

		ARTY_FireMissionDialog.Open();
	}

	//------------------------------------------------------------------------------------------------
	//! CLIENT : demande une mission de tir.
	void ARTY_RequestFireMission(RplId batteryId, vector target, ARTY_EAmmoType type, int rounds, float areaRadius, float burstHeight)
	{
		if (Replication.IsServer())
			ARTY_RpcAsk_FireMission(batteryId, target, type, rounds, areaRadius, burstHeight); // hote / solo
		else
			Rpc(ARTY_RpcAsk_FireMission, batteryId, target, type, rounds, areaRadius, burstHeight);
	}

	//------------------------------------------------------------------------------------------------
	//! CLIENT : demande l'annulation de la mission en cours.
	void ARTY_RequestCancelMission(RplId batteryId, int missionId)
	{
		if (Replication.IsServer())
			ARTY_RpcAsk_CancelMission(batteryId, missionId);
		else
			Rpc(ARTY_RpcAsk_CancelMission, batteryId, missionId);
	}

	//------------------------------------------------------------------------------------------------
	//! SERVEUR : envoie un message au joueur proprietaire de ce controller.
	void ARTY_SendFeedback(string title, string msg)
	{
		if (GetGame().GetPlayerController() == this)
			ARTY_RpcDo_Feedback(title, msg); // joueur local (hote / solo)
		else
			Rpc(ARTY_RpcDo_Feedback, title, msg);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ARTY_RpcAsk_FireMission(RplId batteryId, vector target, int type, int rounds, float areaRadius, float burstHeight)
	{
		ARTY_FireSupportSystemComponent battery = ARTY_FireSupportSystemComponent.FindByRplId(batteryId);
		if (!battery)
		{
			ARTY_SendFeedback("Appui feu", "Batterie introuvable");
			return;
		}
		if (ARTY_IsSatelliteBlocked(battery, "Demande refusee"))
			return;

		string err = battery.RequestFireMission(target, type, rounds, areaRadius, burstHeight, GetPlayerId());
		if (err != "")
			ARTY_SendFeedback(battery.GetName(), "Mission refusee : " + err);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ARTY_RpcAsk_CancelMission(RplId batteryId, int missionId)
	{
		ARTY_FireSupportSystemComponent battery = ARTY_FireSupportSystemComponent.FindByRplId(batteryId);
		if (!battery)
			return;
		if (ARTY_IsSatelliteBlocked(battery, "Annulation impossible"))
			return;

		string err = battery.CancelMission(missionId, GetPlayerId());
		if (err != "")
			ARTY_SendFeedback(battery.GetName(), err);
	}

	//------------------------------------------------------------------------------------------------
	//! SERVEUR : la tablette joint les batteries par satellite (portee illimitee). Si le satellite est brouille
	//! a la position du demandeur (mod SignalCore facultatif), la demande est refusee (demandeur + GM).
	//! Pas de personnage (GM en camera libre) : pas de controle.
	protected bool ARTY_IsSatelliteBlocked(ARTY_FireSupportSystemComponent battery, string action)
	{
		IEntity requester = GetControlledEntity();
		if (!requester)
			return false;

		float jamming = ARTY_SignalLink.GetJamming(requester.GetOrigin(), ARTY_SignalLink.SATELLITE);
		if (jamming < ARTY_SignalLink.SATELLITE_BLOCKED)
			return false;

		Print(string.Format("[ARTY] Satellite brouille (intensite %1/100) pour le joueur %2 : %3", Math.Round(jamming * 100), GetPlayerId(), action), LogLevel.NORMAL);
		ARTY_FireSupportSystemComponent.SendToRequesterAndGms(GetPlayerId(), battery.GetName(), action + " : liaison satellite indisponible");
		return true;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void ARTY_RpcDo_Feedback(string title, string msg)
	{
		SCR_HintManagerComponent.ShowCustomHint(msg, title, 6);
	}
}
