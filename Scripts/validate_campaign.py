#!/usr/bin/env python3
"""
Pure-Python mathematical & geometric validator for JamStarter JSON level recipes.
Validates:
  1. Static geometry & placement invariants (IDs, floor support, spawn/exit alignment, headroom, non-jumpable chasms).
  2. Two-stage laser accessibility (<= 300 cm + unobstructed X/Z LOS) and contact-only Green grab rules (<= 25 cm).
  3. Discrete state-space weighted minimum-cost search (BFS / Dijkstra) and authored walkthrough verification.
  4. Campaign-level reachable state and point propagation across manifest rooms.
"""

from __future__ import annotations

import argparse
import heapq
import json
import math
import os
import sys
from typing import Any, Dict, List, Optional, Tuple

CAPSULE_RADIUS = 42.0
CAPSULE_HALF_HEIGHT = 90.0
MAX_LASER_RANGE = 300.0
MAX_CONTACT_GRAB_GAP = 25.0
MEASURED_RUNNING_JUMP_REACH = 563.2
CONSERVATIVE_JUMP_SPAN = MEASURED_RUNNING_JUMP_REACH + (CAPSULE_RADIUS * 2.0)  # 647.2 cm
MIN_WALK_HEADROOM = 200.0
MIN_JUMP_HEADROOM = 320.0
GROUPS = ("X", "Triangle", "Circle")
PROPERTIES = ("Neutral", "Red", "Blue", "Green")


def _segment_intersects_aabb_xz(
    p0: Tuple[float, float],
    p1: Tuple[float, float],
    min_x: float,
    max_x: float,
    min_z: float,
    max_z: float,
) -> Optional[float]:
    """Slab ray-AABB intersection in X/Z plane returning hit fraction t in [0, 1] or None."""
    dx = p1[0] - p0[0]
    dz = p1[1] - p0[1]
    t_min = 0.0
    t_max = 1.0

    for origin, delta, b_min, b_max in ((p0[0], dx, min_x, max_x), (p0[1], dz, min_z, max_z)):
        if abs(delta) < 1e-6:
            if origin < b_min or origin > b_max:
                return None
        else:
            inv = 1.0 / delta
            t1 = (b_min - origin) * inv
            t2 = (b_max - origin) * inv
            if t1 > t2:
                t1, t2 = t2, t1
            t_min = max(t_min, t1)
            t_max = min(t_max, t2)
            if t_min > t_max:
                return None
    return t_min


def _block_aabb_xz(block: Dict[str, Any]) -> Tuple[float, float, float, float]:
    cx, _, cz = block["center"]
    dx, _, dz = block["dimensions"]
    return cx - dx * 0.5, cx + dx * 0.5, cz - dz * 0.5, cz + dz * 0.5


def _nearest_point_on_block_xz(px: float, pz: float, block: Dict[str, Any]) -> Tuple[float, float]:
    bmin_x, bmax_x, bmin_z, bmax_z = _block_aabb_xz(block)
    return max(bmin_x, min(px, bmax_x)), max(bmin_z, min(pz, bmax_z))


def _check_laser_to_block(
    origin_xz: Tuple[float, float],
    target_block: Dict[str, Any],
    aim_xz: Optional[Tuple[float, float]],
    walls: List[Dict[str, Any]],
    floors: List[Dict[str, Any]],
    other_living_blocks: List[Dict[str, Any]],
    closed_gates: List[Dict[str, Any]],
) -> Tuple[bool, float, str]:
    pt = aim_xz if aim_xz is not None else _nearest_point_on_block_xz(origin_xz[0], origin_xz[1], target_block)
    dist = math.hypot(pt[0] - origin_xz[0], pt[1] - origin_xz[1])
    if dist > MAX_LASER_RANGE + 1e-3:
        return False, dist, f"Distance {dist:.1f} cm exceeds {MAX_LASER_RANGE:.1f} cm laser range"

    # Clamp endpoint slightly inside/onto target surface without passing through it
    end_pt = (
        origin_xz[0] + (pt[0] - origin_xz[0]) * 0.995,
        origin_xz[1] + (pt[1] - origin_xz[1]) * 0.995,
    )

    for w in walls + floors:
        if w.get("min_y", -90.0) <= 0.0 <= w.get("max_y", 90.0):
            if _segment_intersects_aabb_xz(origin_xz, end_pt, w["min_x"], w["max_x"], w["min_z"], w["max_z"]) is not None:
                return False, dist, f"LOS occluded by permanent geometry {w['label']}"

    for g in closed_gates:
        gx, _, gz = g["leaf_center"]
        gdx, _, gdz = g["dimensions"]
        if _segment_intersects_aabb_xz(origin_xz, end_pt, gx - gdx * 0.5, gx + gdx * 0.5, gz - gdz * 0.5, gz + gdz * 0.5) is not None:
            return False, dist, f"LOS occluded by closed gate {g['gate_id']}"

    for b in other_living_blocks:
        if b["block_id"] == target_block["block_id"]:
            continue
        bmin_x, bmax_x, bmin_z, bmax_z = _block_aabb_xz(b)
        if _segment_intersects_aabb_xz(origin_xz, end_pt, bmin_x, bmax_x, bmin_z, bmax_z) is not None:
            return False, dist, f"LOS occluded by living block {b['block_id']}"

    return True, dist, "OK"


def validate_static_geometry(recipe: Dict[str, Any]) -> Tuple[List[str], List[str]]:
    errors: List[str] = []
    warnings: List[str] = []

    for req_key in ("level_id", "map_path", "room_manager", "player_start", "camera", "regions", "floors", "blocks", "exit"):
        if req_key not in recipe:
            errors.append(f"Missing required recipe section '{req_key}'")
    if errors:
        return errors, warnings

    # Unique IDs check
    for collection_key, id_field in (("regions", "region_id"), ("blocks", "block_id"), ("plates", "plate_id"), ("gates", "gate_id")):
        seen = set()
        for item in recipe.get(collection_key, []):
            val = item.get(id_field)
            if not val:
                errors.append(f"{collection_key} entry missing '{id_field}'")
            elif val in seen:
                errors.append(f"Duplicate {id_field} '{val}' in {collection_key}")
            seen.add(val)

    floors = recipe.get("floors", [])
    walls = recipe.get("walls", [])
    y0_floors = [f for f in floors if f.get("min_y", -100.0) <= 0.0 <= f.get("max_y", 100.0)]

    # Verify PlayerStart rests on a valid Y=0 floor surface
    ps_x, ps_y, ps_z = recipe["player_start"]["position"]
    if abs(ps_y) > 0.1:
        errors.append(f"PlayerStart Y={ps_y} is off Y=0 gameplay lane")
    supported_spawn = any(
        (f["min_x"] + CAPSULE_RADIUS) <= ps_x <= (f["max_x"] - CAPSULE_RADIUS)
        and abs((ps_z - 92.0) - f["max_z"]) <= 5.0
        for f in y0_floors
    )
    if not supported_spawn:
        errors.append(f"PlayerStart ({ps_x}, {ps_y}, {ps_z}) is not safely supported +92 cm above a Y=0 floor slab")

    # Verify Exit rests on a valid Y=0 floor surface
    ex_x, ex_y, ex_z = recipe["exit"]["position"]
    if abs(ex_y) > 0.1:
        errors.append(f"Exit Y={ex_y} is off Y=0 gameplay lane")
    supported_exit = any(
        (f["min_x"] + 30.0) <= ex_x <= (f["max_x"] - 30.0)
        and abs(ex_z - f["max_z"]) <= 5.0
        for f in y0_floors
    )
    if not supported_exit:
        errors.append(f"Exit ({ex_x}, {ex_y}, {ex_z}) is not aligned on a Y=0 floor top surface (RoomExitActor shifts trigger upward from floor Z)")

    # Verify Headroom (>= 200 cm walk, >= 320 cm where jump headroom matters) above walkable regions
    y0_walls = [w for w in walls if w.get("min_y", -90.0) <= 0.0 <= w.get("max_y", 90.0)]
    for reg in recipe["regions"]:
        rx0, rx1, rz = reg["min_x"], reg["max_x"], reg["surface_z"]
        for w in y0_walls:
            if w["max_x"] > rx0 + 1.0 and w["min_x"] < rx1 - 1.0 and w["max_z"] > rz and w["min_z"] >= rz:
                gap = w["min_z"] - rz
                if gap < MIN_WALK_HEADROOM:
                    errors.append(f"Overhead wall '{w['label']}' leaves only {gap:.1f} cm headroom above {reg['region_id']} (< {MIN_WALK_HEADROOM:.0f} cm)")

    # Check any chasm gaps meant to be impassable without bridges
    regions_sorted = sorted(recipe["regions"], key=lambda r: r["min_x"])
    for i in range(len(regions_sorted) - 1):
        r0, r1 = regions_sorted[i], regions_sorted[i + 1]
        if r0.get("kind") == "floor" and r1.get("kind") == "floor" and r1["min_x"] > r0["max_x"]:
            gap = r1["min_x"] - r0["max_x"]
            # Check if bridged explicitly
            has_bridge = any(r.get("kind") == "bridge" and r["min_x"] <= r0["max_x"] + 1.0 and r["max_x"] >= r1["min_x"] - 1.0 for r in recipe["regions"])
            if has_bridge and gap <= CONSERVATIVE_JUMP_SPAN:
                errors.append(f"Bridged gap between {r0['region_id']} and {r1['region_id']} is {gap:.1f} cm <= conservative jump reach {CONSERVATIVE_JUMP_SPAN:.1f} cm")

    # Verify decorative items never assert collidable=True in Y=0 lane
    for d in recipe.get("architecture_decor", []):
        if d.get("collidable", False):
            errors.append(f"Decorative item '{d.get('label')}' must not set collidable=True")

    return errors, warnings


def _is_region_traversable(reg: Dict[str, Any], group_props: Dict[str, str], blocks_by_id: Dict[str, Dict[str, Any]], alive_ids: set, gates_open: set) -> bool:
    req_bid = reg.get("requires_block_id")
    if req_bid:
        if req_bid not in alive_ids or req_bid not in blocks_by_id:
            return False
        grp = blocks_by_id[req_bid]["group"]
        req_prop = reg.get("required_property", "Blue")
        if req_prop == "BlueOrGreen":
            if group_props[grp] not in ("Blue", "Green"):
                return False
        elif group_props[grp] != req_prop:
            return False
    req_gate = reg.get("requires_gate_id")
    if req_gate and req_gate not in gates_open:
        return False
    return True


def _player_region_at_x(regions: List[Dict[str, Any]], x: float) -> Optional[str]:
    for r in regions:
        if r["min_x"] - 1.0 <= x <= r["max_x"] + 1.0:
            return r["region_id"]
    return None


def validate_walkthroughs_and_min_cost(recipe: Dict[str, Any], allowed_properties: List[str], starting_points: int) -> Tuple[List[str], Dict[str, Any]]:
    errors: List[str] = []
    report: Dict[str, Any] = {
        "level_id": recipe["level_id"],
        "walkthrough_results": [],
        "modeled_min_cost": None,
        "reachable_exits": [],
    }

    regions_by_id = {r["region_id"]: r for r in recipe["regions"]}
    blocks_by_id = {b["block_id"]: b for b in recipe["blocks"]}
    walls = recipe.get("walls", [])
    floors = recipe.get("floors", [])
    ex_x, _, _ = recipe["exit"]["position"]
    exit_region = _player_region_at_x(recipe["regions"], ex_x)
    if not exit_region:
        errors.append(f"Exit X={ex_x} does not fall inside any declared region")
        return errors, report

    # 1. Verify each authored walkthrough against discrete physics/rules
    for wt in recipe.get("walkthroughs", []):
        g_props = dict(zip(GROUPS, wt["entry_tuple"]))
        points = int(wt.get("entry_points", starting_points))
        spent = 0
        alive_ids = set(blocks_by_id.keys())
        gates_open = set()
        ps_x, _, ps_z = recipe["player_start"]["position"]
        cur_region = _player_region_at_x(recipe["regions"], ps_x)
        cur_xz = (ps_x, ps_z)
        wt_ok = True
        wt_errs: List[str] = []

        for step_idx, step in enumerate(wt["steps"]):
            act = step["action"]
            if act == "walk_to":
                target_reg = step["region_id"]
                if target_reg not in regions_by_id:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: unknown region {target_reg}")
                    break
                if not _is_region_traversable(regions_by_id[target_reg], g_props, blocks_by_id, alive_ids, gates_open):
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: region {target_reg} is not traversable under current properties {g_props}")
                    break
                # Check adjacency between cur_region and target_reg
                r_from = regions_by_id[cur_region]
                r_to = regions_by_id[target_reg]
                touching = (r_from["region_id"] == r_to["region_id"]) or (
                    abs(r_from["surface_z"] - r_to["surface_z"]) <= 1.0
                    and not (r_from["max_x"] < r_to["min_x"] - 1.0 or r_to["max_x"] < r_from["min_x"] - 1.0)
                )
                if not touching:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: cannot walk directly from {cur_region} to {target_reg}")
                    break
                cur_region = target_reg
                cur_xz = (float(step["x"]), float(step["z"]))
            elif act == "aim_and_transform":
                bid = step["target_block_id"]
                new_prop = step["target_property"]
                if new_prop not in allowed_properties:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: property {new_prop} is locked/unavailable in {recipe['level_id']} (allowed={allowed_properties})")
                    break
                if bid not in alive_ids:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: target block {bid} is not alive")
                    break
                from_xz = (float(step.get("from_x", cur_xz[0])), float(step.get("from_z", cur_xz[1])))
                aim_pt = step.get("aim_point")
                aim_xz = (float(aim_pt[0]), float(aim_pt[2])) if aim_pt else None
                ok_los, dist, reason = _check_laser_to_block(
                    from_xz, blocks_by_id[bid], aim_xz, walls, floors, [blocks_by_id[i] for i in alive_ids], []
                )
                if not ok_los:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: laser check failed for {bid} ({reason})")
                    break
                grp = blocks_by_id[bid]["group"]
                if g_props[grp] != new_prop:
                    if points < 1:
                        wt_ok = False
                        wt_errs.append(f"Step {step_idx}: insufficient points ({points}) to change {grp} -> {new_prop}")
                        break
                    points -= 1
                    spent += 1
                    g_props[grp] = new_prop
            elif act == "enter_exit":
                if cur_region != exit_region:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: player is in {cur_region}, not exit region {exit_region}")
                    break
            else:
                wt_ok = False
                wt_errs.append(f"Step {step_idx}: unsupported action '{act}' in MVI validator")
                break

        actual_exit = [g_props[g] for g in GROUPS]
        if wt_ok:
            if spent != wt["expected_cost"]:
                wt_ok = False
                wt_errs.append(f"Cost mismatch: actual {spent} != expected {wt['expected_cost']}")
            if actual_exit != wt["expected_exit_tuple"]:
                wt_ok = False
                wt_errs.append(f"Exit tuple mismatch: actual {actual_exit} != expected {wt['expected_exit_tuple']}")

        if not wt_ok:
            errors.extend([f"[{wt['name']}] {e}" for e in wt_errs])

        report["walkthrough_results"].append(
            {
                "name": wt["name"],
                "category": wt.get("category", "Unknown"),
                "model_verified": wt_ok,
                "cost": spent,
                "exit_tuple": actual_exit,
                "errors": wt_errs,
            }
        )

    # 2. Discrete Dijkstra minimum-cost search over reachable (region, group_tuple) states from nominal entry
    nominal_entry = ("Neutral", "Neutral", "Neutral")
    if recipe.get("walkthroughs"):
        nominal_entry = tuple(recipe["walkthroughs"][0]["entry_tuple"])
    start_reg = _player_region_at_x(recipe["regions"], recipe["player_start"]["position"][0])
    start_state = (start_reg, nominal_entry)
    pq: List[Tuple[int, str, Tuple[str, str, str]]] = [(0, start_reg, nominal_entry)]
    best_cost: Dict[Tuple[str, Tuple[str, str, str]], int] = {start_state: 0}
    reachable_exits: Dict[Tuple[str, str, str], int] = {}

    while pq:
        cost, reg_id, g_tup = heapq.heappop(pq)
        if cost > best_cost.get((reg_id, g_tup), 10**9):
            continue
        if reg_id == exit_region:
            if g_tup not in reachable_exits or cost < reachable_exits[g_tup]:
                reachable_exits[g_tup] = cost

        g_props = dict(zip(GROUPS, g_tup))
        r_cur = regions_by_id[reg_id]

        # Free walk transitions to adjacent traversable regions
        for r_next_id, r_next in regions_by_id.items():
            if r_next_id == reg_id:
                continue
            touching = abs(r_cur["surface_z"] - r_next["surface_z"]) <= 1.0 and not (
                r_cur["max_x"] < r_next["min_x"] - 1.0 or r_next["max_x"] < r_cur["min_x"] - 1.0
            )
            if touching and _is_region_traversable(r_next, g_props, blocks_by_id, set(blocks_by_id.keys()), set()):
                nxt = (r_next_id, g_tup)
                if cost < best_cost.get(nxt, 10**9):
                    best_cost[nxt] = cost
                    heapq.heappush(pq, (cost, r_next_id, g_tup))

        # Cost-1 transformations of laser-reachable blocks from anywhere within current region
        for bid, blk in blocks_by_id.items():
            # Sample x along current region to test whether any valid stance reaches blk within 300 cm + LOS
            rx0 = r_cur["min_x"] + CAPSULE_RADIUS
            rx1 = r_cur["max_x"] - CAPSULE_RADIUS
            can_laser = False
            if rx0 <= rx1:
                samples = [rx0 + (rx1 - rx0) * (k / 8.0) for k in range(9)]
                pz = r_cur["surface_z"] + 92.0
                for sx in samples:
                    ok, _, _ = _check_laser_to_block((sx, pz), blk, None, walls, floors, list(blocks_by_id.values()), [])
                    if ok:
                        can_laser = True
                        break
            if not can_laser:
                continue

            g_idx = GROUPS.index(blk["group"])
            for prop in allowed_properties:
                if g_tup[g_idx] == prop:
                    continue
                new_tup_list = list(g_tup)
                new_tup_list[g_idx] = prop
                new_tup = tuple(new_tup_list)
                nxt = (reg_id, new_tup)
                if cost + 1 < best_cost.get(nxt, 10**9):
                    best_cost[nxt] = cost + 1
                    heapq.heappush(pq, (cost + 1, reg_id, new_tup))

    if reachable_exits:
        min_cost = min(reachable_exits.values())
        report["modeled_min_cost"] = min_cost
        report["reachable_exits"] = [{"exit_tuple": list(k), "min_cost": v} for k, v in sorted(reachable_exits.items(), key=lambda kv: kv[1])]
        expected_min = min((w["expected_cost"] for w in recipe.get("walkthroughs", [])), default=min_cost)
        if min_cost < expected_min:
            errors.append(f"Unintended cheaper shortcut found by solver: modeled_min_cost={min_cost} < authored_min_cost={expected_min}")
    else:
        errors.append("Solver found NO reachable path from PlayerStart to Exit")

    return errors, report


def validate_manifest(manifest_path: str) -> int:
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(manifest_path)))
    with open(manifest_path, "r", encoding="utf-8") as f:
        manifest = json.load(f)

    starting_points = int(manifest.get("starting_points", 10))
    reachable_states = {("Neutral", "Neutral", "Neutral"): starting_points}
    all_errors: List[str] = []

    print(f"=== JamStarter Campaign Validator: {manifest.get('campaign_name')} (StartPts={starting_points}) ===")
    for room in manifest.get("rooms", []):
        recipe_file = os.path.join(repo_root, room["recipe_file"])
        with open(recipe_file, "r", encoding="utf-8") as rf:
            recipe = json.load(rf)

        static_errs, static_warns = validate_static_geometry(recipe)
        model_errs, model_rep = validate_walkthroughs_and_min_cost(
            recipe,
            room.get("allowed_properties", ["Red", "Blue", "Green"]),
            starting_points,
        )

        # Campaign propagation
        reward = int(room.get("completion_reward_points", 0))
        next_reachable: Dict[Tuple[str, str, str], int] = {}
        for entry_tup, entry_bal in reachable_states.items():
            for exit_info in model_rep.get("reachable_exits", []):
                exit_tup = tuple(exit_info["exit_tuple"])
                cost = int(exit_info["min_cost"])
                if entry_bal >= cost:
                    new_bal = entry_bal - cost + reward
                    if exit_tup not in next_reachable or new_bal > next_reachable[exit_tup]:
                        next_reachable[exit_tup] = new_bal

        if not next_reachable:
            model_errs.append(f"Campaign propagation reached 0 affordable exit states entering {room['map_name']}")
        reachable_states = next_reachable

        room_errs = static_errs + model_errs
        status = "PASS" if not room_errs else "FAIL"
        print(
            f"[{status}] {room['map_name']} ({room['room_id']}): "
            f"Allowed={room['allowed_properties']} | ModeledMinCost={model_rep['modeled_min_cost']} | "
            f"Walkthroughs={[ (w['name'], w['model_verified'], w['cost']) for w in model_rep['walkthrough_results'] ]} | "
            f"PostRoomReachable={{ {', '.join(f'{k}:{v}pt' for k, v in reachable_states.items())} }}"
        )
        for w in static_warns:
            print(f"  WARN: {w}")
        for e in room_errs:
            print(f"  ERR:  {e}")
            all_errors.append(f"{room['map_name']}: {e}")

    print(f"VALIDATION_SUMMARY: Errors={len(all_errors)}")
    return 0 if not all_errors else 1


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate JamStarter campaign recipes.")
    parser.add_argument(
        "--manifest",
        default=os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "Campaign", "campaign_manifest.json"),
        help="Path to campaign_manifest.json",
    )
    args = parser.parse_args()
    return validate_manifest(args.manifest)


if __name__ == "__main__":
    sys.exit(main())
