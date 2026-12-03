# ArtySupport — Feuille de route

Version publiée : **0.1.0** (2026-11-30). Voir `Workshop/CHANGELOG.md`.
Décisions prises avec l'utilisateur le 2026-11-30 (maquettes + diagrammes fournis).

---

## v0.2.0 — « Batterie de mortier », file de missions, nouvelle interface

### A. La batterie
- [x] Renommer en **« Batterie de mortier »** (nom GM, nom par défaut). Ajouter un champ **Type** (« Mortier ») affiché dans l'appli,
      pour préparer la batterie 155 mm (v0.3.0). Principe inchangé : 1 batterie = N pièces du même type.
- [x] **Indicatif** choisi en GM dans une **liste** (Alpha, Bravo, Charlie, Delta, Echo, Foxtrot…) — menu déroulant
      dans les attributs (les attributs GM ne gèrent pas le texte libre). Le nom affiché = « Batterie <Indicatif> ».
- [x] Modèle : **tente de commandement** (première version, asset à retravailler) au lieu de la radio R-123M. Garder un objet **interactif** pour l'action
      « Ouvrir le PC de tir » (RigidBody Static + ModelGeometry) et repositionner le contexte d'action.
- [x] **Image** (et icône) de la batterie et de la tablette dans le navigateur GM (`SCR_EditableEntityUIInfo` > Image ;
      piste : `SCR_EditorImageGeneratorEntity` du jeu, sinon capture importée en .edds).
- [x] Nouveaux attributs GM (curseurs) : **délai d'analyse** (déf. 5 s), **délai de préparation** (déf. 6 s),
      **réorganisation entre missions** min/max (déf. 5–10 s).

### B. Missions : file d'attente et historique (serveur)
Chaque demande a un **identifiant unique** (numéro séquentiel par batterie, affiché « #1, #2… »).

Cycle de vie d'une demande :
```
Réception ──► EN ANALYSE ──(délai d'analyse ~5 s : simulation du calcul)──► faisable ?
                                                   │ non (stock, portée, file pleine) ──► REFUSÉE (motif)
                                                   │ oui : obus RÉSERVÉS dans le stock
                                                   ▼
                                              EN ATTENTE  (file FIFO, 5 max)
                                                   │ la batterie est libre
                                                   ▼
                                              EN COURS ── préparation (~6 s) ──► salves (temps entre salves)
                                                   │                              │ demande d'annulation ?
                                                   ▼                              ▼
                                              TERMINÉE                        ANNULÉE (obus non tirés rendus)
                                                   │
                                                   ▼
                                    RÉORGANISATION (5–10 s, aléatoire) ──► mission suivante de la file
```
- [x] Annulation (**Stop**) par **n'importe quel porteur de tablette** (et le GM) :
      EN ANALYSE / EN ATTENTE → ANNULÉE + obus rendus ; EN COURS → arrêt des salves restantes + obus non tirés rendus.
- [x] Refus si : stock insuffisant (compte les obus déjà réservés), hors portée (min/max), **file pleine (5 en attente)**.
- [x] **Historique : 20 dernières missions** par batterie (les missions en analyse/attente/en cours ne sont jamais purgées).
- [x] Messages (SHOT avec temps de vol, SPLASH, fin, refus, annulation) **au demandeur seul** ;
      les autres joueurs voient l'état dans l'historique.
- [x] Marqueur de debug : un marqueur par mission en cours (inchangé sinon).
- [x] Réplication vers tous les clients (une chaîne encodée par mission, `ARTY_Mission.Encode`) : liste des missions (id, demande, statut) + stocks restants / réservés.
      À trancher à l'implémentation : propriétés répliquées en tableaux de types simples, ou `RplSave/RplLoad`.

### C. Interface « ArtySupportApps v0.2.0 » (maquettes de l'utilisateur) — FAIT (testé en jeu le 2026-11-30)
**Page 1 — Liste des batteries** (une ligne par batterie) :
nom, type, nombre de pièces, **position (grille)**, stocks par munition, portée min/max,
état (« Mission en cours », « En réorganisation », « Disponible », nb en attente), bouton **Voir**.

**Page 2 — Détail d'une batterie** (bouton **Retour**) :
- Gauche haut : nom, type, pièces, stocks, portée min/max.
- Gauche bas, **Demande de support** : munition, nombre d'obus, dispersion (m), coordonnées (grille),
  **correction Nord/Est**, **hauteur d'ouverture** (seulement sous-munitions / éclairant) ;
  infos en direct : distance, temps de vol, **densité de tir (1 obus pour X m²)**, alertes (hors portée…) ;
  bouton **Demande de support**.
- Droite, **Missions** : tableau ID / Demande (« 12 HE sur 01250 04800 ») / Statut (couleurs : refusé en rouge…) /
  Actions **Stop** (si en analyse, attente ou en cours) et **Reprendre** (recopie la mission dans le formulaire).
- Pistes techniques : une seule boîte de dialogue avec deux panneaux (on bascule la visibilité), lignes créées
  dynamiquement depuis un petit layout « ligne » ; rafraîchissement périodique (déjà en place, 4×/s).

### D. Corrections issues du test serveur dédié (2026-11-30)
- [x] Kick `REPLICATION / SYSTEM_FAILURE` en posant la tablette : préfabriqué sans `ID` → ajouté.
- [x] Liste des batteries vide quand on est loin : streaming réseau → batterie en `Streamable Disabled`.
- [x] `.meta` de `ARTY_AttributeList.conf` disparu (attributs GM cassés dans le mod publié) → recréé avec le GUID d'origine.
- [ ] **Re-test serveur** après republication (batterie lointaine visible, curseurs GM, mission complète, 2ᵉ joueur).

### E. Son des départs depuis la batterie — FAIT (testé le 2026-12-01)
- [ ] Jouer le **son de tir du mortier** à la position de la batterie, **au départ** de chaque obus (une fois par pièce,
      avec le même petit décalage aléatoire que les salves) — aujourd'hui seuls les impacts sont simulés.
- [ ] Sons du jeu : `Sounds/Weapons/Mortars/M252/Weapons_Mortars_M252_Shot.acp` (`{BAFA286ACB945CF7}`)
      + **`LongRangeSoundComponent`** (son lointain) comme sur le mortier vanilla (`WeaponSoundComponent`).
- [ ] Le serveur déclenche, **tous les joueurs** entendent (RPC `RplRcver.Broadcast` depuis la batterie).
- [x] Événement sonore confirmé : `SOUND_SHOT` (classe `Sound_Weapons_Shot_Base.conf`, avec `speedOfSoundSimulation 1` : délai du son géré par le moteur). À vérifier au test, portée d'écoute, délai du son avec la distance.
- [ ] Prévoir le son par type de batterie (mortier maintenant, 155 mm ensuite).

### F. Sous-munitions plus efficaces — FAIT (testé le 2026-12-01 : dégâts + effets OK)
Constat : 30 × grenade 40 mm **M406** = éclats faibles (charge « HE », 300 éclats, masse/portée ×60).
Les éclats partent en sphère depuis le point d'explosion : au contact du sol, la moitié part dans la terre.
- [ ] Faire exploser chaque sous-munition **légèrement au-dessus du sol** (~0,5–1 m, comme une vraie sous-munition
      à fusée de proximité) en faisant apparaître directement une **charge à fragmentation** au lieu de lâcher une grenade.
- [ ] Charge candidate : `Warhead_Grenade_M67` (grenade à main, **400 éclats, masse/portée ×90**, conteneur HEF)
      — déjà utilisée pour l'effet d'ouverture en l'air, on sait qu'elle explose dès qu'elle apparaît.
- [ ] Réglages GM/prefab : hauteur d'explosion des sous-munitions, nombre, rayon ; comparer en test avec l'actuel.

### G. Avant de publier la v0.2.0
- [x] Vérifier la grille carte ↔ monde sur Everon et Arland avec le marqueur de debug.
- [x] Ménage : `PrefabsEditable/` supprimé, projectile de test supprimé. Changelog à jour.
- [ ] Vérifier les `.meta` juste avant de publier (commande dans CLAUDE.md).

---

## v0.3.0 — Batterie 155 mm — FAIT (testé le 2026-12-01)
- [x] `prefabs/ARTY/ARTY_HowitzerBattery.et` (« Batterie 155 mm », type « 155 mm ») : 3 pièces, portée 2 000 – 20 000 m,
      vitesse simulée 400 m/s (≈50 s de vol à 20 km), recharge 12 s, analyse 8 s, préparation 15 s, réorganisation 15–25 s,
      erreur 0,4 % de la distance. Copie autonome de la batterie de mortier (pas d'héritage : on ne peut pas retirer les stocks hérités).
- [x] **Une seule munition : HE 155** (30 obus par défaut).
- [x] Obus `prefabs/ARTY/Ammo/ARTY_Ammo_Shell_155mm_HE.et` (hérité du M821) + charge `ARTY_Warhead_Shell_HE_155.et`
      (héritée de `Warhead_Shell_HE_M821`) : 6,8 kg d'explosif (×10), 6 000 éclats, souffle 3 m, grande explosion TNT, cratère ×6.
- [x] Son : le jeu n'a pas d'obusier → départ et impact = son des charges de démolition (`SOUND_EXPLOSION`).
- [x] Vignette GM « BATTERIE 155 MM » importée et liée (`m_Image`).
- [x] Testé : puissance, son, portée et performances OK.
- [ ] Modèle propre à la batterie 155 (pour l'instant même radio + tente que le mortier).

## v0.4.0 — Dérive due au vent (erreur commune par mission) — CODÉ (à tester)
Décision (2026-12-01) : l'erreur individuelle par obus existe déjà (cercle demandé + erreur ∝ distance) ; on ajoute
**seulement une erreur commune à toute la mission, calculée à partir du vent du jeu** (pas d'aléa supplémentaire).
- [x] Dérive = vitesse du vent × temps de vol × **sensibilité au vent** de la batterie, dans le sens où souffle le vent,
      calculée au début du tir et appliquée à tous les obus de la mission (`ARTY_Mission.m_vAimPoint`).
- [x] Vent lu via `ChimeraWorld.GetTimeAndWeatherManager()` : `GetWindSpeed()` (m/s), `GetWindDirection()` (°).
      Hypothèse : direction = cap VERS lequel souffle le vent (la carte du jeu affiche +180°). Case « Inverser la direction
      du vent » dans le préfabriqué si le test montre l'inverse.
- [x] Attribut GM **« Sensibilité au vent (%) »** (0–100, défaut 50 %).
- [x] Application : « Vent : X m/s vers NE | Dérive estimée : ~Y m vers NE (corriger de … m N, … m E) ».
- [x] Marqueurs de debug : **croix bleue = cible**, **croix rouge = impact visé** (cible + dérive), par mission, visibles **60 s** après la fin du tir.
- [x] Correction de tir cohérente : même vent → même dérive → les corrections convergent sans mémoriser de décalage.
- [ ] Test : vérifier le **sens** de la dérive (régler un vent fort en GM, comparer marqueur/impacts), régler la sensibilité par défaut.

## Réaction de l'IA aux tirs — CODÉ (à tester)
Constat : l'IA ne se mettait pas à couvert. `SCR_AIDangerReaction_Explosion` ignore une explosion dont l'auteur n'est pas
une faction ennemie ; nos obus apparaissaient sans tireur → explosions considérées « amies ».
- [x] **Tireur = joueur demandeur** : `Launch(..., gunner = personnage du joueur)` + `SetInstigator` sur le projectile,
      `OnUserTriggerOverrideInstigator` pour les sous-munitions. L'IA ennemie réagit (menace ↑ : à terre / à couvert, < 100 m),
      dégâts et éliminations attribués au joueur. Missions sans demandeur (test GM) : pas de tireur (comportement d'avant).
- [ ] Test : IA ennemie qui se plaque / s'abrite sous les impacts ; vérifier qu'une IA ALLIÉE du demandeur réagit aussi
      (sinon elle ignore toujours les obus « amis » qui lui tombent dessus).
- [ ] Option écartée pour l'instant : **zone dangereuse** (`SCR_AIDangerEvent_UnsafeArea` via
      `GetGame().GetAIWorld().RequestBroadcastDangerEvent`) pour que l'IA évacue la zone pilonnée.

## Fenêtre d'attributs GM réorganisée — CODÉ (à tester)
- [x] 3 onglets (catégories maison) : **Batterie** (indicatif, pièces, stocks), **Configuration** (distances, temps, vent),
      **Debug** (marqueurs, inversion du vent) — `Configs/Editors/AttributeCategories/ARTY_Category_*.conf`.
- [x] Séparateurs titrés (Stocks, Distances, Temps, Vent) : attribut `ARTY_SeparatorEditorAttribute` + une mise en page
      sans composant par titre (`UI/layouts/ARTY/ARTY_Separator_*.layout`) — le jeu n'appelle le composant d'UI que s'il existe.
- [x] « Inverser la direction du vent » devient un attribut GM (onglet Debug), répliqué pour l'estimation côté joueur.
- [ ] Test : onglets, icônes, séparateurs (sinon repli : préfixer les noms « Distances · … »).

## v0.6.0 — Outils, lisibilité, équilibrage (demandes du 2026-12-02, après une partie)

> Codé le 2026-12-02, **à tester** dans le Workbench.

### A. Nouvelle page « Outils » dans l'application (maquette de l'utilisateur)
- [x] Accès depuis l'application (bouton « Outils » sur la page liste), bouton **Retour**.
- [x] **Position GPS** : la tablette sert de GPS → grille (10 chiffres) de la position du **porteur de la tablette**,
      mise à jour en direct.
- [x] **Calcul de position** depuis la position GPS + **azimut en millièmes OTAN** (6400 mils = 360°, 0 = Nord, sens horaire)
      + **distance (m)** → bouton **Calculer** → « Position calculée : xxxxx yyyyy ».
- [x] Bouton « Utiliser pour une demande » : **reporte la position calculée** dans la grille du formulaire, retour à la liste pour choisir la batterie.
- [x] Partie droite : **convertisseur d'angles** (unité de départ millièmes OTAN / degrés / radians → les 3 valeurs), bouton « Utiliser comme azimut ».

### B. Lisibilité de l'application
- [x] Page liste : **séparation visuelle** nette entre les batteries (trait / fond alterné / encadré par ligne).
- [x] **Icône par type de batterie** (mortier / 155 mm) sur la liste **et** sur la page détail.
      Pistes : icônes du jeu (imagesets) ou vignettes existantes (`ARTY_Battery_Preview`, `ARTY_Battery155_Preview`).

### C. Bug : historique d'une autre batterie affiché
- [x] Liste → détail batterie A (avec historique) → Retour → détail batterie B **sans** mission : le tableau affiche encore
      les missions de A. Cause : `ShowDetail` remet le cache `m_sMissionsSignature` à "", qui est aussi la signature
      d'une liste vide → pas de reconstruction. Correctif : vider les lignes et utiliser une valeur sentinelle à chaque changement de batterie.

### D. Équilibrage : sous-munitions sur le 155 mm
- [x] Retirer les **sous-munitions de la batterie de mortier** (improbable sur un mortier, et trop puissantes).
- [x] Les ajouter à la **batterie 155 mm** (obus cargo type DPICM) : stock + curseur GM (déjà générique).
      Réajuster si besoin (nombre de sous-munitions, rayon) vu la portée/le temps de vol du 155.

### F. Bug : batterie fantôme « Alpha » en 00000 00000
- [x] Le prefab ouvert dans l'éditeur du Workbench crée une copie de la batterie (position 0 0 0) qui s'inscrivait dans la liste.
      Correctif : seules les batteries du monde de jeu s'inscrivent (`EOnInit`).

### E. Messages au joueur ET au GM
- [x] Les messages de mission (reçue, acceptée/refusée, SHOT, SPLASH, fin, annulation) vont au **demandeur et aux GM**
      (joueurs ayant le Game Master), préfixés par la batterie et le demandeur pour le GM.

## v0.7.0 — Brouillage GPS et satellite (demandes du 2026-12-02)

> Statut : codé le 2026-12-02, **testé** le 2026-12-02 dans le Workbench (sans brouillage, puis avec SignalJammer
> via un projet de test). Refus satellite pas encore observé dans le journal.
> Conception : `addons/SignalCore/docs/CONCEPTION.md`.

### A. Liaison facultative (décision du 2026-12-02 : aucune dépendance)
- [x] ArtySupport **ne dépend pas** de SignalCore : `ARTY_SignalLink` cherche `SIG_JammingManager` par son nom
      (`ToType`) et appelle `GetJamming` par réflexion (`ScriptModule.Call`). Sans SignalCore ou sans brouilleur : intensité 0, rien ne change.
- [x] Vérifié en jeu : l'appel par réflexion marche (journal `SignalCore detecte` avec SignalCore, `SignalCore absent`
      sans). Le mod passerelle n'est pas nécessaire.

### B. GPS brouillé (page Outils)
- [x] Intensité GPS à la position du porteur de la tablette.
- [x] Sous le seuil (déf. 80 %) : position affichée **décalée** jusqu'à 300 m × intensité, décalage qui varie lentement.
- [x] Au-dessus : « Position GPS : pas de signal ». Le calcul de position part de la position GPS décalée.

### C. Liaison satellite des demandes de tir
- [x] La tablette joint les batteries par **satellite**, sans limite de portée.
- [x] Côté serveur, à la réception d'une demande ou d'une annulation : intensité SATELLITE à la position du demandeur ;
      au-dessus du seuil (déf. 50 %) → **refus** « Liaison satellite indisponible » (demandeur + GM).
- [x] La radio n'entre pas en jeu pour les demandes de tir.

## v0.7.1 — GPS brouillé calculé par SignalCore (demande du 2026-12-03)

> Statut : codé et testé OK le 2026-12-03 (Workbench). **Version 0.7.1 (tag)**. Nécessite SignalCore 0.2.0 pour le GPS brouillé.

- [x] La position GPS brouillée (décalage, perte du signal) est **demandée à SignalCore** (`HasGpsSignal`,
      `GetGpsPositionX/Z` par réflexion, id du joueur comme graine) : même fausse position que dans les autres mods
      et que la fenêtre de debug de SignalJammer. Calcul local supprimé.
- [x] Sans SignalCore : vraie position. SignalCore 0.1.0 (sans API GPS) : vraie position + avertissement dans le journal.
- [x] Position de la tablette = « Position GPS » de la fenêtre de debug de SignalJammer : **testé OK le 2026-12-03** (Workbench, 02485 05357 / 02485 05356).
- [x] Correctif : « Calculer » avec Azimut ou Distance vide plantait (`ToFloat` sur texte vide, « Wrong parameter value », bug présent depuis 0.6.0) → message « Azimut invalide » / « Distance invalide ». **Testé OK le 2026-12-03.**

### Liaison satellite progressive (demande du 2026-12-03)
> Codé le 2026-12-03, **à tester**. Valeurs fixées dans `ARTY_SatLink` (décision : pas d'attribut GM).

- [x] **Qualité de liaison** = 100 − brouillage SATELLITE, calculée dans **une seule fonction** (`ARTY_SatLink.GetQuality`),
      prête pour un futur test « ciel visible » (bâtiment, grotte).
- [x] **Paliers** : bonne ≥ 70 %, dégradée 40–70 %, instable 15–40 %, aucune liaison < 15 %.
- [x] **Envoi / annulation (serveur)** : dégradée = latence 2–8 s et 20 % d'échecs ; instable = latence 8–20 s et 50 % d'échecs ;
      aucune = « Impossible de communiquer avec le serveur de demandes ». Échec : « Échec de transmission, réessayez »
      (demandeur + GM). Remplace le refus à 50 % de brouillage.
- [x] **Réception (tablette)** : liste des batteries, infos et missions mises à jour au rythme de la liaison
      (0,25 s / 2–8 s / 8–20 s), mêmes taux d'échec ; « Impossible de récupérer les données depuis le serveur »,
      « Données d'il y a X s ». Le calcul local (distance, temps de vol, vent) reste immédiat.
- [x] **Bandeau du haut** sur toutes les pages : « POS » (position GPS brouillée), état des données, icône de couverture
      (4 icônes `UI/Textures/ARTY/ARTY_Sat_0..3`, générées par `_dev/tools/saticons.ps1`) teintée selon le palier, pourcentage.
- [x] Icônes importées le 2026-12-03, GUID reportés dans `ARTY_FireMissionDialog` (`SAT_ICON_*`).
- [x] **Envoi en cours** visible pendant la latence (demande du 2026-12-03) : ligne orange dans le bandeau
      « Envoi en cours : HE mortier x6 (Batterie Bravo) (7 s) », une par envoi (demandes et annulations), effacée quand le
      serveur a traité ou refusé la transmission (`ARTY_PendingTransmissions`, RPC `ARTY_RpcDo_TransmitDone`), oubliée après 40 s.
      Gardée si on ferme et rouvre la tablette.
- [x] Palier instable **testé OK le 2026-12-03** (journal Workbench : 2 échecs puis transmissions en 16,3 s et 15,2 s ; brouilleur éteint : immédiat).
- [x] Affichage **testé OK le 2026-12-03** : bandeau (icône, couleur, pourcentage, « Données d'il y a X s ») et ligne « Envoi en cours » (compteur puis effacement).
- [ ] Reste à voir en partie : paliers dégradé (40–70 %) et aucune liaison (< 15 %).

## v0.7.2 — Liaison satellite selon l'environnement (décisions du 2026-12-03)

> **Version 0.7.2 (tag) le 2026-12-03.** Statut : codé et **testé OK le 2026-12-03** (Workbench : bâtiment = pas de liaison, véhicule = bonne liaison, forêt = pertes
> ponctuelles). Envoi d'une demande depuis un bâtiment : à tester. Nécessite SignalCore 0.3.0 (sinon : brouillage seul).

- [x] `ARTY_SatLink.GetQuality(porteur)` demande (par réflexion, `GetSignalQuality`) à SignalCore la qualité SATELLITE (brouillage × visibilité du satellite fixe,
      sud, 70°), en ignorant le véhicule du porteur de la tablette : dans un bâtiment ou derrière un obstacle au sud,
      plus de liaison. Serveur (envoi) et tablette (bandeau) font le même calcul.

## Plus tard (non prioritaire)
- [ ] **Interface affichée sur la tablette en jeu** (écran de l'objet, render target) au lieu d'une fenêtre.
- [ ] Raccourci modifiable dans les options (`keyBindingMenu.conf`, modèle : `D:\dev\src\MedicalMenu`).
- [ ] Modèle de la tente de commandement à retravailler.
- [ ] Nom de batterie en texte libre (fenêtre GM dédiée) si la liste d'indicatifs ne suffit pas.
