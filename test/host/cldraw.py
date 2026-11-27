#!/usr/bin/env python3
"""cldraw.py (0.40): decodes PRESENT's scaling draw (the host test's first,
written by test/host/sim.c with V3D_DRAW_DUMP) with Mesa's v3d_packet.xml:
every packet known and the length Mesa's packers give it, the fields that
matter as intended, and the shader record and attribute records decoded
as Mesa's structs.

Usage: cldraw.py XML DIR
SPDX-License-Identifier: GPL-2.0-or-later
Copyright (c) 2026 Andrew Youll
"""
import importlib.util
import os
import sys
import xml.etree.ElementTree as ET

xml, d = sys.argv[1], sys.argv[2]
spec = importlib.util.spec_from_file_location(
    "cldecode", os.path.join(os.path.dirname(os.path.abspath(__file__)), "cldecode.py"))
src = open(spec.origin).read().split("\nfails = 0\n")[0]
ns = {"__name__": "cldecode_tables", "sys": sys}
sys.argv = [sys.argv[0], xml, d]
exec(compile(src, spec.origin, "exec"), ns)
decode, ok, field_values = ns["decode"], ns["ok"], ns["field_values"]
fails = 0


def check(cond, what):
    global fails
    if not cond:
        fails += 1
        print("FAIL:", what)


def part(name):
    return open(os.path.join(d, "draw-%s.bin" % name), "rb").read()


def names(lst):
    return [n for n, _, _ in lst]


def first(lst, name):
    return [f for n, f, _ in lst if n == name][0]


bcl, gen, rcl = decode(part("bcl")), decode(part("gen")), decode(part("rcl"))

# the bin list: Mesa's start_binning, state, then the draw
want = ["Number of Layers", "Tile Binning Mode Cfg", "Flush VCD cache", "Occlusion Query Counter",
        "Start Tile Binning", "clip_window", "Cfg Bits", "Viewport Offset",
        "Clipper XY Scaling", "Clipper Z Scale and Offset", "Clipper Z min/max clipping planes",
        "Blend Enables", "Color Write Masks", "Zero All Flat Shade Flags",
        "Zero All Non-perspective Flags", "Zero All Centroid Flags", "Sample State",
        "VCM Cache Size", "GL Shader State", "Vertex Array Prims", "Flush"]
check(names(bcl) == want, "bin list: %s" % names(bcl))
tb = first(bcl, "Tile Binning Mode Cfg")
cb = first(bcl, "Cfg Bits")
check(cb["Enable Forward Facing Primitive"] and cb["Enable Reverse Facing Primitive"]
      and not cb["Blend enable"] and not cb["Z updates enable"] and cb["Depth-Test Function"] == 7,
      "Cfg Bits: both faces, depth test always: %s" % cb)
gs = first(bcl, "GL Shader State")
check(gs["number of attribute arrays"] == 2, "two attributes")
vp = first(bcl, "Vertex Array Prims")
check(vp["mode"] == 5 and vp["Length"] == 4 and vp["Index of First Vertex"] == 0, "a strip of 4")
check(first(bcl, "Sample State")["Mask"] == 15, "sample mask")

# the render list
rn = names(rcl)
check(all(n.startswith("Tile Rendering Mode Cfg") for n in rn[:4])
      and any("Generic Tile List" in n for n in rn) and "Supertile Coordinates" in rn,
      "render list: %s" % rn[:12])
print("  render list ends: %s" % rn[-1])
com = rcl[0][1]
check(com["Image Width (pixels)"] == tb["Width (in pixels)"]
      and com["Image Height (pixels)"] == tb["Height (in pixels)"], "frame sizes agree")
ib = first(rcl, "Tile List Initial Block Size")
check(ib["Size of first block in chained tile lists"] == tb["tile allocation initial block size"]
      and ib["Use auto-chained tile lists"], "first blocks agree with the binner's")

# the generic tile list
check(names(gen) == ["Tile Coordinates Implicit", "End of Loads", "Prim List Format",
                     "Set InstanceID", "Branch to Implicit Tile List", "Store Tile Buffer General",
                     "End of Tile Marker", "Return from sub-list"], "generic list: %s" % names(gen))
check(first(gen, "Prim List Format")["primitive type"] == 2, "list triangles")

# the shader record and its attributes, as Mesa's structs
root = ET.parse(xml).getroot()
structs = {s.get("name"): [f for f in s.iter("field") if ok(f)]
           for s in root.iter("struct") if ok(s)}


def struct(name, data):
    fields = structs[name]
    for f in fields:     # "8b" starts are bytes
        st = f.get("start")
        if st.endswith("b"):
            f.set("start", str(int(st[:-1]) * 8))
    return field_values(fields, data)


rec = part("rec")
sr = struct("GL Shader State Record", rec[:36])
check(sr["Number of varyings in Fragment Shader"] == 2, "two varyings")
for s in ("Vertex", "Coordinate"):
    check(sr["%s Shader start in final thread section" % s] and not sr["%s Shader 4-way threadable" % s]
          and sr["%s Shader Propagate NaNs" % s], "%s shader single segment" % s)
check(not sr["Fragment Shader start in final thread section"] and sr["Fragment Shader Propagate NaNs"],
      "the fragment shader switches thread before its writes")
check(not sr["Coordinate shader has separate input and output VPM blocks"]
      and sr["Coordinate Shader output VPM segment size"] == 1
      and sr["Vertex Shader output VPM segment size"] == 1, "VPM segments")
a0 = struct("GL Shader State Attribute Record", rec[36:52])
a1 = struct("GL Shader State Attribute Record", rec[52:68])
check(a0["Vec size"] == 2 and a0["Type"] == 6 and a0["Read as int/uint"]
      and a0["Number of values read by Coordinate shader"] == 2
      and a0["Number of values read by Vertex shader"] == 2 and a0["Stride"] == 8, "attribute 0: %s" % a0)
check(a1["Vec size"] == 2 and a1["Type"] == 2 and a1["Number of values read by Coordinate shader"] == 0
      and a1["Number of values read by Vertex shader"] == 2 and a1["Stride"] == 8, "attribute 1: %s" % a1)

print("cldraw: %s" % ("all ok" if not fails else "%d failed" % fails))
sys.exit(1 if fails else 0)
