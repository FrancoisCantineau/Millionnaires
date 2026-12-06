"""Plain-Python 2D geometry for the stage 0 builder (no Unreal import, testable outside the editor).

Units are centimetres in the plan frame: x = +X UE, y = +Y UE (north, toward Saturn, is -Y).
Every room outline is made of closed loops (lists of (x, y)); a ring has two loops. Shapes are
convex or annular, which keeps meshing trivial (fans and strips).
"""
import math

CURVE_STEP = 220.0      # max length of one straight piece on a curved outline (one kit panel, scaled)


def _n(v):
    return max(3, int(math.ceil(v)))


def ellipse_pts(cx, cy, rx, ry, a0=0.0, a1=2 * math.pi, closed=True):
    """Points on an ellipse, angles in radians, plan convention (angle 0 = +x, pi/2 = +y)."""
    per = math.pi * (3 * (rx + ry) - math.sqrt((3 * rx + ry) * (rx + 3 * ry)))
    span = abs(a1 - a0)
    n = _n(per * span / (2 * math.pi) / CURVE_STEP)
    if closed:
        return [(cx + rx * math.cos(a0 + span * i / n), cy + ry * math.sin(a0 + span * i / n)) for i in range(n)]
    return [(cx + rx * math.cos(a0 + (a1 - a0) * i / n), cy + ry * math.sin(a0 + (a1 - a0) * i / n)) for i in range(n + 1)]


def rect_pts(x0, y0, x1, y1):
    return [(x0, y0), (x1, y0), (x1, y1), (x0, y1)]


def chamfer_pts(x0, y0, x1, y1, c):
    return [(x0 + c, y0), (x1 - c, y0), (x1, y0 + c), (x1, y1 - c), (x1 - c, y1), (x0 + c, y1), (x0, y1 - c), (x0, y0 + c)]


def rounded_pts(x0, y0, x1, y1, r):
    out = []
    for (cx, cy, a) in ((x1 - r, y0 + r, -math.pi / 2), (x1 - r, y1 - r, 0.0), (x0 + r, y1 - r, math.pi / 2),
                        (x0 + r, y0 + r, math.pi)):
        out += ellipse_pts(cx, cy, r, r, a, a + math.pi / 2, closed=False)
    # drop duplicates
    clean = []
    for p in out:
        if not clean or math.hypot(p[0] - clean[-1][0], p[1] - clean[-1][1]) > 1.0:
            clean.append(p)
    return clean


def signed_area(loop):
    a = 0.0
    for i in range(len(loop)):
        x0, y0 = loop[i]
        x1, y1 = loop[(i + 1) % len(loop)]
        a += x0 * y1 - x1 * y0
    return a * 0.5


def ccw(loop):
    return loop if signed_area(loop) > 0 else list(reversed(loop))


def seg_dist(px, py, ax, ay, bx, by):
    dx, dy = bx - ax, by - ay
    L2 = dx * dx + dy * dy
    t = 0.0 if L2 == 0 else max(0.0, min(1.0, ((px - ax) * dx + (py - ay) * dy) / L2))
    qx, qy = ax + t * dx, ay + t * dy
    return math.hypot(px - qx, py - qy), t


def point_in_loops(px, py, loops):
    inside = False
    for loop in loops:
        n = len(loop)
        j = n - 1
        for i in range(n):
            xi, yi = loop[i]
            xj, yj = loop[j]
            if (yi > py) != (yj > py):
                xx = xj + (py - yj) * (xi - xj) / (yi - yj)
                if px < xx:
                    inside = not inside
            j = i
    return inside


def boundary_dist(px, py, loops):
    best = 1e18
    for loop in loops:
        n = len(loop)
        for i in range(n):
            ax, ay = loop[i]
            bx, by = loop[(i + 1) % n]
            d, _ = seg_dist(px, py, ax, ay, bx, by)
            best = min(best, d)
    return best


def depth(px, py, loops):
    """Signed distance to the outline: > 0 inside."""
    d = boundary_dist(px, py, loops)
    return d if point_in_loops(px, py, loops) else -d


def edges(loop):
    """(a, b, inward normal) for each edge of a loop whose interior is on its left (CCW outer loop),
    or on its right for a hole; the caller passes loops already oriented so interior is on the left."""
    out = []
    n = len(loop)
    for i in range(n):
        a = loop[i]
        b = loop[(i + 1) % n]
        dx, dy = b[0] - a[0], b[1] - a[1]
        L = math.hypot(dx, dy)
        if L < 1.0:
            continue
        out.append((a, b, (-dy / L, dx / L)))
    return out


def line_intersect(p, d, q, e):
    """Intersection of lines p + t d and q + s e; None if parallel."""
    den = d[0] * e[1] - d[1] * e[0]
    if abs(den) < 1e-9:
        return None
    t = ((q[0] - p[0]) * e[1] - (q[1] - p[1]) * e[0]) / den
    return (p[0] + t * d[0], p[1] + t * d[1])


def offset_loop(loop, inset):
    """Face line of the walls: every edge moved 'inset' toward the interior (left side), corners mitred."""
    es = edges(loop)
    lines = []
    for (a, b, nrm) in es:
        lines.append(((a[0] + nrm[0] * inset, a[1] + nrm[1] * inset), (b[0] - a[0], b[1] - a[1]), nrm))
    pts = []
    m = len(lines)
    for i in range(m):
        p0, d0, _ = lines[i - 1]
        p1, d1, _ = lines[i]
        x = line_intersect(p0, d0, p1, d1)
        pts.append(x if x is not None else p1)
    # segment i runs pts[i] -> pts[i+1] on edge i
    out = []
    for i in range(m):
        out.append((pts[i], pts[(i + 1) % m], lines[i][2]))
    return out


def polygon_area(loop):
    return abs(signed_area(loop))


def sample_loop(loop, step):
    """Points every 'step' cm along a closed loop, with their running length."""
    out = []
    s = 0.0
    n = len(loop)
    for i in range(n):
        a = loop[i]
        b = loop[(i + 1) % n]
        L = math.hypot(b[0] - a[0], b[1] - a[1])
        k = max(1, int(L // step))
        for j in range(k):
            t = j / k
            out.append((a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, s + L * t))
        s += L
    return out, s


def clip_halfplane(loop, k, sign, c):
    """Part of a polygon on the side sign * (p[k] - c) <= 0 (Sutherland-Hodgman, one plane)."""
    def inside(p):
        return sign * (p[k] - c) <= 1e-6

    def cut(p, q):
        t = (c - p[k]) / (q[k] - p[k])
        return (p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t)
    out = []
    n = len(loop)
    for i in range(n):
        p, q = loop[i], loop[(i + 1) % n]
        if inside(q):
            if not inside(p):
                out.append(cut(p, q))
            out.append(q)
        elif inside(p):
            out.append(cut(p, q))
    clean = []
    for p in out:
        if not clean or math.hypot(p[0] - clean[-1][0], p[1] - clean[-1][1]) > 0.5:
            clean.append(p)
    if len(clean) > 1 and math.hypot(clean[0][0] - clean[-1][0], clean[0][1] - clean[-1][1]) <= 0.5:
        clean.pop()
    return clean
