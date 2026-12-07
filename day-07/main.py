from sys import argv

from z3 import Solver, Int, sat

bindings = {}

def point(p: str):
    if p not in bindings:
        bindings[p] = (Int(f"{p}.x"), Int(f"{p}.y"))
    return bindings[p]

def add_at(s: Solver, p: str, x: int, y: int):
    px, py = point(p)
    s.add(px == x, py== y)

def add_offset(s: Solver, a: str, b: str, x: int, y: int):
    ax, ay = point(a)
    bx, by = point(b)
    s.add(ax == bx + x, ay == by + y)

def add_between(s: Solver, a: str, b: str, c: str):
    ax, ay = point(a)
    bx, by = point(b)
    cx, cy = point(c)
    s.add(ax == bx + (cx - bx) / 2, ay == by + (cy - by) / 2)

s = Solver()

def parse_line(line: str, s: Solver):
    splitted = iter(line.strip().split(" "))
    point_id = next(splitted)
    next(splitted)
    match next(splitted):
        case "at":
            x, y = map(int, next(splitted).split(","))
            add_at(s, point_id, x, y)
        case "between":
            a = next(splitted)
            next(splitted)
            b = next(splitted)
            add_between(s, point_id, a, b)
        case x:
            x, y = map(int, x.split(","))
            next(splitted)
            start = next(splitted)
            add_offset(s, point_id, start, x, y)

s = Solver()
with open(argv[1]) as f:
    for line in f.readlines():
        parse_line(line, s)

res = s.check()
if res == sat:
    model = s.model()
    target = "X"
    if len(argv) == 3:
        target = argv[2]

    x = model.eval(bindings[target][0])
    y = model.eval(bindings[target][1])
    print(f"{target}={x},{y}")
