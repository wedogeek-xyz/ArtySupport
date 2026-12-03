# ArtySupport

![ArtySupport](Workshop/cover.png)

**FR** — Appui feu d'artillerie simulé pour **Arma Reforger**, pensé pour le coop contre l'IA : posez des batteries en
Game Master, demandez des missions depuis une tablette (**Ctrl+P**) et suivez la file de tirs en direct.

**EN** — Simulated artillery fire support for **Arma Reforger** co-op vs AI: place batteries as Game Master, call
missions from a tablet (**Ctrl+P**) and follow the fire queue live.

Version **0.7.2** · Aucune dépendance / no dependency · [Changelog](Workshop/CHANGELOG.md) · [Roadmap](ROADMAP.md)

| | |
|---|---|
| ![Liste des batteries](Workshop/screenshots/01_liste_batteries.png) | ![Détail et file de missions](Workshop/screenshots/02_detail_file_missions.png) |
| ![Attributs GM](Workshop/screenshots/04_gm_onglet_batterie.png) | ![Refus hors portée](Workshop/screenshots/03_detail_refus_portee.png) |

---

## Français

Pas de servants IA ni de problème de portée réelle des pièces : la batterie est un poste de commandement qui simule le
tir, mais les obus qui tombent sont de vrais projectiles du jeu.

### Game Master
- **Batterie de mortier** et **batterie 155 mm** posables depuis le navigateur GM.
- Attributs en onglets : **indicatif** (Alpha → Zulu), nombre de pièces, **portée min/max**, délais (analyse, préparation,
  réorganisation), stocks d'obus, sensibilité au vent, marqueur de debug.
- **Tablettes PC de tir** à poser pour équiper les joueurs.

### Joueurs
- Tablette dans l'inventaire → **Ctrl+P** (ou action sur la radio de la batterie).
- Liste des batteries (état, stocks, portée, missions), page détail : munition, nombre d'obus, dispersion, grille 8 ou
  10 chiffres, correction Nord/Est. Distance, temps de vol et densité de tir en direct.
- Suivi des missions : *En analyse*, *En attente*, *Préparation*, *En cours*, *Terminée*, *Refusée* (avec motif) ;
  **Stop** et **Reprendre**. Page **Outils**.

### Tir
- **Munitions** : HE mortier, fumigène, éclairant (fusée sous parachute), sous-munitions (155 mm), HE 155.
- **File de missions** : 5 en attente max par batterie ; obus réservés à l'acceptation, rendus à l'annulation.
- **Réalisme** : dispersion = zone choisie + erreur selon la distance, salves selon le nombre de pièces, temps de vol
  simulé, **dérive due au vent**, sons de départ, tirs fratricides possibles. L'IA réagit (le demandeur est le tireur).

### Brouillage et liaison satellite (facultatif)
Avec [SignalCore](https://github.com/wedogeek-xyz/SignalCore) et [SignalJammer](https://github.com/wedogeek-xyz/SignalJammer)
(sans eux, rien ne change) :
- GPS brouillé : position faussée ou absente sur la tablette.
- **Liaison satellite progressive** : qualité = brouillage × visibilité du satellite (sud, 70°). Dans un bâtiment, sous un
  pont ou derrière une crête la liaison est coupée ou dégradée ; en forêt, le feuillage la dégrade ; dans un véhicule
  elle reste bonne. Données reçues au rythme de la liaison, envoi des demandes retardé ou refusé.

### Installation
- Joueurs et serveurs : abonnement sur le **Workshop** (ArtySupport).
- Développement : cloner ce dépôt dans `Documents/My Games/ArmaReforgerWorkbench/addons/` et ouvrir `addon.gproj`
  dans le Workbench. Monde de test : `testArty.ent`.

---

## English

No AI gun crews and no real gun-range headaches: the battery is a command post that simulates firing, while the rounds
that land are real game projectiles.

### Game Master
- **Mortar battery** and **155 mm battery** placeable from the GM browser.
- Tabbed attributes: **callsign**, number of guns, **min/max range**, delays, round stocks, wind sensitivity, debug marker.
- **Fire tablets** to equip players.

### Players
- Tablet in inventory → **Ctrl+P** (or the action on the battery radio).
- Battery list and detail page: round type, count, dispersion, 8/10-digit grid, N/E adjustment; live distance, time of
  flight and fire density.
- Mission tracking with statuses (analysis, queued, preparing, firing, done, refused with reason), **Stop** and **Resume**.

### Firing
- **Rounds**: mortar HE, smoke, illumination, cluster (155 mm), HE 155.
- **Queue**: up to 5 queued missions per battery; rounds reserved on acceptance, refunded on cancel.
- **Realism**: dispersion grows with distance, salvos per gun, simulated time of flight, **wind drift**, firing sounds,
  friendly fire possible. AI reacts (the requester is the instigator).

### Jamming and satellite link (optional)
With [SignalCore](https://github.com/wedogeek-xyz/SignalCore) and [SignalJammer](https://github.com/wedogeek-xyz/SignalJammer)
(nothing changes without them): jammed GPS, and a **progressive satellite link** combining jamming and satellite
visibility (buildings, bridges, ridges and foliage degrade it; vehicles keep it).

### Install
- Players and servers: subscribe on the **Workshop** (ArtySupport).
- Development: clone into `Documents/My Games/ArmaReforgerWorkbench/addons/` and open `addon.gproj` in Workbench.
  Test world: `testArty.ent`.
