# Changelog — ArtySupport

## 0.7.2 — 2026-12-03 « Liaison satellite selon l'environnement »

Toujours sans dépendance. Obstacles pris en compte avec **SignalCore 0.3.0** (SignalCore plus ancien : brouillage seul).

### Ajouté (FR)
- **La liaison satellite dépend de l'endroit où vous êtes** : satellite fixe au sud, à 70°. Dans un bâtiment, sous un
  pont, contre un mur au sud ou derrière une crête, la liaison est coupée ou dégradée ; en forêt, le feuillage la dégrade.
  Dans un véhicule, la liaison reste bonne (antenne sur le toit). Le bandeau de la tablette et l'envoi des demandes
  (serveur) font le même calcul.

### Added (EN)
- **The satellite link depends on where you stand**: fixed satellite due south, 70° up. Inside a building, under a
  bridge, against a south wall or behind a ridge, the link is cut or degraded; in a forest, foliage degrades it.
  Inside a vehicle the link stays good (roof antenna). The tablet top bar and request sending (server) use the same calculation.

## 0.7.1 — 2026-12-03 « Liaison satellite »

Toujours sans dépendance. Brouillage GPS / satellite avec **SignalCore 0.2.0** (SignalCore 0.1.0 : GPS non brouillé).

### Ajouté (FR)
- **Liaison satellite progressive** (qualité = 100 − brouillage satellite) au lieu d'un refus franc à 50 % :
  - bonne (≥ 70 %) : tout est immédiat ;
  - dégradée (40–70 %) : demandes et annulations arrivent après 2 à 8 s, 20 % d'échecs (« Échec de transmission, réessayez ») ;
  - instable (15–40 %) : 8 à 20 s, un envoi sur deux échoue ;
  - aucune (< 15 %) : « Impossible de communiquer avec le serveur de demandes ».
  Le serveur décide ; demandeur et Game Masters sont prévenus des échecs.
- **Données des batteries reçues par satellite** : liste, infos et missions mises à jour au rythme de la liaison,
  « Données d'il y a X s », « Impossible de récupérer les données depuis le serveur ». Les calculs de la tablette
  (distance, temps de vol, vent, Outils) restent immédiats.
- **Bandeau du haut** sur toutes les pages : position GPS (« POS »), état des données, icône de couverture
  (0 à 3 ondes, couleur selon la qualité) et pourcentage.
- **« Envoi en cours »** dans le bandeau, avec le temps écoulé, jusqu'à ce que le serveur ait traité ou refusé l'envoi.

### Modifié (FR)
- La position GPS brouillée est **calculée par SignalCore** : même fausse position que dans les autres mods.

### Corrigé (FR)
- Page Outils : **« Calculer » avec Azimut ou Distance vide plantait** (erreur de script) ; affiche maintenant
  « Azimut invalide » ou « Distance invalide ».

### Added (EN)
- **Progressive satellite link** (quality = 100 − satellite jamming) instead of a hard refusal at 50 %:
  good (≥ 70 %) instant; degraded (40–70 %) requests and cancellations arrive after 2–8 s, 20 % failures;
  unstable (15–40 %) 8–20 s, half of them fail; none (< 15 %) "cannot reach the request server".
  The server decides; the requester and Game Masters are told about failures.
- **Battery data received by satellite**: list, info and missions update at the link's pace ("data from X s ago",
  "cannot fetch data from the server"). Tablet-side calculations stay instant.
- **Top bar** on every page: GPS position, data state, coverage icon (0–3 waves, coloured by quality) and percentage.
- **"Sending"** line in the top bar with the elapsed time, until the server has processed or refused it.

### Changed (EN)
- The jammed GPS position is **computed by SignalCore**: same fake position as in other mods.

### Fixed (EN)
- Tools page: **"Calculate" with an empty Azimuth or Distance crashed** (script error); now shows "invalid azimuth" / "invalid distance".

## 0.7.0 — 2026-12-02 « Brouillage GPS et satellite »

### Ajouté (FR)
- **Compatibilité facultative avec SignalCore / SignalJammer** (aucune dépendance : sans ces mods, rien ne change) :
  - **GPS brouillé** (page Outils) : la position affichée dérive jusqu'à 300 m selon l'intensité du brouillage,
    puis « pas de signal » au-delà de 80 % ; le calcul de position part de la position brouillée ;
  - **Liaison satellite brouillée** : au-delà de 50 %, les demandes de tir et les annulations sont refusées
    (« liaison satellite indisponible », message au demandeur et aux Game Masters).

### Added (EN)
- **Optional SignalCore / SignalJammer support** (no dependency: nothing changes without them):
  jammed GPS drifts up to 300 m, then shows "no signal" above 80 %; a jammed satellite link (above 50 %) refuses
  fire requests and cancellations (the requester and Game Masters are told).

## 0.6.0 — 2026-12-02 « Outils, lisibilité, équilibrage »

### Ajouté (FR)
- **Page « Outils »** dans l'application (bouton **Outils** sur la liste des batteries) :
  - **Position GPS** du porteur de la tablette (grille 10 chiffres + altitude), en direct ;
  - **Calcul de position** depuis la position GPS, un **azimut en millièmes OTAN** (6400 = 360°, 0 = Nord) et une **distance** ;
    bouton **« Utiliser pour une demande »** qui reporte la grille calculée dans le formulaire de demande ;
  - **Convertisseur d'angles** millièmes OTAN ↔ degrés ↔ radians, bouton **« Utiliser comme azimut »**.
- **Icône du type de batterie** (mortier / 155 mm) sur la liste et sur la page détail.
- Les messages de mission sont envoyés au **demandeur et à tous les Game Masters** (avec le nom du demandeur).

### Modifié (FR)
- Liste des batteries : **trait de séparation** entre les batteries.
- **Équilibrage** : les obus à sous-munitions passent de la batterie de mortier à la **batterie 155 mm** (10 par défaut).

### Corrigé (FR)
- Après avoir consulté une batterie avec historique, une autre batterie affichait cet historique.
- Batterie fantôme « Alpha » en 00000 00000 dans la liste (copie d'aperçu du préfabriqué ouvert dans le Workbench).

### Added / Changed / Fixed (EN)
- New **Tools** page: GPS position of the tablet holder, position from azimuth (NATO mils) + distance with "use for a request",
  angle converter (mils / degrees / radians).
- Battery **type icon** in the list and detail pages, separator lines between batteries.
- Mission messages sent to the requester **and all Game Masters**.
- Cluster rounds moved from the mortar battery to the **155 mm battery**.
- Fixed: mission history of another battery shown; phantom battery at 00000 00000.

## 0.5.0 — 2026-12-01 « Attributs GM en onglets, réaction de l'IA »

### Modifié (FR)
- **Fenêtre d'attributs GM de la batterie réorganisée en 3 onglets** :
  - **Batterie** : indicatif, pièces, stocks ;
  - **Configuration** : distances (portée min/max), temps (analyse, préparation, réorganisation), vent (sensibilité) ;
  - **Debug** : marqueurs de debug, inversion de la direction du vent.
  Séparateurs titrés (Stocks, Distances, Temps, Vent) et libellés raccourcis.
- **« Inverser la direction du vent »** devient réglable en GM (avant : seulement dans le préfabriqué).
- **Réaction de l'IA** : les obus et sous-munitions ont maintenant pour tireur le joueur qui a demandé la mission.
  L'IA ennemie reconnaît les explosions comme ennemies (elle les ignorait) et les dégâts sont attribués au joueur.

### Changed (EN)
- Battery GM attributes split into **3 tabs** (Battery, Configuration, Debug) with titled separators; wind direction inversion
  is now a GM attribute.
- Rounds now have the requesting player as shooter: enemy AI reacts to the explosions, damage is credited to the player.

### Limites connues / Known limitations
- Réaction de l'IA à confirmer en jeu (mise à couvert sous les impacts).

## 0.4.0 — 2026-12-01 « Dérive due au vent »

### Ajouté (FR)
- **Dérive due au vent du jeu** : chaque mission subit un décalage commun = vitesse du vent × temps de vol × sensibilité,
  dans le sens où souffle le vent (en plus de l'erreur propre à chaque obus). Même vent → même dérive : la correction de tir converge.
- Attribut GM **« Sensibilité au vent (%) »** par batterie (0 = pas de dérive, défaut 50 %).
- Application : affichage du **vent** et de la **dérive estimée**, avec la correction Nord/Est à appliquer.
- Marqueur de debug : **croix bleue sur la cible**, **croix rouge sur l'impact visé**, par mission, visibles **60 s** après la fin du tir.

### Added (EN)
- **In-game wind drift** applied to each mission (wind speed × time of flight × sensitivity), GM **wind sensitivity** slider,
  wind and estimated drift shown in the app, debug markers for target (blue) and aimed impact (red) kept 60 s.

### Limites connues / Known limitations
- Sens de la dérive à confirmer en jeu (case « Inverser la direction du vent » dans le préfabriqué si besoin).

## 0.3.0 — 2026-12-01 « Batterie 155 mm »

### Ajouté (FR)
- **Batterie 155 mm** posable en Game Master (avec sa propre vignette) :
  - une seule munition pour l'instant : **obus HE 155** (30 par défaut, ravitaillement GM) ;
  - portée **2 000 à 20 000 m**, temps de vol simulé plus long (≈50 s à 20 km), salves toutes les 12 s ;
  - délais plus longs que le mortier (analyse 8 s, préparation 15 s, réorganisation 15 à 25 s), tous réglables en GM ;
  - indicatif, pièces, portée, délais, stock et marqueur de debug réglables comme pour la batterie de mortier.
- **Obus HE 155** : charge d'environ 6,8 kg d'explosif (10 fois l'obus de mortier), 6 000 éclats, grande explosion, gros cratère.
- **Son** lourd au départ et à l'impact (le jeu ne contient pas d'obusier : son de charge de démolition).

### Added (EN)
- **155 mm battery** (GM-placeable, own thumbnail): **HE 155 only** for now, range 2,000–20,000 m, longer time of flight
  and delays, all GM-configurable like the mortar battery.
- **HE 155 shell**: ~6.8 kg explosive charge, 6,000 fragments, large explosion and crater; heavy firing/impact sound.

### Limites connues / Known limitations
- La batterie 155 mm utilise pour l'instant le même modèle (radio sous tente) que la batterie de mortier.
- Test à 2 joueurs / serveur dédié de la v0.2.0 à refaire après republication.

## 0.2.0 — 2026-11-30 « Batterie de mortier, file de missions, nouvelle interface »

### Ajouté (FR)
- **File de missions** par batterie : on peut empiler des demandes même pendant un tir, elles sont exécutées l'une après l'autre.
  - Chaque demande a un **numéro** (#1, #2…) et passe par : *En analyse* (≈5 s) → *En attente* (obus réservés) ou *Refusée* (motif)
    → *Préparation* (≈6 s) → *En cours* → *Terminée*, puis la batterie se **réorganise** (5 à 10 s) avant la mission suivante.
  - **5 missions en attente** maximum par batterie ; **historique des 20 dernières** missions.
  - **Stop** sur n'importe quelle mission en analyse, en attente ou en cours (tout porteur de tablette) : les obus non tirés sont rendus au stock.
- **Nouvelle interface « ArtySupportApps »** à deux pages :
  - **Liste des batteries** : nom, type, pièces, position, stocks, portée, état (Disponible / Mission en cours / En réorganisation), missions en attente, bouton **Voir**.
  - **Détail d'une batterie** : formulaire de demande (munition, nombre, dispersion, grille, correction N/E, hauteur d'ouverture seulement pour sous-munitions/éclairant),
    infos en direct (distance, temps de vol, **densité de tir**, alerte hors de portée), **tableau des missions** avec statuts en couleur, **Stop** et **Reprendre**.
  - La fenêtre reste ouverte après une demande pour suivre la mission.
- **Indicatif de batterie** (Alpha → Zulu) choisi en GM ; le premier indicatif libre est attribué automatiquement à la pose.
- **Portée minimale / maximale** réglables en GM, par batterie, quelle que soit la munition.
- **Délais réglables en GM** : analyse, préparation, réorganisation min/max.
- **Images** de la batterie et de la tablette dans le navigateur du Game Master.
- **Son des départs** : chaque pièce fait entendre le coup de départ du mortier M252 depuis la position de la batterie,
  pour tous les joueurs (délai du son avec la distance géré par le moteur).

### Modifié (FR)
- **Sous-munitions beaucoup plus efficaces** : charges à fragmentation de grenade M67 (400 éclats) qui explosent à 0,8 m du sol
  après un temps de chute réaliste, au lieu de grenades 40 mm qui explosaient au contact (la moitié des éclats partait dans le sol).
  Explosion d'ouverture en l'air et explosions des sous-munitions visibles et audibles par tous.
- La batterie s'appelle désormais **« Batterie de mortier »** (préparation de la future batterie 155 mm) et affiche un **type**.
- Modèle : poste radio sous une **tente de commandement**.
- Messages préfixés par le numéro de mission (« #3 Mission ACCEPTÉE - position 2 dans la file »).
- La portée n'est plus définie par munition mais par batterie.

### Added (EN)
- Per-battery **mission queue** (analysis → queued with reserved rounds / refused → preparing → firing → done, then reorganization),
  mission IDs, max 5 queued, 20-mission history, **Stop** any active mission (unfired rounds refunded).
- New two-page **ArtySupportApps** UI: battery list (state, stocks, range, position) and battery detail (request form with live
  distance / time of flight / fire density, missions table with colored statuses, Stop and Resume).
- GM-selectable battery **callsign** (auto-assigned), GM **min/max range**, GM **delays**, GM browser **thumbnails**.

- Battery **firing sound** (M252 shot) heard by everyone from the battery position.

### Changed (EN)
- Battery renamed **"Mortar battery"** with a battery type; radio station now inside a **command tent**; range is per battery.
- **Much stronger cluster rounds**: M67 fragmentation charges detonating 0.8 m above ground, with visible/audible explosions.

### Corrigé / Fixed
- Multijoueur : renvoi `REPLICATION / SYSTEM_FAILURE` en posant la tablette (identifiant d'entité manquant).
- Serveur dédié : liste des batteries vide quand on est loin de la batterie (streaming réseau désactivé pour la batterie).
- Mod publié : attributs GM de la batterie inopérants (fichier d'enregistrement de la liste d'attributs manquant).
- Multiplayer kick when placing the tablet; empty battery list on dedicated servers when far away; GM attributes missing in the published mod.

### Limites connues / Known limitations
- Testé en solo / hébergement local dans le Workbench ; **test à 2 joueurs / serveur dédié à faire**.
- Conversion grille → position vérifiée sur Everon et Arland.
- Pas encore de batterie 155 mm (prévue en 0.3.0).

## 0.1.0 — 2026-11-30 (première version / first release)

### Ajouté (FR)
- **Batterie d'artillerie simulée** posable depuis le Game Master (poste radio R-123M). Une batterie = N pièces du même type.
- **Attributs GM** de la batterie : nombre de pièces, portée minimale et maximale, stock par type d'obus, marqueur de debug.
- **4 types d'obus** : HE mortier (M821), fumigène (M819), éclairant (fusée sous parachute) et obus à sous-munitions (ouverture en l'air, rayon calculé depuis la hauteur d'ouverture).
- **Tir réaliste** : vrais projectiles du jeu, dispersion = zone choisie + erreur proportionnelle à la distance (ellipse dans l'axe du tir), salves selon le nombre de pièces, décalage aléatoire entre les pièces, temps de vol simulé.
- **Application « PC de tir »** : choix de la batterie et de la munition, grille 8/10 chiffres, correction Nord/Est, nombre d'obus, rayon de zone, hauteur d'ouverture, récapitulatif des stocks, distance / portée / temps de vol en direct.
- **Messages de mission** : SHOT (temps de vol), SPLASH, fin de mission, refus motivés (stock, portée, batterie occupée).
- **Annulation de mission** : les obus non tirés sont rendus au stock.
- **Tablette PC de tir** (objet d'inventaire, posable en GM) : **Ctrl+P** ouvre l'application si la tablette est dans l'inventaire. L'action « Ouvrir le PC de tir » est aussi disponible sur la batterie.
- **Mémorisation de la saisie** entre deux ouvertures (correction de tir facilitée).
- **Marqueur de debug** (option GM) : croix rouge sur la carte à la cible, avec grille et durée estimée.
- Stocks, pièces et portées **synchronisés** pour tous les joueurs.

### Added (EN)
- GM-placeable simulated artillery battery (R-123M radio station). One battery = N guns of the same type.
- GM attributes: number of guns, min/max range, stock per round type, debug marker.
- 4 round types: mortar HE (M821), smoke (M819), illumination (parachute flare), cluster (airburst, radius derived from burst height).
- Real game projectiles, dispersion = chosen area + range-based error, salvos by number of guns, staggered guns, simulated time of flight.
- "Fire Direction" app: battery/round selection, 8/10-digit grid, N/E correction, rounds, area radius, burst height, live stock/range/time-of-flight info.
- Mission feedback (SHOT / SPLASH / end), mission cancel with refund of unfired rounds.
- Fire tablet item (GM-placeable): Ctrl+P opens the app when carried. Action on the battery as well.
- Inputs remembered between uses, debug map marker, replicated state.

### Limites connues / Known limitations
- Testé en solo / hébergement local dans le Workbench ; serveur dédié pas encore testé.
- La conversion grille → position suppose que la grille de la carte correspond aux coordonnées du monde (à vérifier carte par carte avec le marqueur de debug).
- Pas encore de batterie 155 mm.
