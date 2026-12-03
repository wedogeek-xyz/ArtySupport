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
	//! requestId : numero de l'envoi (ARTY_PendingTransmissions), renvoye par le serveur en fin de transmission.
	void ARTY_RequestFireMission(RplId batteryId, vector target, ARTY_EAmmoType type, int rounds, float areaRadius, float burstHeight, int requestId)
	{
		if (Replication.IsServer())
			ARTY_RpcAsk_FireMission(batteryId, target, type, rounds, areaRadius, burstHeight, requestId); // hote / solo
		else
			Rpc(ARTY_RpcAsk_FireMission, batteryId, target, type, rounds, areaRadius, burstHeight, requestId);
	}

	//------------------------------------------------------------------------------------------------
	//! CLIENT : demande l'annulation de la mission en cours.
	void ARTY_RequestCancelMission(RplId batteryId, int missionId, int requestId)
	{
		if (Replication.IsServer())
			ARTY_RpcAsk_CancelMission(batteryId, missionId, requestId);
		else
			Rpc(ARTY_RpcAsk_CancelMission, batteryId, missionId, requestId);
	}

	//------------------------------------------------------------------------------------------------
	//! SERVEUR : previent le joueur que la transmission requestId est terminee (traitee ou echouee).
	void ARTY_SendTransmitDone(int requestId)
	{
		if (GetGame().GetPlayerController() == this)
			ARTY_RpcDo_TransmitDone(requestId); // joueur local (hote / solo)
		else
			Rpc(ARTY_RpcDo_TransmitDone, requestId);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void ARTY_RpcDo_TransmitDone(int requestId)
	{
		ARTY_PendingTransmissions.Remove(requestId);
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
	protected void ARTY_RpcAsk_FireMission(RplId batteryId, vector target, int type, int rounds, float areaRadius, float burstHeight, int requestId)
	{
		ARTY_FireSupportSystemComponent battery = ARTY_FireSupportSystemComponent.FindByRplId(batteryId);
		if (!battery)
		{
			ARTY_SendTransmitDone(requestId);
			ARTY_SendFeedback("Appui feu", "Batterie introuvable");
			return;
		}

		float latency;
		if (!ARTY_TransmitBySatellite(battery, "Demande", latency))
		{
			ARTY_SendTransmitDone(requestId);
			return;
		}

		if (latency > 0)
			GetGame().GetCallqueue().CallLater(ARTY_ProcessFireMission, latency * 1000, false, batteryId, target, type, rounds, areaRadius, burstHeight, requestId);
		else
			ARTY_ProcessFireMission(batteryId, target, type, rounds, areaRadius, burstHeight, requestId);
	}

	//------------------------------------------------------------------------------------------------
	//! SERVEUR : la demande est arrivee (apres la latence satellite eventuelle).
	protected void ARTY_ProcessFireMission(RplId batteryId, vector target, int type, int rounds, float areaRadius, float burstHeight, int requestId)
	{
		ARTY_SendTransmitDone(requestId);

		ARTY_FireSupportSystemComponent battery = ARTY_FireSupportSystemComponent.FindByRplId(batteryId);
		if (!battery)
		{
			ARTY_SendFeedback("Appui feu", "Batterie introuvable");
			return;
		}

		string err = battery.RequestFireMission(target, type, rounds, areaRadius, burstHeight, GetPlayerId());
		if (err != "")
			ARTY_SendFeedback(battery.GetName(), "Mission refusee : " + err);
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Server)]
	protected void ARTY_RpcAsk_CancelMission(RplId batteryId, int missionId, int requestId)
	{
		ARTY_FireSupportSystemComponent battery = ARTY_FireSupportSystemComponent.FindByRplId(batteryId);
		if (!battery)
		{
			ARTY_SendTransmitDone(requestId);
			return;
		}

		float latency;
		if (!ARTY_TransmitBySatellite(battery, "Annulation", latency))
		{
			ARTY_SendTransmitDone(requestId);
			return;
		}

		if (latency > 0)
			GetGame().GetCallqueue().CallLater(ARTY_ProcessCancelMission, latency * 1000, false, batteryId, missionId, requestId);
		else
			ARTY_ProcessCancelMission(batteryId, missionId, requestId);
	}

	//------------------------------------------------------------------------------------------------
	//! SERVEUR : l'annulation est arrivee (apres la latence satellite eventuelle).
	protected void ARTY_ProcessCancelMission(RplId batteryId, int missionId, int requestId)
	{
		ARTY_SendTransmitDone(requestId);

		ARTY_FireSupportSystemComponent battery = ARTY_FireSupportSystemComponent.FindByRplId(batteryId);
		if (!battery)
			return;

		string err = battery.CancelMission(missionId, GetPlayerId());
		if (err != "")
			ARTY_SendFeedback(battery.GetName(), err);
	}

	//------------------------------------------------------------------------------------------------
	//! SERVEUR : la tablette joint les batteries par satellite (portee illimitee). Selon la qualite de la
	//! liaison a la position du demandeur (ARTY_SatLink, brouillage SignalCore facultatif) :
	//! - aucune liaison : echec « impossible de communiquer » ;
	//! - degradee / instable : echec au hasard « echec de transmission », sinon latence avant traitement ;
	//! - bonne : traitement immediat.
	//! Echec : message au demandeur et aux GM ; false. Pas de personnage (GM en camera libre) : pas de controle.
	protected bool ARTY_TransmitBySatellite(ARTY_FireSupportSystemComponent battery, string action, out float latency)
	{
		latency = 0;
		IEntity requester = GetControlledEntity();
		if (!requester)
			return true;

		float quality = ARTY_SatLink.GetQuality(requester.GetOrigin());
		ARTY_ESatLinkTier tier = ARTY_SatLink.GetTier(quality);
		if (tier == ARTY_ESatLinkTier.GOOD)
			return true;

		string fail;
		if (tier == ARTY_ESatLinkTier.NONE)
			fail = ARTY_SatLink.MSG_NO_LINK_SEND;
		else if (!ARTY_SatLink.RollSuccess(tier))
			fail = ARTY_SatLink.MSG_SEND_FAILED;

		if (fail != "")
		{
			Print(string.Format("[ARTY] Satellite %1 (qualite %2/100) pour le joueur %3 : %4 - %5", ARTY_SatLink.GetTierLabel(tier), Math.Round(quality * 100), GetPlayerId(), action, fail), LogLevel.NORMAL);
			ARTY_FireSupportSystemComponent.SendToRequesterAndGms(GetPlayerId(), battery.GetName(), action + " : " + fail);
			return false;
		}

		latency = ARTY_SatLink.RollLatency(tier);
		Print(string.Format("[ARTY] Satellite %1 (qualite %2/100) pour le joueur %3 : %4 transmise en %5 s", ARTY_SatLink.GetTierLabel(tier), Math.Round(quality * 100), GetPlayerId(), action, Math.Round(latency * 10) / 10), LogLevel.NORMAL);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	[RplRpc(RplChannel.Reliable, RplRcver.Owner)]
	protected void ARTY_RpcDo_Feedback(string title, string msg)
	{
		SCR_HintManagerComponent.ShowCustomHint(msg, title, 6);
	}
}
