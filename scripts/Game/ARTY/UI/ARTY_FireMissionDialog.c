//------------------------------------------------------------------------------------------------
//! Application "ArtySupportApps" (v0.2.0) : 2 pages dans une seule boite de dialogue.
//!  - Page LISTE  : une ligne par batterie (identite, stocks, portee, etat) + bouton "Voir".
//!  - Page DETAIL : infos batterie + formulaire de demande (gauche), tableau des missions (droite).
//! Tout ici tourne cote CLIENT ; les demandes partent au serveur via ARTY_PlayerController.
class ARTY_FireMissionDialog : SCR_ConfigurableDialogUi
{
	static const ResourceName PRESETS = "{D56E053B62ECA054}Configs/ARTY/ARTY_Dialogs.conf";
	static const string PRESET_TAG = "FIRE_MISSION";
	static const string VERSION = "v0.2.0";

	// Lignes (GUID completes apres enregistrement dans le Workbench)
	static const ResourceName BATTERY_ROW_LAYOUT = "{3EDC952B30FD9F42}UI/layouts/ARTY/ARTY_BatteryRow.layout";
	static const ResourceName MISSION_ROW_LAYOUT = "{4FC7B8EA40C40268}UI/layouts/ARTY/ARTY_MissionRow.layout";

	static const string BUTTON_BACK = "back";

	// Saisie memorisee entre deux ouvertures
	protected static string s_sLastGrid = "";
	protected static int s_iLastRounds = 3;
	protected static float s_fLastRadius = 50;
	protected static float s_fLastBurst = -1;
	protected static int s_iLastAmmoIndex = 0;

	// Widgets
	protected Widget m_wListPanel;
	protected Widget m_wDetailPanel;
	protected Widget m_wBatteryRows;
	protected Widget m_wMissionRows;
	protected TextWidget m_wBatteryInfo;
	protected TextWidget m_wInfo;
	protected SCR_ComboBoxComponent m_Ammo;
	protected SCR_EditBoxComponent m_Grid;
	protected SCR_EditBoxComponent m_CorrN;
	protected SCR_EditBoxComponent m_CorrE;
	protected SCR_EditBoxComponent m_Rounds;
	protected SCR_EditBoxComponent m_Radius;
	protected SCR_EditBoxComponent m_Burst;

	// Etat
	protected ARTY_FireSupportSystemComponent m_Selected;          // null = page liste
	protected ref array<ARTY_FireSupportSystemComponent> m_aBatteries = {};
	protected ref array<SCR_ButtonTextComponent> m_aViewButtons = {};  // meme ordre que m_aBatteries
	protected ref array<Widget> m_aBatteryRowWidgets = {};
	protected ref array<ref ARTY_Mission> m_aMissions = {};
	protected ref array<SCR_ButtonTextComponent> m_aStopButtons = {};   // meme ordre que m_aMissions
	protected ref array<SCR_ButtonTextComponent> m_aResumeButtons = {};
	protected string m_sMissionsSignature;
	protected float m_fRefreshTimer;

	//------------------------------------------------------------------------------------------------
	//! Ouvre l'application. preselect : batterie a afficher directement (sinon page liste).
	static ARTY_FireMissionDialog Open(ARTY_FireSupportSystemComponent preselect = null)
	{
		ARTY_FireMissionDialog dialog = new ARTY_FireMissionDialog();
		SCR_ConfigurableDialogUi.CreateFromPreset(PRESETS, PRESET_TAG, dialog);
		if (preselect)
			dialog.ShowDetail(preselect);
		return dialog;
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuOpen(SCR_ConfigurableDialogUiPreset preset)
	{
		super.OnMenuOpen(preset);

		Widget root = GetRootWidget();
		m_wListPanel = root.FindAnyWidget("ListPanel");
		m_wDetailPanel = root.FindAnyWidget("DetailPanel");
		m_wBatteryRows = root.FindAnyWidget("BatteryRows");
		m_wMissionRows = root.FindAnyWidget("MissionRows");
		m_wBatteryInfo = TextWidget.Cast(root.FindAnyWidget("BatteryInfo"));
		m_wInfo = TextWidget.Cast(root.FindAnyWidget("Info"));
		m_Ammo = SCR_ComboBoxComponent.GetComboBoxComponent("Ammo", root);
		m_Grid = SCR_EditBoxComponent.GetEditBoxComponent("Grid", root);
		m_CorrN = SCR_EditBoxComponent.GetEditBoxComponent("CorrN", root);
		m_CorrE = SCR_EditBoxComponent.GetEditBoxComponent("CorrE", root);
		m_Rounds = SCR_EditBoxComponent.GetEditBoxComponent("Rounds", root);
		m_Radius = SCR_EditBoxComponent.GetEditBoxComponent("Radius", root);
		m_Burst = SCR_EditBoxComponent.GetEditBoxComponent("Burst", root);

		if (m_Ammo)
			m_Ammo.m_OnChanged.Insert(OnAmmoChanged);

		// Saisie memorisee
		SetEdit(m_Grid, s_sLastGrid);
		SetEdit(m_CorrN, "0");
		SetEdit(m_CorrE, "0");
		SetEdit(m_Rounds, s_iLastRounds.ToString());
		SetEdit(m_Radius, s_fLastRadius.ToString());
		if (s_fLastBurst > 0)
			SetEdit(m_Burst, s_fLastBurst.ToString());
		else
			SetEdit(m_Burst, "");

		m_OnButtonPressed.Insert(OnCustomButton);
		ShowList();
	}

	//------------------------------------------------------------------------------------------------
	override void OnMenuUpdate(float tDelta)
	{
		super.OnMenuUpdate(tDelta);

		m_fRefreshTimer += tDelta;
		if (m_fRefreshTimer < 0.25)
			return;
		m_fRefreshTimer = 0;

		if (m_Selected)
			RefreshDetail();
		else
			RefreshList();
	}

	//================================================================================================
	// NAVIGATION
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	void ShowList()
	{
		m_Selected = null;
		ShowWidget(m_wListPanel, true);
		ShowWidget(m_wDetailPanel, false);
		SetButtonVisible(BUTTON_CONFIRM, false);
		SetButtonVisible(BUTTON_BACK, false);
		RebuildBatteryRows();
		RefreshList();
	}

	//------------------------------------------------------------------------------------------------
	void ShowDetail(ARTY_FireSupportSystemComponent battery)
	{
		if (!battery)
			return;

		m_Selected = battery;
		ShowWidget(m_wListPanel, false);
		ShowWidget(m_wDetailPanel, true);
		SetButtonVisible(BUTTON_CONFIRM, true);
		SetButtonVisible(BUTTON_BACK, true);

		RefreshAmmoList(s_iLastAmmoIndex);
		m_sMissionsSignature = "";
		RefreshDetail();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCustomButton(SCR_ConfigurableDialogUi dialog, string tag)
	{
		if (tag == BUTTON_BACK)
		{
			SaveInputs();
			ShowList();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Bouton "Fermer" : on garde la saisie
	protected override void OnCancel()
	{
		SaveInputs();
		super.OnCancel();
	}

	//================================================================================================
	// PAGE LISTE
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	//! (Re)cree une ligne par batterie presente.
	protected void RebuildBatteryRows()
	{
		ClearChildren(m_wBatteryRows);
		m_aBatteries.Clear();
		m_aViewButtons.Clear();
		m_aBatteryRowWidgets.Clear();

		foreach (ARTY_FireSupportSystemComponent b : ARTY_FireSupportSystemComponent.GetAllSystems())
		{
			if (!b || !m_wBatteryRows)
				continue;

			Widget row = GetGame().GetWorkspace().CreateWidgets(BATTERY_ROW_LAYOUT, m_wBatteryRows);
			if (!row)
				continue;

			SCR_ButtonTextComponent view = FindButtonText(row, "View");
			if (view)
				view.m_OnClicked.Insert(OnViewClicked);

			m_aBatteries.Insert(b);
			m_aViewButtons.Insert(view);
			m_aBatteryRowWidgets.Insert(row);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshList()
	{
		// Une batterie a ete posee ou supprimee : on reconstruit
		if (CountValidSystems() != m_aBatteries.Count())
			RebuildBatteryRows();

		foreach (int i, ARTY_FireSupportSystemComponent b : m_aBatteries)
		{
			if (!b)
				continue;
			Widget row = m_aBatteryRowWidgets[i];

			SetRowText(row, "Ident", string.Format("%1\nType : %2\nPieces : %3\nPosition : %4",
				b.GetName(), b.GetType(), b.GetPieces(), ARTY_GridHelper.WorldToGrid(b.GetOwner().GetOrigin())));
			SetRowText(row, "Stocks", "Stock :\n" + GetStocksText(b, "\n"));

			string state = string.Format("Portee : %1 - %2 m\n%3", Math.Round(b.GetMinRange()), Math.Round(b.GetMaxRange()),
				ARTY_FireSupportSystemComponent.GetStateLabel(b.GetState()));
			int pending = b.GetPendingCount();
			if (pending > 0)
				state += string.Format("\n%1 en attente", pending);
			SetRowText(row, "State", state);

			TextWidget stateW = TextWidget.Cast(row.FindAnyWidget("State"));
			if (stateW)
				stateW.SetColor(GetStateColor(b.GetState()));
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnViewClicked(SCR_ButtonBaseComponent button)
	{
		int idx = m_aViewButtons.Find(SCR_ButtonTextComponent.Cast(button));
		if (m_aBatteries.IsIndexValid(idx) && m_aBatteries[idx])
			ShowDetail(m_aBatteries[idx]);
	}

	//------------------------------------------------------------------------------------------------
	protected int CountValidSystems()
	{
		int n;
		foreach (ARTY_FireSupportSystemComponent b : ARTY_FireSupportSystemComponent.GetAllSystems())
		{
			if (b)
				n++;
		}
		return n;
	}

	//================================================================================================
	// PAGE DETAIL
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	protected void RefreshDetail()
	{
		if (!m_Selected)
			return;

		ARTY_FireSupportSystemComponent b = m_Selected;

		// --- Infos batterie ---
		if (m_wBatteryInfo)
		{
			m_wBatteryInfo.SetText(string.Format("%1   (%2 - %3 pieces)\nStock : %4\nPortee : %5 - %6 m   |   Etat : %7",
				b.GetName(), b.GetType(), b.GetPieces(), GetStocksText(b, "  |  "),
				Math.Round(b.GetMinRange()), Math.Round(b.GetMaxRange()),
				ARTY_FireSupportSystemComponent.GetStateLabel(b.GetState())));
		}

		// --- Hauteur d'ouverture : seulement pour sous-munitions / eclairant ---
		ARTY_AmmoStock stock = GetSelectedStock();
		bool needsBurst = stock && (stock.m_eType == ARTY_EAmmoType.CLUSTER || stock.m_eType == ARTY_EAmmoType.ILLUM);
		if (m_Burst)
			ShowWidget(m_Burst.GetRootWidget(), needsBurst);

		RefreshInfo();
		RefreshMissions();
	}

	//------------------------------------------------------------------------------------------------
	//! Distance, temps de vol, densite de tir, alertes.
	protected void RefreshInfo()
	{
		if (!m_wInfo || !m_Selected)
			return;

		ARTY_AmmoStock stock = GetSelectedStock();
		if (!stock)
		{
			m_wInfo.SetText("Aucune munition");
			return;
		}

		vector target;
		if (!ComputeTarget(target))
		{
			m_wInfo.SetText("Grille invalide (8 ou 10 chiffres)");
			m_wInfo.SetColor(Color.FromRGBA(255, 120, 90, 255));
			return;
		}

		float dist = vector.DistanceXZ(m_Selected.GetOwner().GetOrigin(), target);
		float tof = m_Selected.ComputeFlightTime(target, stock.m_eType);
		int rounds = GetEditFloat(m_Rounds, 1);
		float radius = GetEditFloat(m_Radius, 0);

		string txt = string.Format("Distance : %1 m   |   Temps de vol : %2 s", Math.Round(dist), Math.Round(tof));

		// Vent et derive estimee (meme calcul que le serveur au moment du tir)
		float windSpeed, windTowards;
		if (m_Selected.GetWind(windSpeed, windTowards))
		{
			vector drift = m_Selected.ComputeWindDrift(tof);
			float driftLen = drift.Length();
			txt += string.Format("\nVent : %1 m/s vers %2", Math.Round(windSpeed * 10) / 10, ARTY_FireSupportSystemComponent.HeadingToCompass(windTowards));
			if (driftLen >= 1)
				txt += string.Format("   |   Derive estimee : ~%1 m vers %2 (corriger de %3 m N, %4 m E)",
					Math.Round(driftLen), ARTY_FireSupportSystemComponent.HeadingToCompass(windTowards),
					Math.Round(-drift[2]), Math.Round(-drift[0]));
			else
				txt += "   |   Derive negligeable";
		}
		if (radius > 0 && rounds > 0)
			txt += string.Format("\nDensite de tir : 1 obus pour %1 m2", Math.Round(Math.PI * radius * radius / rounds));
		else
			txt += "\nDensite de tir : tir sur un point";

		Color color = Color.FromRGBA(220, 220, 210, 255);
		if (dist > m_Selected.GetMaxRange())
		{
			txt += "\nHORS DE PORTEE (trop loin)";
			color = Color.FromRGBA(255, 90, 70, 255);
		}
		else if (dist < m_Selected.GetMinRange())
		{
			txt += "\nHORS DE PORTEE (trop pres)";
			color = Color.FromRGBA(255, 90, 70, 255);
		}

		m_wInfo.SetText(txt);
		m_wInfo.SetColor(color);
	}

	//------------------------------------------------------------------------------------------------
	//! Tableau des missions : reconstruit seulement si la liste ou un statut a change.
	protected void RefreshMissions()
	{
		if (!m_wMissionRows || !m_Selected)
			return;

		array<ref ARTY_Mission> missions = {};
		m_Selected.GetMissions(missions);

		string signature;
		foreach (ARTY_Mission m : missions)
			signature += string.Format("%1:%2;", m.m_iId, m.m_eStatus);
		if (signature == m_sMissionsSignature)
			return;
		m_sMissionsSignature = signature;

		ClearChildren(m_wMissionRows);
		m_aMissions.Clear();
		m_aStopButtons.Clear();
		m_aResumeButtons.Clear();

		// Les plus recentes en haut
		for (int i = missions.Count() - 1; i >= 0; i--)
		{
			ARTY_Mission m = missions[i];
			Widget row = GetGame().GetWorkspace().CreateWidgets(MISSION_ROW_LAYOUT, m_wMissionRows);
			if (!row)
				continue;

			SetRowText(row, "Id", "#" + m.m_iId);
			SetRowText(row, "Desc", m.GetSummary());

			string status = ARTY_Mission.GetStatusLabel(m.m_eStatus);
			if (m.m_eStatus == ARTY_EMissionStatus.REFUSED && m.m_sReason != "")
				status += "\n" + m.m_sReason;
			SetRowText(row, "Status", status);
			TextWidget statusW = TextWidget.Cast(row.FindAnyWidget("Status"));
			if (statusW)
				statusW.SetColor(GetStatusColor(m.m_eStatus));

			SCR_ButtonTextComponent stop = FindButtonText(row, "Stop");
			if (stop)
			{
				stop.m_OnClicked.Insert(OnStopClicked);
				// On garde la place du bouton (transparent + inactif) pour que les colonnes restent alignees
				bool canStop = m.CanBeCancelled();
				stop.SetEnabled(canStop, false);
				float alpha = 0;
				if (canStop)
					alpha = 1;
				stop.GetRootWidget().SetOpacity(alpha);
			}

			SCR_ButtonTextComponent resume = FindButtonText(row, "Resume");
			if (resume)
				resume.m_OnClicked.Insert(OnResumeClicked);

			m_aMissions.Insert(m);
			m_aStopButtons.Insert(stop);
			m_aResumeButtons.Insert(resume);
		}
	}

	//------------------------------------------------------------------------------------------------
	protected void OnStopClicked(SCR_ButtonBaseComponent button)
	{
		int idx = m_aStopButtons.Find(SCR_ButtonTextComponent.Cast(button));
		if (!m_aMissions.IsIndexValid(idx) || !m_Selected)
			return;

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (pc)
			pc.ARTY_RequestCancelMission(m_Selected.GetRplId(), m_aMissions[idx].m_iId);
	}

	//------------------------------------------------------------------------------------------------
	//! "Reprendre" : recopie la mission dans le formulaire (pour la relancer ou la corriger).
	protected void OnResumeClicked(SCR_ButtonBaseComponent button)
	{
		int idx = m_aResumeButtons.Find(SCR_ButtonTextComponent.Cast(button));
		if (!m_aMissions.IsIndexValid(idx) || !m_Selected)
			return;

		ARTY_Mission m = m_aMissions[idx];
		SetEdit(m_Grid, m.GetGrid());
		SetEdit(m_CorrN, "0");
		SetEdit(m_CorrE, "0");
		SetEdit(m_Rounds, m.m_iRounds.ToString());
		SetEdit(m_Radius, Math.Round(m.m_fRadius).ToString());
		if (m.m_fBurstHeight > 0)
			SetEdit(m_Burst, Math.Round(m.m_fBurstHeight).ToString());
		else
			SetEdit(m_Burst, "");

		// Selectionne la meme munition
		for (int i = 0; i < m_Selected.GetStockTotal(); i++)
		{
			if (m_Selected.GetStockAt(i).m_eType == m.m_eType && m_Ammo)
				m_Ammo.SetCurrentItem(i, false, false, false);
		}
		RefreshDetail();
	}

	//------------------------------------------------------------------------------------------------
	//! Bouton "Demande de support" : envoie la demande, la fenetre reste ouverte pour suivre la file.
	protected override void OnConfirm()
	{
		if (!m_Selected)
			return;

		ARTY_AmmoStock stock = GetSelectedStock();
		vector target;
		if (!stock)
		{
			SCR_HintManagerComponent.ShowCustomHint("Choisis une munition.", "Appui feu", 4);
			return;
		}
		if (!ComputeTarget(target))
		{
			SCR_HintManagerComponent.ShowCustomHint("Grille invalide : 8 ou 10 chiffres.", "Appui feu", 4);
			return;
		}

		int rounds = GetEditFloat(m_Rounds, 1);
		float radius = GetEditFloat(m_Radius, 0);
		float burst = GetEditFloat(m_Burst, -1);

		SCR_PlayerController pc = SCR_PlayerController.Cast(GetGame().GetPlayerController());
		if (!pc)
			return;

		pc.ARTY_RequestFireMission(m_Selected.GetRplId(), target, stock.m_eType, rounds, radius, burst);

		// Correction de tir : la grille enregistree inclut la correction, les corrections repartent a 0
		SaveInputs();
		SetEdit(m_Grid, s_sLastGrid);
		SetEdit(m_CorrN, "0");
		SetEdit(m_CorrE, "0");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnAmmoChanged(SCR_ComboBoxComponent comp, int index)
	{
		RefreshDetail();
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshAmmoList(int selectIndex)
	{
		if (!m_Ammo || !m_Selected)
			return;

		m_Ammo.ClearAll();
		for (int i = 0; i < m_Selected.GetStockTotal(); i++)
			m_Ammo.AddItem(ARTY_Mission.GetAmmoLabel(m_Selected.GetStockAt(i).m_eType));

		if (selectIndex >= m_Selected.GetStockTotal() || selectIndex < 0)
			selectIndex = 0;
		if (m_Selected.GetStockTotal() > 0)
			m_Ammo.SetCurrentItem(selectIndex, false, false, false);
	}

	//------------------------------------------------------------------------------------------------
	protected ARTY_AmmoStock GetSelectedStock()
	{
		if (!m_Ammo || !m_Selected)
			return null;
		int idx = m_Ammo.GetCurrentIndex();
		if (idx < 0 || idx >= m_Selected.GetStockTotal())
			return null;
		return m_Selected.GetStockAt(idx);
	}

	//------------------------------------------------------------------------------------------------
	//! Calcule la cible (grille + correction). Retourne false si la grille est invalide.
	protected bool ComputeTarget(out vector target)
	{
		if (!m_Grid || !ARTY_GridHelper.GridToWorld(m_Grid.GetValue(), target))
			return false;

		target[0] = target[0] + GetEditFloat(m_CorrE, 0);
		target[2] = target[2] + GetEditFloat(m_CorrN, 0);
		target[1] = GetGame().GetWorld().GetSurfaceY(target[0], target[2]);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! Memorise toute la saisie (tir, retour a la liste, fermeture).
	protected void SaveInputs()
	{
		if (!m_Selected)
			return;

		vector target;
		if (ComputeTarget(target))
			s_sLastGrid = ARTY_GridHelper.WorldToGrid(target);
		else if (m_Grid)
			s_sLastGrid = m_Grid.GetValue();

		s_iLastRounds = GetEditFloat(m_Rounds, s_iLastRounds);
		s_fLastRadius = GetEditFloat(m_Radius, s_fLastRadius);
		s_fLastBurst = GetEditFloat(m_Burst, -1);
		if (m_Ammo)
			s_iLastAmmoIndex = m_Ammo.GetCurrentIndex();
	}

	//================================================================================================
	// OUTILS
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	//! "HE mortier : 56 | Fumigene : 20 ..."
	protected static string GetStocksText(ARTY_FireSupportSystemComponent b, string separator)
	{
		string txt;
		for (int i = 0; i < b.GetStockTotal(); i++)
		{
			if (i > 0)
				txt += separator;
			txt += string.Format("%1 : %2", ARTY_Mission.GetAmmoLabel(b.GetStockAt(i).m_eType), b.GetStockCountAt(i));
		}
		return txt;
	}

	//------------------------------------------------------------------------------------------------
	protected static Color GetStatusColor(ARTY_EMissionStatus status)
	{
		switch (status)
		{
			case ARTY_EMissionStatus.REFUSED: return Color.FromRGBA(255, 90, 70, 255);
			case ARTY_EMissionStatus.CANCELLED: return Color.FromRGBA(150, 150, 150, 255);
			case ARTY_EMissionStatus.DONE: return Color.FromRGBA(140, 210, 120, 255);
			case ARTY_EMissionStatus.FIRING: return Color.FromRGBA(255, 160, 50, 255);
			case ARTY_EMissionStatus.PREPARING: return Color.FromRGBA(255, 200, 90, 255);
		}
		return Color.FromRGBA(220, 220, 210, 255);
	}

	//------------------------------------------------------------------------------------------------
	protected static Color GetStateColor(ARTY_EBatteryState state)
	{
		switch (state)
		{
			case ARTY_EBatteryState.BUSY: return Color.FromRGBA(255, 90, 70, 255);
			case ARTY_EBatteryState.REORGANIZING: return Color.FromRGBA(255, 200, 90, 255);
		}
		return Color.FromRGBA(140, 210, 120, 255);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetButtonVisible(string tag, bool visible)
	{
		SCR_InputButtonComponent button = FindButton(tag);
		if (button)
			ShowWidget(button.GetRootWidget(), visible);
	}

	//------------------------------------------------------------------------------------------------
	protected static SCR_ButtonTextComponent FindButtonText(Widget parent, string name)
	{
		Widget w = parent.FindAnyWidget(name);
		if (!w)
			return null;
		return SCR_ButtonTextComponent.Cast(w.FindHandler(SCR_ButtonTextComponent));
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetRowText(Widget parent, string name, string text)
	{
		TextWidget w = TextWidget.Cast(parent.FindAnyWidget(name));
		if (w)
			w.SetText(text);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ShowWidget(Widget w, bool visible)
	{
		if (w)
			w.SetVisible(visible);
	}

	//------------------------------------------------------------------------------------------------
	protected static void ClearChildren(Widget parent)
	{
		if (!parent)
			return;
		Widget child = parent.GetChildren();
		while (child)
		{
			Widget next = child.GetSibling();
			child.RemoveFromHierarchy();
			child = next;
		}
	}

	//------------------------------------------------------------------------------------------------
	protected static void SetEdit(SCR_EditBoxComponent edit, string value)
	{
		if (edit)
			edit.SetValue(value);
	}

	//------------------------------------------------------------------------------------------------
	protected static float GetEditFloat(SCR_EditBoxComponent edit, float defaultValue)
	{
		if (!edit)
			return defaultValue;
		string s = edit.GetValue().Trim();
		if (s.IsEmpty())
			return defaultValue;
		return s.ToFloat();
	}
}
