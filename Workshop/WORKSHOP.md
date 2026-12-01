# Textes Workshop — ArtySupport 0.2.0

## Summary (résumé court)

FR :
Appui feu d'artillerie simulé pour le coop contre IA : posez des batteries de mortier en Game Master, demandez des missions (HE, fumigène, éclairant, sous-munitions) depuis une tablette avec Ctrl+P, suivez la file de tirs en direct.

EN :
Simulated artillery fire support for co-op vs AI: place mortar batteries as Game Master, call HE, smoke, illumination or cluster missions from a tablet with Ctrl+P and follow the fire queue live.

---

## Description

### FR

**ArtySupport** ajoute un appui feu d'artillerie simulé, pensé pour les parties en coopération contre l'IA en petit groupe. Pas de servants IA à gérer, pas de problème de portée réelle des pièces : la batterie est un poste de commandement posé sur la carte qui simule le tir, mais les obus qui tombent sont de vrais projectiles du jeu.

**Pour le Game Master**
- Posez une ou plusieurs **Batteries de mortier** (poste radio sous tente) depuis le navigateur GM.
- Réglez chaque batterie dans ses attributs : **indicatif** (Alpha, Bravo…), nombre de pièces, **portée min/max**, délais (analyse, préparation, réorganisation), stock de chaque type d'obus (ravitaillement), marqueur de debug.
- Posez des **Tablettes PC de tir** au sol pour équiper les joueurs.

**Pour les joueurs**
- Avec une tablette dans l'inventaire, appuyez sur **Ctrl+P** (ou utilisez l'action « Ouvrir le PC de tir » sur la radio de la batterie).
- **Liste des batteries** : état, stocks, portée, missions en attente. Cliquez sur **Voir**.
- **Détail** : choisissez la munition, le nombre d'obus, la dispersion et la grille (8 ou 10 chiffres), corrigez Nord/Est si besoin, puis **Demande de support**. Distance, temps de vol et densité de tir s'affichent en direct.
- Suivez vos missions dans le tableau : *En analyse*, *En attente*, *Préparation*, *En cours*, *Terminée*, *Refusée* (avec le motif). **Stop** pour annuler, **Reprendre** pour relancer ou corriger un tir.

**File de missions**
- Les demandes s'empilent (5 en attente max par batterie) et sont tirées l'une après l'autre, avec un temps d'analyse, de préparation et de réorganisation entre deux missions.
- Les obus sont réservés à l'acceptation et rendus en cas d'annulation.

**Munitions** : HE mortier, fumigène, éclairant (fusée sous parachute), sous-munitions (ouverture en l'air, rayon selon la hauteur).

**Réalisme** : dispersion = zone choisie + erreur qui augmente avec la distance ; salves selon le nombre de pièces ; temps de vol simulé ; tirs fratricides possibles.

**Aucune dépendance.** Version 0.2.0 : testée en solo / hébergement local. Retours bienvenus !

### EN

**ArtySupport** adds simulated artillery fire support, built for small-group co-op vs AI. No AI gun crews and no real gun-range headaches: the battery is a command post on the map that simulates the firing, while the rounds that land are real game projectiles.

**Game Master**
- Place one or more **Mortar batteries** (radio station in a tent) from the GM browser.
- Configure each one: **callsign**, number of guns, **min/max range**, delays (analysis, preparation, reorganization), stock per round type, debug marker.
- Place **Fire tablets** on the ground to equip players.

**Players**
- With a tablet in your inventory, press **Ctrl+P** (or use the action on the battery radio).
- **Battery list**: state, stocks, range, queued missions → **Voir** (view).
- **Detail**: pick round type, rounds, dispersion and grid, adjust N/E, then request support. Live distance, time of flight and fire density.
- Missions table with statuses (analysis, queued, preparing, firing, done, refused with reason), **Stop** and **Resume**.

**Mission queue**: up to 5 queued missions per battery, fired one after another; rounds reserved on acceptance and refunded on cancel.

**No dependencies.** Version 0.2.0: tested in single player / local host. Feedback welcome!
