import argparse
import json
from .core import Memory, Runtime
from .sim import Simulator, ReferencePolicy

def main():
    p = argparse.ArgumentParser(description='Seneschal simulation (no live game control)')
    p.add_argument('--db', default='seneschal-demo.sqlite3')
    p.add_argument('--steps', type=int, default=12)
    args = p.parse_args()
    if not 1 <= args.steps <= 10000:
        p.error('--steps must be 1..10000')
    m = Memory(args.db)
    try:
        r = Runtime(Simulator(m.latest()), ReferencePolicy(), m, lambda event: print(json.dumps(event),flush=True))
        for _ in range(args.steps):
            r.step()
    finally:
        m.close()

if __name__ == '__main__':
    main()
