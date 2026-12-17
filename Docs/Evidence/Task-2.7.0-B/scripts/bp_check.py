"""Task 2.7.0-B post-C++-change Blueprint load/status/CDO compatibility check (read-only)."""
import unreal
import traceback


def main():
    ELS = unreal.EditorLoadingAndSavingUtils
    AR = unreal.AssetRegistryHelpers.get_asset_registry()
    BEL = unreal.BlueprintEditorLibrary
    res = {"dirty_before": len(ELS.get_dirty_content_packages()), "dirty_maps_before": len(ELS.get_dirty_map_packages()), "blueprints": {}, "cdo": {}, "not_up_to_date": [], "dispatch_lib": False}
    paths = [
        "/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter",
        "/Game/NineHeavensRPG/Characters/Dummy/BP_NHRPG_TrainingDummy",
        "/Game/NineHeavensRPG/Characters/Player/AnimationBlueprints/ABP_NHRPGCharacter",
        "/Game/NineHeavensRPG/UI/HUD/WBP_NHRPG_HUD",
        "/Game/NineHeavensRPG/UI/HUD/WBP_NHRPG_AttributeBars",
        "/Game/NineHeavensRPG/UI/HUD/WBP_NHRPG_SkillBar",
        "/Game/NineHeavensRPG/UI/HUD/WBP_NHRPG_DummyHealthBar",
        "/Game/NineHeavensRPG/UI/Menus/WBP_NHRPG_PauseMenu",
    ]
    objs = {}
    for p in paths:
        try:
            a = unreal.load_asset(p)
            objs[p] = a
            entry = {"class": a.get_class().get_path_name() if a else None, "status": str(a.status) if a and hasattr(a, "status") else None,
                     "parent": str(BEL.get_blueprint_parent_class(a)) if a else None, "loaded": a is not None}
            res["blueprints"][p] = entry
            print("B27_BP_LOAD", p, "|", str(entry)[:420])
        except Exception as ex:
            res["blueprints"][p] = {"loaded": False, "error": str(ex)[:250]}
            print("B27_BP_LOAD_ERR", p, repr(ex)[:250])
    for p in ("/Game/ThirdPerson/Blueprints/BP_ThirdPersonCharacter", "/Game/NineHeavensRPG/Characters/Dummy/BP_NHRPG_TrainingDummy"):
        try:
            bp = objs[p]
            cdo = unreal.get_default_object(bp.generated_class())
            attr = cdo.get_editor_property("AttributeComponent")
            vals = {k: float(attr.get_editor_property(k)) for k in ("health", "max_health", "mana", "max_mana", "stamina", "max_stamina")}
            vals["level"] = int(attr.get_editor_property("level"))
            res["cdo"][p] = {"attribute": vals}
            print("B27_CDO_ATTR", p, vals)
            try:
                cc = cdo.get_editor_property("CombatComponent")
                vals2 = {k: float(cc.get_editor_property(k)) for k in ("attack_damage", "attack_cooldown", "attack_range", "attack_sweep_radius", "attack_origin_forward_offset", "attack_origin_height_offset", "attack_damage_multiplier", "critical_multiplier")}
                res["cdo"][p]["combat"] = vals2
                print("B27_CDO_COMBAT", p, vals2)
            except Exception:
                res["cdo"][p]["combat"] = None
                print("B27_CDO_COMBAT_NONE", p)
        except Exception as ex:
            res["cdo"][p] = {"error": str(ex)[:250]}
            print("B27_CDO_ERR", p, repr(ex)[:250])
    assets = AR.get_assets_by_path("/Game", recursive=True, include_only_on_disk_assets=True)
    loaded = 0
    for a in assets:
        cn = str(a.asset_class_path.asset_name)
        if cn in ("Blueprint", "WidgetBlueprint", "AnimBlueprint", "ControlRigBlueprint"):
            bp = a.get_asset()
            loaded += 1
            st = str(getattr(bp, "status", "?"))
            if "BS_UP_TO_DATE" not in st:
                res["not_up_to_date"].append({"asset": str(a.package_name), "status": st})
    res["all_blueprint_assets_loaded"] = loaded
    res["asset_count"] = len(assets)
    res["dispatch_library_available"] = hasattr(unreal, "NHRPGDamageDispatchLibrary")
    res["dispatch_library_methods"] = [n for n in dir(unreal.NHRPGDamageDispatchLibrary) if "dispatch" in n.lower() or "damage" in n.lower()] if res["dispatch_library_available"] else []
    res["dirty_after"] = len(ELS.get_dirty_content_packages())
    res["dirty_maps_after"] = len(ELS.get_dirty_map_packages())
    res["dirty_package_names"] = [str(x) for x in ELS.get_dirty_content_packages()][:20]
    print("B27_SUMMARY", res["asset_count"], loaded, res["not_up_to_date"], res["dispatch_library_available"], res["dispatch_library_methods"], "dirty=", res["dirty_after"], res["dirty_maps_after"])
    return res


traceback.print_exc if False else None
bp_check_result = main()
bp_check_result
