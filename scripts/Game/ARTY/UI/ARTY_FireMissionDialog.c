//------------------------------------------------------------------------------------------------
//! Application "ArtySupportApps" : 3 pages dans une seule boite de dialogue.
//!  - Page LISTE  : une ligne par batterie (icone de type, identite, stocks, portee, etat) + bouton "Voir".
//!  - Page DETAIL : infos batterie + formulaire de demande (gauche), tableau des missions (droite).
//!  - Page OUTILS : calcul d'une position depuis la position GPS du joueur, un azimut (milliemes OTAN) et une distance.
//! Tout ici tourne cote CLIENT ; les demandes partent au serveur via ARTY_PlayerController.
class ARTY_FireMissionDialog : SCR_ConfigurableDialogUi
{
	static const ResourceName PRESETS = "{D56E053B62ECA054}Configs/ARTY/ARTY_Dialogs.conf";
	static const string PRESET_TAG = "FIRE_MISSION";
	static const string VERSION = "v0.7.1";

	// Lignes (GUID completes apres enregistrement dans le Workbench)
	static const ResourceName BATTERY_ROW_LAYOUT = "{3EDC952B30FD9F42}UI/layouts/ARTY/ARTY_BatteryRow.layout";
	static const ResourceName MISSION_ROW_LAYOUT = "{4FC7B8EA40C40268}UI/layouts/ARTY/ARTY_MissionRow.layout";

	static const string BUTTON_BACK = "back";
	static const string BUTTON_TOOLS = "tools";

	//! Milliemes OTAN : 6400 pour un tour complet
	static const float MILS_PER_TURN = 6400;

	// Page outils : saisie memorisee
	protected static string s_sLastAzimuth = "";
	protected static string s_sLastDistance = "";
	protected static string s_sLastAngle = "";
	protected static int s_iLastAngleUnit = 0;   // 0 = milliemes OTAN, 1 = degres, 2 = radians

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
	protected ImageWidget m_wDetailTypeIcon;

	// Page outils
	protected Widget m_wToolsPanel;
	protected TextWidget m_wGpsInfo;
	protected TextWidget m_wToolResult;
	protected SCR_EditBoxComponent m_Azimuth;
	protected SCR_EditBoxComponent m_Distance;
	protected SCR_ButtonTextComponent m_UseResult;
	protected bool m_bToolsPage;
	protected bool m_bHasToolResult;
	protected vector m_vToolResult;
	protected SCR_ComboBoxComponent m_AngleUnit;
	protected SCR_EditBoxComponent m_AngleValue;
	protected TextWidget m_wAngleResult;
	protected SCR_ButtonTextComponent m_UseAngle;
	protected bool m_bHasAngleResult;
	protected float m_fAngleResultMils;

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

	// Bandeau du haut (v0.7.1) : position GPS, etat des donnees, couverture satellite
	protected TextWidget m_wStatusPos;
	protected TextWidget m_wDataStatus;
	protected TextWidget m_wSendStatus;
	protected ImageWidget m_wSatIcon;
	protected TextWidget m_wSatPercent;
	protected bool m_bSatIconsLoaded;

	//! Icones de couverture, une par palier (meme ordre que ARTY_ESatLinkTier : aucune, instable, degradee, bonne).
	//! Images generees par _dev/tools/saticons.ps1 (blanches, teintees par palier) ; vide = icone masquee.
	static const ResourceName SAT_ICON_NONE = "{5E2498130B8F4A28}UI/Textures/ARTY/ARTY_Sat_0.edds";
	static const ResourceName SAT_ICON_UNSTABLE = "{AA2CDF8B0652225C}UI/Textures/ARTY/ARTY_Sat_1.edds";
	static const ResourceName SAT_ICON_DEGRADED = "{F4C4F6C8B9DFAC53}UI/Textures/ARTY/ARTY_Sat_2.edds";
	static const ResourceName SAT_ICON_GOOD = "{00CCB150B402C427}UI/Textures/ARTY/ARTY_Sat_3.edds";

	// Donnees des batteries recues par satellite (liste, infos et missions de la batterie affichee)
	protected float m_fDataTimer;		// s avant la prochaine tentative de mise a jour
	protected float m_fDataAge = -1;	// s depuis la derniere mise a jour reussie (-1 = aucune sur cette page)
	protected bool m_bDataError;		// derniere tentative ratee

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
		m_wDetailTypeIcon = ImageWidget.Cast(root.FindAnyWidget("DetailTypeIcon"));

		// Bandeau du haut
		m_wStatusPos = TextWidget.Cast(root.FindAnyWidget("StatusPos"));
		m_wDataStatus = TextWidget.Cast(root.FindAnyWidget("DataStatus"));
		m_wSendStatus = TextWidget.Cast(root.FindAnyWidget("SendStatus"));
		m_wSatIcon = ImageWidget.Cast(root.FindAnyWidget("SatIcon"));
		m_wSatPercent = TextWidget.Cast(root.FindAnyWidget("SatPercent"));
		LoadSatIcons();

		// Page outils
		m_wToolsPanel = root.FindAnyWidget("ToolsPanel");
		m_wGpsInfo = TextWidget.Cast(root.FindAnyWidget("GpsInfo"));
		m_wToolResult = TextWidget.Cast(root.FindAnyWidget("ToolResult"));
		m_Azimuth = SCR_EditBoxComponent.GetEditBoxComponent("Azimuth", root);
		m_Distance = SCR_EditBoxComponent.GetEditBoxComponent("Distance", root);
		SetEdit(m_Azimuth, s_sLastAzimuth);
		SetEdit(m_Distance, s_sLastDistance);
		SCR_ButtonTextComponent calculate = FindButtonText(root, "Calculate");
		if (calculate)
			calculate.m_OnClicked.Insert(OnCalculateClicked);
		m_UseResult = FindButtonText(root, "UseResult");
		if (m_UseResult)
			m_UseResult.m_OnClicked.Insert(OnUseResultClicked);

		// Convertisseur d'angles
		m_AngleUnit = SCR_ComboBoxComponent.GetComboBoxComponent("AngleUnit", root);
		m_AngleValue = SCR_EditBoxComponent.GetEditBoxComponent("AngleValue", root);
		m_wAngleResult = TextWidget.Cast(root.FindAnyWidget("AngleResult"));
		if (m_AngleUnit)
		{
			m_AngleUnit.ClearAll();
			m_AngleUnit.AddItem("Milliemes OTAN");
			m_AngleUnit.AddItem("Degres");
			m_AngleUnit.AddItem("Radians");
			m_AngleUnit.SetCurrentItem(s_iLastAngleUnit, false, false, false);
		}
		SetEdit(m_AngleValue, s_sLastAngle);
		SCR_ButtonTextComponent convert = FindButtonText(root, "Convert");
		if (convert)
			convert.m_OnClicked.Insert(OnConvertClicked);
		m_UseAngle = FindButtonText(root, "UseAngle");
		if (m_UseAngle)
			m_UseAngle.m_OnClicked.Insert(OnUseAngleClicked);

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

		// Donnees des batteries : mises a jour au rythme de la liaison satellite
		if (m_fDataAge >= 0)
			m_fDataAge += tDelta;
		m_fDataTimer -= tDelta;
		if (m_fDataTimer <= 0 && !m_bToolsPage)
			TryFetchData();

		m_fRefreshTimer += tDelta;
		if (m_fRefreshTimer < 0.25)
			return;
		m_fRefreshTimer = 0;

		RefreshStatusBar();
		if (m_bToolsPage)
			RefreshTools();
		else if (m_Selected)
			RefreshDetailLocal();
	}

	//================================================================================================
	// LIAISON SATELLITE (v0.7.1) : bandeau du haut et reception des donnees
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	//! Qualite de la liaison a la position du porteur de la tablette (1 sans personnage : GM en camera).
	protected float GetLinkQuality()
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return 1;
		return ARTY_SatLink.GetQuality(player.GetOrigin());
	}

	//------------------------------------------------------------------------------------------------
	//! Tentative de mise a jour des donnees affichees (liste ou batterie choisie), reussie selon la
	//! qualite de la liaison. Prochaine tentative : tout de suite (bonne liaison) a ~20 s (instable).
	protected void TryFetchData()
	{
		ARTY_ESatLinkTier tier = ARTY_SatLink.GetTier(GetLinkQuality());
		m_fDataTimer = ARTY_SatLink.RollRefreshDelay(tier);

		if (!ARTY_SatLink.RollSuccess(tier))
		{
			m_bDataError = true;
			RefreshStatusBar();
			return;
		}

		m_bDataError = false;
		m_fDataAge = 0;
		if (m_Selected)
			RefreshDetailData();
		else
			RefreshList();
		RefreshStatusBar();
	}

	//------------------------------------------------------------------------------------------------
	//! Nouvelle page : ses donnees sont a recuperer (tentative immediate).
	protected void RequestData()
	{
		m_fDataAge = -1;
		m_bDataError = false;
		m_fDataTimer = 0;
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshStatusBar()
	{
		// Position GPS (meme calcul que la page Outils)
		if (m_wStatusPos)
		{
			vector pos;
			if (GetGpsPosition(pos))
				m_wStatusPos.SetText("POS : " + ARTY_GridHelper.WorldToGrid(pos));
			else
				m_wStatusPos.SetText("POS : pas de signal GPS");
		}

		// Couverture satellite
		float quality = GetLinkQuality();
		ARTY_ESatLinkTier tier = ARTY_SatLink.GetTier(quality);
		Color color = ARTY_SatLink.GetTierColor(tier);
		if (m_wSatPercent)
		{
			m_wSatPercent.SetText(Math.Round(quality * 100).ToString() + " %");
			m_wSatPercent.SetColor(color);
		}
		if (m_wSatIcon && m_bSatIconsLoaded)
		{
			m_wSatIcon.SetImage(tier);
			m_wSatIcon.SetColor(color);
		}

		// Envois en cours (latence satellite), sur toutes les pages
		if (m_wSendStatus)
		{
			m_wSendStatus.SetText(ARTY_PendingTransmissions.GetText());
			m_wSendStatus.SetColor(Color.FromRGBA(240, 170, 60, 255));
		}

		// Etat des donnees (rien sur la page Outils : pas de donnees serveur)
		if (!m_wDataStatus)
			return;

		string txt;
		if (!m_bToolsPage)
		{
			if (m_bDataError)
			{
				txt = ARTY_SatLink.MSG_NO_DATA;
				if (m_fDataAge >= 0)
					txt += string.Format("\n(donnees d'il y a %1 s)", Math.Round(m_fDataAge));
			}
			else if (m_fDataAge < 0)
				txt = "Recuperation des donnees...";
			else if (m_fDataAge >= 1.5)
				txt = string.Format("Donnees d'il y a %1 s", Math.Round(m_fDataAge));
		}
		m_wDataStatus.SetText(txt);
		m_wDataStatus.SetColor(color);
	}

	//------------------------------------------------------------------------------------------------
	//! Charge les icones de couverture dans l'image (indice = palier).
	protected void LoadSatIcons()
	{
		if (!m_wSatIcon)
			return;

		array<ResourceName> icons = {SAT_ICON_NONE, SAT_ICON_UNSTABLE, SAT_ICON_DEGRADED, SAT_ICON_GOOD};
		foreach (ResourceName icon : icons)
		{
			if (icon.IsEmpty())
			{
				ShowWidget(m_wSatIcon.GetParent(), false);
				return;
			}
		}

		foreach (int i, ResourceName icon : icons)
			m_wSatIcon.LoadImageTexture(i, icon);
		m_bSatIconsLoaded = true;
	}

	//================================================================================================
	// NAVIGATION
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	void ShowList()
	{
		m_Selected = null;
		m_bToolsPage = false;
		ShowWidget(m_wListPanel, true);
		ShowWidget(m_wDetailPanel, false);
		ShowWidget(m_wToolsPanel, false);
		SetButtonVisible(BUTTON_CONFIRM, false);
		SetButtonVisible(BUTTON_BACK, false);
		SetButtonVisible(BUTTON_TOOLS, true);
		// Lignes remplies a la prochaine reception des donnees (selon la liaison satellite)
		RequestData();
		RefreshStatusBar();
	}

	//------------------------------------------------------------------------------------------------
	void ShowDetail(ARTY_FireSupportSystemComponent battery)
	{
		if (!battery)
			return;

		m_Selected = battery;
		m_bToolsPage = false;
		ShowWidget(m_wListPanel, false);
		ShowWidget(m_wDetailPanel, true);
		ShowWidget(m_wToolsPanel, false);
		SetButtonVisible(BUTTON_CONFIRM, true);
		SetButtonVisible(BUTTON_BACK, true);
		SetButtonVisible(BUTTON_TOOLS, false);

		SetTypeIcon(m_wDetailTypeIcon, battery);
		RefreshAmmoList(s_iLastAmmoIndex);

		// Valeur sentinelle + tableau vide : force la reconstruction pour la nouvelle batterie,
		// meme si elle n'a aucune mission (une liste vide a aussi la signature "").
		m_sMissionsSignature = "-";
		ClearChildren(m_wMissionRows);
		m_aMissions.Clear();
		m_aStopButtons.Clear();
		m_aResumeButtons.Clear();

		// Infos et missions : a la prochaine reception des donnees (selon la liaison satellite)
		if (m_wBatteryInfo)
			m_wBatteryInfo.SetText(battery.GetName() + "\n-");
		RequestData();
		RefreshDetailLocal();
		RefreshStatusBar();
	}

	//------------------------------------------------------------------------------------------------
	//! Page outils (calcul de position), accessible depuis la liste.
	void ShowTools()
	{
		SaveInputs();
		m_Selected = null;
		m_bToolsPage = true;
		ShowWidget(m_wListPanel, false);
		ShowWidget(m_wDetailPanel, false);
		ShowWidget(m_wToolsPanel, true);
		SetButtonVisible(BUTTON_CONFIRM, false);
		SetButtonVisible(BUTTON_BACK, true);
		SetButtonVisible(BUTTON_TOOLS, false);
		RefreshTools();
		RefreshStatusBar();
	}

	//------------------------------------------------------------------------------------------------
	protected void OnCustomButton(SCR_ConfigurableDialogUi dialog, string tag)
	{
		// Les boutons caches peuvent encore recevoir leur touche : on verifie la page affichee
		if (tag == BUTTON_BACK && (m_Selected || m_bToolsPage))
		{
			SaveInputs();
			SaveToolInputs();
			ShowList();
		}
		else if (tag == BUTTON_TOOLS && !m_Selected && !m_bToolsPage)
		{
			ShowTools();
		}
	}

	//------------------------------------------------------------------------------------------------
	//! Bouton "Fermer" : on garde la saisie
	protected override void OnCancel()
	{
		SaveInputs();
		SaveToolInputs();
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

			SetTypeIcon(ImageWidget.Cast(row.FindAnyWidget("TypeIcon")), b);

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
	//! Donnees recues par satellite : infos de la batterie et tableau des missions.
	protected void RefreshDetailData()
	{
		if (!m_Selected)
			return;

		ARTY_FireSupportSystemComponent b = m_Selected;
		if (m_wBatteryInfo)
		{
			m_wBatteryInfo.SetText(string.Format("%1   (%2 - %3 pieces)\nStock : %4\nPortee : %5 - %6 m   |   Etat : %7",
				b.GetName(), b.GetType(), b.GetPieces(), GetStocksText(b, "  |  "),
				Math.Round(b.GetMinRange()), Math.Round(b.GetMaxRange()),
				ARTY_FireSupportSystemComponent.GetStateLabel(b.GetState())));
		}

		RefreshMissions();
	}

	//------------------------------------------------------------------------------------------------
	//! Partie calculee sur la tablette (sans liaison) : champ hauteur d'ouverture, distance, temps de vol...
	protected void RefreshDetailLocal()
	{
		if (!m_Selected)
			return;

		// --- Hauteur d'ouverture : seulement pour sous-munitions / eclairant ---
		ARTY_AmmoStock stock = GetSelectedStock();
		bool needsBurst = stock && (stock.m_eType == ARTY_EAmmoType.CLUSTER || stock.m_eType == ARTY_EAmmoType.ILLUM);
		if (m_Burst)
			ShowWidget(m_Burst.GetRootWidget(), needsBurst);

		RefreshInfo();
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
		{
			int requestId = ARTY_PendingTransmissions.Add(string.Format("annulation #%1 (%2)", m_aMissions[idx].m_iId, m_Selected.GetName()));
			pc.ARTY_RequestCancelMission(m_Selected.GetRplId(), m_aMissions[idx].m_iId, requestId);
			RefreshStatusBar();
		}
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
		RefreshDetailLocal();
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

		// Suivi de l'envoi dans le bandeau (« Envoi en cours »), efface quand le serveur a fini
		string label = string.Format("%1 x%2 (%3)", ARTY_Mission.GetAmmoLabel(stock.m_eType), rounds, m_Selected.GetName());
		int requestId = ARTY_PendingTransmissions.Add(label);
		pc.ARTY_RequestFireMission(m_Selected.GetRplId(), target, stock.m_eType, rounds, radius, burst, requestId);
		RefreshStatusBar();

		// Liaison degradee : la demande met du temps a arriver (le serveur decide du resultat)
		ARTY_ESatLinkTier tier = ARTY_SatLink.GetTier(GetLinkQuality());
		if (tier == ARTY_ESatLinkTier.DEGRADED || tier == ARTY_ESatLinkTier.UNSTABLE)
			SCR_HintManagerComponent.ShowCustomHint("Transmission par satellite en cours...", "Appui feu", 4);

		// Correction de tir : la grille enregistree inclut la correction, les corrections repartent a 0
		SaveInputs();
		SetEdit(m_Grid, s_sLastGrid);
		SetEdit(m_CorrN, "0");
		SetEdit(m_CorrE, "0");
	}

	//------------------------------------------------------------------------------------------------
	protected void OnAmmoChanged(SCR_ComboBoxComponent comp, int index)
	{
		RefreshDetailLocal();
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
	// PAGE OUTILS : calcul de position (GPS + azimut + distance)
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	//! Position GPS = position de l'entite controlee par le joueur local (celui qui tient la tablette).
	//! Brouillage GPS (mod SignalCore facultatif) : la position decalee et la perte de signal sont
	//! calculees par SignalCore (meme fausse position que dans les autres mods). Aucun indicateur.
	protected bool GetGpsPosition(out vector pos)
	{
		IEntity player = SCR_PlayerController.GetLocalControlledEntity();
		if (!player)
			return false;

		return ARTY_SignalLink.GetGpsPosition(player.GetOrigin(), SCR_PlayerController.GetLocalPlayerId(), pos);
	}

	//------------------------------------------------------------------------------------------------
	protected void RefreshTools()
	{
		if (m_wGpsInfo)
		{
			vector pos;
			if (GetGpsPosition(pos))
				m_wGpsInfo.SetText(string.Format("Position GPS : %1   (altitude %2 m)", ARTY_GridHelper.WorldToGrid(pos), Math.Round(pos[1])));
			else
				m_wGpsInfo.SetText("Position GPS : pas de signal");
		}

		if (m_UseResult)
			ShowWidget(m_UseResult.GetRootWidget(), m_bHasToolResult);
		if (m_UseAngle)
			ShowWidget(m_UseAngle.GetRootWidget(), m_bHasAngleResult);
	}

	//------------------------------------------------------------------------------------------------
	//! Convertit l'angle saisi (unite choisie) en milliemes OTAN, degres et radians.
	protected void OnConvertClicked(SCR_ButtonBaseComponent button)
	{
		m_bHasAngleResult = false;
		SaveToolInputs();

		string txt = s_sLastAngle.Trim();
		txt.Replace(",", ".");
		if (txt.IsEmpty())
		{
			SetColoredText(m_wAngleResult, "Angle invalide : saisis un nombre", false);
			RefreshTools();
			return;
		}

		float value = txt.ToFloat();
		float mils;
		if (s_iLastAngleUnit == 1)
			mils = value * MILS_PER_TURN / 360;
		else if (s_iLastAngleUnit == 2)
			mils = value * MILS_PER_TURN / Math.PI2;
		else
			mils = value;

		float degrees = mils * 360 / MILS_PER_TURN;
		float radians = mils * Math.PI2 / MILS_PER_TURN;

		// Azimut ramene entre 0 et 6400 (pour "Utiliser comme azimut")
		float azimuth = mils - Math.Floor(mils / MILS_PER_TURN) * MILS_PER_TURN;
		m_fAngleResultMils = Math.Round(azimuth * 10) / 10;
		m_bHasAngleResult = true;

		SetColoredText(m_wAngleResult, string.Format("Milliemes OTAN : %1\nDegres : %2\nRadians : %3",
			Math.Round(mils * 10) / 10, Math.Round(degrees * 100) / 100, Math.Round(radians * 10000) / 10000), true);
		RefreshTools();
	}

	//------------------------------------------------------------------------------------------------
	//! Reporte l'angle converti (en milliemes, 0 a 6400) dans le champ Azimut du calcul de position.
	protected void OnUseAngleClicked(SCR_ButtonBaseComponent button)
	{
		if (!m_bHasAngleResult)
			return;
		SetEdit(m_Azimuth, m_fAngleResultMils.ToString());
		SaveToolInputs();
	}

	//------------------------------------------------------------------------------------------------
	//! Azimut en milliemes OTAN (0 = Nord, sens horaire, 6400 = tour complet) + distance -> position.
	protected void OnCalculateClicked(SCR_ButtonBaseComponent button)
	{
		m_bHasToolResult = false;
		SaveToolInputs();

		vector origin;
		if (!GetGpsPosition(origin))
		{
			SetToolResult("Position calculee : pas de signal GPS", false);
			return;
		}

		string azText = s_sLastAzimuth.Trim();
		string distText = s_sLastDistance.Trim();
		azText.Replace(",", ".");
		distText.Replace(",", ".");
		// Champ vide : ToFloat("") provoque une exception (« Wrong parameter value ») -> verifier avant
		if (azText.IsEmpty())
		{
			SetToolResult("Azimut invalide : entre 0 et 6400 milliemes", false);
			return;
		}
		if (distText.IsEmpty())
		{
			SetToolResult("Distance invalide : nombre de metres positif", false);
			return;
		}

		float mils = azText.ToFloat();
		float dist = distText.ToFloat();
		if (mils < 0 || mils > MILS_PER_TURN)
		{
			SetToolResult("Azimut invalide : entre 0 et 6400 milliemes", false);
			return;
		}
		if (dist <= 0)
		{
			SetToolResult("Distance invalide : nombre de metres positif", false);
			return;
		}

		float rad = mils * Math.PI2 / MILS_PER_TURN;
		vector target = origin;
		target[0] = origin[0] + Math.Sin(rad) * dist;   // Est
		target[2] = origin[2] + Math.Cos(rad) * dist;   // Nord
		target[1] = GetGame().GetWorld().GetSurfaceY(target[0], target[2]);

		m_vToolResult = target;
		m_bHasToolResult = true;
		float degrees = mils * 360 / MILS_PER_TURN;
		SetToolResult(string.Format("Position calculee : %1\n(azimut %2 mils = %3 deg, distance %4 m, altitude %5 m)",
			ARTY_GridHelper.WorldToGrid(target), Math.Round(mils), Math.Round(degrees * 10) / 10, Math.Round(dist), Math.Round(target[1])), true);
		RefreshTools();
	}

	//------------------------------------------------------------------------------------------------
	//! Reporte la position calculee dans la grille du formulaire de demande, puis retour a la liste.
	protected void OnUseResultClicked(SCR_ButtonBaseComponent button)
	{
		if (!m_bHasToolResult)
			return;

		s_sLastGrid = ARTY_GridHelper.WorldToGrid(m_vToolResult);
		SetEdit(m_Grid, s_sLastGrid);
		SetEdit(m_CorrN, "0");
		SetEdit(m_CorrE, "0");
		SaveToolInputs();
		ShowList();
		SCR_HintManagerComponent.ShowCustomHint("Grille " + s_sLastGrid + " reportee dans la demande : choisis une batterie.", "Outils", 5);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetToolResult(string text, bool ok)
	{
		SetColoredText(m_wToolResult, text, ok);
	}

	//------------------------------------------------------------------------------------------------
	//! Texte vert (ok) ou rouge (erreur).
	protected static void SetColoredText(TextWidget w, string text, bool ok)
	{
		if (!w)
			return;
		w.SetText(text);
		if (ok)
			w.SetColor(Color.FromRGBA(140, 210, 120, 255));
		else
			w.SetColor(Color.FromRGBA(255, 90, 70, 255));
	}

	//------------------------------------------------------------------------------------------------
	protected void SaveToolInputs()
	{
		if (m_Azimuth)
			s_sLastAzimuth = m_Azimuth.GetValue();
		if (m_Distance)
			s_sLastDistance = m_Distance.GetValue();
		if (m_AngleValue)
			s_sLastAngle = m_AngleValue.GetValue();
		if (m_AngleUnit && m_AngleUnit.GetCurrentIndex() >= 0)
			s_iLastAngleUnit = m_AngleUnit.GetCurrentIndex();
	}

	//================================================================================================
	// OUTILS
	//================================================================================================

	//------------------------------------------------------------------------------------------------
	//! Affiche l'icone du type de la batterie (cache le cadre si la batterie n'en a pas).
	protected static void SetTypeIcon(ImageWidget image, ARTY_FireSupportSystemComponent battery)
	{
		if (!image)
			return;
		ResourceName icon;
		if (battery)
			icon = battery.GetTypeIcon();
		Widget frame = image.GetParent();
		if (icon.IsEmpty())
		{
			ShowWidget(frame, false);
			return;
		}
		ShowWidget(frame, true);
		image.LoadImageTexture(0, icon);
		image.SetImage(0);
	}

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
