"""Task 2.7.0-B U01-U18: unified damage dispatch / shield / source / event timing PIE suite.
Real UE5.9 PIE via Unreal MCP; real InputToolset keys for player attacks; fixtures only for positioning,
shield activation on summoned target characters, health/mana restore and direct dispatcher/legacy API calls.
"""
import sys
import asyncio
import math
import time
import unreal

sys.path.insert(0, r"[PROJECT_ROOT]\Saved\Task262")
import nhrpg_fulltest_lib as L

L.call_tool = call_tool


def dmg_info(base=20.0, mult=1.0):
    info = unreal.NHRPGDamageInfo()
    info.set_editor_property("base_damage", float(base))
    info.set_editor_property("damage_multiplier", float(mult))
    return info


def rget(res, key, default=None):
    try:
        return res.get_editor_property(key)
    except Exception:
        return default


def dispatch(target, info, instigator, causer):
    return unreal.NHRPGDamageDispatchLibrary.dispatch_combat_damage_to_actor(target, info, instigator, causer)


def cname(actor):
    if not actor:
        return None
    try:
        return str(actor.get_name())
    except Exception:
        return None


def causer_name(attr):
    try:
        c = attr.get_last_damage_causer()
        return cname(c) if c else None
    except Exception:
        return None


def died_count(attr):
    return int(attr.get_editor_property("died_event_count"))


def snap_target(t):
    attr = t.get_component_by_class(unreal.NHRPGAttributeComponent)
    sc = t.get_component_by_class(unreal.NHRPGSkillComponent)
    return {
        "hp": round(float(attr.health), 3),
        "max_hp": round(float(attr.max_health), 3),
        "mana": round(float(attr.mana), 3),
        "dead": bool(attr.is_dead()),
        "died_count": died_count(attr),
        "causer": causer_name(attr),
        "shield_active": bool(sc.is_shield_active()) if sc else False,
        "shield_reduction": round(float(sc.get_shield_damage_reduction()), 3) if sc else 0.0,
        "shield_remaining": round(float(sc.get_shield_remaining_time()), 3) if sc else 0.0,
    }


async def spawn_character(x, y, yaw=180.0, z=96.0):
    w, pc, pawn, sc, cc, attr = L.ctx()
    before = set(a.get_name() for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.NHRPGCharacter))
    unreal.SystemLibrary.execute_console_command(w, "Summon /Script/NineHeavensRPG.NHRPGCharacter")
    await asyncio.sleep(0.4)
    target = None
    for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.NHRPGCharacter):
        if a.get_name() not in before:
            target = a
            break
    if target:
        target.set_actor_location(unreal.Vector(float(x), float(y), float(z)), False, True)
        target.set_actor_rotation(unreal.Rotator(pitch=0.0, yaw=float(yaw), roll=0.0), False)
        await asyncio.sleep(0.35)
    return target


def destroy_actor_safe(a):
    try:
        if a:
            a.destroy_actor()
    except Exception:
        pass


async def shield_target(t):
    sc = t.get_component_by_class(unreal.NHRPGSkillComponent)
    cast = bool(sc.try_cast_skill(3))
    await asyncio.sleep(0.12)
    return cast, bool(sc.is_shield_active()), round(float(sc.get_shield_damage_reduction()), 3)


def T(passed, **kw):
    d = {"passed": bool(passed)}
    d.update(kw)
    return d


async def main():
    w, pc, pawn, sc, cc, attr = L.ctx()
    out = {
        "suite": "U01-U18",
        "task": "2.7.0-B",
        "world": w.get_path_name(),
        "engine": "UE 5.9.0 real PIE",
        "pawn": pawn.get_class().get_path_name(),
        "tests": {},
        "notes": [
            "真实 InputToolset.ApplyKey 仅用于玩家普通攻击/技能；U11/U12 等直接调用统一分发入口的薄适配层 NHRPGDamageDispatchLibrary.DispatchCombatDamageToActor",
            "Shielded character target fixtures are native ANHRPGCharacter summoned via console, positioned, and cast their own QiShield via TryCastSkill(3) (same fixture method as A03)",
            "RestoreHealth/RestoreMana/reset_dummy/position changes are test fixtures only; no health fields are written directly",
        ],
    }
    tests = out["tests"]
    L.reset_dummies()
    L.restore_mana()
    L.restore_health()
    await asyncio.sleep(0.25)

    # ---------------- U01 basic attack -> shielded ANHRPGCharacter target: 10 not 20 ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health()
    t = await spawn_character(0.0, -700.0, 180.0)
    try:
        await L.place(-150.0, -700.0, 0.0)
        if t:
            cast_ok, shield_on, red = await shield_target(t)
            await asyncio.sleep(0.1)
            before = snap_target(t)
            r = await L.apply_key("LeftMouseButton", 0.05)
            await asyncio.sleep(0.3)
            after = snap_target(t)
            inp = L.in_summary(r)
            ci = after["causer"] == pawn.get_name()
            passed = (cast_ok and shield_on and red == 0.5 and before["hp"] == 100.0 and after["hp"] == 90.0
                      and round(before["hp"] - after["hp"], 3) == 10.0 and after["died_count"] == before["died_count"]
                      and inp.get("handledTicks", 0) > 0 and any("IA_Attack" in m for m in inp.get("mappedTo", []))
                      and ci)
            tests["U01"] = T(passed, title="普通攻击统一分发（带盾角色目标 20→10）", method="真实 LMB 经 InputToolset；控制台 Summon 原生 ANHRPGCharacter 夹具，目标自身 TryCastSkill(3) 开启50%护盾；玩家(-150,-700)面向目标(0,-700)",
                             target_fixture="native ANHRPGCharacter", shield={"cast_ok": cast_ok, "active": shield_on, "reduction": red},
                             target_before=before, target_after=after, delta=round(before["hp"] - after["hp"], 3), causer_is_player=ci, input=inp)
    finally:
        destroy_actor_safe(t)
    await asyncio.sleep(0.2)

    # ---------------- U02 QiBlade -> shielded character target: 15 (not 30/7.5) ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health()
    t = await spawn_character(150.0, -700.0, 180.0)
    try:
        await L.place(-220.0, -700.0, 0.0)
        if t:
            cast_ok, shield_on, red = await shield_target(t)
            await asyncio.sleep(0.1)
            before = snap_target(t)
            mb = L.snap_main()
            r = await L.apply_key("One", 0.05)
            await asyncio.sleep(0.55)
            after = snap_target(t)
            ma = L.snap_main()
            inp = L.in_summary(r)
            passed = (cast_ok and shield_on and red == 0.5 and before["hp"] == 100.0 and after["hp"] == 85.0
                      and round(before["hp"] - after["hp"], 3) == 15.0 and after["died_count"] == before["died_count"]
                      and after["causer"] == pawn.get_name() and inp.get("handledTicks", 0) > 0
                      and any("IA_Skill1" in m for m in inp.get("mappedTo", []))
                      and ma["casts"][0] == mb["casts"][0] + 1 and abs((ab := L.attr_snap(attr))["mana"] - (mb["mana"] - 20.0)) < 0.01
                      and ma["outcome"] == "Cast" and ma["projectiles"] == 0)
            tests["U02"] = T(passed, title="剑气斩统一分发（带盾角色目标 30→15，单次减伤）", method="真实 One；Summon 原生 ANHRPGCharacter 目标(+150,-700)，目标自查开盾50%；玩家(-220,-700) yaw0",
                             target_before=before, target_after=after, delta=round(before["hp"] - after["hp"], 3),
                             shield={"cast_ok": cast_ok, "active": shield_on, "reduction": red}, causer_is_player=(after["causer"] == pawn.get_name()),
                             input=inp, player_mana_before=mb["mana"], player_mana_after=L.attr_snap(attr)["mana"], casts_after=ma["casts"], projectiles_after=ma["projectiles"])
    finally:
        destroy_actor_safe(t)
    await asyncio.sleep(0.2)

    # ---------------- U03 BladeRing -> shielded character target: 12 (not 24/6) ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health()
    # Move Dummy_Far well outside ring sphere overlap (280 + ~38 capsule radius); fixture positioning only.
    L.move_dummy(L.dummies()["Dummy_Far"], 500.0, -600.0)
    await asyncio.sleep(0.08)
    t = await spawn_character(60.0, -700.0, 180.0)
    try:
        await L.place(-100.0, -700.0, 0.0)
        if t:
            cast_ok, shield_on, red = await shield_target(t)
            await asyncio.sleep(0.1)
            before = snap_target(t)
            db = L.snap_dummies()
            mb = L.snap_main()
            r = await L.apply_key("Two", 0.05)
            await asyncio.sleep(0.5)
            after = snap_target(t)
            da = L.snap_dummies()
            ma = L.snap_main()
            inp = L.in_summary(r)
            other_unchanged = all(abs(float(da[k]["hp"]) - float(db[k]["hp"])) < 0.001 for k in db)
            passed = (cast_ok and shield_on and red == 0.5 and before["hp"] == 100.0 and after["hp"] == 88.0
                      and round(before["hp"] - after["hp"], 3) == 12.0 and after["died_count"] == before["died_count"]
                      and after["causer"] == pawn.get_name() and other_unchanged and inp.get("handledTicks", 0) > 0
                      and any("IA_Skill2" in m for m in inp.get("mappedTo", []))
                      and ma["casts"][1] == mb["casts"][1] + 1 and ma["outcome"] == "Cast")
            tests["U03"] = T(passed, title="剑影环斩统一分发（带盾角色目标 24→12，单次减伤）", method="真实 Two；Summon 原生 ANHRPGCharacter 目标(+60,-700)，目标自查开盾50%；玩家(-100,-700) yaw0；夹具将Dummy_Far移到(500,-600)使其在环斩范围外，其他木桩不在范围",
                             target_before=before, target_after=after, delta=round(before["hp"] - after["hp"], 3),
                             shield={"cast_ok": cast_ok, "active": shield_on, "reduction": red}, causer_is_player=(after["causer"] == pawn.get_name()),
                             other_dummies_unchanged=other_unchanged, other_dummies_before={k: db[k]["hp"] for k in db}, other_dummies_after={k: da[k]["hp"] for k in da},
                             input=inp, casts_after=ma["casts"], effects_after=ma["effects"])
    finally:
        destroy_actor_safe(t)
    await asyncio.sleep(0.2)

    # ---------------- U04 QiDash -> shielded character target: 10 (not 20/5) ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health()
    t = await spawn_character(0.0, -700.0, 180.0)
    try:
        await L.place(-220.0, -700.0, 0.0)
        if t:
            cast_ok, shield_on, red = await shield_target(t)
            await asyncio.sleep(0.1)
            before = snap_target(t)
            mb = L.snap_main()
            r = await L.apply_key("Three", 0.05)
            await asyncio.sleep(0.55)
            after = snap_target(t)
            ma = L.snap_main()
            inp = L.in_summary(r)
            moved = math.hypot(ma["loc"][0] - mb["loc"][0], ma["loc"][1] - mb["loc"][1])
            passed = (cast_ok and shield_on and red == 0.5 and before["hp"] == 100.0 and after["hp"] == 90.0
                      and round(before["hp"] - after["hp"], 3) == 10.0 and after["died_count"] == before["died_count"]
                      and after["causer"] == pawn.get_name() and inp.get("handledTicks", 0) > 0
                      and any("IA_Skill3" in m for m in inp.get("mappedTo", []))
                      and ma["casts"][2] == mb["casts"][2] + 1 and ma["outcome"] == "Cast" and 595.0 <= moved <= 605.0
                      and ma["projectiles"] == 0)
            tests["U04"] = T(passed, title="御剑突进统一分发（带盾角色目标 20→10，单次减伤）", method="真实 Three；Summon 原生 ANHRPGCharacter 目标(0,-700)，目标自查开盾50%；玩家(-220,-700) yaw0 沿+X突进穿过目标",
                             target_before=before, target_after=after, delta=round(before["hp"] - after["hp"], 3),
                             shield={"cast_ok": cast_ok, "active": shield_on, "reduction": red}, causer_is_player=(after["causer"] == pawn.get_name()),
                             displacement_2d=round(moved, 3), input=inp, casts_after=ma["casts"], effects_after=ma["effects"], projectiles_after=ma["projectiles"])
    finally:
        destroy_actor_safe(t)
    await asyncio.sleep(0.2)

    # ---------------- U05 character target shield applied exactly once (dispatcher -> receiver -> attr) ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health()
    t = await spawn_character(60.0, -700.0, 180.0)
    try:
        if t:
            cast_ok, shield_on, red = await shield_target(t)
            await asyncio.sleep(0.08)
            before = snap_target(t)
            res = dispatch(t, dmg_info(40.0, 1.0), pawn, pawn)
            applied = float(rget(res, "applied_damage", 0.0)); final = float(rget(res, "final_damage", 0.0)); b_applied = bool(rget(res, "applied", False))
            await asyncio.sleep(0.08)
            after = snap_target(t)
            passed = (cast_ok and shield_on and red == 0.5 and before["hp"] == 100.0 and after["hp"] == 80.0
                      and abs(applied - 20.0) < 0.01 and abs(final - 20.0) < 0.01 and b_applied
                      and round(before["hp"] - after["hp"], 3) == 20.0 and after["causer"] == pawn.get_name())
            tests["U05"] = T(passed, title="角色目标护盾只应用一次（40→20，而非40/10）", method="Summon 带盾原生 ANHRPGCharacter 目标，直接调用统一分发适配层 DamageInfo(40×1.0)，验证角色接收修正一次后仅扣血一次",
                             shield={"cast_ok": cast_ok, "active": shield_on, "reduction": red}, target_before=before, target_after=after,
                             dispatcher_result={"applied": applied, "final": final, "accepted": b_applied}, delta=round(before["hp"] - after["hp"], 3))
    finally:
        destroy_actor_safe(t)
    await asyncio.sleep(0.2)

    # ---------------- U06 non-character dummy target: 20/30/24/20 under unified dispatch ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health()
    u06 = {}
    near = L.dummies()["Dummy_Near"]
    # basic
    L.reset_dummies(); await L.place(-200.0, 0.0, 0.0); near = L.dummies()["Dummy_Near"]
    b = L.snap_dummy(near); r = await L.apply_key("LeftMouseButton", 0.05); await asyncio.sleep(0.28); a = L.snap_dummy(near); inp = L.in_summary(r)
    u06["basic"] = {"before": b["hp"], "after": a["hp"], "delta": round(b["hp"] - a["hp"], 3), "causer_is_player": causer_name(near.get_attribute_component()) == pawn.get_name(), "input": inp}
    # qi blade
    await L.wait_cd(sc, 0, 0.15); L.reset_dummies(); L.restore_mana(); await L.place(-220.0, -70.0, 17.65); near = L.dummies()["Dummy_Near"]
    b = L.snap_dummy(near); r = await L.apply_key("One", 0.05); await asyncio.sleep(0.55); a = L.snap_dummy(near); inp = L.in_summary(r)
    u06["qiblade"] = {"before": b["hp"], "after": a["hp"], "delta": round(b["hp"] - a["hp"], 3), "causer_is_player": causer_name(near.get_attribute_component()) == pawn.get_name(), "input": inp}
    # blade ring
    await L.wait_cd(sc, 1, 0.15); L.reset_dummies(); L.restore_mana(); await L.place(-220.0, -70.0, 17.65); near = L.dummies()["Dummy_Near"]
    b = L.snap_dummy(near); r = await L.apply_key("Two", 0.05); await asyncio.sleep(0.5); a = L.snap_dummy(near); inp = L.in_summary(r)
    u06["bladering"] = {"before": b["hp"], "after": a["hp"], "delta": round(b["hp"] - a["hp"], 3), "causer_is_player": causer_name(near.get_attribute_component()) == pawn.get_name(), "input": inp}
    # qi dash
    await L.wait_cd(sc, 2, 0.15); L.reset_dummies(); L.restore_mana(); await L.place(-220.0, -70.0, 17.65); near = L.dummies()["Dummy_Near"]
    b = L.snap_dummy(near); r = await L.apply_key("Three", 0.05); await asyncio.sleep(0.55); a = L.snap_dummy(near); inp = L.in_summary(r)
    u06["qidash"] = {"before": b["hp"], "after": a["hp"], "delta": round(b["hp"] - a["hp"], 3), "causer_is_player": causer_name(near.get_attribute_component()) == pawn.get_name(), "input": inp}
    expected = {"basic": 20.0, "qiblade": 30.0, "bladering": 24.0, "qidash": 20.0}
    passed = all(abs(u06[k]["before"] - 100.0) < 0.01 and abs(u06[k]["delta"] - expected[k]) < 0.01 and u06[k]["causer_is_player"] and u06[k]["input"].get("handledTicks", 0) > 0 for k in expected)
    tests["U06"] = T(passed, title="非角色目标（木桩）正常扣血：普攻/剑气斩/环斩/突进 = 20/30/24/20", method="真实 LMB/One/Two/Three 依次对 Dummy_Near（每次 reset 到100并等待相应冷却），验证木桩不套用玩家护盾/仍走属性组件兜底", results=u06, expected=expected)

    # ---------------- U07 damage applied exactly once (single OnDamaged callback, one HP delta) ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); near = L.dummies()["Dummy_Near"]; near_attr = near.get_attribute_component()
    events = []
    def on_dmg_once(damage, remaining):
        events.append({"causer": causer_name(near_attr), "damage": float(damage), "remaining": float(remaining)})
    near_attr.on_damaged.add_callable(on_dmg_once)
    try:
        before = L.snap_dummy(near)
        res = dispatch(near, dmg_info(20.0, 1.0), pawn, pawn)
        await asyncio.sleep(0.08)
        after = L.snap_dummy(near)
        applied = float(rget(res, "applied_damage", 0.0)); final = float(rget(res, "final_damage", 0.0)); b_applied = bool(rget(res, "applied", False))
        passed = (before["hp"] == 100.0 and after["hp"] == 80.0 and round(before["hp"] - after["hp"], 3) == 20.0
                  and len(events) == 1 and abs(applied - 20.0) < 0.01 and abs(final - 20.0) < 0.01 and b_applied
                  and after["died_event_count"] == before["died_event_count"])
        tests["U07"] = T(passed, title="伤害只应用一次（统一分发调用：HP 100→80，OnDamaged 仅1次）", method="直接统一分发适配层 Info(20×1.0) 对 Dummy_Near；OnDamaged 回调计数；验证 applied=final=20 且单次扣血/单次事件",
                         target_before=before, target_after=after, delta=round(before["hp"] - after["hp"], 3), result={"applied": applied, "final": final, "accepted": b_applied}, on_damaged_callbacks=events)
    finally:
        near_attr.on_damaged.remove_callable(on_dmg_once)
    await asyncio.sleep(0.1)

    # ---------------- U08 DamageCauser recorded correctly (distinct from Instigator) ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); near = L.dummies()["Dummy_Near"]; far = L.dummies()["Dummy_Far"]; near_attr = near.get_attribute_component()
    before = L.snap_dummy(near)
    res = dispatch(near, dmg_info(20.0, 1.0), pawn, far)
    await asyncio.sleep(0.08)
    after = L.snap_dummy(near)
    recorded = causer_name(near_attr)
    passed = (before["hp"] == 100.0 and after["hp"] == 80.0 and round(before["hp"] - after["hp"], 3) == 20.0
              and recorded == far.get_name() and recorded != pawn.get_name() and bool(rget(res, "applied", False)))
    tests["U08"] = T(passed, title="DamageCauser 正确记录（Instigator≠Causer时记录Causer）", method="直接统一分发：Target=Dummy_Near, Instigator=玩家, DamageCauser=Dummy_Far；验证目标记录 Causer=Dummy_Far 而非 Instigator",
                     target_before=before, target_after=after, delta=round(before["hp"] - after["hp"], 3), instigator=cname(pawn), expected_causer=cname(far), recorded_causer=recorded)

    # ---------------- U09 OnDamaged event reads current damage source ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); near = L.dummies()["Dummy_Near"]; far = L.dummies()["Dummy_Far"]; near_attr = near.get_attribute_component()
    # old source = Dummy_Far, nonlethal 5
    near.apply_combat_damage(dmg_info(5.0, 1.0), far)
    await asyncio.sleep(0.08)
    old = snap_target(near)
    await L.place(-200.0, 0.0, 0.0)
    seen = []
    def on_dmg_src(damage, remaining):
        seen.append({"causer": causer_name(near_attr), "damage": float(damage), "remaining": float(remaining)})
    near_attr.on_damaged.add_callable(on_dmg_src)
    try:
        r = await L.apply_key("LeftMouseButton", 0.05)
        await asyncio.sleep(0.3)
        after = snap_target(near)
        inp = L.in_summary(r)
        passed = (old["hp"] == 95.0 and old["causer"] == far.get_name() and after["hp"] == 75.0
                  and round(old["hp"] - after["hp"], 3) == 20.0 and len(seen) == 1 and seen[0]["causer"] == pawn.get_name()
                  and after["causer"] == pawn.get_name() and inp.get("handledTicks", 0) > 0)
        tests["U09"] = T(passed, title="OnDamaged 事件读取本次伤害来源（旧来源Dummy_Far，真实普攻本次来源=玩家）", method="先将 Dummy_Near 旧来源设为 Dummy_Far（直接 ApplyCombatDamage 5），再真实 LMB 命中；OnDamaged 回调内读取 GetLastDamageCauser",
                         before_real_attack=old, after_real_attack=after, delta=round(old["hp"] - after["hp"], 3), on_damaged_seen=seen, input=inp)
    finally:
        near_attr.on_damaged.remove_callable(on_dmg_src)
    await asyncio.sleep(0.1)

    # ---------------- U10 OnDied event reads current lethal killer ----------------
    await L.wait_cd(sc, 0, 0.15); L.reset_dummies(); L.restore_mana(); L.restore_health(); near = L.dummies()["Dummy_Near"]; near_attr = near.get_attribute_component()
    # old source = Dummy_Far; pre-damage 80 -> HP20 (alive); then real QiBlade lethal (30)
    far = L.dummies()["Dummy_Far"]
    near.apply_combat_damage(dmg_info(80.0, 1.0), far)
    await asyncio.sleep(0.08)
    old = snap_target(near)
    await L.place(-220.0, -70.0, 17.65)
    died_seen = []
    def on_died_src(dead_component):
        died_seen.append({"causer": causer_name(near_attr), "component_arg_name": str(getattr(dead_component, "get_name", lambda: None)())})
    near_attr.on_died.add_callable(on_died_src)
    try:
        r = await L.apply_key("One", 0.05)
        await asyncio.sleep(0.55)
        after = snap_target(near)
        inp = L.in_summary(r)
        passed = (old["hp"] == 20.0 and old["causer"] == far.get_name() and after["hp"] == 0.0 and after["dead"]
                  and after["died_count"] == old["died_count"] + 1 and len(died_seen) == 1 and died_seen[0]["causer"] == pawn.get_name()
                  and after["causer"] == pawn.get_name() and inp.get("handledTicks", 0) > 0)
        tests["U10"] = T(passed, title="OnDied 事件读取本次击杀来源（旧来源Dummy_Far，QiBlade真实击杀来源=玩家）", method="先以 Dummy_Far 为来源施加80夹具伤害（Dummy_Near 100→20，旧来源=Dummy_Far），绑定 OnDied，再真实 One 剑气斩致死；OnDied 回调内读取 GetLastDamageCauser",
                         before_lethal=old, after_lethal=after, delta=round(old["hp"] - after["hp"], 3), died_seen=died_seen, input=inp)
    finally:
        near_attr.on_died.remove_callable(on_died_src)
    await asyncio.sleep(0.1)

    # ---------------- U11 invalid/disallowed attacker does not change source or HP ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); near = L.dummies()["Dummy_Near"]; far = L.dummies()["Dummy_Far"]; near_attr = near.get_attribute_component()
    near.apply_combat_damage(dmg_info(5.0, 1.0), far)
    await asyncio.sleep(0.08)
    before = snap_target(near)  # hp95, source far
    # (a) self as Instigator (disallowed self-damage / invalid attacker)
    res_self_i = dispatch(near, dmg_info(20.0, 1.0), near, pawn)
    await asyncio.sleep(0.08)
    after_self_i = snap_target(near)
    # (b) self as DamageCauser with valid instigator
    res_self_c = dispatch(near, dmg_info(20.0, 1.0), pawn, near)
    await asyncio.sleep(0.08)
    after_self_c = snap_target(near)
    u11 = {"before": before, "after_self_instigator": after_self_i, "after_self_causer": after_self_c,
           "self_instigator_result": {"applied": float(rget(res_self_i, "applied_damage", -1.0)), "accepted": bool(rget(res_self_i, "applied", True))},
           "self_causer_result": {"applied": float(rget(res_self_c, "applied_damage", -1.0)), "accepted": bool(rget(res_self_c, "applied", True))}}
    # optional destroyed-actor instigator probe (depending on Python binding acceptance)
    tmp = None
    try:
        w, pc, pawn2, sc2, cc2, attr2 = L.ctx()
        before_dummies = set(a.get_name() for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.NHRPGTrainingDummy))
        unreal.SystemLibrary.execute_console_command(w, "Summon /Script/NineHeavensRPG.NHRPGTrainingDummy")
        await asyncio.sleep(0.25)
        for a in unreal.GameplayStatics.get_all_actors_of_class(w, unreal.NHRPGTrainingDummy):
            if a.get_name() not in before_dummies:
                tmp = a; break
        if tmp:
            tmp.destroy_actor()
            await asyncio.sleep(0.1)
            res_dead = dispatch(near, dmg_info(20.0, 1.0), tmp, pawn)
            await asyncio.sleep(0.08)
            after_dead = snap_target(near)
            u11["destroyed_instigator_result"] = {"executed": True, "applied": float(rget(res_dead, "applied_damage", -1.0)), "accepted": bool(rget(res_dead, "applied", True)), "after": after_dead}
        else:
            u11["destroyed_instigator_result"] = {"executed": False, "reason": "temporary dummy spawn not found"}
    except Exception as ex:
        u11["destroyed_instigator_result"] = {"executed": False, "reason": str(ex)[:200]}
    passed = (before["hp"] == 95.0 and after_self_i["hp"] == 95.0 and after_self_c["hp"] == 95.0
              and after_self_i["causer"] == far.get_name() and after_self_c["causer"] == far.get_name()
              and not bool(rget(res_self_i, "applied", True)) and not bool(rget(res_self_c, "applied", True))
              and after_self_i["died_count"] == before["died_count"] and after_self_c["died_count"] == before["died_count"])
    # If destroyed pointer successfully passed to Python, require rejection too; if Python refuses binding, record as not-run probe.
    ds = u11.get("destroyed_instigator_result", {})
    if ds.get("executed"):
        passed = passed and ds.get("accepted") is False and ds.get("after", {}).get("hp") == 95.0 and ds.get("after", {}).get("causer") == far.get_name()
    tests["U11"] = T(passed, title="无效/不允许的攻击者不更新来源（拒绝自我攻击且HP/来源不变）", method="统一分发适配层：Target=Dummy_Near(旧来源Dummy_Far,HP95)，分别以 Instigator=Target、DamageCauser=Target 传入，验证返回bApplied=false且HP/来源不变；另探测已销毁Actor作为Instigator",
                     details=u11)
    await asyncio.sleep(0.1)

    # ---------------- U12 invalid target causes no damage/events ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); near = L.dummies()["Dummy_Near"]
    w, pc, pawn, sc, cc, attr = L.ctx()
    before_player = L.attr_snap(attr)
    u12 = {}
    try:
        res_none = dispatch(None, dmg_info(20.0, 1.0), pawn, pawn)
        u12["none_target"] = {"executed": True, "applied": float(rget(res_none, "applied_damage", -1.0)), "accepted": bool(rget(res_none, "applied", True))}
    except Exception as ex:
        u12["none_target"] = {"executed": False, "reason": str(ex)[:200]}
    # valid actor without receiver/AttributeComponent (static mesh actor in map)
    try:
        mesh_actors = list(unreal.GameplayStatics.get_all_actors_of_class(w, unreal.StaticMeshActor))
        if mesh_actors:
            res_mesh = dispatch(mesh_actors[0], dmg_info(20.0, 1.0), pawn, pawn)
            u12["non_damageable_mesh_target"] = {"executed": True, "target": cname(mesh_actors[0]), "applied": float(rget(res_mesh, "applied_damage", -1.0)), "accepted": bool(rget(res_mesh, "applied", True))}
        else:
            u12["non_damageable_mesh_target"] = {"executed": False, "reason": "no StaticMeshActor in PIE world"}
    except Exception as ex:
        u12["non_damageable_mesh_target"] = {"executed": False, "reason": str(ex)[:200]}
    after_player = L.attr_snap(attr)
    hp_ok = abs(after_player["health"] - before_player["health"]) < 0.001
    passed = (u12["none_target"].get("executed") and u12["none_target"].get("accepted") is False and abs(u12["none_target"].get("applied", -1.0)) < 0.001
              and u12["non_damageable_mesh_target"].get("executed") and u12["non_damageable_mesh_target"].get("accepted") is False
              and hp_ok)
    tests["U12"] = T(passed, title="无效目标不造成伤害（None目标/无可受击组件目标）", method="统一分发适配层传入 Target=None 与地图 StaticMeshActor（无接口无AttributeComponent）；验证返回默认结果bApplied=false、无崩溃、玩家生命不变", details=u12,
                     player_health_before=before_player["health"], player_health_after=after_player["health"])
    await asyncio.sleep(0.1)

    # ---------------- U13 dead target takes no repeated damage/events; source unchanged ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); near = L.dummies()["Dummy_Near"]; near_attr = near.get_attribute_component()
    res_kill = dispatch(near, dmg_info(999.0, 1.0), pawn, pawn)
    await asyncio.sleep(0.1)
    dead_before = snap_target(near)
    cb_dmg = []; cb_died = []
    def on_dmg_dead(damage, remaining): cb_dmg.append(causer_name(near_attr))
    def on_died_dead(dead_component): cb_died.append(causer_name(near_attr))
    near_attr.on_damaged.add_callable(on_dmg_dead)
    near_attr.on_died.add_callable(on_died_dead)
    try:
        res_again = dispatch(near, dmg_info(20.0, 1.0), pawn, pawn)
        res_legacy_again = near.apply_combat_damage(dmg_info(20.0, 1.0), pawn)
        await asyncio.sleep(0.1)
        dead_after = snap_target(near)
        passed = (dead_before["dead"] and dead_before["hp"] == 0.0 and dead_after["dead"]
                  and dead_after["hp"] == 0.0 and dead_after["died_count"] == dead_before["died_count"]
                  and not bool(rget(res_again, "applied", True)) and not bool(rget(res_legacy_again, "applied", True))
                  and len(cb_dmg) == 0 and len(cb_died) == 0)
        tests["U13"] = T(passed, title="死亡目标不重复受到伤害（HP=0、DiedEventCount不变、无新事件）", method="统一分发999致死 Dummy_Near 后，绑定 OnDamaged/OnDied 再次调用统一分发及旧 ApplyCombatDamage 20；验证均bApplied=false、HP/DiedEventCount/回调不变",
                         dead_before=dead_before, dead_after=dead_after, repeat_dispatch={"applied": float(rget(res_again, "applied_damage", -1.0)), "accepted": bool(rget(res_again, "applied", True))},
                         repeat_legacy={"applied": float(rget(res_legacy_again, "applied_damage", -1.0)), "accepted": bool(rget(res_legacy_again, "applied", True))}, new_on_damaged=cb_dmg, new_on_died=cb_died)
    finally:
        near_attr.on_damaged.remove_callable(on_dmg_dead)
        near_attr.on_died.remove_callable(on_died_dead)
    await asyncio.sleep(0.15)

    # ---------------- U14 legacy ANHRPGCharacter::ApplyDamage compatibility ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); await asyncio.sleep(0.1)
    # ensure no lingering player shield
    if sc.is_shield_active():
        await asyncio.sleep(float(sc.get_shield_remaining_time()) + 0.4)
    far = L.dummies()["Dummy_Far"]
    # establish old causer on player (direct component formula call; 5 raw)
    attr.apply_combat_damage(dmg_info(5.0, 1.0), far)
    await asyncio.sleep(0.08)
    pre_old = L.attr_snap(attr); old_src = causer_name(attr)
    ret1 = float(pawn.apply_damage(20.0))
    await asyncio.sleep(0.08)
    post1 = L.attr_snap(attr); src1 = causer_name(attr)
    # cast shield via actual key Four
    await L.place(-60.0, -260.0, 0.0); L.restore_mana(); L.restore_health(); await asyncio.sleep(0.15)
    rkey = await L.apply_key("Four", 0.05); await asyncio.sleep(0.2)
    inp = L.in_summary(rkey); shield_on = bool(sc.is_shield_active()); red = round(float(sc.get_shield_damage_reduction()), 3)
    sh_before = L.attr_snap(attr)
    ret2 = float(pawn.apply_damage(20.0)); await asyncio.sleep(0.08)
    sh_after = L.attr_snap(attr); src2 = causer_name(attr)
    passed = (pre_old["health"] == 95.0 and old_src == far.get_name() and abs(ret1 - 20.0) < 0.01 and post1["health"] == 75.0
              and src1 is None and inp.get("handledTicks", 0) > 0 and shield_on and red == 0.5
              and sh_before["health"] == 100.0 and abs(ret2 - 10.0) < 0.01 and sh_after["health"] == 90.0 and src2 is None)
    tests["U14"] = T(passed, title="旧 ANHRPGCharacter::ApplyDamage(float) 兼容：无盾20、护盾下10、空来源清空旧来源", method="真实接口 pawn.apply_damage(float)：先由Dummy_Far建立旧来源后调用20→HP95→75、返回20、来源None；再真实 Four 开启50%护盾后调用20→HP100→90、返回10、来源None（无递归/单次减伤）",
                     unshielded={"old_source": old_src, "before": pre_old["health"], "return": ret1, "after": post1["health"], "new_source": src1},
                     shielded={"cast_input": inp, "shield_active": shield_on, "shield_reduction": red, "before": sh_before["health"], "return": ret2, "after": sh_after["health"], "new_source": src2})
    await asyncio.sleep(0.1)

    # ---------------- U15 legacy AttributeComponent::TakeDamage compatibility (owner receiver vs non-character) ----------------
    # Player shield from U14 remains active; old source = Dummy_Near via direct component call (bypasses shield by design)
    near = L.dummies()["Dummy_Near"]
    L.restore_health()
    await asyncio.sleep(0.05)
    attr.apply_combat_damage(dmg_info(5.0, 1.0), near)
    await asyncio.sleep(0.05)
    p_pre = L.attr_snap(attr); p_old_src = causer_name(attr)
    p_shield_on = bool(sc.is_shield_active())
    pret = float(attr.take_damage(20.0))
    await asyncio.sleep(0.08)
    p_post = L.attr_snap(attr); p_new_src = causer_name(attr)
    # dummy owner (non-receiver): raw internal final core; old source player then TakeDamage 20 -> HP 100? use fresh reset
    L.reset_dummies(); near = L.dummies()["Dummy_Near"]; near_attr = near.get_attribute_component()
    near.apply_combat_damage(dmg_info(5.0, 1.0), pawn)
    await asyncio.sleep(0.05)
    d_pre = near_attr.health; d_old_src = causer_name(near_attr)
    dret = float(near_attr.take_damage(20.0))
    await asyncio.sleep(0.08)
    d_post = near_attr.health; d_new_src = causer_name(near_attr)
    passed = (p_shield_on and p_pre["health"] == 95.0 and p_old_src == near.get_name() and abs(pret - 10.0) < 0.01
              and p_post["health"] == 85.0 and p_new_src is None
              and abs(d_pre - 95.0) < 0.01 and d_old_src == pawn.get_name() and abs(dret - 20.0) < 0.01
              and abs(d_post - 75.0) < 0.01 and d_new_src is None)
    tests["U15"] = T(passed, title="旧 UNHRPGAttributeComponent::TakeDamage(float) 兼容：玩家Owner走接收/护盾，木桩走最终核心，空来源清空", method="玩家护盾中 attr.take_damage(20)：旧来源Dummy_Near、HP100→95→85、返回10、来源清空；木桩 attr.take_damage(20)：旧来源玩家、HP100→95→75、返回20、来源清空；无递归",
                     player={"shield_active": p_shield_on, "old_source": p_old_src, "before": p_pre["health"], "return": pret, "after": p_post["health"], "new_source": p_new_src},
                     dummy={"old_source": d_old_src, "before": d_pre, "return": dret, "after": d_post, "new_source": d_new_src})
    await asyncio.sleep(0.1)

    # ---------------- U17 shield expiry restores full damage (use player shield from U14) ----------------
    L.restore_health(); await asyncio.sleep(0.05)
    shield_before = bool(sc.is_shield_active()); rem = float(sc.get_shield_remaining_time())
    if shield_before:
        await asyncio.sleep(max(0.0, rem) + 0.55)
    else:
        await asyncio.sleep(0.2)
    shield_after = bool(sc.is_shield_active()); red_after = float(sc.get_shield_damage_reduction())
    L.restore_health(); await asyncio.sleep(0.05)
    pre = L.attr_snap(attr)["health"]
    ret = float(pawn.apply_damage(20.0)); await asyncio.sleep(0.08)
    post = L.attr_snap(attr)["health"]; src = causer_name(attr)
    passed = (shield_before and (not shield_after) and red_after == 0.0 and pre == 100.0 and abs(ret - 20.0) < 0.01 and post == 80.0 and src is None)
    tests["U17"] = T(passed, title="护盾过期后恢复完整伤害（20→10→过期后20）", method="沿用U14真实Four开启的护盾，等待剩余时间+0.55s确认active=false/reduction=0，再用旧ApplyDamage(20)验证HP100→80、返回20、来源None",
                     shield_before={"active": shield_before, "remaining": round(rem, 3)}, shield_after={"active": shield_after, "reduction": round(red_after, 3)},
                     before_hp=pre, returned=ret, after_hp=post, new_source=src)
    await asyncio.sleep(0.15)

    # ---------------- U16 null DamageCauser does not retain previous attacker ----------------
    L.reset_dummies(); L.restore_mana(); L.restore_health(); await L.place(-200.0, 0.0, 0.0); await asyncio.sleep(0.65)
    near = L.dummies()["Dummy_Near"]; near_attr = near.get_attribute_component()
    r_old = await L.apply_key("LeftMouseButton", 0.05); await asyncio.sleep(0.28)
    old_hp = near.get_health(); old_src = causer_name(near_attr)
    null_events = []
    def on_dmg_null(damage, remaining): null_events.append(causer_name(near_attr))
    near_attr.on_damaged.add_callable(on_dmg_null)
    try:
        res_null = dispatch(near, dmg_info(5.0, 1.0), pawn, None)
        await asyncio.sleep(0.1)
        after_hp = near.get_health(); new_src = causer_name(near_attr)
        passed = (old_src == pawn.get_name() and abs(old_hp - 80.0) < 0.01 and bool(rget(res_null, "applied", False))
                  and abs(float(rget(res_null, "applied_damage", 0.0)) - 5.0) < 0.01 and abs(after_hp - 75.0) < 0.01
                  and new_src is None and len(null_events) == 1 and null_events[0] is None)
        tests["U16"] = T(passed, title="空DamageCauser不沿用旧来源（成功伤害清空并事件内读取None）", method="真实 LMB 使 Dummy_Near 来源=玩家、HP80；统一分发适配层以 Instigator=玩家、DamageCauser=None 施加5；验证HP→75、来源=None且OnDamaged回调读取None",
                         old_attack={"input": L.in_summary(r_old), "hp_after": old_hp, "source": old_src}, dispatch_result={"applied": float(rget(res_null, "applied_damage", 0.0)), "accepted": bool(rget(res_null, "applied", False))},
                         hp_after_null=after_hp, source_after_null=new_src, on_damaged_seen=null_events)
    finally:
        near_attr.on_damaged.remove_callable(on_dmg_null)
    await asyncio.sleep(0.1)

    # ---------------- U18 alternating attacks: exact once per hit / no duplicate damage ----------------
    for slot in (0, 1, 2):
        await L.wait_cd(sc, slot, 0.12)
    L.reset_dummies(); L.restore_mana(); L.restore_health(); await asyncio.sleep(0.7)
    near = L.dummies()["Dummy_Near"]; near_attr = near.get_attribute_component()
    hits = []
    def on_dmg_alt(damage, remaining): hits.append({"hp": round(float(near_attr.health), 3), "causer": causer_name(near_attr)})
    near_attr.on_damaged.add_callable(on_dmg_alt)
    try:
        mb = L.snap_main(); b_hp = near_attr.health
        # 1) basic
        await L.place(-150.0, 0.0, 0.0); await asyncio.sleep(0.65)
        r1 = await L.apply_key("LeftMouseButton", 0.05); await asyncio.sleep(0.3); hp1 = near_attr.health; i1 = L.in_summary(r1)
        # 2) QiBlade
        await L.place(-220.0, -70.0, 17.65)
        r2 = await L.apply_key("One", 0.05); await asyncio.sleep(0.55); hp2 = near_attr.health; i2 = L.in_summary(r2)
        # 3) BladeRing
        r3 = await L.apply_key("Two", 0.05); await asyncio.sleep(0.5); hp3 = near_attr.health; i3 = L.in_summary(r3)
        # 4) QiDash
        r4 = await L.apply_key("Three", 0.05); await asyncio.sleep(0.55); hp4 = near_attr.health; i4 = L.in_summary(r4)
        ma = L.snap_main(); ui = L.ui_ok(attr)
        passed = (abs(b_hp - 100.0) < 0.01 and abs(hp1 - 80.0) < 0.01 and abs(hp2 - 50.0) < 0.01 and abs(hp3 - 26.0) < 0.01 and abs(hp4 - 6.0) < 0.01
                  and len(hits) == 4 and all(h["causer"] == pawn.get_name() for h in hits)
                  and ma["mana"] == 20.0 and ma["casts"][0] == mb["casts"][0] + 1 and ma["casts"][1] == mb["casts"][1] + 1
                  and ma["casts"][2] == mb["casts"][2] + 1 and ma["casts"][3] == mb["casts"][3]
                  and causer_name(near_attr) == pawn.get_name() and near_attr.health > 0.0
                  and all(x.get("handledTicks", 0) > 0 for x in (i1, i2, i3, i4))
                  and any("IA_Attack" in m for m in i1.get("mappedTo", [])) and any("IA_Skill1" in m for m in i2.get("mappedTo", []))
                  and any("IA_Skill2" in m for m in i3.get("mappedTo", [])) and any("IA_Skill3" in m for m in i4.get("mappedTo", []))
                  and ma["projectiles"] == 0 and ma["effects"] == 0 and (not ma["shield_active"]) and ui["ok"])
        tests["U18"] = T(passed, title="多种攻击交替不会重复扣血（真实输入 LMB→One→Two→Three：100→80→50→26→6）", method="同一 Dummy_Near 连续真实输入普攻/剑气斩/剑影环斩/御剑突进，每次重置位置/冷却就绪；核对每步血量差、OnDamaged恰好4次、每次来源=玩家、灵力100→20、各技能CastCount仅+1、护盾未激活、UI同步、无残留",
                         seq={"start": b_hp, "after_basic": hp1, "after_qiblade": hp2, "after_blade_ring": hp3, "after_qi_dash": hp4},
                         on_damaged_hits=hits, inputs={"basic": i1, "qiblade": i2, "bladering": i3, "qidash": i4},
                         player_before={"mana": mb["mana"], "casts": mb["casts"]}, player_after={"mana": ma["mana"], "casts": ma["casts"], "cd": ma["cd"], "projectiles": ma["projectiles"], "effects": ma["effects"], "shield_active": ma["shield_active"]}, ui_ok=ui["ok"])
    finally:
        near_attr.on_damaged.remove_callable(on_dmg_alt)

    # cleanup player state for a clean session end (keep alive)
    L.reset_dummies(); L.restore_mana(); L.restore_health()
    out["passed"] = sum(1 for v in tests.values() if v.get("passed"))
    out["failed"] = sum(1 for v in tests.values() if not v.get("passed"))
    out["test_names"] = sorted(tests.keys())
    return out

suite_result = await main()
suite_result
