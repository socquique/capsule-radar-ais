#!/usr/bin/env python3
"""A stand-in for an AIS-catcher receiver, to try the local feed without one.

Serves GET /api/v1/vessels (the fields and parameters the firmware uses) with made-up
ships that move around whatever point the radar asks for.

    python3 tools/mock_aiscatcher.py                  # http://<this computer>:8119
    python3 tools/mock_aiscatcher.py --key secret     # asks for a key
    python3 tools/mock_aiscatcher.py --fail 429       # answers every request with an error
"""
import argparse, json, math, time
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import parse_qs, urlsplit

PARAMS = {"near", "radius_nm", "sort", "limit", "max_age_s"}
KINDS = [  # class, ship_type, mmsi_type, nav_status, knots
    ("cargo", 70, "class_a", "under_way_engine", 12.5), ("tanker", 80, "class_a", "at_anchor", 0.1),
    ("passenger", 60, "class_a", "under_way_engine", 21.0), ("fishing", 30, "class_a", "fishing", 3.5),
    ("class_b", 36, "class_b", None, 5.5), ("class_b", 37, "class_b", None, 0.0),
    ("special", 52, "class_a", "moored", 0.0), ("cargo", 79, "class_a", "not_under_command", 1.0),
    ("base_station", None, "base_station", None, None), ("aton", 14, "aton", None, None),
]

def vessels(lat, lon, n):
    t = time.time()
    for i in range(n):
        cls, typ, mt, nav, kn = KINDS[i % len(KINDS)]
        r, w = 1 + (i * 1.7) % 16, (kn or 0) / (1 + (i * 1.7) % 16) / 3600      # nm, rad/s on a circle
        a = i * 2.4 + t * w
        yield {"mmsi": 224000000 + i, "name": f"MOCK {i}" if i % 7 else None, "destination": "DENIA" if i % 3 else None,
               "class": cls, "ship_type": typ, "mmsi_type": mt,
               "lat": lat + r * math.cos(a) / 60, "lon": lon + r * math.sin(a) / 60 / math.cos(math.radians(lat)),
               "speed_kn": kn, "course_deg": round(math.degrees(a + math.pi / 2) % 360, 1) if kn else None,
               "heading_deg": None, "nav_status": nav, "to_bow_m": 60 + i, "to_stern_m": 20, "to_port_m": 8,
               "to_starboard_m": 8, "draught_m": 5.5 if mt == "class_a" else None,
               "eta": {"month": 12, "day": 4, "hour": 9, "minute": 30} if mt == "class_a" else None,
               "age_s": i % 50, "_r": r}

class H(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"
    def problem(self, status, detail, **headers):
        self.reply(status, {"type": "about:blank", "status": status, "detail": detail}, "application/problem+json", headers)
    def reply(self, status, obj, ctype="application/json", headers={}):
        b = json.dumps(obj).encode()
        self.send_response(status)
        self.send_header("Content-Type", ctype)
        for k, v in headers.items(): self.send_header(k.replace("_", "-"), v)
        self.send_header("Transfer-Encoding", "chunked")            # the harder case for the client
        self.end_headers()
        for i in range(0, len(b), 3000):
            c = b[i:i + 3000]
            self.wfile.write(b"%x\r\n%s\r\n" % (len(c), c))
        self.wfile.write(b"0\r\n\r\n")
    def do_GET(self):
        u = urlsplit(self.path); q = {k: v[0] for k, v in parse_qs(u.query).items()}
        if ARGS.fail: return self.problem(ARGS.fail, "asked to fail", Retry_After="30")
        if u.path != "/api/v1/vessels": return self.problem(404, "no such resource")
        if ARGS.key and self.headers.get("Authorization") != "Bearer " + ARGS.key: return self.problem(401, "key needed")
        if set(q) - PARAMS: return self.problem(400, "unknown parameter: " + ", ".join(set(q) - PARAMS))
        lat, lon = map(float, q["near"].split(","))
        rows = [v for v in vessels(lat, lon, ARGS.ships) if v["_r"] <= float(q.get("radius_nm", 10))]
        rows.sort(key=lambda v: v["_r"])
        limit = int(q.get("limit", 100)); more = len(rows) > limit
        data = [{k: v for k, v in r.items() if k != "_r"} for r in rows[:limit]]
        self.reply(200, {"data": data, "meta": {"count": len(data), "complete": not more,
                                                "next": "/api/v1/vessels?cursor=x" if more else None}})

p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
p.add_argument("--port", type=int, default=8119); p.add_argument("--key"); p.add_argument("--fail", type=int)
p.add_argument("--ships", type=int, default=30)
ARGS = p.parse_args()
print(f"mock AIS-catcher on port {ARGS.port}")
ThreadingHTTPServer(("", ARGS.port), H).serve_forever()
