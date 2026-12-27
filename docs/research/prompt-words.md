# The VR control in every prompt and tip (weapon.txt "controlwords")

A player in VR has no keyboard: "1", "C", "LCTRL" or "RMB" on the screen mean nothing to them. With `controlwords 1` every prompt and tip of the campaign
names the control that does it where the player is. It works on top of `gripprompts` (docs/research/grip-prompts.md): its GRIP and TRIGGER stand where they
are right, on with it whatever `gripprompts` says, and one table (`controlwords.h`, `ControlAt`) says the rest. Off by default (`kOnByDefault`): not seen
in the running game yet. `controlwords 0` gives the game's own keys back from the next prompt; `controlwords 2` says in the log each prompt it leaves alone
too.

The lists below are the campaign's whole: every prompt entity and every tip of the levels' own data (2026-12-21, read from the game's files), with the
English text of the game's own text table. The co-op missions' are left out.

- **The action decides, not the letter.** A key moved in the options, or taken away, gives the same word: what is asked is the prompt's action, and the
  game's name for the key is only ever replaced, never read.
- **The place decides which control.** On foot, the jet's back seat, its pod seat, the tank, a mounted gun by the hands, any other seat. The mod's own code
  is the source of each: `input.cpp`, `stance.h`, `ejectkey.h`, `jetseat.h` (`RouteButtons`, `WeaponKeyOf`), `tankseat.h` (`RouteButtons`), `mountgun.h`.
- **No sentence of the campaign has a key in it.** The key is always the box beside it. Three loading hints name a control in words: at the end.
- **There is no left-handed setting** in the mod, so no words for one. TRIGGER on foot is the trigger of whichever hand holds the gun.
- **The weapons of the jet are on the LEFT stick** (flicked left, right, down: 1, 2, 3), not the right one, which looks round or aims the pod.

## The prompts in the world

The box stands between HOLD or PRESS and the sentence. "Key today" is the default binding's; "(pad)" is a pad's own action (the levels have most of these twice, a pad's and a keyboard's; its key, if it has one, wasn't read).

| Mission (level file) | String id | The sentence | Key today | Where he is | What does it there | The box |
|---|---|---|---|---|---|---|
| Swordbreaker's school, Uprising's alley (Gameplay/Prefabs/KickDoor) | (none) | (none: a door to kick in) | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Bridge_LOG) | ID_H_INT_SP_BANK_TO_CLIMB | TO CLIMB | PRESS SPACE | on foot | the right stick's click | PRESS **RIGHT STICK CLICK** |
| Operation Guillotine (SP_Bank/Convoy_LOG) | ID_H_INT_SP_BANK_GET_IN | GET IN | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/House_LOG) | ID_H_INT_SP_BANK_BREACH | BREACH | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Intro_LOG) | ID_H_INT_SP_BANK_MOUNT_MORTAR | MOUNT MORTAR | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Intro_LOG) | ID_H_INT_SP_BANK_CLIMB_OVER | CLIMB OVER | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Prefabs/Logic/BlockedDoor01) | ID_H_INT_SP_BANK_BREACH | BREACH | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Prefabs/Logic/BreachDoor01) | ID_H_INT_SP_BANK_BREACH | BREACH | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Prefabs/anim/RapellScene2) | ID_H_INT_SP_BANK_TO_RAPPEL | TO RAPPEL | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Prefabs/anim/VaultScene) | ID_H_INT_SP_BANK_HELP_LIFT_THE_LID | HELP LIFT THE LID | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Ride_LOG) | ID_H_INT_SP_BANK_ENTER_VEHICLE | ENTER VEHICLE | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Guillotine (SP_Bank/Tank_LOG) | ID_H_INT_SP_BANK_JUMP_IN_WINDOW | JUMP IN WINDOW | PRESS SPACE | on foot | the right stick's click | PRESS **RIGHT STICK CLICK** |
| Operation Guillotine (SP_Bank/Tank_LOG) | ID_H_INT_SP_BANK_CLIMB_OVER | CLIMB OVER | PRESS SPACE | on foot | the right stick's click | PRESS **RIGHT STICK CLICK** |
| Operation Swordbreaker (SP_Earthquake/CellarLogic) | ID_H_INT_SP_EARTHQUAKE_TO_PRONE | TO PRONE | HOLD (pad) | on foot | the right stick down, held 0.45 s | HOLD **RIGHT STICK DOWN** |
| Operation Swordbreaker (SP_Earthquake/CellarLogic) | ID_H_INT_SP_EARTHQUAKE_TO_PRONE | TO PRONE | PRESS Z | on foot | the right stick down, held 0.45 s | HOLD **RIGHT STICK DOWN** |
| Operation Swordbreaker (SP_Earthquake/CellarLogic) | (none) | (none) | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Swordbreaker (SP_Earthquake/MeatMarketLogic) | ID_H_INT_SP_BANK_BREACH | BREACH | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Operation Swordbreaker (SP_Earthquake/RooftopSniperLogic) | ID_H_INT_SP_EARTHQUAKE_TO_PRONE | TO PRONE | PRESS Z | on foot | the right stick down, held 0.45 s | HOLD **RIGHT STICK DOWN** |
| Operation Swordbreaker (SP_Earthquake/RooftopSniperLogic) | ID_H_INT_SP_EARTHQUAKE_TO_PRONE | TO PRONE | HOLD (pad) | on foot | the right stick down, held 0.45 s | HOLD **RIGHT STICK DOWN** |
| Operation Swordbreaker (SP_Earthquake/RooftopSniperLogic) | ID_H_INT_SP_EARTHQUAKE_EQUIP_RPG | EQUIP RPG | PRESS R | on foot | a free hand's grip | PRESS **GRIP** |
| Uprising (SP_Earthquake2/Bazaar_LOG) | ID_H_INT_SP_EARTHQUAKE2_OPEN | OPEN | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Uprising (SP_Earthquake2/Bazaar_LOG) | ID_H_INT_SP_EARTHQUAKE2_STAB | STAB | PRESS LMB | on foot | the trigger of the hand with the gun | PRESS **TRIGGER** |
| Uprising (SP_Earthquake2/MeatMarket_LOG) | ID_H_INT_SP_EARTHQUAKE2_CROUCH | TO CROUCH | HOLD LCTRL | on foot | the right stick flicked down | PRESS **RIGHT STICK DOWN** |
| Uprising (SP_Earthquake2/MeatMarket_LOG) | ID_H_INT_SP_EARTHQUAKE2_TO_PRONE | TO PRONE | PRESS Z | on foot | the right stick down, held 0.45 s | HOLD **RIGHT STICK DOWN** |
| Uprising (SP_Earthquake2/MeatMarket_LOG) | ID_H_INT_SP_EARTHQUAKE2_CROUCH | TO CROUCH | PRESS (pad) | on foot | the right stick flicked down | PRESS **RIGHT STICK DOWN** |
| Uprising (SP_Earthquake2/MeatMarket_LOG) | ID_H_INT_SP_EARTHQUAKE2_TO_PRONE | TO PRONE | HOLD (pad) | on foot | the right stick down, held 0.45 s | HOLD **RIGHT STICK DOWN** |
| Uprising (SP_Earthquake2/Prefabs/Logic/BreachDoorSchool) | ID_H_INT_SP_BANK_BREACH | BREACH | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Uprising (SP_Earthquake2/Prefabs/Logic/PushObject_1p) | ID_H_INT_SP_EARTHQUAKE2_PUSH | PUSH | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Uprising (SP_Earthquake2/School_LOG) | ID_H_INT_SP_EARTHQUAKE2_OPEN | OPEN | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Uprising (SP_Earthquake2/StagingArea_LOG) | ID_H_INT_SP_EARTHQUAKE2_ENTER_GUNNER_SEAT | ENTER GUNNER SEAT | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| The Great Destroyer (SP_Finale/Escape_LOG) | ID_H_INT_SP_FINALE_JUMP_OUT_OF_WINDOW | JUMP OUT OF WINDOW | PRESS SPACE | on foot | the right stick's click | PRESS **RIGHT STICK CLICK** |
| The Great Destroyer (SP_Finale/Prefabs/anim/SolomonEncounteronTrain) | ID_H_INT_SP_FINALE_OPEN | OPEN | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| The Great Destroyer (SP_Finale/TrainRide_LOG) | ID_H_INT_SP_FINALE_CLIMB_OUT | CLIMB OUT | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| The Great Destroyer (SP_Finale/TrainRide_LOG) | ID_H_INT_SP_FINALE_CROUCH | PRESS TO CROUCH | PRESS LCTRL | on foot | the right stick flicked down | PRESS **RIGHT STICK DOWN** |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_MES_SP_JET_SELECT_HARM_MISSILES_WEAPON1 | TO SELECT HARM MISSILES | PRESS E | the jet, pod seat | Y | PRESS **Y** |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_MES_SP_JET_SELECT_HARM_MISSILES_WEAPON1 | TO SELECT HARM MISSILES | PRESS 1 | the jet, pod seat | the left stick flicked left | PRESS **LEFT STICK LEFT** |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_MES_SP_JET_SELECT_JDAMS_WEAPON2 | TO SELECT F-18 JDAM BOMB GUIDANCE | PRESS 2 | the jet, pod seat | the left stick flicked right | PRESS **LEFT STICK RIGHT** |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_INT_SP_JET_TO_CALL_IN_THE_A10_THUNDERBOLT | TO CALL IN THE A-10 THUNDERBOLT | PRESS 3 | the jet, pod seat | the left stick flicked down | PRESS **LEFT STICK DOWN** |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_INT_SP_JET_TO_TOGGLE_INFRARED | TO TOGGLE INFRARED | PRESS C | the jet, pod seat | the left stick's click | PRESS **LEFT STICK CLICK** |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_MES_SP_JET_KEEP_CROSSHAIR_OVER_TARGET | KEEP CROSSHAIR OVER TARGET | PRESS none | the jet, pod seat | no box | no box |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_MES_SP_JET_MARK_GUNRUN_STRIKE_POSITION | MARK GUNRUN STRIKE POSITION | PRESS LMB | the jet, pod seat | the right trigger | PRESS **RIGHT TRIGGER** |
| Going Hunting (SP_Jet/HighwayOfDeath_Gameplay) | ID_H_OBJ_SP_JET_CALL_IN_JDAM_TO_DESTROY_ALL_PARKED_PLANES | CALL IN JDAM TO DESTROY ALL PARKED PLANES | PRESS LMB | the jet, pod seat | the right trigger | PRESS **RIGHT TRIGGER** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_TO_ENABLE_HELMET_HMD | TO ENABLE HELMET HMD | PRESS E | the jet, back seat | Y | PRESS **Y** |
| Going Hunting (SP_Jet/Logic) | ID_H_OBJ_SP_JET_CHECK_RIGHT_SIDE_FLAPS_AND_STABILAZORS | CHECK RIGHT SIDE FLAPS AND STABS | PRESS none | the jet, back seat | no box | no box |
| Going Hunting (SP_Jet/Logic) | ID_H_OBJ_SP_JET_CHECK_LEFT_SIDE_FLAPS_AND_STABILAZORS | CHECK LEFT SIDE FLAPS AND STABS | PRESS none | the jet, back seat | no box | no box |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_WEAPON_SELECT_1 | TO SELECT GUN | PRESS 1 | the jet, back seat | the left stick flicked left | PRESS **LEFT STICK LEFT** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_TO_FIRE_CANNON | TO FIRE GUN | PRESS LMB | the jet, back seat | the right trigger | PRESS **RIGHT TRIGGER** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_WEAPON_SELECT_2 | TO SELECT AIM-9X MISSILE | PRESS 2 | the jet, back seat | the left stick flicked right | PRESS **LEFT STICK RIGHT** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_TO_FIRE_MISSILE | TO FIRE AIM-9X MISSILE | PRESS LMB | the jet, back seat | the right trigger | PRESS **RIGHT TRIGGER** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_TO_LAUNCH_FLARES | TO FIRE COUNTERMEASURES | PRESS X | the jet, back seat | the left trigger (the flares) | PRESS **LEFT TRIGGER** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_PRESS_E_TO_CLOSE_CANOPY | TO CLOSE CANOPY | PRESS E | the jet, back seat | Y | PRESS **Y** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_PRESS_E_FOR_TAKEOFF | FOR TAKEOFF | PRESS E | the jet, back seat | Y | PRESS **Y** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_WEAPON_SELECT_1 | TO SELECT GUN | PRESS (pad) | the jet, back seat | the left stick's flicks | PRESS **LEFT STICK** |
| Going Hunting (SP_Jet/Logic) | ID_H_MES_SP_JET_WEAPON_SELECT_2 | TO SELECT AIM-9X MISSILE | PRESS (pad) | the jet, back seat | the left stick's flicks | PRESS **LEFT STICK** |
| Semper Fidelis (SP_New_York/TrainRide_LOG) | ID_H_INT_SP_FINALE_CLIMB_OUT | CLIMB OUT | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Semper Fidelis (SP_New_York/TrainRide_LOG) | ID_H_INT_SP_FINALE_FIRE | FIRE | PRESS LMB | on foot | the trigger of the hand with the gun | PRESS **TRIGGER** |
| Semper Fidelis (SP_New_York/TrainRide_LOG) | ID_H_INT_SP_FINALE_IRONSIGHT | IRONSIGHT | PRESS RMB | on foot | no aim button: the sight brought up to the eye | PRESS **RAISE TO EYE** |
| Semper Fidelis (SP_New_York/TrainRide_LOG) | ID_H_INT_SP_FINALE_CROUCH | PRESS TO CROUCH | PRESS LCTRL | on foot | the right stick flicked down | PRESS **RIGHT STICK DOWN** |
| Comrades (SP_Paris/GasEventSluice_Squad) | ID_H_INT_SP_PARIS_BREACH_DOOR | BREACH DOOR | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Comrades (SP_Paris/ParkingDeckGate_Logic) | ID_H_INT_SP_PARIS_TO_CUT_WIRE | TO CUT WIRE | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Comrades (SP_Paris/Trading_Floor_Squad) | ID_H_INT_SP_PARIS_OPEN_DOOR | OPEN DOOR | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Night Shift (SP_Sniper/Backstreets_SQUAD_OBJECTS) | ID_H_INT_SP_SNIPER_TO_CLIMB_WALL | TO CLIMB WALL | PRESS SPACE | on foot | the right stick's click | PRESS **RIGHT STICK CLICK** |
| Night Shift (SP_Sniper/Backstreets_SQUAD_OBJECTS) | ID_H_INT_SP_SNIPER_TO_RAPPEL | TO RAPPEL | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Night Shift (SP_Sniper/FailKnife_SQUAD_LOGIC) | ID_H_MES_SP_SNIPER_PRESS_E_TO_EXIT_SEWER | TO EXIT SEWER | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Night Shift (SP_Sniper/MallDefence_LOGIC) | ID_H_INT_SP_SNIPER_TO_BREACH | BREACH | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Night Shift (SP_Sniper/RocketApartment_Logic) | ID_H_INT_SP_SNIPER_STEALTH_KILL | STEALTH KILL | PRESS LMB | on foot | the trigger of the hand with the gun | PRESS **TRIGGER** |
| Thunder Run (SP_Tank/DesertFort_AI) | ID_H_MES_SP_TANK_LASER_DESIGNATE_THE_TARGET | CALL IN CLOSE AIR SUPPORT | PRESS E | another seat | Y | PRESS **Y** |
| Thunder Run (SP_Tank/MICLIC_AI) | ID_H_INT_SP_TANK_PICK_UP_TRIGGER | PICK UP TRIGGER | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Thunder Run (SP_Tank/MICLIC_AI) | ID_H_INT_SP_TANK_TRIGGER_LINE_CHARGE | TRIGGER LINE CHARGE | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Thunder Run (SP_Tank/MICLIC_AI) | ID_H_INT_SP_TANK_ENTER_VEHICLE | ENTER VEHICLE | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Fear No Evil (SP_Tank_b/DriveToBankPlaza_01_FriendlyAI) | ID_H_INT_SP_TANK_B_FOR_THROTTLE | FOR THROTTLE | PRESS W | the tank, driving | the left stick forward | PRESS **LEFT STICK UP** |
| Kaffarov (SP_Villa/GateHouse_Logic) | ID_H_MES_SP_VILLA_PRESS_E_TO_OPEN_GATE | TO OPEN GATE | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Kaffarov (SP_Villa/Halo_Logic) | ID_H_INT_SP_VILLA_TO_START_JUMP | TO START JUMP | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Kaffarov (SP_Villa/Landing_Logic) | ID_H_INT_SP_VILLA_OPEN_DROGUE | OPEN DROGUE | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Kaffarov (SP_Villa/PoolHouse_Logic) | (none) | (none: the pool house's door) | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |
| Kaffarov (SP_Villa/Rail_Logic) | ID_H_TO_ENTER_VEHICLE | TO ENTER VEHICLE | PRESS E | on foot | a free hand's grip | PRESS **GRIP** |

## The tips

The box stands left of the sentence. A tip has up to four rows; the rows after the first are marked "+".

| Mission (level file) | String id | The sentence | Key today | Where he is | What does it there | The box |
|---|---|---|---|---|---|---|
| any level (Gameplay/Logic/SpAmmoCrateWithTooltip) | ID_H_MES_PREFABS_AMMO_CRATE_WALK_UP_CLOSE | AMMO CRATE - WALK UP CLOSE TO RESUPPLY | none | on foot | no box | no box |
| Operation Guillotine (SP_Bank/Prefabs/UseJavelinLogic) | ID_P_WNAME_Javelin | FGM-148 JAVELIN | 5 | on foot | Y held 0.7 s: the other gun, the launcher | **HOLD Y** |
| Operation Guillotine (SP_Bank/Prefabs/UseJavelinLogic) | ID_H_MES_SP_VALLEY_SWITCH_TO_AT4 | SWITCH TO SMAW | (pad) | on foot | Y held 0.7 s: the other gun, the launcher | **HOLD Y** |
| Operation Guillotine (SP_Bank/Tank_HAWKLAUNCHER) | ID_H_MES_SP_BANK_HOLD_AIM_ON_TARGET_TO_LOCK_ON | HOLD AIM ON TARGET TO LOCK ON | RMB | on foot | no aim button: the sight brought up to the eye | **RAISE TO EYE** |
| Operation Swordbreaker (SP_Earthquake/AlleySquadMovement) | ID_H_MES_SP_EARTHQUAKE_TO_SPRINT | PRESS TO SPRINT | LSHIFT | on foot | the left stick's click | **LEFT STICK CLICK** |
| Operation Swordbreaker (SP_Earthquake/BuildingHallway) | ID_H_MES_SP_EARTHQUAKE_SPRINT_PAST_WINDOWS | PRESS TO SPRINT PAST WINDOWS | LSHIFT | on foot | the left stick's click | **LEFT STICK CLICK** |
| Operation Swordbreaker (SP_Earthquake/ParkingLotSniper) | ID_H_MES_SP_EARTHQUAKE_THROW_GRENADE | THROW GRENADE | G | on foot | a grenade taken off the chest | **GRIP AT LEFT CHEST** |
| Operation Swordbreaker (SP_Earthquake/Prefabs/Logic/UseSniperLogic) | ID_H_MES_SP_EARTHQUAKE_TO_SWITCH_PRIMARY_WEAPONS | TO SWITCH PRIMARY WEAPONS | 2 | on foot | Y held 0.7 s: the other gun, the launcher | **HOLD Y** |
| Operation Swordbreaker (SP_Earthquake/Prefabs/Logic/UseSniperLogic) | ID_H_MES_SP_EARTHQUAKE_TO_SWITCH_PRIMARY_WEAPONS | TO SWITCH PRIMARY WEAPONS | (pad) | on foot | Y held 0.7 s: the other gun, the launcher | **HOLD Y** |
| Uprising (SP_Earthquake2/Cafe_SCM) | ID_H_INT_SP_EARTHQUAKE2_CROUCH | TO CROUCH | (pad) | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| Uprising (SP_Earthquake2/Cafe_SCM) | ID_H_INT_SP_EARTHQUAKE2_CROUCH | TO CROUCH | LCTRL | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| Uprising (SP_Earthquake2/Prefabs/Logic/PushObject_1p) | ID_H_MES_SP_EARTHQUAKE2_REPEAT | REPEAT | E | on foot | a free hand's grip | **GRIP** |
| Uprising (SP_Earthquake2/StagingArea_SCM) | ID_H_MES_SP_EARTHQUAKE2_ZOOM_GUN | ZOOM GUN | RMB | another seat | no control | **NOT IN VR** |
| The Great Destroyer (SP_Finale/TrainRide_SCM) | ID_H_MES_SP_FINALE_CROUCH | PRESS TO CROUCH | (pad) | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| The Great Destroyer (SP_Finale/TrainRide_SCM) | ID_H_MES_SP_FINALE_CROUCH | PRESS TO CROUCH | LCTRL | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| Going Hunting (SP_Jet/Dogfight1_VO) | ID_H_MES_SP_JET_TO_FIRE_CANNON | TO FIRE GUN | LMB | the jet, back seat | the right trigger | **RIGHT TRIGGER** |
| Going Hunting (SP_Jet/EnemyShooting_Dogfight1) | ID_H_MES_SP_JET_PRESS_TO_LAUNCH_COUNTERMEASURE | TO FIRE COUNTERMEASURES | X | the jet, back seat | the left trigger (the flares) | **LEFT TRIGGER** |
| Going Hunting (SP_Jet/EnemyShooting_Dogfight2) | ID_H_MES_SP_JET_PRESS_TO_LAUNCH_COUNTERMEASURE | TO FIRE COUNTERMEASURES | X | the jet, back seat | the left trigger (the flares) | **LEFT TRIGGER** |
| Going Hunting (SP_Jet/Schematic_HWoD_Targets) | ID_H_MES_SP_JET_ ZOOM_CAMERA | TO ZOOM CAMERA | RMB | the jet, pod seat | the left trigger (the camera's zoom) | **LEFT TRIGGER** |
| Going Hunting (SP_Jet/Shared_Cockpit_Events) | ID_H_MES_SP_JET_AIM_AND_PRESS_FIRE_WHEN_LOCKED | AIM AND FIRE WHEN LOCKED | LMB | the jet, back seat | the right trigger | **RIGHT TRIGGER** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_FINALE_IRONSIGHT | IRONSIGHT | RMB | on foot | no aim button: the sight brought up to the eye | **RAISE TO EYE** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_FINALE_HOLD_TO_PICKUP_WEAPON | TO PICK UP WEAPON | R | on foot | a free hand's grip | **GRIP** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_FINALE_FIRE | FIRE | RMB | on foot | the trigger of the hand with the gun | **TRIGGER** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_WEAPON_CONTROLS | WEAPON CONTROLS | none | on foot | no box | no box |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_FIRE | TO FIRE | LMB | on foot | the trigger of the hand with the gun | **TRIGGER** |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_ZOOM | TO ZOOM | RMB | on foot | no aim button: the sight brought up to the eye | **RAISE TO EYE** |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_RELOAD | TO RELOAD | R | on foot | X | **X** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_MOVEMENT_CONTROL | MOVEMENT CONTROL | none | on foot | no box | no box |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_FINALE_CROUCH | PRESS TO CROUCH | LCTRL | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_MOVEMENT_CONTROL | MOVEMENT CONTROL | none | on foot | no box | no box |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_FINALE_CROUCH | PRESS TO CROUCH | (pad) | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_WEAPON_CONTROLS | WEAPON CONTROLS | none | on foot | no box | no box |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_FIRE | TO FIRE | LMB | on foot | the trigger of the hand with the gun | **TRIGGER** |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_ZOOM | TO ZOOM | RMB | on foot | no aim button: the sight brought up to the eye | **RAISE TO EYE** |
| + Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_NEW_YORK_RELOAD | TO RELOAD | R | on foot | X | **X** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_FINALE_CROUCH | PRESS TO CROUCH | LCTRL | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| Semper Fidelis (SP_New_York/TrainRide_SCM) | ID_H_MES_SP_FINALE_CROUCH | PRESS TO CROUCH | (pad) | on foot | the right stick flicked down | **RIGHT STICK DOWN** |
| Night Shift (SP_Sniper/ReconNest_SQUAD) | ID_H_MES_SP_SNIPER_STEADY_AIM | HOLD TO STEADY AIM | LSHIFT | on foot | the left stick's click | **LEFT STICK CLICK** |
| Thunder Run (SP_Tank/DesertFortSchema_FriendlyAI) | ID_H_MES_SP_TANK_BOOST_SPEED | PRESS TO BOOST SPEED | LSHIFT | the tank, driving | the left stick's click | **LEFT STICK CLICK** |
| + Thunder Run (SP_Tank/DesertFortSchema_FriendlyAI) | ID_H_MES_SP_TANK_TOGGLE_ZOOM | TOGGLE ZOOM | RMB | the tank, driving | the left trigger, held | **LEFT TRIGGER** |
| Thunder Run (SP_Tank/DesertFortSchema_FriendlyAI) | ID_H_MES_SP_TANK_LASER_DESIGNATOR | LAUNCH AIRSTRIKE | E | another seat | Y | **Y** |
| Thunder Run (SP_Tank/DesertFortSchema_FriendlyAI) | ID_H_MES_SP_TANK_762_MM_COAXIAL_MACHINEGUN | 7,62 MM COAXIAL MACHINEGUN | 2 | the tank, driving | the right A | **A** |
| + Thunder Run (SP_Tank/DesertFortSchema_FriendlyAI) | ID_H_MES_SP_TANK_120_MM_CANNON | 120 MM CANNON | 1 | the tank, driving | the right A | **A** |
| Thunder Run (SP_Tank/DesertIntroSchema_FriendlyAI) | ID_H_MES_SP_TANK_THROTTLE | THROTTLE | W | the tank, driving | the left stick forward | **LEFT STICK UP** |
| + Thunder Run (SP_Tank/DesertIntroSchema_FriendlyAI) | ID_H_MES_SP_TANK_STEER | STEER | A, D | the tank, driving | the left stick | **LEFT STICK** |
| + Thunder Run (SP_Tank/DesertIntroSchema_FriendlyAI) | ID_H_MES_SP_TANK_REVERSE | REVERSE | S | the tank, driving | the left stick back | **LEFT STICK DOWN** |
| Thunder Run (SP_Tank/DesrtIntroSchema_EnemyAI) | ID_H_MES_SP_TANK_AIM_TURRET | AIM TURRET | MOUSE | the tank, driving | the right stick | **RIGHT STICK** |
| + Thunder Run (SP_Tank/DesrtIntroSchema_EnemyAI) | ID_H_MES_SP_TANK_TOGGLE_ZOOM | TOGGLE ZOOM | RMB | the tank, driving | the left trigger, held | **LEFT TRIGGER** |
| + Thunder Run (SP_Tank/DesrtIntroSchema_EnemyAI) | ID_H_MES_SP_TANK_FIRE_MAIN_GUN | FIRE MAIN GUN | LMB | the tank, driving | the right trigger | **RIGHT TRIGGER** |
| Thunder Run (SP_Tank/DesrtIntroSchema_EnemyAI) | ID_H_MES_SP_TANK_TOGGLE_THERMAL_CAMERA | TO TOGGLE THERMAL VISION | C | the tank, driving | the right stick's click | **RIGHT STICK CLICK** |
| Thunder Run (SP_Tank/HighwayOfDeathSchema_FriendlyAI) | ID_H_MES_SP_TANK_762_MM_COAXIAL_MACHINEGUN | 7,62 MM COAXIAL MACHINEGUN | 2 | the tank, driving | the right A | **A** |
| + Thunder Run (SP_Tank/HighwayOfDeathSchema_FriendlyAI) | ID_H_MES_SP_TANK_120_MM_CANNON | 120 MM CANNON | 1 | the tank, driving | the right A | **A** |
| Thunder Run (SP_Tank/HighwayOfDeathSchema_FriendlyAI) | ID_H_MES_SP_TANK_TOGGLE_ZOOM | TOGGLE ZOOM | RMB | the tank, driving | the left trigger, held | **LEFT TRIGGER** |
| + Thunder Run (SP_Tank/HighwayOfDeathSchema_FriendlyAI) | ID_H_MES_SP_TANK_TOGGLE_THERMAL_CAMERA | TO TOGGLE THERMAL VISION | C | the tank, driving | the right stick's click | **RIGHT STICK CLICK** |
| + Thunder Run (SP_Tank/HighwayOfDeathSchema_FriendlyAI) | ID_H_MES_SP_TANK_BOOST_SPEED | PRESS TO BOOST SPEED | LSHIFT | the tank, driving | the left stick's click | **LEFT STICK CLICK** |
| Fear No Evil (SP_Tank_b/DriveToBankPlaza_01_FriendlyAI_Schematic) | ID_H_MES_SP_TANK_THROTTLE | THROTTLE | W | the tank, driving | the left stick forward | **LEFT STICK UP** |
| + Fear No Evil (SP_Tank_b/DriveToBankPlaza_01_FriendlyAI_Schematic) | ID_H_MES_SP_TANK_STEER | STEER | A, D | the tank, driving | the left stick | **LEFT STICK** |
| + Fear No Evil (SP_Tank_b/DriveToBankPlaza_01_FriendlyAI_Schematic) | ID_H_MES_SP_TANK_REVERSE | REVERSE | S | the tank, driving | the left stick back | **LEFT STICK DOWN** |
| Fear No Evil (SP_Tank_b/DriveToBankPlaza_03_EnemyAI_Schematic) | ID_H_MES_SP_TANK_762_MM_COAXIAL_MACHINEGUN | 7,62 MM COAXIAL MACHINEGUN | 2 | the tank, driving | the right A | **A** |
| + Fear No Evil (SP_Tank_b/DriveToBankPlaza_03_EnemyAI_Schematic) | ID_H_MES_SP_TANK_120_MM_CANNON | 120 MM CANNON | 1 | the tank, driving | the right A | **A** |
| Fear No Evil (SP_Tank_b/DriveToBankPlaza_03_EnemyAI_Schematic) | ID_H_MES_SP_TANK_AIM_TURRET | AIM TURRET | MOUSE | the tank, driving | the right stick | **RIGHT STICK** |
| + Fear No Evil (SP_Tank_b/DriveToBankPlaza_03_EnemyAI_Schematic) | ID_H_MES_SP_TANK_TOGGLE_ZOOM | TOGGLE ZOOM | RMB | the tank, driving | the left trigger, held | **LEFT TRIGGER** |
| + Fear No Evil (SP_Tank_b/DriveToBankPlaza_03_EnemyAI_Schematic) | ID_H_MES_SP_TANK_FIRE_MAIN_GUN | FIRE MAIN GUN | LMB | the tank, driving | the right trigger | **RIGHT TRIGGER** |
| Fear No Evil (SP_Tank_b/DriveToBankPlaza_03_EnemyAI_Schematic) | ID_H_MES_SP_TANK_TOGGLE_THERMAL_CAMERA | TO TOGGLE THERMAL VISION | C | the tank, driving | the right stick's click | **RIGHT STICK CLICK** |
| Rock and a Hard Place (SP_Valley/Prefabs/UseRPGLogic) | ID_H_MES_SP_VALLEY_SWITCH_TO_AT4 | SWITCH TO SMAW | 5 | on foot | Y held 0.7 s: the other gun, the launcher | **HOLD Y** |
| Rock and a Hard Place (SP_Valley/Prefabs/UseRPGLogic) | ID_H_MES_SP_VALLEY_SWITCH_TO_AT4 | SWITCH TO SMAW | (pad) | on foot | Y held 0.7 s: the other gun, the launcher | **HOLD Y** |
| Rock and a Hard Place (SP_Valley/Prefabs/UseRPGLogic) | ID_H_MES_SP_VALLEY_RESUPPLY_AT_AMMUNITION_DEPOT | RESUPPLY AT AMMUNITION DEPOT | none | on foot | no box | no box |
| Rock and a Hard Place (SP_Valley/Valley_Jet) | ID_H_MES_SP_BANK_HOLD_AIM_ON_TARGET_TO_LOCK_ON | HOLD AIM ON TARGET TO LOCK ON | RMB | on foot | no aim button: the sight brought up to the eye | **RAISE TO EYE** |
| Kaffarov (SP_Villa/Basement_Logic_s) | ID_H_MES_SP_VILLA_TOGGLE_FLASHLIGHT | TOGGLE FLASHLIGHT | T | on foot | no control | **NOT IN VR** |
| Kaffarov (SP_Villa/PoolHouse_Logic_Schematic) | ID_H_MES_SP_VILLA_HOLD_BREATH | HOLD BREATH | LSHIFT | on foot | the left stick's click | **LEFT STICK CLICK** |
| Kaffarov (SP_Villa/PoolHouse_Logic_Schematic) | ID_H_MES_SP_VILLA_INFRA_RED | INFRA RED | (pad) | on foot | no control | **NOT IN VR** |
| Kaffarov (SP_Villa/PoolHouse_Logic_Schematic) | ID_H_MES_SP_VILLA_SWITCH_TO_SVD | SWITCH TO SVD | 1 | on foot | Y held 0.7 s: the other gun, the launcher | **HOLD Y** |

## The other boxes

| What | Key today | The box |
|---|---|---|
| A gun on the ground (HOLD) | R | HOLD **GRIP** with guns taken by hand, else HOLD **X** |
| A vehicle's way in | E | **GRIP** on foot where a free grip is the interact key, else **Y** |
| The ammunition's reload hint | R | **X**; driving the tank **HOLD X**; at a mounted gun's handles **NOT IN VR** (X is quiet there) |
| A quick-time event | SPACE, E, Z, F, the mouse | **GRIP** (gripprompts.h) |
| The jump onto the train (The Great Destroyer, SP_Finale/Street_SCM: the quick-time box on SPACE) | SPACE | **RIGHT STICK CLICK**; **GRIP** where the grips answer the game's jumps too (`jumpgrips`) |

That jump shows the quick-time box with play's own Jump awaited behind it (F0932DC8, 13.5 to 24.0 s into its sequence) and no quick-time event's key, and the
grips answer play's own keys only in a scripted moment. So the box asks the game's live triggers as its text is asked for (`JumpWord`): play's Jump alone reads
RIGHT STICK CLICK, a quick-time trigger on SPACE, alone or beside it, reads GRIP as every other box of the campaign on SPACE. Its clip sizes the box to the
word (QuickTimeEvent's `setupButton`).

## Each tip once on a PC (weapon.txt "tipsonce", on with "controlwords")

The owner, 2026-12-22: the tips "should all really be introduced in the first missions and then never should show up again, it's down to the player to
remember". So each of the game's own tips is shown the first time the game sends it, then never again on that PC (`tipsonce.h`):

- **What a tip teaches is kept, not its text**: the sprint seen in Swordbreaker's alley, "PRESS TO SPRINT PAST WINDOWS" doesn't come; the crouch of Semper
  Fidelis stands for The Great Destroyer's, Thunder Run's tank for Fear No Evil's. A tip of several rows comes while one of them is new. A
  thing that first comes later (the jet, the tank, the launcher) is told there, once.
- **The basics belong to the first mission**: Uprising's "TO CROUCH" isn't shown at all, nor is Swordbreaker's sprint once the mod's own tips (`taught.h`) teach it
  in Semper Fidelis.
- **Always shown**: the pushes' "REPEAT" and the drone's "LAUNCH AIRSTRIKE" (the game waits for that very key), "RESUPPLY AT AMMUNITION DEPOT" (the last rocket
  gone, the tank still there: it says where the mission goes on), and any text that isn't in the lists above.
- **Never shown**: a tip whose every key is on no control in VR: the infrared gadget, the Humvee gun's zoom, the flashlight without `lightbutton`. In a tip with other rows the
  row stays, with NOT IN VR.
- **The prompts in the world aren't tips**: they stand where the mission waits for the action (the crouch on the train's roof, the prone at the RPG, the climbs, the
  doors). They stay, but for the one over a gun on the ground, which the prompts' icon has its own word for (`gunsign`).
- What was shown is kept in `%LOCALAPPDATA%\BF3 VR\tips_shown.txt`, a plain list of words. `tipsonce 0` in weapon.txt shows every tip every time, `tipsonce 2`
  forgets what's been shown (for a film or a test), deleting the file too. In a build that also has `taught.h` (what the mod has
  taught the player) that keeps them instead, each by its lesson's first text id (`tipsonce.cpp`).

A tip that isn't shown is dropped the way the game drops all of them with its own option for hints off (HintSystem): its builder answers 10h, "nothing to
show" (00933CC6 in the original build, 00A11C86 in the update). No level waits for a tip on the screen: what follows one (Thunder Run's thermal tip after the
turret's, the parking lot's grenade) comes by the message entity's own clock (00FD8B20), shown or not. And a tip that asks for one gun still tells Y held which,
shown or not.

## The tips that ask for one gun

"SWITCH TO SVD" (key 1), "TO SWITCH PRIMARY WEAPONS" (2), "FGM-148 JAVELIN" and "SWITCH TO SMAW" (5) want the gun of one slot. The levels show each only with
that gun carried and another one up (a CharacterStateTrigger on the weapon, held and carried). Y held goes from gun to gun, and with three carried not always
to that one: on Operation Guillotine's plaza one hold from the 870 raised the M4A1 while the tip asked for the Javelin, and in Rock and a Hard Place, with
the Stinger in slot 1, no hold of Y ever raised the SMAW. So for 6 s after such a tip comes (it stands 5) Y held raises the very gun it names (`SlotOfTip`,
`TipPick`; `input.cpp` `PickAsked`), then goes on as ever. Without `controlwords` nothing changes.

## The loading screen's hints

Changed only where the text the game found is the very English sentence below: another language keeps its own.

| String id | The sentence | The new one |
|---|---|---|
| ID_M_HINT_SP10 | Equip weapons by walking close to them and holding RELOAD. | Equip weapons by walking close to them and squeezing the grip. (Only with guns taken by hand.) |
| ID_M_HINT_SP16, ID_M_HINT_SPQB03 | You can always press Pause (pause) to access your objectives menu for more information. | You can always hold B to access your objectives menu for more information. ("the right B" on the Index; Windows Mixed Reality's controllers and the Vive's wands have no B: left alone.) |

## Each controller's names

| Control | Quest, Pico, Focus 3, Reverb G2, Cosmos | Steam Frame | Index | Windows Mixed Reality | Vive wands |
|---|---|---|---|---|---|
| The magazine | X | X | LEFT A | LEFT PAD CLICK | LEFT MENU |
| Use | Y | Y | LEFT B | LEFT MENU | RIGHT MENU |
| The other gun | HOLD Y | HOLD Y | HOLD LEFT B | HOLD LEFT MENU | HOLD RIGHT MENU |
| The tank's other gun | A | A | RIGHT A | RIGHT PAD CLICK | NOT IN VR |
| The sticks | LEFT STICK, RIGHT STICK | the same | the same | the same | LEFT PAD, RIGHT PAD |

The right hand's profile picks the column (`input.cpp`, as it changes); the first is every other controller's too, as they are mapped as it.

## What has no control in VR

Three tips ask for something no control of the mod's does. Their box reads NOT IN VR: the game's own key would send the player looking for a keyboard.

- The Humvee's roof gun's zoom ("ZOOM GUN"): held quiet (`mountgun.h`).
- The weapon's light ("TOGGLE FLASHLIGHT", Kaffarov): T is on no control. In a build that has `lightbutton.h`, with its word on, the free hand's trigger at the
  gun's light presses it: TRIGGER AT LIGHT, and the tip comes (once).
- The pool house's "INFRA RED" (Kaffarov): the gadget of slot 4, which no pick of the mod's raises. It stands behind the game's aim button with an SVD in the
  hands (EFEF8E3B), so it hardly comes in VR at all; "HOLD BREATH" beside it likewise.

"THROW GRENADE" is a fourth with `grenades 0`.

Nothing in the levels on foot waits for the aim button but those two tips: the train's IRONSIGHT prompt is off in the data and nothing turns it on, its tip is
never sent. So RAISE TO EYE leaves no scene waiting.

In the seats, the actions that no control reaches there (a mounted gun's handles: everything but the trigger and use; another seat: the flares, the camera,
the stance, the light) read NOT IN VR too, should a prompt ever ask one. What the table doesn't have keeps the game's own key: moving and looking at a mounted
gun or in another seat, the weapon picks, a jump, a grenade and the knife in another seat, the map and the like. No prompt or tip above asks one of those.

## Every key name the game can show

The game writes a key as an id ("ID_IDK_LeftCtrl") that its interface translates: `ID_IDK_*` the keyboard's (A to Z, F1 to F15, 0 to 9 and the NUM keys;
SPACE, LSHIFT, LCTRL, LALT, RSHIFT, RCTRL, RALT, CAPS LOCK, ENTER, BACKSPC, ESC, UP, DOWN, LEFT, RIGHT, HOME, END, PAGE UP, PAGE DOWN, INSERT, DELETE, the
signs and the media keys), `ID_IDB_Button_0` to `_7` the mouse's (LMB, RMB, MOUSE2 to MOUSE7), `ID_IDB_MouseWheel` (MOUSE WHEEL), `ID_IDB_MouseMovement`
(MOUSE), the other `ID_IDB_*` a pad's or a stick's (PAD UP, TRIGGER 1, BUTTON 1 to 30, POV 1 N, ROT X +, AXIS Z +), `ID_IDA_*` the axes (AXIS 0 X ...). The
number keys' names are one letter long. All of them stand in the same boxes and none is looked at, so none has a row of its own.

## Left as the game has it

- The menus ("PRESS ENTER TO BEGIN", the options' key lists): flat screens, their own keys work.
- The co-op missions' prompts and tips; the multiplayer's loading hints ("melee button", "Sprint button").
- A few texts no level's data uses any more ("PRESS E", "PRESS 1 TO 3 TO CYCLE WEAPONS", "HOLD LT AND KEEP ...").
- The 40 mm, Stinger and C4 tips (`UI/Flow/Logic/UIWeaponTooltipLogic`): no file of the campaign refers to them.
- The words aren't translated, as GRIP and TRIGGER aren't: Latin capitals, which every font of the game's has for its own key names.

## Where the words go in (addresses of the original build; the update's are in `controlwords.h`)

- **The world prompt** (0093AF20) asks 0090C550 for its key's name and reads it through the answer's own pointer (0093B1EF). The answer is a constant
  string of the mod's, so a prompt remade each frame costs no memory and no search, and the game's own string is freed as before. The prompt copies the text
  into 128 bytes of its own; its clip sizes the box to the text and moves what is right of it.
- **HOLD or PRESS** before the box is the prompt's flag (its eleventh word, 0093B21A), which only picks that word. It is put right for the control: prone is
  the stick held down, the crouch a flick of it though its key is held (Left Ctrl, 1 s; `stance.h` holds it).
- **A tip** (00931930) asks 00930560 for each row's key in order. A word past the string's room goes in through the game's own string assign (0040CBF0, the
  same place in both builds). Which text a row has is read from the tip's data (+0x0C, +0x10), for the two rows whose action isn't what they mean:
  ID_H_MES_SP_FINALE_FIRE ("FIRE" on the aim button) and ID_H_MES_SP_FINALE_HOLD_TO_PICKUP_WEAPON (a gun is taken by hand). The tip's boxes hang from
  their right end, so a longer word moves them left.
- **The reload hint** (00926FA7) reads its key through the answer's pointer too.
- **The loading hints** pass the translator (01756290): the answer is replaced after the game gave it.

One byte that isn't as read, or a build that isn't known: nothing of this is on, the prompts stay the game's, one line in the log says where.

## What the game must show

1. That each prompt says its word and that the long ones ("HOLD RIGHT STICK DOWN", "GRIP AT LEFT CHEST") are readable in the headset, in their box and on
   the picture.
2. That the loading screen's hints pass the translator.
3. That the jump onto the train says RIGHT STICK CLICK from its first frame, and that a tip that asks for one gun gets it by one hold of Y (Guillotine's plaza).
4. That a prompt of the jet's or the tank's says the seat's word at once as the seat is taken (the tips' text id says the seat; a world prompt follows as
   it is remade).
5. That a tip comes once: Semper Fidelis from its start twice, the second time without one, and the level goes on as ever.
