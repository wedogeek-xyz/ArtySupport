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

## v0.3.0 — Batterie 155 mm
- [ ] `Batterie d'obusiers 155 mm` héritée de la batterie de mortier : portée ~20 km, vitesse simulée plus élevée,
      délais plus longs, moins de pièces par défaut, type « 155 mm ».
- [ ] **Une seule munition pour commencer : HE 155** (pas de fumigène / éclairant / sous-munitions sur cette batterie).
- [ ] Obus HE 155 : hérité de `Ammo_Shell_81mm_HE_M821` + charge plus forte (hériter de `Warhead_Shell_HE_M821` :
      plus d'éclats que ses 2800, rayon de souffle plus grand). Le type `HE_155` existe déjà dans le code et les attributs GM.
- [ ] Son de départ propre au 155 (plus lourd, portée d'écoute plus grande) — voir E.
- [ ] Modèle / image propres à cette batterie.

## Plus tard (non prioritaire)
- [ ] **Interface affichée sur la tablette en jeu** (écran de l'objet, render target) au lieu d'une fenêtre.
- [ ] Raccourci modifiable dans les options (`keyBindingMenu.conf`, modèle : `D:\dev\src\MedicalMenu`).
- [ ] Modèle de la tente de commandement à retravailler.
- [ ] Nom de batterie en texte libre (fenêtre GM dédiée) si la liste d'indicatifs ne suffit pas.
