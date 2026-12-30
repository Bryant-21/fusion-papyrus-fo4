# Fusion:SKSEMissing

SKSE64 Papyrus functions that are not implemented yet or do not apply to Fallout 4: declared so scripts compile, they do nothing and return a neutral value (False, 0, None). Apart from Fusion:SKSE because Fallout 4 loads no script with more than 511 global functions.

## Placeholders

These exist so ported scripts compile. They do no work and return the value shown.

- `Float GetDuration(ActiveMagicEffect akSelf)`: returns `0.0`
- `Float GetMagnitude(ActiveMagicEffect akSelf)`: returns `0.0`
- `Float GetTimeElapsed(ActiveMagicEffect akSelf)`: returns `0.0`
- `RegisterForActorAction(ScriptObject akSelf, Int actionType)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `RegisterForCrosshairRef(ScriptObject akSelf)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `RegisterForNiNodeUpdate(ScriptObject akSelf)`: does nothing  
  Fallout 4 sends no event after a 3D (NiNode) rebuild. (ActiveMagicEffect, Alias, Form)
- `UnregisterForActorAction(ScriptObject akSelf, Int actionType)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `UnregisterForAllControls(ScriptObject akSelf)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `UnregisterForCrosshairRef(ScriptObject akSelf)`: does nothing  
  (ActiveMagicEffect, Alias, Form)
- `UnregisterForNiNodeUpdate(ScriptObject akSelf)`: does nothing  
  See RegisterForNiNodeUpdate. (ActiveMagicEffect, Alias, Form)
- `EquipItemById(Actor akSelf, Form item, Int itemId, Int equipSlot = 0, Bool preventUnequip = false, Bool equipSound = true)`: does nothing
- `Int GetEquippedItemId(Actor akSelf, Int aLocation)`: returns `0`
- `Form GetEquippedObject(Actor akSelf, Int aLocation)`: returns `None`
- `Faction[] GetFactions(Actor akSelf, Int minRank, Int maxRank)`: returns `None`
- `Spell GetNthSpell(Form akSelf, Int n)`: returns `None`  
  (Actor, ActorBase, Race, Shout)
- `Int GetSpellCount(Form akSelf)`: returns `0`  
  (Actor, ActorBase, Race)
- `Int GetWornItemId(Actor akSelf, Int slotMask)`: returns `0`
- `RegenerateHead(Actor akSelf)`: does nothing  
  Skyrim's body weight slider and head regeneration; Fallout 4 builds bodies and faces through its own morphs.
- `ReplaceHeadPart(Actor akSelf, HeadPart oPart, HeadPart newPart)`: does nothing
- `ResetAI(Actor akSelf)`: does nothing
- `ResetExpressionOverrides(Actor akSelf)`: does nothing
- `SetExpressionModifier(Actor akSelf, Int index, Float value)`: does nothing
- `SetExpressionPhoneme(Actor akSelf, Int index, Float value)`: does nothing
- `UpdateWeight(Actor akSelf, Float neckDelta)`: does nothing  
  Skyrim's body weight slider and head regeneration; Fallout 4 builds bodies and faces through its own morphs.
- `CombatStyle GetCombatStyle(ActorBase akSelf)`: returns `None`
- `Float GetFaceMorph(ActorBase akSelf, Int index)`: returns `0.0`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `Int GetFacePreset(ActorBase akSelf, Int index)`: returns `0`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `TextureSet GetFaceTextureSet(ActorBase akSelf)`: returns `None`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `Form GetHairColor(ActorBase akSelf)`: returns `None`  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `Float GetHeight(ActorBase akSelf)`: returns `0.0`
- `Int GetIndexOfHeadPartByType(ActorBase akSelf, Int type)`: returns `0`
- `Int GetIndexOfOverlayHeadPartByType(ActorBase akSelf, Int type)`: returns `0`
- `HeadPart GetNthHeadPart(ActorBase akSelf, Int slotPart)`: returns `None`
- `HeadPart GetNthOverlayHeadPart(ActorBase akSelf, Int slotPart)`: returns `None`
- `Int GetNumHeadParts(ActorBase akSelf)`: returns `0`
- `Int GetNumOverlayHeadParts(ActorBase akSelf)`: returns `0`
- `Armor GetSkin(Form akSelf)`: returns `None`  
  (ActorBase, Race)
- `Armor GetSkinFar(ActorBase akSelf)`: returns `None`
- `VoiceType GetVoiceType(ActorBase akSelf)`: returns `None`
- `SetClass(ActorBase akSelf, Class c)`: does nothing
- `SetCombatStyle(ActorBase akSelf, CombatStyle cs)`: does nothing
- `SetFaceMorph(ActorBase akSelf, Float value, Int index)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetFacePreset(ActorBase akSelf, Int value, Int index)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetFaceTextureSet(ActorBase akSelf, TextureSet textures)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetHairColor(ActorBase akSelf, Form color)`: does nothing  
  Skyrim's face sliders; Fallout 4 faces are morph-region based.
- `SetHeight(ActorBase akSelf, Float height)`: does nothing
- `SetNthHeadPart(ActorBase akSelf, HeadPart aHeadPart, Int slotPart)`: does nothing
- `SetSkin(Form akSelf, Armor skin)`: does nothing  
  (ActorBase, Race)
- `SetSkinFar(ActorBase akSelf, Armor skin)`: does nothing
- `SetVoiceType(ActorBase akSelf, VoiceType nVoice)`: does nothing
- `Float ActorValueInfo_GetExperienceForLevel(ActorValue akSelf, Int currentLevel)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Int ActorValueInfo_GetSkillLegendaryLevel(ActorValue akSelf)`: returns `0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `ActorValueInfo_SetSkillLegendaryLevel(ActorValue akSelf, Int level)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `AddSkillExperience(ActorValue akSelf, Float exp)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `ActorValue GetActorValueInfoByID(Int id)`: returns `None`
- `ActorValue GetAVIByID(Int id)`: returns `None`
- `Perk[] GetPerks(ActorValue akSelf, Actor akActor = None, Bool unowned = true, Bool allRanks = false)`: returns `None`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `GetPerkTree(ActorValue akSelf, FormList list, Actor akActor = None, Bool unowned = true, Bool allRanks = false)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillExperience(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillImproveMult(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillImproveOffset(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillOffsetMult(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetSkillUseMult(ActorValue akSelf)`: returns `0.0`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Bool IsSkill(ActorValue akSelf)`: returns `False`  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillExperience(ActorValue akSelf, Float exp)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillImproveMult(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillImproveOffset(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillOffsetMult(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `SetSkillUseMult(ActorValue akSelf, Float value)`: does nothing  
  Skyrim's skill progression (experience, legendary levels, skill perk trees); Fallout 4 has no skills.
- `Float GetDamage(Ammo akSelf)`: returns `0.0`
- `Projectile GetProjectile(Form akSelf)`: returns `None`  
  (Ammo, MagicEffect)
- `Bool IsBolt(Ammo akSelf)`: returns `False`  
  Fallout 4 has no crossbow bolts.
- `Int GetQuality(Form akSelf)`: returns `0`  
  Fallout 4 has no alchemy apparatus forms.
- `SetQuality(Form akSelf, Int quality)`: does nothing  
  Fallout 4 has no alchemy apparatus forms.
- `String GetIconPath(Armor akSelf, Bool bFemalePath)`: returns `""`
- `String GetMessageIconPath(Armor akSelf, Bool bFemalePath)`: returns `""`
- `String GetModelPath(Form akSelf, Bool firstPerson = False, Bool female = False)`: returns `""`  
  (Armor, ArmorAddon, Art, Weapon)
- `Form GetNthArmorAddon(Armor akSelf, Int n)`: returns `None`
- `Int GetNumArmorAddons(Armor akSelf)`: returns `0`
- `Int GetWeightClass(Armor akSelf)`: returns `0`
- `Bool IsBoots(Armor akSelf)`: returns `False`
- `Bool IsClothing(Armor akSelf)`: returns `False`
- `Bool IsClothingBody(Armor akSelf)`: returns `False`
- `Bool IsClothingFeet(Armor akSelf)`: returns `False`
- `Bool IsClothingHands(Armor akSelf)`: returns `False`
- `Bool IsClothingHead(Armor akSelf)`: returns `False`
- `Bool IsClothingPoor(Armor akSelf)`: returns `False`
- `Bool IsClothingRich(Armor akSelf)`: returns `False`
- `Bool IsClothingRing(Armor akSelf)`: returns `False`
- `Bool IsCuirass(Armor akSelf)`: returns `False`
- `Bool IsGauntlets(Armor akSelf)`: returns `False`
- `Bool IsHeavyArmor(Armor akSelf)`: returns `False`
- `Bool IsHelmet(Armor akSelf)`: returns `False`
- `Bool IsJewelry(Armor akSelf)`: returns `False`
- `Bool IsLightArmor(Armor akSelf)`: returns `False`
- `Bool IsShield(Armor akSelf)`: returns `False`
- `SetIconPath(Armor akSelf, String path, Bool bFemalePath)`: does nothing
- `SetMessageIconPath(Armor akSelf, String path, Bool bFemalePath)`: does nothing
- `SetModelPath(Form akSelf, String path, Bool firstPerson = False, Bool female = False)`: does nothing  
  (Armor, ArmorAddon, Art, Weapon)
- `SetWeightClass(Armor akSelf, Int weightClass)`: does nothing
- `TextureSet GetModelNthTextureSet(Form akSelf, Int n, Bool first, Bool female)`: returns `None`
- `Int GetModelNumTextureSets(Form akSelf, Bool first, Bool female)`: returns `0`
- `Race GetNthAdditionalRace(Form akSelf, Int n)`: returns `None`
- `Int GetNumAdditionalRaces(Form akSelf)`: returns `0`
- `SetModelNthTextureSet(Form akSelf, TextureSet texture, Int n, Bool first, Bool female)`: does nothing
- `Int Book_GetSkill(Book akSelf)`: returns `0`  
  Skyrim's skill books and spell tomes; Fallout 4 books teach neither.
- `Spell GetSpell(Book akSelf)`: returns `None`  
  Skyrim's skill books and spell tomes; Fallout 4 books teach neither.
- `Bool IsRead(Book akSelf)`: returns `False`
- `Bool IsTakeable(Book akSelf)`: returns `False`
- `Float GetFirstPersonFieldOfView()`: returns `0.0`
- `Float GetFirstPersonFOV()`: returns `0.0`
- `Float GetWorldFieldOfView()`: returns `0.0`
- `Float GetWorldFOV()`: returns `0.0`
- `SetFirstPersonFieldOfView(Float fov)`: does nothing
- `SetFirstPersonFOV(Float fov)`: does nothing
- `SetWorldFieldOfView(Float fov)`: does nothing
- `SetWorldFOV(Float fov)`: does nothing
- `Float GetActualWaterLevel(Cell akSelf)`: returns `0.0`
- `Float GetWaterLevel(Cell akSelf)`: returns `0.0`
- `Int ColorForm_GetBlue(Form akSelf)`: returns `0`
- `Int ColorForm_GetGreen(Form akSelf)`: returns `0`
- `Float ColorForm_GetHue(Form akSelf)`: returns `0.0`
- `Int ColorForm_GetRed(Form akSelf)`: returns `0`
- `Float ColorForm_GetSaturation(Form akSelf)`: returns `0.0`
- `Float ColorForm_GetValue(Form akSelf)`: returns `0.0`
- `Int GetColor(Form akSelf)`: returns `0`
- `SetColor(Form akSelf, Int color)`: does nothing
- `Bool GetAllowDualWielding(CombatStyle akSelf)`: returns `False`
- `Float GetAvoidThreatChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeDuelingCircleMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeDuelingFallbackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeFlankingFlankDistance(CombatStyle akSelf)`: returns `0.0`
- `Float GetCloseRangeFlankingStalkTime(CombatStyle akSelf)`: returns `0.0`
- `Float GetDefensiveMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetFlightDiveBombChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetFlightFlyingAttackChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetFlightHoverChance(CombatStyle akSelf)`: returns `0.0`
- `Float GetGroupOffensiveMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetLongRangeStrafeMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMagicMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeAttackStaggeredMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashAttackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashPowerAttackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeBashRecoiledMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleePowerAttackBlockingMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleePowerAttackStaggeredMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetMeleeSpecialAttackMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetOffensiveMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetRangedMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetShoutMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetStaffMult(CombatStyle akSelf)`: returns `0.0`
- `Float GetUnarmedMult(CombatStyle akSelf)`: returns `0.0`
- `SetAllowDualWielding(CombatStyle akSelf, Bool allow)`: does nothing
- `SetAvoidThreatChance(CombatStyle akSelf, Float chance)`: does nothing
- `SetCloseRangeDuelingCircleMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetCloseRangeDuelingFallbackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetCloseRangeFlankingFlankDistance(CombatStyle akSelf, Float mult)`: does nothing
- `SetCloseRangeFlankingStalkTime(CombatStyle akSelf, Float mult)`: does nothing
- `SetDefensiveMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetFlightDiveBombChance(CombatStyle akSelf, Float chance)`: does nothing
- `SetFlightFlyingAttackChance(CombatStyle akSelf, Float mult)`: does nothing
- `SetFlightHoverChance(CombatStyle akSelf, Float chance)`: does nothing
- `SetGroupOffensiveMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetLongRangeStrafeMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMagicMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeAttackStaggeredMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashAttackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashPowerAttackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeBashRecoiledMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleePowerAttackBlockingMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleePowerAttackStaggeredMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetMeleeSpecialAttackMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetOffensiveMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetRangedMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetShoutMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetStaffMult(CombatStyle akSelf, Float mult)`: does nothing
- `SetUnarmedMult(CombatStyle akSelf, Float mult)`: does nothing
- `Form GetForm(Form akSelf, String aKey)`: returns `None`
- `SetForm(Form akSelf, String aKey, Form newForm)`: does nothing
- `Enchantment GetBaseEnchantment(Enchantment akSelf)`: returns `None`
- `FormList GetKeywordRestrictions(Enchantment akSelf)`: returns `None`
- `SetKeywordRestrictions(Enchantment akSelf, FormList newKeywordList)`: does nothing
- `Form GetNthParent(Form akSelf, Int n)`: returns `None`
- `Int GetNumParents(Form akSelf)`: returns `0`
- `ClearFactionFlag(Faction akSelf, Int flag)`: does nothing
- `ClearVendor(Faction akSelf)`: does nothing
- `FormList GetBuySellList(Faction akSelf)`: returns `None`
- `ObjectReference GetMerchantContainer(Faction akSelf)`: returns `None`
- `Int GetVendorEndHour(Faction akSelf)`: returns `0`
- `Int GetVendorRadius(Faction akSelf)`: returns `0`
- `Int GetVendorStartHour(Faction akSelf)`: returns `0`
- `Bool IsFactionFlagSet(Faction akSelf, Int flag)`: returns `False`
- `Bool IsNotSellBuy(Faction akSelf)`: returns `False`
- `Bool IsVendor(Faction akSelf)`: returns `False`
- `MakeVendor(Faction akSelf)`: does nothing
- `Bool OnlyBuysStolenItems(Faction akSelf)`: returns `False`
- `SetBuySellList(Faction akSelf, FormList akList)`: does nothing
- `SetFactionFlag(Faction akSelf, Int flag)`: does nothing
- `SetMerchantContainer(Faction akSelf, ObjectReference akContainer)`: does nothing
- `SetNotSellBuy(Faction akSelf, Bool notSellBuy)`: does nothing
- `SetOnlyBuysStolenItems(Faction akSelf, Bool onlyStolen)`: does nothing
- `SetVendorEndHour(Faction akSelf, Int hour)`: does nothing
- `SetVendorRadius(Faction akSelf, Int radius)`: does nothing
- `SetVendorStartHour(Faction akSelf, Int hour)`: does nothing
- `Sound GetHarvestSound(Form akSelf)`: returns `None`  
  (Flora, TreeObject)
- `Form GetIngredient(Form akSelf)`: returns `None`  
  (Flora, TreeObject)
- `SetHarvestSound(Form akSelf, Sound akSoundDescriptor)`: does nothing  
  (Flora, TreeObject)
- `SetIngredient(Form akSelf, Form akIngredient)`: does nothing  
  (Flora, TreeObject)
- `TextureSet GetWorldModelNthTextureSet(Form akSelf, Int n)`: returns `None`
- `Int GetWorldModelNumTextureSets(Form akSelf)`: returns `0`
- `SetPlayerKnows(Form akSelf, Bool knows)`: does nothing
- `SetWorldModelNthTextureSet(Form akSelf, TextureSet nSet, Int n)`: does nothing
- `Form TempClone(Form akSelf)`: returns `None`
- `ObjectReference GetDialogueTarget()`: returns `None`
- `Float GetExperienceForLevel(Int currentLevel)`: returns `0.0`
- `Form GetHotkeyBoundObject(Int hotkey)`: returns `None`
- `Int GetNthTintMaskColor(Int n)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `String GetNthTintMaskTexturePath(Int n)`: returns `""`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Int GetNthTintMaskType(Int n)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Int GetNumTintMasks()`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Int GetNumTintsByType(Int type)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Float GetPlayerExperience()`: returns `0.0`
- `Bool GetPlayerMovementMode()`: returns `False`
- `Int GetSkillLegendaryLevel(String aActorValue)`: returns `0`  
  Skyrim's legendary skill resets; Fallout 4 has no skill levels to reset.
- `Int GetTintMaskColor(Int type, Int index)`: returns `0`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `String GetTintMaskTexturePath(Int type, Int index)`: returns `""`  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Bool IsObjectFavorited(Form aForm)`: returns `False`
- `LoadGame(String name)`: does nothing
- `SaveGame(String name)`: does nothing
- `SetNthTintMaskColor(Int n, Int color)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `SetNthTintMaskTexturePath(String path, Int n)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `SetPlayerExperience(Float exp)`: does nothing
- `SetPlayerLevel(Int level)`: does nothing
- `SetPlayersLastRiddenHorse(Actor horse)`: does nothing  
  Fallout 4 has no horses.
- `SetSkillLegendaryLevel(String aActorValue, Int level)`: does nothing  
  Skyrim's legendary skill resets; Fallout 4 has no skill levels to reset.
- `SetTintMaskColor(Int color, Int type, Int index)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `SetTintMaskTexturePath(String path, Int type, Int index)`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `UnbindObjectHotkey(Int hotkey)`: does nothing
- `UpdateHairColor()`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `UpdateTintMaskColors()`: does nothing  
  Skyrim's tint-mask face layers; Fallout 4 faces use its own tinting (LooksMenu / F4SE face morphs).
- `Form[] GetAllAmmo(String modName, Keyword[] keywords = None, Bool playable = true)`: returns `None`
- `Form[] GetAllArmor(String modName, Keyword[] keywords = None, Bool playable = true, Bool ignoreTemplates = true, Bool ignoreEnchantments = true, Bool onlyEnchanted = false, Bool ignoreSkin = true)`: returns `None`
- `Form[] GetAllBooks(String modName, Keyword[] keywords = None, Bool regular = true, Bool aSpell = false, Bool skill = false)`: returns `None`
- `Form[] GetAllIngredients(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllKeys(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllMiscItems(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllPotions(String modName, Keyword[] keywords = None, Bool potions = true, Bool food = false, Bool poison = false)`: returns `None`
- `Form[] GetAllScrolls(String modName, Keyword[] keywords = None)`: returns `None`
- `Form[] GetAllWeapons(String modName, Keyword[] keywords = None, Bool playable = true, Bool ignoreTemplates = true, Bool ignoreEnchantments = true, Bool onlyEnchanted = false, Int weaponTypes = -1)`: returns `None`
- `Int GetIndexOfExtraPart(HeadPart akSelf, HeadPart p)`: returns `0`
- `HeadPart GetNthExtraPart(HeadPart akSelf, Int n)`: returns `None`
- `Int GetNumExtraParts(HeadPart akSelf)`: returns `0`
- `Bool GetIsNthEffectKnown(Ingredient akSelf, Int index)`: returns `False`  
  Fallout 4 ingredients have no known-effect flags.
- `ClearEffectFlag(MagicEffect akSelf, Int flag)`: does nothing
- `Int GetArea(MagicEffect akSelf)`: returns `0`
- `Float GetBaseCost(MagicEffect akSelf)`: returns `0.0`
- `Form GetCastingArt(MagicEffect akSelf)`: returns `None`
- `Int GetCastingType(MagicEffect akSelf)`: returns `0`
- `Float GetCastTime(Form akSelf)`: returns `0.0`  
  (MagicEffect, Scroll, Spell)
- `Int GetDeliveryType(MagicEffect akSelf)`: returns `0`
- `Form GetEnchantArt(MagicEffect akSelf)`: returns `None`
- `EffectShader GetEnchantShader(MagicEffect akSelf)`: returns `None`
- `Spell GetEquipAbility(MagicEffect akSelf)`: returns `None`
- `Explosion GetExplosion(MagicEffect akSelf)`: returns `None`
- `Form GetHitEffectArt(MagicEffect akSelf)`: returns `None`
- `EffectShader GetHitShader(MagicEffect akSelf)`: returns `None`
- `ImageSpaceModifier GetImageSpaceMod(MagicEffect akSelf)`: returns `None`
- `ImpactDataSet GetImpactDataSet(MagicEffect akSelf)`: returns `None`
- `Light GetLight(MagicEffect akSelf)`: returns `None`
- `Perk GetPerk(Form akSelf)`: returns `None`  
  (MagicEffect, Scroll, Spell)
- `String GetResistance(MagicEffect akSelf)`: returns `""`
- `Int GetSkillLevel(MagicEffect akSelf)`: returns `0`
- `Float GetSkillUsageMult(MagicEffect akSelf)`: returns `0.0`
- `Sound[] GetSounds(MagicEffect akSelf)`: returns `None`
- `Bool IsEffectFlagSet(MagicEffect akSelf, Int flag)`: returns `False`
- `SetArea(MagicEffect akSelf, Int area)`: does nothing
- `SetAssociatedSkill(MagicEffect akSelf, String skill)`: does nothing
- `SetBaseCost(MagicEffect akSelf, Float cost)`: does nothing
- `SetCastingArt(MagicEffect akSelf, Form obj)`: does nothing
- `SetCastTime(MagicEffect akSelf, Float castTime)`: does nothing
- `SetEffectFlag(MagicEffect akSelf, Int flag)`: does nothing
- `SetEnchantArt(MagicEffect akSelf, Form obj)`: does nothing
- `SetEnchantShader(MagicEffect akSelf, EffectShader obj)`: does nothing
- `SetEquipAbility(MagicEffect akSelf, Spell obj)`: does nothing
- `SetExplosion(MagicEffect akSelf, Explosion obj)`: does nothing
- `SetHitEffectArt(MagicEffect akSelf, Form obj)`: does nothing
- `SetHitShader(MagicEffect akSelf, EffectShader obj)`: does nothing
- `SetImageSpaceMod(MagicEffect akSelf, ImageSpaceModifier obj)`: does nothing
- `SetImpactDataSet(MagicEffect akSelf, ImpactDataSet obj)`: does nothing
- `SetLight(MagicEffect akSelf, Light obj)`: does nothing
- `SetPerk(MagicEffect akSelf, Perk obj)`: does nothing
- `SetProjectile(MagicEffect akSelf, Projectile obj)`: does nothing
- `SetResistance(MagicEffect akSelf, String skill)`: does nothing
- `SetSkillLevel(MagicEffect akSelf, Int level)`: does nothing
- `SetSkillUsageMult(MagicEffect akSelf, Float usageMult)`: does nothing
- `SetNodeTextureSet(ObjectReference ref, String node, TextureSet tSet, Bool firstPerson)`: does nothing
- `CreateEnchantment(ObjectReference akSelf, Float maxCharge, MagicEffect[] effects, Float[] magnitudes, Int[] areas, Int[] durations)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `ObjectReference GetEnableParent(ObjectReference akSelf)`: returns `None`
- `Float GetItemCharge(ObjectReference akSelf)`: returns `0.0`  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `Float GetItemMaxCharge(ObjectReference akSelf)`: returns `0.0`  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `ReferenceAlias GetNthReferenceAlias(ObjectReference akSelf, Int n)`: returns `None`
- `Int GetNumReferenceAliases(ObjectReference akSelf)`: returns `0`
- `Potion GetPoison(ObjectReference akSelf)`: returns `None`  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `ReferenceAlias[] GetReferenceAliases(ObjectReference akSelf)`: returns `None`
- `Float GetTotalArmorWeight(ObjectReference akSelf)`: returns `0.0`
- `Bool IsHarvested(ObjectReference akSelf)`: returns `False`
- `Bool IsOffLimits(ObjectReference akSelf)`: returns `False`
- `ResetInventory(ObjectReference akSelf)`: does nothing
- `Bool SetDisplayName(ObjectReference akSelf, String name, Bool force = false)`: returns `False`
- `SetEnchantment(ObjectReference akSelf, Enchantment source, Float maxCharge)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `SetItemCharge(ObjectReference akSelf, Float charge)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `SetItemHealthPercent(ObjectReference akSelf, Float health)`: does nothing
- `SetItemMaxCharge(ObjectReference akSelf, Float maxCharge)`: does nothing  
  Skyrim's enchantment charge and poisons; Fallout 4 weapons have no charge or poison.
- `Form GetNthPart(Outfit akSelf, Int n)`: returns `None`
- `Int GetNumParts(Outfit akSelf)`: returns `0`
- `LeveledItem GetNthEntryLeveledList(Perk akSelf, Int n)`: returns `None`
- `Int GetNthEntryPriority(Perk akSelf, Int n)`: returns `0`
- `Quest GetNthEntryQuest(Perk akSelf, Int n)`: returns `None`
- `Int GetNthEntryRank(Perk akSelf, Int n)`: returns `0`
- `Spell GetNthEntrySpell(Perk akSelf, Int n)`: returns `None`
- `Int GetNthEntryStage(Perk akSelf, Int n)`: returns `0`
- `String GetNthEntryText(Perk akSelf, Int n)`: returns `""`
- `Float GetNthEntryValue(Perk akSelf, Int n, Int i)`: returns `0.0`
- `Int GetNumEntries(Perk akSelf)`: returns `0`
- `Bool SetNthEntryLeveledList(Perk akSelf, Int n, LeveledItem lList)`: returns `False`
- `Bool SetNthEntryPriority(Perk akSelf, Int n, Int priority)`: returns `False`
- `Bool SetNthEntryQuest(Perk akSelf, Int n, Quest newQuest)`: returns `False`
- `Bool SetNthEntryRank(Perk akSelf, Int n, Int rank)`: returns `False`
- `Bool SetNthEntrySpell(Perk akSelf, Int n, Spell newSpell)`: returns `False`
- `Bool SetNthEntryStage(Perk akSelf, Int n, Int stage)`: returns `False`
- `Bool SetNthEntryText(Perk akSelf, Int n, String newText)`: returns `False`
- `Bool SetNthEntryValue(Perk akSelf, Int n, Int i, Float value)`: returns `False`
- `Sound GetUseSound(Potion akSelf)`: returns `None`
- `Bool IsFood(Potion akSelf)`: returns `False`
- `Bool IsPoison(Potion akSelf)`: returns `False`
- `Bool AllowPCDialogue(Race akSelf)`: returns `False`
- `Bool AllowPickpocket(Race akSelf)`: returns `False`
- `Bool AvoidsRoads(Race akSelf)`: returns `False`
- `Bool CanFly(Race akSelf)`: returns `False`
- `Bool CanSwim(Race akSelf)`: returns `False`
- `Bool CantOpenDoors(Race akSelf)`: returns `False`
- `Bool CanWalk(Race akSelf)`: returns `False`
- `ClearAllowPCDialogue(Race akSelf)`: does nothing
- `ClearAllowPickpocket(Race akSelf)`: does nothing
- `ClearAvoidsRoads(Race akSelf)`: does nothing
- `ClearCantOpenDoors(Race akSelf)`: does nothing
- `ClearNoCombatInWater(Race akSelf)`: does nothing
- `ClearNoKNockdowns(Race akSelf)`: does nothing
- `ClearNoShadow(Race akSelf)`: does nothing
- `ClearRaceFlag(Race akSelf, Int n)`: does nothing
- `VoiceType GetDefaultVoiceType(Race akSelf, Bool female)`: returns `None`
- `Race GetNthPlayableRace(Int n)`: returns `None`
- `Int GetNumPlayableRaces()`: returns `0`
- `Bool IsChildRace(Race akSelf)`: returns `False`
- `Bool IsImmobile(Race akSelf)`: returns `False`
- `Bool IsNotPushable(Race akSelf)`: returns `False`
- `Bool IsRaceFlagSet(Race akSelf, Int n)`: returns `False`
- `MakeCanFly(Race akSelf)`: does nothing
- `MakeCanSwim(Race akSelf)`: does nothing
- `MakeCanWalk(Race akSelf)`: does nothing
- `MakeChildRace(Race akSelf)`: does nothing
- `MakeImmobile(Race akSelf)`: does nothing
- `MakeMobile(Race akSelf)`: does nothing
- `MakeNoKnockdowns(Race akSelf)`: does nothing
- `MakeNonChildRace(Race akSelf)`: does nothing
- `MakeNonFlying(Race akSelf)`: does nothing
- `MakeNonSwimming(Race akSelf)`: does nothing
- `MakeNonWalking(Race akSelf)`: does nothing
- `MakeNotPushable(Race akSelf)`: does nothing
- `MakePlayable(Race akSelf)`: does nothing
- `MakePushable(Race akSelf)`: does nothing
- `MakeUnplayable(Race akSelf)`: does nothing
- `Bool NoCombatInWater(Race akSelf)`: returns `False`
- `Bool NoKnockdowns(Race akSelf)`: returns `False`
- `Bool NoShadow(Race akSelf)`: returns `False`
- `SetAllowPCDialogue(Race akSelf)`: does nothing
- `SetAllowPickpocket(Race akSelf)`: does nothing
- `SetAvoidsRoads(Race akSelf)`: does nothing
- `SetCantOpenDoors(Race akSelf)`: does nothing
- `SetDefaultVoiceType(Race akSelf, Bool female, VoiceType voice)`: does nothing
- `SetNoCombatInWater(Race akSelf)`: does nothing
- `SetNoShadow(Race akSelf)`: does nothing
- `SetRaceFlag(Race akSelf, Int n)`: does nothing
- `Float GetNthRecoveryTime(Shout akSelf, Int n)`: returns `0.0`
- `WordOfPower GetNthWordOfPower(Shout akSelf, Int n)`: returns `None`
- `SetNthRecoveryTime(Shout akSelf, Int n, Float time)`: does nothing
- `SetNthSpell(Shout akSelf, Int n, Spell aSpell)`: does nothing
- `SetNthWordOfPower(Shout akSelf, Int n, WordOfPower aWoop)`: does nothing
- `Int GetGemSize(SoulGem akSelf)`: returns `0`  
  Fallout 4 has no soul gems.
- `Int GetSoulSize(SoulGem akSelf)`: returns `0`  
  Fallout 4 has no soul gems.
- `Sound GetDescriptor(Sound akSelf)`: returns `None`
- `Float GetDecibelAttenuation(Sound akSelf)`: returns `0.0`
- `Int GetDecibelVariance(Sound akSelf)`: returns `0`
- `Int GetFrequencyShift(Sound akSelf)`: returns `0`
- `Int GetFrequencyVariance(Sound akSelf)`: returns `0`
- `SetDecibelAttenuation(Sound akSelf, Float dbAttenuation)`: does nothing
- `SetDecibelVariance(Sound akSelf, Int dbVariance)`: does nothing
- `SetFrequencyShift(Sound akSelf, Int frequencyShift)`: does nothing
- `SetFrequencyVariance(Sound akSelf, Int frequencyVariance)`: does nothing
- `AddSpawn(Int handle, Form formToPlace, ObjectReference target, Float[] positionOffset, Float[] rotation, Int count = 1, Bool bForcePersist = false, Bool bInitiallyDisabled = false)`: does nothing
- `Cancel(Int handle)`: does nothing
- `ObjectReference[] Run(Int handle)`: returns `None`
- `Int SpawnerTask_Create()`: returns `0`
- `Int GetEffectiveMagickaCost(Spell akSelf, Actor caster)`: returns `0`
- `Int GetMagickaCost(Spell akSelf)`: returns `0`
- `String GetNthTexturePath(TextureSet akSelf, Int n)`: returns `""`
- `Int GetNumTexturePaths(TextureSet akSelf)`: returns `0`
- `SetNthTexturePath(TextureSet akSelf, Int n, String texturePath)`: does nothing
- `Bool IsTextInputEnabled()`: returns `False`
- `PushBoolA(Int handle, Bool[] args)`: does nothing
- `PushFloatA(Int handle, Float[] args)`: does nothing
- `PushIntA(Int handle, Int[] args)`: does nothing
- `PushStringA(Int handle, String[] args)`: does nothing
- `Int UICallback_Create(String menuName, String target)`: returns `0`
- `UICallback_PushBool(Int handle, Bool value)`: does nothing
- `UICallback_PushFloat(Int handle, Float value)`: does nothing
- `UICallback_PushInt(Int handle, Int value)`: does nothing
- `UICallback_PushString(Int handle, String value)`: does nothing
- `UICallback_Release(Int handle)`: does nothing
- `Bool UICallback_Send(Int handle)`: returns `False`
- `Int GetCritDamage(Weapon akSelf)`: returns `0`
- `Spell GetCritEffect(Weapon akSelf)`: returns `None`
- `Bool GetCritEffectOnDeath(Weapon akSelf)`: returns `False`
- `Static GetEquippedModel(Weapon akSelf)`: returns `None`
- `String GetResist(Weapon akSelf)`: returns `""`
- `String GetSkill(Weapon akSelf)`: returns `""`
- `Int GetWeaponType(Weapon akSelf)`: returns `0`
- `Bool IsBattleaxe(Weapon akSelf)`: returns `False`
- `Bool IsBow(Weapon akSelf)`: returns `False`
- `Bool IsDagger(Weapon akSelf)`: returns `False`
- `Bool IsGreatsword(Weapon akSelf)`: returns `False`
- `Bool IsMace(Weapon akSelf)`: returns `False`
- `Bool IsStaff(Weapon akSelf)`: returns `False`
- `Bool IsSword(Weapon akSelf)`: returns `False`
- `Bool IsWarAxe(Weapon akSelf)`: returns `False`
- `Bool IsWarhammer(Weapon akSelf)`: returns `False`
- `SetCritDamage(Weapon akSelf, Int damage)`: does nothing
- `SetCritEffect(Weapon akSelf, Spell ce)`: does nothing
- `SetCritEffectOnDeath(Weapon akSelf, Bool ceod)`: does nothing
- `SetEquippedModel(Weapon akSelf, Static model)`: does nothing
- `SetResist(Weapon akSelf, String resist)`: does nothing
- `SetSkill(Weapon akSelf, String skill)`: does nothing
- `SetWeaponType(Weapon akSelf, Int type)`: does nothing
- `Weapon Weapon_GetTemplate(Weapon akSelf)`: returns `None`
- `Float GetFogDistance(Weather akSelf, Bool day, Int type)`: returns `0.0`
- `Float GetSunDamage(Weather akSelf)`: returns `0.0`
- `Float GetSunGlare(Weather akSelf)`: returns `0.0`
- `Float GetWindDirection(Weather akSelf)`: returns `0.0`
- `Float GetWindDirectionRange(Weather akSelf)`: returns `0.0`
- `String GetDisplayName(Actor akActor, Int handSlot, Int slotMask)`: returns `""`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Enchantment GetEnchantment(Actor akActor, Int handSlot, Int slotMask)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Float GetItemHealthPercent(Actor akActor, Int handSlot, Int slotMask)`: returns `0.0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_CreateEnchantment(Actor akActor, Int handSlot, Int slotMask, Float maxCharge, MagicEffect[] effects, Float[] magnitudes, Int[] areas, Int[] durations)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Float WornObject_GetItemCharge(Actor akActor, Int handSlot, Int slotMask)`: returns `0.0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Float WornObject_GetItemMaxCharge(Actor akActor, Int handSlot, Int slotMask)`: returns `0.0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `ReferenceAlias WornObject_GetNthReferenceAlias(Actor akActor, Int handSlot, Int slotMask, Int n)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Int WornObject_GetNumReferenceAliases(Actor akActor, Int handSlot, Int slotMask)`: returns `0`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Potion WornObject_GetPoison(Actor akActor, Int handSlot, Int slotMask)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `ReferenceAlias[] WornObject_GetReferenceAliases(Actor akActor, Int handSlot, Int slotMask)`: returns `None`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `Bool WornObject_SetDisplayName(Actor akActor, Int handSlot, Int slotMask, String name, Bool force = false)`: returns `False`  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_SetEnchantment(Actor akActor, Int handSlot, Int slotMask, Enchantment source, Float maxCharge)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_SetItemHealthPercent(Actor akActor, Int handSlot, Int slotMask, Float health)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
- `WornObject_SetItemMaxCharge(Actor akActor, Int handSlot, Int slotMask, Float maxCharge)`: does nothing  
  Skyrim's per-hand worn instance data (charge, poison, enchantment); Fallout 4 weapons and armor carry instance data through object mods instead.
