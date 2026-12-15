import argparse
import json
from dataclasses import asdict, replace
from .operator import Mode, Guidance, ControlHold
from .recovery import RecoveryMemory, RecoveryOperator
from .sim import Simulator, ReferencePolicy


def interactive(op):
    print('Simulation only. Commands: play, step, run N, pause, manual, do ACTION, handback, objective TEXT, prefer ACTION, forbid ACTIONS, clear, advise, pending, reconcile ID NOTE, status, quit')
    while True:
        try:
            cmd, _, arg = input('seneschal> ').strip().partition(' ')
        except (EOFError, KeyboardInterrupt):
            return
        try:
            if cmd == 'quit': return
            elif cmd == 'play': op.play()
            elif cmd == 'pause': op.pause()
            elif cmd == 'manual': op.takeover()
            elif cmd == 'handback': op.handback()
            elif cmd == 'step': op.step()
            elif cmd == 'run':
                n = int(arg)
                if not 1 <= n <= 10000: raise ValueError('run must be 1..10000')
                for _ in range(n): op.step()
            elif cmd == 'do':
                if op.mode != Mode.MANUAL: raise ControlHold('Manual ownership required')
                state = op.bridge.observe()
                result = op.bridge.execute(arg, state.revision)
                op.emit({'type': 'manual_action', 'action': arg, 'state': asdict(result)})
            elif cmd == 'objective': op.guide(replace(op.guidance, objective=arg))
            elif cmd == 'prefer': op.guide(replace(op.guidance, preferred=arg))
            elif cmd == 'forbid': op.guide(replace(op.guidance, forbidden=tuple(arg.split())))
            elif cmd == 'clear': op.guide(Guidance())
            elif cmd == 'advise': op.advise()
            elif cmd == 'pending': op.emit({'type': 'pending', 'records': op.memory.pending_records()})
            elif cmd == 'reconcile':
                ident, _, note = arg.partition(' ')
                op.reconcile(int(ident), note)
            elif cmd == 'status': op.emit({'type': 'status', 'mode': op.mode.value, 'state': asdict(op.bridge.observe()), 'guidance': asdict(op.guidance)})
            elif cmd: print('Unknown command')
        except (ValueError, RuntimeError, OSError) as exc:
            print('Held:', exc)


def main():
    p = argparse.ArgumentParser(description='Seneschal simulation (no live game control)')
    p.add_argument('--db', default='seneschal-demo.sqlite3')
    p.add_argument('--steps', type=int, default=12)
    p.add_argument('--interactive', action='store_true')
    args = p.parse_args()
    if not 1 <= args.steps <= 10000:
        p.error('--steps must be 1..10000')
    m = RecoveryMemory(args.db)
    try:
        op = RecoveryOperator(Simulator(m.latest()), ReferencePolicy(), m, lambda event: print(json.dumps(event), flush=True))
        if args.interactive:
            interactive(op)
        else:
            op.play()
            for _ in range(args.steps): op.step()
    finally:
        m.close()


if __name__ == '__main__':
    main()
