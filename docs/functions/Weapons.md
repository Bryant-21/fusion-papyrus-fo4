# Fusion:Weapons

Weapon functions Fallout 4 and F4SE lack (FusionPapyrus.dll). Instance functions take (akContainer, akWeapon, aiIndex): aiIndex 0..n-1 is that stack of akWeapon in akContainer (Fusion:Items.GetInstanceCount), a negative index the equipped stack. With the defaults (None, -1) on an actor they read its equipped weapon. Stats include every attached OMOD; an unmodded weapon reports its base form. Functions that change the game run on the next frame (main thread): they return True when the change was queued. Without such a weapon the functions return 0, None, False or an empty array.

20 functions.

## Instance stats (equipped or in an inventory)

- `Ammo GetAmmo(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`  
  Ammo the instance fires, OMOD ammo changes included. For an actor's equipped gun: the ammo it currently loads.
- `Int GetClipSize(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`  
  Magazine capacity of the instance.
- `Int GetAttackDamage(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`  
  Base physical damage of the instance (extra damage types are not added).
- `Float GetMinRange(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`
- `Float GetMaxRange(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`
- `Float GetSpeed(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`  
  Attack (fire) speed multiplier of the instance.
- `Float GetAttackDelay(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`  
  Seconds between attacks set on the instance.
- `Float GetReloadSpeed(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`
- `Float GetAPCost(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`
- `Float GetCritMultiplier(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`
- `Bool IsAutomatic(ObjectReference akContainer, Form akWeapon = None, Int aiIndex = -1)`  
  True when the instance fires automatically (an automatic receiver counts). Fallout 4 has no fire-mode selector.

## An actor's equipped gun

- `Ammo GetEquippedAmmo(Actor akActor)`  
  Ammo the equipped gun loads, including OMOD ammo changes (Weapon.GetAmmo only reads the base form).
- `Int GetAmmoInClip(Actor akActor)`  
  Rounds in the equipped gun's magazine.
- `Bool SetAmmoInClip(Actor akActor, Int aiCount)`  
  Sets the rounds in the magazine (queued). Inventory ammo is unchanged.
- `Bool Reload(Actor akActor)`  
  Plays a normal reload (ActionReload: animation, sounds, ammo from the inventory), queued. The game may refuse it, for example with a full magazine or while the actor cannot act.
- `Bool ReloadInstant(Actor akActor)`  
  Fills the magazine at once without animation (queued), by the game's reload rules: actors that use ammo (the player, guns flagged NPCs Use Ammo, teammates without TeammateDontUseAmmoKeyword) load what they carry, others a full clip.
- `Bool SetEquippedAmmo(Actor akActor, Ammo akAmmo)`  
  Makes the equipped gun fire akAmmo and reloads it (queued). Changes the live instance only: re-equipping, attaching a mod or loading a save rebuilds the instance from its OMODs. Fails on a weapon without OMODs (no instance).
- `ObjectMod[] GetEquippedWeaponMods(Actor akActor)`  
  OMODs on the equipped weapon instance.
- `Bool AttachModToEquippedWeapon(Actor akActor, ObjectMod akMod)`  
  Attaches akMod to the equipped weapon and re-equips it so the change applies (queued). Works when the actor carries several copies of the weapon, unlike ObjectReference.AttachModToInventoryItem.
- `Bool RemoveModFromEquippedWeapon(Actor akActor, ObjectMod akMod)`  
  Removes akMod from the equipped weapon and re-equips it (queued).
