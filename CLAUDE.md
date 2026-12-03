# ArtySupport — contexte pour reprendre le travail

Mod **Arma Reforger** (Enfusion / Enforce Script), projet Workbench, jeu **1.9.0.42**.
Appui feu d'artillerie **simulé** pour des parties **coop contre IA en petit groupe**. Aucune dépendance
(seulement ArmaReforger `58D0FB3206B6F859`). Versions : **0.2.0** (file de missions, interface 2 pages) et **0.3.0** (batterie 155 mm) codées et testées en Workbench. Suite : voir `ROADMAP.md`.

## Façon de travailler (préférences de l'utilisateur)
- Échanger **en français**. L'utilisateur débute en modding Workbench : le **guider pas à pas**
  (étapes numérotées, noms de menus exacts), poser les choix **de façon interactive** (outil de questions).
- **Claude écrit le code, l'utilisateur teste** dans le Workbench et renvoie captures / erreurs.
- Après chaque manip Workbench, **relire le fichier sur disque** pour vérifier ce qui a été enregistré.
- Les journaux du Workbench sont lisibles directement :
  `Documents/My Games/ArmaReforgerWorkbench/logs/<dernier dossier>/console.log` (filtrer `ARTY`).
- Test en jeu : monde GM (ex. Arland), poser les objets depuis le GM, faire apparaître son perso, **Y** pour jouer.

## Principe de conception
- Pas de vraies pièces ni de servants IA : la **batterie** est un objet posé (référence de position).
  **1 batterie = N pièces du même type** (aujourd'hui mortier ; 155 mm prévu en batterie séparée).
- Les obus sont de **vrais projectiles du jeu** apparaissant au-dessus du point d'impact, lancés vers le bas.
- Dispersion = zone choisie (disque) + erreur gaussienne ∝ distance (×3 dans l'axe du tir).
- Salves = nombre de pièces, temps de recharge entre salves, décalage aléatoire entre pièces, temps de vol simulé.
- Tirs fratricides activés. Stocks ravitaillés **uniquement par le GM**. Batterie indestructible.

## Fichiers
| Fichier | Rôle |
|---|---|
| `scripts/Game/ARTY/ARTY_FireSupportSystemComponent.c` | Batterie : stocks, portée min/max, missions (serveur), salves, sous-munitions, éclairant, annulation, marqueur debug, état répliqué (RplProp), mode test |
| `scripts/Game/ARTY/Signal/ARTY_SatLink.c` | Liaison satellite de la tablette : qualité (fonction unique), paliers, latence, échecs, messages (v0.7.1) |
| `scripts/Game/ARTY/Signal/ARTY_SignalLink.c` | Liaison **facultative** avec SignalCore (brouillage GPS / satellite) par réflexion : aucune dépendance, intensité 0 sans SignalCore |
| `scripts/Game/ARTY/ARTY_GridHelper.c` | Grille 8/10 chiffres ↔ position monde (suppose grille = coordonnées monde en m) |
| `scripts/Game/ARTY/Editor/ARTY_EditorAttributes.c` | Attributs GM : pièces, portée min/max, stock par type, marqueur debug |
| `scripts/Game/ARTY/Network/ARTY_PlayerController.c` | `modded SCR_PlayerController` : RPC client→serveur (tir, annulation), retours (hints), raccourci Ctrl+P |
| `scripts/Game/ARTY/UI/ARTY_FireMissionDialog.c` | Application « PC de tir » (`SCR_ConfigurableDialogUi`), mémorise la saisie |
| `scripts/Game/ARTY/UI/ARTY_OpenFireMissionAction.c` | Action « Ouvrir le PC de tir » sur la batterie |
| `scripts/Game/ARTY/UI/ARTY_FireTabletComponent.c` | Marque la tablette ; `HasTablet(character)` |
| `prefabs/ARTY/ARTY_Battery.et` | Batterie (GUID `3DDDC419528D9AE5`), modèle radio R-123M, RigidBody, ActionsManager, éditable GM |
| `prefabs/ARTY/ARTY_HowitzerBattery.et` | Batterie 155 mm (GUID `76242F1D37D5EB15`), copie autonome de la batterie mortier, stock HE 155 seul, son de démolition |
| `prefabs/ARTY/Ammo/ARTY_Ammo_Shell_155mm_HE.et` / `ARTY_Warhead_Shell_HE_155.et` | Obus HE 155 (`E60F43AA424E4A02`, hérité du M821) et sa charge (`B38D99CD010C961A`, ×10) |
| `prefabs/ARTY/ARTY_FireTablet.et` | Tablette (GUID `EBD4D8AA421E26E1`), héritée de `BallisticTable_US.et` |
| `Configs/ARTY/ARTY_Dialogs.conf` | Preset de la fenêtre (GUID `D56E053B62ECA054`), tag `FIRE_MISSION` |
| `UI/layouts/ARTY/ARTY_FireMissionContent.layout` | Contenu de la fenêtre (GUID `186FECA041E85FF7`) |
| `Configs/Editors/AttributeLists/ARTY_AttributeList.conf` | Liste d'attributs GM, rangée en 3 onglets (`Configs/Editors/AttributeCategories/ARTY_Category_{Battery,Config,Debug}.conf`) avec séparateurs (`UI/layouts/ARTY/ARTY_Separator_*.layout`, titre en dur, sans composant) |
| `Configs/Editors/PlaceableEntities/ARTY_PlaceableEntities.conf` | Registre GM (batterie + tablette) |
| `prefabs/Editor/Modes/EditorModeEdit.et` | Surcharge : ajoute notre registre et notre liste d'attributs |
| `Configs/System/chimeraInputCommon.conf` | Surcharge : action `ARTY_OpenFireMission` (Ctrl+P) |
| `Workshop/` | Changelog, textes Workshop, couverture |
| `_dev/tools/` | Lecteur des archives .pak du jeu + `saticons.ps1` (icônes de couverture satellite) + `genlayouts.js` (génère les 3 layouts de l'appli : `node _dev/tools/genlayouts.js UI/layouts/ARTY`, ne pas éditer les .layout à la main) |

## Savoir-faire / pièges rencontrés
- **Lire les fichiers du jeu** : les `.pak` (format PAC1, fichiers zlib) sont lisibles avec
  `node _dev/tools/pak.js <pak> list [filtre]` / `cat <chemin>` et
  `node _dev/tools/extract.js <pak> <dossier_sortie> <préfixe> [regex]`.
  Paks : `D:/SteamLibrary/steamapps/common/Arma Reforger/addons/data/*.pak` (scripts et prefabs surtout dans `data007.pak`).
  Indispensable pour copier la syntaxe exacte (layouts, configs, prefabs) et les API des scripts vanilla.
  Pour les GUID : `grep -a -o "{[0-9A-F]\{16\}}<chemin>"` dans les paks.
- **Surcharges** (`Override in 'ArtySupport'`) : le Workbench n'enregistre que les **différences**, le contenu vanilla
  reste. Les créer via le Workbench (bon GUID), puis écrire dedans. Pour un tableau de chaînes, utiliser `+{ … }`.
- **Préfabriqués écrits à la main : toujours mettre une ligne `ID "<16 hex>"`** sous la 1re ligne (sinon kick `REPLICATION / SYSTEM_FAILURE` en multijoueur : serveur et clients génèrent des ID différents).
- **Avant chaque publication**, vérifier que chaque ressource a son `.meta` : `for f in $(find . -type f ( -name "*.conf" -o -name "*.et" -o -name "*.layout" -o -name "*.edds" ) -not -path "./_dev/*"); do [ -f "$f.meta" ] || echo "SANS META: $f"; done` (le .meta de ARTY_AttributeList.conf avait disparu : attributs GM cassés dans le mod publié).
- **Modifier un .et/.conf par motif (awk/sed sur une ligne repère), jamais par numéro de ligne** : une modif précédente décale les lignes (un SoundComponent s'est retrouvé dans `additionalActions` → crash moteur à la pose).
- **Visuel + son d'une explosion = l'`ExplosionEffect` du PROJECTILE** (EffectPrefab = charge, ParticleEffect, SoundEvent). Une charge déclenchée seule ne fait que les dégâts : pour un vrai effet, solution retenue : charge M67 déclenchée à 0,8 m (dégâts) + particule et `SOUND_EXPLOSION` diffusés à tous (`DetonateSubmunition`). Un projectile maison (M406 + charge M67, `Trigger Offset 0 0 -0.8`) faisait très peu de dégâts (décalage probablement vers le sol) : abandonné et supprimé.
- **Une charge (`Warhead_…`) qu'on fait apparaître n'explose pas** : appeler `BaseTriggerComponent.OnUserTrigger(entité)` juste après (comme `SCR_ExplosionGenerator`). Voir `SpawnAndDetonate`.
- **Un `SoundComponent` exige un `SignalsManagerComponent` sur la même entité** (sinon crash moteur à la création, « Access violation » dans SpawnEntityResource).
- **Batterie : `RplComponent` en `Streamable Disabled`** pour qu'elle existe chez tous les clients (sinon liste vide sur serveur dédié quand on est loin).
- **Nouveaux fichiers** écrits à la main : le Workbench les enregistre (`.meta` avec GUID) à l'ouverture ;
  lire le GUID dans le `.meta` puis compléter les références `{GUID}chemin`.
- **Ne pas enregistrer un préfabriqué dans le Workbench avant d'avoir compilé (F7)** les nouvelles classes :
  il supprime ce qu'il ne connaît pas (c'est arrivé à `additionalActions`). Utiliser *Revert Changes* pour relire le disque.
- Action utilisateur invisible = maillage sans collision interactive (palette) → utiliser un modèle interactif.
- Plusieurs attributs GM de la même classe : surcharger `BoolAllowDuplicate()` → true.
- Les enums s'écrivent par **nom** dans les .et/.conf (`m_eType SMOKE`).
- Plugin « In-game Editor > Update Selected Editable Prefabs » plante (NULL `infoCurrent`) : ajouter
  `SCR_EditableEntityComponent` à la main (Flags PLACEABLE, UI Info `SCR_EditableEntityUIInfo`).
- **Raccourci clavier** : toutes les lettres sont prises par le jeu. Méthode qui marche (comme MedicalMenu,
  `D:\dev\src\MedicalMenu`) : action `InputSourceSum > InputSourceCombo (FilterPreset "select")` ajoutée à
  `CharacterGeneralContext` via `ActionRefs +{ }`. Un contexte séparé laissait passer la touche seule (P = menu de groupe).
  Redémarrer le Workbench après un changement de touches.
- Éclairant : l'obus M853A1 lancé par script ne déclenche pas sa fusée → on fait apparaître directement
  `FlareEffect_81mm_M853A1_White.et` à 75 m (300 m n'éclairait pas le sol).
- Sous-munitions : effet d'ouverture `Warhead_Grenade_M67`, sous-munitions `Ammo_Grenade_HE_M406` lâchées de 20 m.
- **Mod facultatif sans dépendance** : ne jamais citer une classe d'un autre mod (sinon plus de compilation sans lui).
  `"NomClasse".ToType()` (null si absent) → `Spawn()` → `GetGame().GetScriptModule().Call(inst, "Methode", false, ret, args…)`.
- Réseau : le client passe par **son** `SCR_PlayerController` (RPC `RplRcver.Server`), le serveur répond en
  `RplRcver.Owner`. En hôte/solo on appelle directement (pas de RPC vers soi-même).
- Boîte de dialogue : `SCR_ConfigurableDialogUi.CreateFromPreset(conf, tag, instance)` ; contenu chargé dans
  `ContentLayoutContainer` ; widgets via `SCR_EditBoxComponent.GetEditBoxComponent(nom, root)` /
  `SCR_ComboBoxComponent.GetComboBoxComponent(...)`.
