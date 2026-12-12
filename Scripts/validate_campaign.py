#!/usr/bin/env python3
"""
Pure-Python mathematical & geometric validator for JamStarter JSON level recipes.
Supports:
  - Static geometry invariants (IDs, Y=0 floor support, flush plate pockets, headroom, non-jumpable chasms, decorative NoCollision).
  - 2-stage laser range (<= 300 cm) & X/Z LOS occlusion traces (permanent walls, closed gates, living blocks).
  - Contact-only Green grabbing (<= 25 cm face gap, clear 84 cm side stance, >= 15 cm Z overlap) & horizontal push/pull routes.
  - Red individual destruction, Hold/Latch/Timed plates, AND/OR receivers, gates, and controlled wall stairwells.
  - Weighted Dijkstra minimum-cost search from each reachable incoming campaign entry tuple + authored walkthrough verification.
"""

from __future__ import annotations

import argparse
import heapq
import json
import math
import os
import sys
from typing import Any, Dict, FrozenSet, List, Optional, Tuple

CAPSULE_RADIUS = 42.0
CAPSULE_HALF_HEIGHT = 90.0
MAX_LASER_RANGE = 300.0
MAX_CONTACT_GRAB_GAP = 25.0
MEASURED_RUNNING_JUMP_REACH = 563.2
CONSERVATIVE_JUMP_SPAN = MEASURED_RUNNING_JUMP_REACH + (CAPSULE_RADIUS * 2.0)  # 647.2 cm
MAX_JUMP_OVER_CUBE_HEIGHT = 100.0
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


def _block_aabb_xz(block: Dict[str, Any], pos_override: Optional[Tuple[float, float]] = None) -> Tuple[float, float, float, float]:
    cx, cz = pos_override if pos_override is not None else (block["center"][0], block["center"][2])
    dx, _, dz = block["dimensions"]
    return cx - dx * 0.5, cx + dx * 0.5, cz - dz * 0.5, cz + dz * 0.5


def _nearest_point_on_block_xz(px: float, pz: float, block: Dict[str, Any], pos_override: Optional[Tuple[float, float]] = None) -> Tuple[float, float]:
    bmin_x, bmax_x, bmin_z, bmax_z = _block_aabb_xz(block, pos_override)
    return max(bmin_x, min(px, bmax_x)), max(bmin_z, min(pz, bmax_z))


def _check_laser_to_block(
    origin_xz: Tuple[float, float],
    target_block: Dict[str, Any],
    aim_xz: Optional[Tuple[float, float]],
    walls: List[Dict[str, Any]],
    floors: List[Dict[str, Any]],
    living_blocks: List[Dict[str, Any]],
    block_positions: Dict[str, Tuple[float, float]],
    closed_gates: List[Dict[str, Any]],
) -> Tuple[bool, float, str]:
    target_pos = block_positions.get(target_block["block_id"], (target_block["center"][0], target_block["center"][2]))
    pt = aim_xz if aim_xz is not None else _nearest_point_on_block_xz(origin_xz[0], origin_xz[1], target_block, target_pos)
    dist = math.hypot(pt[0] - origin_xz[0], pt[1] - origin_xz[1])
    if dist > MAX_LASER_RANGE + 1e-3:
        return False, dist, f"Distance {dist:.1f} cm exceeds {MAX_LASER_RANGE:.1f} cm laser range"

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

    for b in living_blocks:
        if b["block_id"] == target_block["block_id"]:
            continue
        bpos = block_positions.get(b["block_id"], (b["center"][0], b["center"][2]))
        bmin_x, bmax_x, bmin_z, bmax_z = _block_aabb_xz(b, bpos)
        if _segment_intersects_aabb_xz(origin_xz, end_pt, bmin_x, bmax_x, bmin_z, bmax_z) is not None:
            return False, dist, f"LOS occluded by living block {b['block_id']}"

    return True, dist, "OK"


def _check_contact_grab(
    player_xz: Tuple[float, float],
    block: Dict[str, Any],
    block_xz: Tuple[float, float],
) -> Tuple[bool, str]:
    px, pz = player_xz
    bx, bz = block_xz
    dx, _, dz = block["dimensions"]
    hx, hz = dx * 0.5, dz * 0.5
    center_dx = abs(px - bx)
    if center_dx < (hx + CAPSULE_RADIUS - 4.0):
        return False, f"Player X={px:.1f} is above/below block center {bx:.1f}, not beside side face"
    gap = center_dx - (hx + CAPSULE_RADIUS)
    if gap > MAX_CONTACT_GRAB_GAP:
        return False, f"Side-contact gap {gap:.1f} cm exceeds {MAX_CONTACT_GRAB_GAP:.1f} cm limit"
    overlap_z = min(pz + CAPSULE_HALF_HEIGHT, bz + hz) - max(pz - CAPSULE_HALF_HEIGHT, bz - hz)
    if overlap_z < 15.0:
        return False, f"Vertical overlap {overlap_z:.1f} cm < 15.0 cm"
    return True, "OK"


def _plate_occupied_by_block(plate: Dict[str, Any], block: Dict[str, Any], block_xz: Tuple[float, float]) -> bool:
    px, _, pz = plate["surface_pos"]
    pdx = plate.get("dimensions", [120.0, 100.0, 16.0])[0]
    bx, bz = block_xz
    bdx, _, bdz = block["dimensions"]
    overlap_x = min(px + pdx * 0.5, bx + bdx * 0.5) - max(px - pdx * 0.5, bx - bdx * 0.5)
    min_w = min(pdx, bdx)
    if overlap_x < min_w * 0.40 - 1e-3:
        return False
    block_bottom_z = bz - bdz * 0.5
    return abs(block_bottom_z - pz) <= 8.0


def _effective_prop(
    block_id: str,
    group_props: Dict[str, str],
    locked_props: Dict[str, str],
    blocks_by_id: Dict[str, Dict[str, Any]],
) -> str:
    if block_id in locked_props:
        return locked_props[block_id]
    return group_props[blocks_by_id[block_id]["group"]]


def _evaluate_mechanisms(
    recipe: Dict[str, Any],
    group_props: Dict[str, str],
    locked_props: Dict[str, str],
    alive_ids: set,
    block_positions: Dict[str, Tuple[float, float]],
    latched_plates: set,
    active_timed: Optional[set] = None,
) -> Tuple[set, set]:
    blocks_by_id = {b["block_id"]: b for b in recipe.get("blocks", [])}
    active_plates = set(latched_plates)
    if active_timed:
        active_plates |= set(active_timed)
    for pl in recipe.get("plates", []):
        if pl["mode"] in ("Hold", "Latch"):
            for bid in alive_ids:
                blk = blocks_by_id[bid]
                if _effective_prop(bid, group_props, locked_props, blocks_by_id) == "Green" and _plate_occupied_by_block(pl, blk, block_positions[bid]):
                    active_plates.add(pl["plate_id"])
                    break

    def eval_receiver(input_ids: List[str], cond_mode: str, invert: bool) -> bool:
        if not input_ids:
            res = True
        elif cond_mode == "AnyActive":
            res = any(pid in active_plates for pid in input_ids)
        else:
            res = all(pid in active_plates for pid in input_ids)
        return (not res) if invert else res

    open_gates = set()
    for gt in recipe.get("gates", []):
        is_open = eval_receiver(gt.get("input_plate_ids", []), gt.get("condition_mode", "AllActive"), gt.get("invert_output", False))
        if is_open or gt.get("start_open", False):
            if is_open:
                open_gates.add(gt["gate_id"])
    return active_plates, open_gates


def _is_region_traversable(
    reg: Dict[str, Any],
    group_props: Dict[str, str],
    locked_props: Dict[str, str],
    blocks_by_id: Dict[str, Dict[str, Any]],
    alive_ids: set,
    open_gates: set,
    block_positions: Optional[Dict[str, Tuple[float, float]]] = None,
) -> bool:
    blk_blocker = reg.get("blocked_by_block_id")
    if blk_blocker and blk_blocker in alive_ids:
        return False
    req_bid = reg.get("requires_block_id")
    if req_bid:
        if req_bid not in alive_ids or req_bid not in blocks_by_id:
            return False
        eff = _effective_prop(req_bid, group_props, locked_props, blocks_by_id)
        if block_positions is not None:
            blk = blocks_by_id[req_bid]
            # Suspended Green bridges without underlying support drop cleanly and cannot span a chasm
            if eff == "Green" and reg.get("kind") == "bridge":
                if abs(block_positions[req_bid][1] - blk["center"][2]) > 5.0 or not blk.get("has_floor_support", False):
                    return False
        req_prop = reg.get("required_property", "Blue")
        if req_prop == "BlueOrGreen":
            if eff not in ("Blue", "Green"):
                return False
        elif eff != req_prop:
            return False
    req_gate = reg.get("requires_gate_id")
    if req_gate and req_gate not in open_gates:
        return False
    return True


def _regions_touch_or_stair(r_from: Dict[str, Any], r_to: Dict[str, Any], recipe: Dict[str, Any]) -> bool:
    rid0, rid1 = r_from["region_id"], r_to["region_id"]
    if rid0 == rid1:
        return True
    horizontally_adjacent = not (r_from["max_x"] < r_to["min_x"] - 1.0 or r_to["max_x"] < r_from["min_x"] - 1.0)
    if horizontally_adjacent:
        dz = abs(r_from["surface_z"] - r_to["surface_z"])
        if dz <= 1.0:
            return True
        if dz <= 125.0 and (
            r_from.get("kind") == "pocket"
            or r_to.get("kind") == "pocket"
            or r_from.get("jump_step_accessible", False)
            or r_to.get("jump_step_accessible", False)
        ):
            return True
    for st in recipe.get("staircases", []):
        if {st.get("from_region"), st.get("to_region")} == {rid0, rid1}:
            return True
    return False


def _reachable_floor_component(
    start_reg_id: str,
    regions_by_id: Dict[str, Dict[str, Any]],
    recipe: Dict[str, Any],
    group_props: Dict[str, str],
    locked_props: Dict[str, str],
    blocks_by_id: Dict[str, Dict[str, Any]],
    alive_ids: set,
    open_gates: set,
    block_positions: Dict[str, Tuple[float, float]],
) -> set:
    visited = {start_reg_id}
    queue = [start_reg_id]
    while queue:
        cur = queue.pop(0)
        rc = regions_by_id[cur]
        for nxt_id, rn in regions_by_id.items():
            if nxt_id in visited:
                continue
            if _regions_touch_or_stair(rc, rn, recipe) and _is_region_traversable(
                rn, group_props, locked_props, blocks_by_id, alive_ids, open_gates, block_positions
            ):
                visited.add(nxt_id)
                queue.append(nxt_id)
    return visited


def _compute_min_travel_time(
    start_xz: Tuple[float, float],
    start_reg: str,
    target_reg: str,
    target_x: float,
    recipe: Dict[str, Any],
    regions_by_id: Dict[str, Dict[str, Any]],
    group_props: Dict[str, str],
    locked_props: Dict[str, str],
    blocks_by_id: Dict[str, Dict[str, Any]],
    alive_ids: set,
    open_gates: set,
    active_plates: set,
    block_positions: Dict[str, Tuple[float, float]],
) -> Optional[float]:
    """Shortest travel time (s) from start to target_x in target_reg at 520 cm/s walk and 320 cm/s stairwell."""
    WALK_SPEED = 520.0
    STAIR_SPEED = 320.0
    pq: List[Tuple[float, str, float]] = [(0.0, start_reg, start_xz[0])]
    best: Dict[Tuple[str, int], float] = {}
    while pq:
        t_cur, rid, x_cur = heapq.heappop(pq)
        key = (rid, int(round(x_cur / 20.0)))
        if t_cur >= best.get(key, 1e9) - 1e-6:
            continue
        best[key] = t_cur
        if rid == target_reg:
            return t_cur + abs(target_x - x_cur) / WALK_SPEED
        rc = regions_by_id[rid]
        for rn_id, rn in regions_by_id.items():
            if rn_id != rid and _regions_touch_or_stair(rc, rn, recipe) and _is_region_traversable(
                rn, group_props, locked_props, blocks_by_id, alive_ids, open_gates, block_positions
            ):
                if abs(rc["surface_z"] - rn["surface_z"]) <= 1.0:
                    seam_x = max(rc["min_x"], rn["min_x"]) if rn["min_x"] >= rc["max_x"] - 2.0 else min(rc["max_x"], rn["max_x"])
                    dt = abs(seam_x - x_cur) / WALK_SPEED
                    heapq.heappush(pq, (t_cur + dt, rn_id, seam_x))
                else:
                    # Inclined staircase connection
                    for st in recipe.get("staircases", []):
                        if {st.get("from_region"), st.get("to_region")} == {rid, rn_id}:
                            if st.get("from_region") == rid:
                                entry_x, exit_x = float(st["x_start"]), float(st["x_end"])
                            else:
                                entry_x, exit_x = float(st["x_end"]), float(st["x_start"])
                            slope_len = math.hypot(st["x_end"] - st["x_start"], st["z_end"] - st["z_start"])
                            dt = abs(entry_x - x_cur) / WALK_SPEED + slope_len / WALK_SPEED
                            heapq.heappush(pq, (t_cur + dt, rn_id, exit_x))
        for sw in recipe.get("wall_stairwells", []):
            req_plates = sw.get("input_plate_ids", [])
            cond = sw.get("condition_mode", "AllActive")
            ok_sw = True if not req_plates else (any(p in active_plates for p in req_plates) if cond == "AnyActive" else all(p in active_plates for p in req_plates))
            if not ok_sw:
                continue
            bx, _, bz = sw["bottom_threshold"]
            tx, _, tz = sw["top_threshold"]
            path_len = 240.0 + math.hypot(tx - bx, tz - bz)
            if rid == sw["from_region"]:
                dt = abs(bx - x_cur) / WALK_SPEED + path_len / STAIR_SPEED + 0.35
                heapq.heappush(pq, (t_cur + dt, sw["to_region"], tx))
            elif sw.get("allow_descend_from_top", True) and rid == sw["to_region"]:
                dt = abs(tx - x_cur) / WALK_SPEED + path_len / STAIR_SPEED + 0.35
                heapq.heappush(pq, (t_cur + dt, sw["from_region"], bx))
    return None


def _player_region_at_xz(regions: List[Dict[str, Any]], x: float, foot_z: float) -> Optional[str]:
    for r in regions:
        if r["min_x"] - 1.0 <= x <= r["max_x"] + 1.0 and abs(r["surface_z"] - foot_z) <= 10.0:
            return r["region_id"]
    for r in regions:
        if r["min_x"] - 1.0 <= x <= r["max_x"] + 1.0:
            return r["region_id"]
    return None


def validate_static_geometry(recipe: Dict[str, Any]) -> Tuple[List[str], List[str]]:
    errors: List[str] = []
    warnings: List[str] = []

    for req_key in ("level_id", "map_path", "room_manager", "player_start", "camera", "regions", "floors", "blocks", "exit"):
        if req_key not in recipe:
            errors.append(f"Missing required recipe section '{req_key}'")
    if errors:
        return errors, warnings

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

    ps_x, ps_y, ps_z = recipe["player_start"]["position"]
    if abs(ps_y) > 0.1:
        errors.append(f"PlayerStart Y={ps_y} is off Y=0 gameplay lane")
    supported_spawn = any(
        (f["min_x"] + CAPSULE_RADIUS) <= ps_x <= (f["max_x"] - CAPSULE_RADIUS)
        and abs((ps_z - 92.0) - f["max_z"]) <= 5.0
        for f in y0_floors
    )
    if not supported_spawn:
        errors.append(f"PlayerStart ({ps_x}, {ps_y}, {ps_z}) is not supported +92 cm above a Y=0 floor slab")

    ex_x, ex_y, ex_z = recipe["exit"]["position"]
    if abs(ex_y) > 0.1:
        errors.append(f"Exit Y={ex_y} is off Y=0 gameplay lane")
    supported_exit = any(
        (f["min_x"] + 30.0) <= ex_x <= (f["max_x"] - 30.0)
        and abs(ex_z - f["max_z"]) <= 5.0
        for f in y0_floors
    )
    if not supported_exit:
        errors.append(f"Exit ({ex_x}, {ex_y}, {ex_z}) is not aligned on a Y=0 floor top surface")

    # Verify wall headroom >= 200 cm above every walkable region (>= 320 cm when a jump-over 100 cm cube sits on it)
    y0_walls = [w for w in walls if w.get("min_y", -90.0) <= 0.0 <= w.get("max_y", 90.0)]
    for reg in recipe["regions"]:
        rx0, rx1, rz = reg["min_x"], reg["max_x"], reg["surface_z"]
        has_jump_cube = any(
            rx0 <= b["center"][0] <= rx1
            and abs((b["center"][2] - b["dimensions"][2] * 0.5) - rz) <= 5.0
            and b["dimensions"][2] <= MAX_JUMP_OVER_CUBE_HEIGHT + 5.0
            for b in recipe.get("blocks", [])
        )
        req_headroom = MIN_JUMP_HEADROOM if has_jump_cube else MIN_WALK_HEADROOM
        for w in y0_walls:
            if w["max_x"] > rx0 + 1.0 and w["min_x"] < rx1 - 1.0 and w["max_z"] > rz and w["min_z"] >= rz:
                gap = w["min_z"] - rz
                if gap < req_headroom:
                    errors.append(f"Overhead wall '{w['label']}' leaves only {gap:.1f} cm headroom above {reg['region_id']} (< {req_headroom:.0f} cm)")
        # Also verify multi-story floors overhead leave required clearance
        for f in y0_floors:
            if f["max_x"] > rx0 + 1.0 and f["min_x"] < rx1 - 1.0 and f["min_z"] >= rz + 10.0:
                gap = f["min_z"] - rz
                if gap < req_headroom:
                    errors.append(f"Upper floor '{f['label']}' leaves only {gap:.1f} cm headroom above {reg['region_id']} (< {req_headroom:.0f} cm)")

    # Verify non-jumpable bridged chasms on same surface Z
    regions_sorted = sorted(recipe["regions"], key=lambda r: (r["surface_z"], r["min_x"]))
    for i in range(len(regions_sorted) - 1):
        r0, r1 = regions_sorted[i], regions_sorted[i + 1]
        if abs(r0["surface_z"] - r1["surface_z"]) <= 1.0 and r0.get("kind") == "floor" and r1.get("kind") == "floor" and r1["min_x"] > r0["max_x"]:
            gap = r1["min_x"] - r0["max_x"]
            has_bridge = any(
                r.get("kind") == "bridge"
                and abs(r["surface_z"] - r0["surface_z"]) <= 1.0
                and r["min_x"] <= r0["max_x"] + 1.0
                and r["max_x"] >= r1["min_x"] - 1.0
                for r in recipe["regions"]
            )
            if has_bridge and gap <= CONSERVATIVE_JUMP_SPAN:
                errors.append(f"Bridged gap between {r0['region_id']} and {r1['region_id']} is {gap:.1f} cm <= conservative jump reach {CONSERVATIVE_JUMP_SPAN:.1f} cm")

    # Verify flush pockets for pressure plates
    for pl in recipe.get("plates", []):
        px, _, pz = pl["surface_pos"]
        pdx, _, pdz = pl.get("dimensions", [120.0, 100.0, 16.0])
        has_pocket = any(
            f["min_x"] <= px - pdx * 0.5 + 1.0
            and f["max_x"] >= px + pdx * 0.5 - 1.0
            and abs(f["max_z"] - (pz - pdz)) <= 2.0
            for f in y0_floors
        )
        if not has_pocket:
            errors.append(f"Plate '{pl['plate_id']}' lacks a flush recessed floor pocket (expected top Z={pz - pdz:.1f})")

    # Check staircases connect cleanly and stay within <= 35 deg ramp inclination
    regions_by_id_static = {r["region_id"]: r for r in recipe.get("regions", [])}
    for st in recipe.get("staircases", []):
        dx_s = abs(float(st["x_end"]) - float(st["x_start"]))
        dz_s = abs(float(st["z_end"]) - float(st["z_start"]))
        if dx_s < 1.0:
            errors.append(f"Staircase '{st['label']}' has zero horizontal run")
        else:
            ang = math.degrees(math.atan2(dz_s, dx_s))
            if ang > 35.0:
                errors.append(f"Staircase '{st['label']}' inclination {ang:.1f} deg exceeds safe 35 deg ramp limit")
        for key_r in ("from_region", "to_region"):
            if st.get(key_r) not in regions_by_id_static:
                errors.append(f"Staircase '{st['label']}' references unknown {key_r}='{st.get(key_r)}'")

    # Check Property Locking configuration
    for blk in recipe.get("blocks", []):
        if blk.get("can_lock") and not blk.get("allowed_lock_properties"):
            errors.append(f"Block '{blk['block_id']}' sets can_lock=True without allowed_lock_properties")

    for d in recipe.get("architecture_decor", []):
        if d.get("collidable", False):
            errors.append(f"Decorative item '{d.get('label')}' must not set collidable=True")

    return errors, warnings


def _find_stacked_riders(
    base_id: str,
    alive_set: set,
    blocks_by_id: Dict[str, Dict[str, Any]],
    pos_dict: Dict[str, Tuple[float, float]],
) -> List[str]:
    """Return alive blocks resting directly atop base_id (recursively upward)."""
    riders: List[str] = []
    frontier = [base_id]
    seen = {base_id}
    while frontier:
        cur = frontier.pop(0)
        cx, cz = pos_dict[cur]
        chz = blocks_by_id[cur]["dimensions"][2] * 0.5
        for oid in alive_set:
            if oid in seen:
                continue
            ox, oz = pos_dict[oid]
            ohz = blocks_by_id[oid]["dimensions"][2] * 0.5
            if abs(ox - cx) <= 40.0 and abs((oz - ohz) - (cz + chz)) <= 5.0:
                seen.add(oid)
                riders.append(oid)
                frontier.append(oid)
    return riders


def _stack_top_at_x(
    stack_x: float,
    stack_z_base: float,
    alive_set: set,
    blocks_by_id: Dict[str, Dict[str, Any]],
    pos_dict: Dict[str, Tuple[float, float]],
) -> float:
    """Measure continuous top Z of alive blocks stacked vertically near stack_x."""
    cur_top = stack_z_base
    used: set = set()
    while True:
        best_top: Optional[float] = None
        best_id: Optional[str] = None
        for bid in alive_set:
            if bid in used:
                continue
            bx, bz = pos_dict[bid]
            hz = blocks_by_id[bid]["dimensions"][2] * 0.5
            if abs(bx - stack_x) <= 45.0 and abs((bz - hz) - cur_top) <= 5.0:
                cand_top = bz + hz
                if best_top is None or cand_top > best_top:
                    best_top = cand_top
                    best_id = bid
        if best_id is None or best_top is None:
            break
        used.add(best_id)
        cur_top = best_top
    return cur_top


def _compute_drop_zone_pos(
    dz: Dict[str, Any],
    bid: str,
    blocks_by_id: Dict[str, Dict[str, Any]],
    alive_set: set,
    pos_dict: Dict[str, Tuple[float, float]],
) -> Tuple[float, float]:
    """Compute final (x, z) for block bid pushed off dz, stacking onto a base block if present."""
    hz = blocks_by_id[bid]["dimensions"][2] * 0.5
    rng = dz.get("stack_if_base_within_x")
    if rng:
        x0, x1 = float(rng[0]), float(rng[1])
        base_floor_z = float(dz.get("stack_base_floor_z", 0.0))
        for oid in sorted(alive_set):
            if oid == bid:
                continue
            ox, oz = pos_dict[oid]
            ohz = blocks_by_id[oid]["dimensions"][2] * 0.5
            if x0 <= ox <= x1 and abs((oz - ohz) - base_floor_z) <= 5.0:
                return (ox, oz + ohz + hz)
    return (float(dz["target_x"]), float(dz["target_z"]))


def validate_room_model(
    recipe: Dict[str, Any],
    allowed_properties: List[str],
    entry_tuples: List[Tuple[str, str, str]],
    starting_points: int,
    entry_balances: Optional[Dict[Tuple[str, str, str], int]] = None,
) -> Tuple[List[str], Dict[str, Any]]:
    errors: List[str] = []
    report: Dict[str, Any] = {
        "level_id": recipe["level_id"],
        "walkthrough_results": [],
        "exit_outcomes_by_entry": {},
    }

    regions_by_id = {r["region_id"]: r for r in recipe["regions"]}
    blocks_by_id = {b["block_id"]: b for b in recipe["blocks"]}
    plates_by_id = {p["plate_id"]: p for p in recipe.get("plates", [])}
    stairwells_by_id = {s["label"]: s for s in recipe.get("wall_stairwells", [])}
    walls = recipe.get("walls", [])
    floors = recipe.get("floors", [])

    ex_x, _, ex_z = recipe["exit"]["position"]
    exit_region = _player_region_at_xz(recipe["regions"], ex_x, ex_z)
    if not exit_region:
        errors.append(f"Exit ({ex_x}, {ex_z}) does not fall inside any declared region")
        return errors, report

    # 1. Verify authored walkthroughs step-by-step
    for wt in recipe.get("walkthroughs", []):
        g_props = dict(zip(GROUPS, wt["entry_tuple"]))
        points = int(wt.get("entry_points", starting_points))
        spent = 0
        alive_ids = set(blocks_by_id.keys())
        block_positions = {bid: (b["center"][0], b["center"][2]) for bid, b in blocks_by_id.items()}
        locked_props: Dict[str, str] = {}
        latched_plates: set = set()
        active_timed: Dict[str, float] = {}
        held_block_id: Optional[str] = None
        ps_x, _, ps_z = recipe["player_start"]["position"]
        cur_region = _player_region_at_xz(recipe["regions"], ps_x, ps_z - 92.0)
        cur_xz = (ps_x, ps_z)
        wt_ok = True
        wt_errs: List[str] = []

        def apply_gravity_drops() -> None:
            for bid in list(alive_ids):
                blk = blocks_by_id[bid]
                eff = _effective_prop(bid, g_props, locked_props, blocks_by_id)
                bx, bz = block_positions[bid]
                hz = blk["dimensions"][2] * 0.5
                if eff == "Green" and not blk.get("has_floor_support", True):
                    # Suspended bridge/block drops if turned Green without floor support beneath
                    block_positions[bid] = (bx, -450.0)

        for step_idx, step in enumerate(wt["steps"]):
            act = step["action"]
            active_plates, open_gates = _evaluate_mechanisms(
                recipe, g_props, locked_props, alive_ids, block_positions, latched_plates, set(active_timed.keys())
            )
            closed_gates = [g for g in recipe.get("gates", []) if g["gate_id"] not in open_gates]
            living_blocks = [blocks_by_id[i] for i in alive_ids]

            if act == "walk_to":
                target_reg = step["region_id"]
                if target_reg not in regions_by_id:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: unknown region {target_reg}")
                    break
                if not _is_region_traversable(regions_by_id[target_reg], g_props, locked_props, blocks_by_id, alive_ids, open_gates, block_positions):
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: region {target_reg} is blocked ({g_props}, open_gates={sorted(open_gates)})")
                    break
                r_from, r_to = regions_by_id[cur_region], regions_by_id[target_reg]
                if not _regions_touch_or_stair(r_from, r_to, recipe):
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: cannot walk directly from {cur_region} to {target_reg}")
                    break
                nx, nz = float(step["x"]), float(step["z"])
                dt = math.hypot(nx - cur_xz[0], nz - cur_xz[1]) / 520.0
                for pid in list(active_timed.keys()):
                    active_timed[pid] -= dt
                    if active_timed[pid] <= 0.0:
                        del active_timed[pid]
                cur_region = target_reg
                cur_xz = (nx, nz)

            elif act == "aim_and_transform":
                bid = step["target_block_id"]
                new_prop = step["target_property"]
                if new_prop not in allowed_properties:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {new_prop} unavailable (allowed={allowed_properties})")
                    break
                if bid not in alive_ids:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: target block {bid} not alive")
                    break
                from_xz = (float(step.get("from_x", cur_xz[0])), float(step.get("from_z", cur_xz[1])))
                aim_pt = step.get("aim_point")
                aim_xz = (float(aim_pt[0]), float(aim_pt[2])) if aim_pt else None
                ok_los, _, reason = _check_laser_to_block(from_xz, blocks_by_id[bid], aim_xz, walls, floors, living_blocks, block_positions, closed_gates)
                if not ok_los:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: laser failed for {bid} ({reason})")
                    break
                grp = blocks_by_id[bid]["group"]
                if g_props[grp] != new_prop:
                    if points < 1:
                        wt_ok = False
                        wt_errs.append(f"Step {step_idx}: insufficient points")
                        break
                    points -= 1
                    spent += 1
                    # Apply Property Locking on unlocked can_lock blocks when changing into an allowed lock property
                    old_effs = {b_id: _effective_prop(b_id, g_props, locked_props, blocks_by_id) for b_id in alive_ids if blocks_by_id[b_id]["group"] == grp}
                    g_props[grp] = new_prop
                    for b_id, old_e in old_effs.items():
                        b_cfg = blocks_by_id[b_id]
                        if b_id not in locked_props and b_cfg.get("can_lock") and old_e != new_prop and new_prop in b_cfg.get("allowed_lock_properties", []):
                            locked_props[b_id] = new_prop
                    apply_gravity_drops()

            elif act == "interact_red":
                bid = step["target_block_id"]
                if bid not in alive_ids:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: target {bid} already destroyed")
                    break
                if _effective_prop(bid, g_props, locked_props, blocks_by_id) != "Red":
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {bid} is not Red")
                    break
                from_xz = (float(step.get("from_x", cur_xz[0])), float(step.get("from_z", cur_xz[1])))
                aim_pt = step.get("aim_point")
                aim_xz = (float(aim_pt[0]), float(aim_pt[2])) if aim_pt else None
                ok_los, _, reason = _check_laser_to_block(from_xz, blocks_by_id[bid], aim_xz, walls, floors, living_blocks, block_positions, closed_gates)
                if not ok_los:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: Red break laser failed ({reason})")
                    break
                alive_ids.remove(bid)

            elif act == "grab_green":
                bid = step["target_block_id"]
                if bid not in alive_ids or _effective_prop(bid, g_props, locked_props, blocks_by_id) != "Green":
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {bid} not alive/Green")
                    break
                px = float(step.get("player_x", cur_xz[0]))
                pz = float(step.get("player_z", cur_xz[1]))
                ok_grab, reason = _check_contact_grab((px, pz), blocks_by_id[bid], block_positions[bid])
                if not ok_grab:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: contact grab failed ({reason})")
                    break
                held_block_id = bid
                cur_xz = (px, pz)

            elif act == "push_pull_to":
                bid = step["target_block_id"]
                if held_block_id != bid:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {bid} is not held")
                    break
                tx, tz = float(step["target_x"]), float(step["target_z"])
                bx0 = block_positions[bid][0]
                side_sign = -1.0 if cur_xz[0] < bx0 else 1.0
                hx = blocks_by_id[bid]["dimensions"][0] * 0.5
                new_px = tx + side_sign * (hx + CAPSULE_RADIUS + 2.0)
                block_positions[bid] = (tx, tz)
                cur_xz = (new_px, tz + 42.0)
                if "target_region" in step:
                    cur_region = step["target_region"]
                # Trigger any Timed plate newly occupied by this block
                for pl in recipe.get("plates", []):
                    if pl["mode"] == "Timed" and pl["plate_id"] not in active_timed:
                        if _plate_occupied_by_block(pl, blocks_by_id[bid], (tx, tz)):
                            active_timed[pl["plate_id"]] = float(pl.get("timed_duration_seconds", 5.0))

            elif act == "push_drop":
                bid = step["target_block_id"]
                if bid not in alive_ids or _effective_prop(bid, g_props, locked_props, blocks_by_id) != "Green":
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {bid} not alive/Green for push_drop")
                    break
                tx, tz = float(step["target_x"]), float(step["target_z"])
                block_positions[bid] = (tx, tz)
                if held_block_id == bid:
                    held_block_id = None
                if "player_x" in step and "player_z" in step:
                    cur_xz = (float(step["player_x"]), float(step["player_z"]))

            elif act == "release_green":
                if held_block_id != step["target_block_id"]:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {step['target_block_id']} not held")
                    break
                held_block_id = None

            elif act == "jump_over_block":
                bid = step["target_block_id"]
                if bid in alive_ids and _effective_prop(bid, g_props, locked_props, blocks_by_id) != "Green":
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: jump-over only unrestricted on Green blocks")
                    break
                if blocks_by_id[bid]["dimensions"][2] > MAX_JUMP_OVER_CUBE_HEIGHT:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: block height {blocks_by_id[bid]['dimensions'][2]} exceeds jump-over height {MAX_JUMP_OVER_CUBE_HEIGHT}")
                    break
                lx, lz = float(step["landing_x"]), float(step["landing_z"])
                dt = math.hypot(lx - cur_xz[0], lz - cur_xz[1]) / 520.0 + 0.35
                for pid in list(active_timed.keys()):
                    active_timed[pid] -= dt
                    if active_timed[pid] <= 0.0:
                        del active_timed[pid]
                cur_xz = (lx, lz)

            elif act == "walk_over_plate":
                pid = step["plate_id"]
                if pid not in plates_by_id:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: unknown plate {pid}")
                    break
                if plates_by_id[pid]["mode"] == "Latch":
                    latched_plates.add(pid)
                elif plates_by_id[pid]["mode"] == "Timed":
                    active_timed[pid] = float(plates_by_id[pid].get("timed_duration_seconds", 5.0))
                cur_xz = (float(step["x"]), float(step["z"]))

            elif act == "stairwell_traverse":
                sw = stairwells_by_id.get(step["stairwell_id"])
                if not sw:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: unknown stairwell {step['stairwell_id']}")
                    break
                req_plates = sw.get("input_plate_ids", [])
                cond = sw.get("condition_mode", "AllActive")
                ok_sw = True if not req_plates else (any(p in active_plates for p in req_plates) if cond == "AnyActive" else all(p in active_plates for p in req_plates))
                if not ok_sw:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: stairwell {sw['label']} mechanism inactive (active_plates={sorted(active_plates)})")
                    break
                bx, _, bz = sw["bottom_threshold"]
                tx, _, tz = sw["top_threshold"]
                dt = (240.0 + math.hypot(tx - bx, tz - bz)) / 320.0 + 0.35
                for pid in list(active_timed.keys()):
                    active_timed[pid] -= dt
                    if active_timed[pid] <= 0.0:
                        del active_timed[pid]
                cur_region = step["target_region"]
                cur_xz = (float(step["x"]), float(step["z"]))

            elif act == "stack_drop_to_stack":
                bid = step["target_block_id"]
                base_id = step["base_block_id"]
                if bid not in alive_ids or _effective_prop(bid, g_props, locked_props, blocks_by_id) != "Green":
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {bid} not alive/Green for stack_drop_to_stack")
                    break
                if base_id not in alive_ids:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: base {base_id} not alive")
                    break
                bx, bz = block_positions[base_id]
                bhz = blocks_by_id[base_id]["dimensions"][2] * 0.5
                hz = blocks_by_id[bid]["dimensions"][2] * 0.5
                block_positions[bid] = (bx, bz + bhz + hz)
                if held_block_id == bid:
                    held_block_id = None
                if "player_x" in step and "player_z" in step:
                    cur_xz = (float(step["player_x"]), float(step["player_z"]))

            elif act == "pull_stack_to":
                bid = step["target_block_id"]
                if held_block_id != bid:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: {bid} is not held for pull_stack_to")
                    break
                tx, tz = float(step["target_x"]), float(step["target_z"])
                bx0, bz0 = block_positions[bid]
                dx, dz_shift = tx - bx0, tz - bz0
                riders = _find_stacked_riders(bid, alive_ids, blocks_by_id, block_positions)
                for r_id in riders:
                    if _effective_prop(r_id, g_props, locked_props, blocks_by_id) != "Green":
                        wt_ok = False
                        wt_errs.append(f"Step {step_idx}: stacked rider {r_id} must be Green to move cleanly")
                        break
                if not wt_ok:
                    break
                for r_id in riders:
                    rx, rz = block_positions[r_id]
                    block_positions[r_id] = (rx + dx, rz + dz_shift)
                side_sign = -1.0 if cur_xz[0] < bx0 else 1.0
                hx = blocks_by_id[bid]["dimensions"][0] * 0.5
                new_px = tx + side_sign * (hx + CAPSULE_RADIUS + 2.0)
                block_positions[bid] = (tx, tz)
                cur_xz = (new_px, tz + 42.0)

            elif act == "climb_stack_to":
                sa_match = None
                for sa in recipe.get("stack_ascents", []):
                    if sa.get("step_region") == cur_region and sa.get("to_region") == step["target_region"]:
                        sa_match = sa
                        break
                if not sa_match:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: no stack_ascent from {cur_region} to {step['target_region']}")
                    break
                top_z = _stack_top_at_x(float(sa_match["stack_x"]), float(sa_match.get("stack_z_base", 0.0)), alive_ids, blocks_by_id, block_positions)
                req_top = float(sa_match.get("stack_z_base", 0.0)) + float(sa_match["required_stack_height"])
                if top_z + 1e-3 < req_top:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: stack top Z={top_z:.1f} < required {req_top:.1f}")
                    break
                cur_region = step["target_region"]
                cur_xz = (float(step["x"]), float(step["z"]))

            elif act == "enter_exit":
                if not _is_region_traversable(regions_by_id[exit_region], g_props, locked_props, blocks_by_id, alive_ids, open_gates, block_positions) or cur_region != exit_region:
                    wt_ok = False
                    wt_errs.append(f"Step {step_idx}: player cannot reach exit region {exit_region} (cur={cur_region}, open_gates={sorted(open_gates)})")
                    break
            else:
                wt_ok = False
                wt_errs.append(f"Step {step_idx}: unknown action '{act}'")
                break

        actual_exit = [g_props[g] for g in GROUPS]
        if wt_ok:
            if spent != wt["expected_cost"]:
                wt_ok = False
                wt_errs.append(f"Cost mismatch: {spent} != {wt['expected_cost']}")
            if actual_exit != wt["expected_exit_tuple"]:
                wt_ok = False
                wt_errs.append(f"Exit tuple mismatch: {actual_exit} != {wt['expected_exit_tuple']}")
        if not wt_ok:
            errors.extend([f"[{wt['name']}] {e}" for e in wt_errs])

        report["walkthrough_results"].append({
            "name": wt["name"],
            "category": wt.get("category", "Unknown"),
            "model_verified": wt_ok,
            "cost": spent,
            "exit_tuple": actual_exit,
            "errors": wt_errs,
        })

    # 2. Discrete Dijkstra minimum-cost search from each reachable campaign entry_tuple
    block_ids_sorted = sorted(blocks_by_id.keys())
    ps_x, _, ps_z = recipe["player_start"]["position"]
    start_reg = _player_region_at_xz(recipe["regions"], ps_x, ps_z - 92.0)

    for entry_tup in entry_tuples:
        max_entry_cost = entry_balances.get(entry_tup, starting_points) if entry_balances else starting_points
        init_alive = frozenset(block_ids_sorted)
        init_pos = tuple((bid, (blocks_by_id[bid]["center"][0], blocks_by_id[bid]["center"][2])) for bid in block_ids_sorted)
        init_locked: FrozenSet[Tuple[str, str]] = frozenset()
        init_latched: FrozenSet[str] = frozenset()
        init_timed: FrozenSet[str] = frozenset()
        init_state = (start_reg, entry_tup, init_alive, init_pos, init_locked, init_latched, init_timed)
        pq: List[Tuple[int, Any]] = [(0, init_state)]
        best_cost: Dict[Any, int] = {init_state: 0}
        reachable_exits: Dict[Tuple[str, str, str], int] = {}

        while pq:
            cost, state = heapq.heappop(pq)
            if cost > best_cost.get(state, 10**9):
                continue
            reg_id, g_tup, alive_fs, pos_tup, locked_fs, latched_fs, timed_fs = state
            g_props = dict(zip(GROUPS, g_tup))
            pos_dict = dict(pos_tup)
            locked_dict = dict(locked_fs)
            alive_set = set(alive_fs)
            active_plates, open_gates = _evaluate_mechanisms(
                recipe, g_props, locked_dict, alive_set, pos_dict, set(latched_fs), set(timed_fs)
            )

            if reg_id == exit_region and _is_region_traversable(regions_by_id[exit_region], g_props, locked_dict, blocks_by_id, alive_set, open_gates, pos_dict):
                if g_tup not in reachable_exits or cost < reachable_exits[g_tup]:
                    reachable_exits[g_tup] = cost

            def push_next(next_state: Any, next_cost: int) -> None:
                if next_cost > max_entry_cost:
                    return
                if next_cost < best_cost.get(next_state, 10**9):
                    best_cost[next_state] = next_cost
                    heapq.heappush(pq, (next_cost, next_state))

            r_cur = regions_by_id[reg_id]
            living_blocks = [blocks_by_id[i] for i in alive_set]
            closed_gates = [g for g in recipe.get("gates", []) if g["gate_id"] not in open_gates]

            # 0-cost adjacent region walks & inclined staircase traversals
            for r_next_id, r_next in regions_by_id.items():
                if r_next_id == reg_id:
                    continue
                if _regions_touch_or_stair(r_cur, r_next, recipe) and _is_region_traversable(
                    r_next, g_props, locked_dict, blocks_by_id, alive_set, open_gates, pos_dict
                ):
                    push_next((r_next_id, g_tup, alive_fs, pos_tup, locked_fs, latched_fs, timed_fs), cost)

            # 0-cost wall stairwell transitions
            for sw in recipe.get("wall_stairwells", []):
                req_plates = sw.get("input_plate_ids", [])
                cond = sw.get("condition_mode", "AllActive")
                ok_sw = True if not req_plates else (any(p in active_plates for p in req_plates) if cond == "AnyActive" else all(p in active_plates for p in req_plates))
                if ok_sw:
                    if reg_id == sw["from_region"]:
                        push_next((sw["to_region"], g_tup, alive_fs, pos_tup, locked_fs, latched_fs, timed_fs), cost)
                    elif sw.get("allow_descend_from_top", True) and reg_id == sw["to_region"]:
                        push_next((sw["from_region"], g_tup, alive_fs, pos_tup, locked_fs, latched_fs, timed_fs), cost)

            # 0-cost Latch plate presses inside current region
            for pl in recipe.get("plates", []):
                if pl["mode"] == "Latch" and pl["plate_id"] not in latched_fs:
                    px, _, pz = pl["surface_pos"]
                    if r_cur["min_x"] <= px <= r_cur["max_x"] and abs(r_cur["surface_z"] - pz) <= 5.0:
                        push_next((reg_id, g_tup, alive_fs, pos_tup, locked_fs, frozenset(set(latched_fs) | {pl["plate_id"]}), timed_fs), cost)

            # 0-cost stack-assisted ascents
            for sa in recipe.get("stack_ascents", []):
                if reg_id == sa.get("step_region") or reg_id == sa.get("from_region"):
                    top_z = _stack_top_at_x(float(sa["stack_x"]), float(sa.get("stack_z_base", 0.0)), alive_set, blocks_by_id, pos_dict)
                    req_top = float(sa.get("stack_z_base", 0.0)) + float(sa["required_stack_height"])
                    if top_z + 1e-3 >= req_top and _is_region_traversable(regions_by_id[sa["to_region"]], g_props, locked_dict, blocks_by_id, alive_set, open_gates, pos_dict):
                        push_next((sa["to_region"], g_tup, alive_fs, pos_tup, locked_fs, latched_fs, timed_fs), cost)

            # Sample player positions in r_cur for laser checks
            rx0 = r_cur["min_x"] + CAPSULE_RADIUS
            rx1 = r_cur["max_x"] - CAPSULE_RADIUS
            sample_xs = [rx0 + (rx1 - rx0) * (k / 8.0) for k in range(9)] if rx0 <= rx1 else []
            pz_cur = r_cur["surface_z"] + 92.0

            walk_comp = _reachable_floor_component(
                reg_id, regions_by_id, recipe, g_props, locked_dict, blocks_by_id, alive_set, open_gates, pos_dict
            )

            # Living block interactions (Break Red = 0, Push/Pull Green = 0, Push-Drop Green = 0, Transform = 1)
            for bid in alive_fs:
                blk = blocks_by_id[bid]
                bx, bz = pos_dict[bid]
                b_grp = blk["group"]
                b_prop = _effective_prop(bid, g_props, locked_dict, blocks_by_id)

                # Green push/pull along connected floor/inclined staircase component onto Hold/Latch/Timed plates, push_targets, or drop_zones
                if b_prop == "Green" and blk["dimensions"][0] <= 200.0:
                    blk_reg_id = _player_region_at_xz(recipe["regions"], bx, bz - blk["dimensions"][2] * 0.5)
                    if blk_reg_id in walk_comp:
                        riders = _find_stacked_riders(bid, alive_set, blocks_by_id, pos_dict)
                        movable_riders = [r_id for r_id in riders if _effective_prop(r_id, g_props, locked_dict, blocks_by_id) == "Green"]
                        if len(movable_riders) == len(riders):
                            for pt in recipe.get("push_targets", []):
                                pt_reg = pt.get("region_id")
                                if pt_reg in walk_comp:
                                    tx, tz = float(pt["target_x"]), float(pt["target_z"])
                                    dx, dz_shift = tx - bx, tz - bz
                                    new_pos_dict = dict(pos_dict)
                                    new_pos_dict[bid] = (tx, tz)
                                    for r_id in riders:
                                        rx, rz = pos_dict[r_id]
                                        new_pos_dict[r_id] = (rx + dx, rz + dz_shift)
                                    new_pos_tup = tuple((k, new_pos_dict[k]) for k in block_ids_sorted)
                                    push_next((reg_id, g_tup, alive_fs, new_pos_tup, locked_fs, latched_fs, timed_fs), cost)

                        for pl in recipe.get("plates", []):
                            pl_x, _, pl_z = pl["surface_pos"]
                            pl_reg_id = _player_region_at_xz(recipe["regions"], pl_x, pl_z)
                            if pl_reg_id in walk_comp:
                                new_pos_dict = dict(pos_dict)
                                new_pos_dict[bid] = (pl_x, pl_z + blk["dimensions"][2] * 0.5)
                                new_pos_tup = tuple((k, new_pos_dict[k]) for k in block_ids_sorted)
                                next_timed_fs = timed_fs
                                if pl["mode"] == "Timed" and pl["plate_id"] not in timed_fs:
                                    # Verify return travel time <= timed_duration_seconds to at least one gated gate region
                                    dur = float(pl.get("timed_duration_seconds", 5.0))
                                    cand_act = set(active_plates) | {pl["plate_id"]}
                                    cand_open = set(open_gates)
                                    for gt in recipe.get("gates", []):
                                        pids = gt.get("input_plate_ids", [])
                                        if pids:
                                            cond_g = gt.get("condition_mode", "AllActive")
                                            ok_g = any(p in cand_act for p in pids) if cond_g == "AnyActive" else all(p in cand_act for p in pids)
                                            if ok_g:
                                                cand_open.add(gt["gate_id"])
                                    ok_time = False
                                    for gt in recipe.get("gates", []):
                                        if gt["gate_id"] in cand_open and gt["gate_id"] not in open_gates:
                                            gx = gt["leaf_center"][0]
                                            for gr in recipe["regions"]:
                                                if gr.get("requires_gate_id") == gt["gate_id"]:
                                                    t_min = _compute_min_travel_time(
                                                        (pl_x, pl_z + 92.0), pl_reg_id, gr["region_id"], gx,
                                                        recipe, regions_by_id, g_props, locked_dict, blocks_by_id, alive_set, cand_open, cand_act, new_pos_dict
                                                    )
                                                    if t_min is not None and t_min <= dur:
                                                        ok_time = True
                                    if ok_time:
                                        next_timed_fs = frozenset(set(timed_fs) | {pl["plate_id"]})
                                push_next((reg_id, g_tup, alive_fs, new_pos_tup, locked_fs, latched_fs, next_timed_fs), cost)

                        for dz in recipe.get("drop_zones", []):
                            if dz.get("from_region") in walk_comp and blk_reg_id == dz.get("from_region"):
                                new_pos_dict = dict(pos_dict)
                                new_pos_dict[bid] = _compute_drop_zone_pos(dz, bid, blocks_by_id, alive_set, pos_dict)
                                new_pos_tup = tuple((k, new_pos_dict[k]) for k in block_ids_sorted)
                                push_next((reg_id, g_tup, alive_fs, new_pos_tup, locked_fs, latched_fs, timed_fs), cost)

                # Laser accessibility check from sample stances inside current region
                can_laser = any(
                    _check_laser_to_block((sx, pz_cur), blk, None, walls, floors, living_blocks, pos_dict, closed_gates)[0]
                    for sx in sample_xs
                )
                if not can_laser:
                    continue

                if b_prop == "Red":
                    push_next((reg_id, g_tup, frozenset(alive_set - {bid}), pos_tup, locked_fs, latched_fs, timed_fs), cost)

                g_idx = GROUPS.index(b_grp)
                for prop in allowed_properties:
                    if g_props[b_grp] == prop:
                        continue
                    nxt_tup_list = list(g_tup)
                    nxt_tup_list[g_idx] = prop
                    nxt_g_props = dict(zip(GROUPS, nxt_tup_list))
                    nxt_locked = dict(locked_dict)
                    nxt_pos = dict(pos_dict)
                    for b_id in alive_set:
                        b_cfg = blocks_by_id[b_id]
                        if b_cfg["group"] == b_grp and b_id not in nxt_locked:
                            old_e = _effective_prop(b_id, g_props, locked_dict, blocks_by_id)
                            if b_cfg.get("can_lock") and old_e != prop and prop in b_cfg.get("allowed_lock_properties", []):
                                nxt_locked[b_id] = prop
                    for b_id in alive_set:
                        b_cfg = blocks_by_id[b_id]
                        if _effective_prop(b_id, nxt_g_props, nxt_locked, blocks_by_id) == "Green" and not b_cfg.get("has_floor_support", True):
                            nxt_pos[b_id] = (nxt_pos[b_id][0], -450.0)
                    nxt_pos_tup = tuple((k, nxt_pos[k]) for k in block_ids_sorted)
                    nxt_locked_fs = frozenset(sorted(nxt_locked.items()))
                    push_next((reg_id, tuple(nxt_tup_list), alive_fs, nxt_pos_tup, nxt_locked_fs, latched_fs, timed_fs), cost + 1)

        report["exit_outcomes_by_entry"][entry_tup] = reachable_exits

        # Check shortcut vs authored walkthrough for matching entry tuple
        matching_wts = [w for w in recipe.get("walkthroughs", []) if tuple(w["entry_tuple"]) == entry_tup]
        if reachable_exits:
            min_found = min(reachable_exits.values())
            if matching_wts:
                expected_min = min(w["expected_cost"] for w in matching_wts)
                if min_found < expected_min:
                    errors.append(f"Shortcut found from entry {entry_tup}: modeled_min={min_found} < expected_min={expected_min}")
        elif matching_wts:
            errors.append(f"Solver found NO exit path from authored entry {entry_tup}")

    return errors, report


def validate_manifest(manifest_path: str) -> int:
    repo_root = os.path.dirname(os.path.dirname(os.path.abspath(manifest_path)))
    with open(manifest_path, "r", encoding="utf-8") as f:
        manifest = json.load(f)

    starting_points = int(manifest.get("starting_points", 10))
    reachable_states: Dict[Tuple[str, str, str], int] = {("Neutral", "Neutral", "Neutral"): starting_points}
    all_errors: List[str] = []

    print(f"=== JamStarter Campaign Validator: {manifest.get('campaign_name')} (StartPts={starting_points}) ===")
    for room in manifest.get("rooms", []):
        recipe_file = os.path.join(repo_root, room["recipe_file"])
        with open(recipe_file, "r", encoding="utf-8") as rf:
            recipe = json.load(rf)

        static_errs, static_warns = validate_static_geometry(recipe)
        entry_tuples = sorted(reachable_states.keys())
        model_errs, model_rep = validate_room_model(
            recipe,
            room.get("allowed_properties", ["Red", "Blue", "Green"]),
            entry_tuples,
            starting_points,
            entry_balances=reachable_states,
        )

        reward = int(room.get("completion_reward_points", 0))
        next_reachable: Dict[Tuple[str, str, str], int] = {}
        for entry_tup, entry_bal in reachable_states.items():
            outcomes = model_rep["exit_outcomes_by_entry"].get(entry_tup, {})
            for exit_tup, cost in outcomes.items():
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
            f"Allowed={room['allowed_properties']} | "
            f"Walkthroughs={[ (w['name'], w['model_verified'], w['cost']) for w in model_rep['walkthrough_results'] ]} | "
            f"PostRoomBestBalances={{ {', '.join(f'{k}:{v}pt' for k, v in sorted(reachable_states.items()))} }}",
            flush=True,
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
