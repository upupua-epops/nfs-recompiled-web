#!/usr/bin/env python3
"""Symbolic control for the PE lock order. No game VM, frames, or target values."""
import json


def local(model, envelope):
    yield 'precheck'
    if model.target is not None or model.pending:
        return
    if envelope:
        yield 'enter S'
    yield 'enter I'
    yield 'write target'
    yield 'write pending'
    yield 'enter S'
    yield 'broadcast'
    yield 'leave S'
    yield 'leave I'
    if envelope:
        yield 'leave S'


def remote(model):
    yield 'enter S'
    yield 'peek'
    yield 'enter I'
    yield 'check target'
    if model.target is None:
        yield 'write target'
        yield 'enter S'
        yield 'broadcast'
        yield 'leave S'
    yield 'leave I'
    yield 'write pending'
    yield 'consume'
    yield 'leave S'


class Model:
    def __init__(self, envelope):
        self.target = None
        self.pending = False
        self.owners = {'S': (None, 0), 'I': (None, 0)}
        self.broadcasts = []
        self.trace = []
        self.consumes = 0
        self.actors = {'local': local(self, envelope), 'remote': remote(self)}
        self.next = {actor: next(iterator) for actor, iterator in self.actors.items()}

    def advance(self, actor):
        action = self.next[actor]
        if action is None:
            return False
        state, _, lock = action.partition(' ')
        if state in ('enter', 'leave'):
            owner, depth = self.owners[lock]
            if state == 'enter':
                if owner not in (None, actor):
                    self.record(actor, 'wait ' + lock)
                    return False
                self.owners[lock] = (actor, depth + 1)
            else:
                assert owner == actor and depth > 0
                self.owners[lock] = (actor if depth > 1 else None, depth - 1)
        elif action == 'write target':
            assert self.owners['I'][0] == actor
            self.target = actor  # provenance symbol only
        elif action == 'write pending':
            self.pending = True
        elif action == 'broadcast':
            assert all(self.owners[lock][0] == actor for lock in ('I', 'S'))
            self.broadcasts.append(self.target)
        elif action == 'consume':
            assert self.owners['S'][0] == actor
            self.consumes += 1
        self.record(actor, action)
        self.next[actor] = next(self.actors[actor], None)
        return True

    def record(self, actor, action):
        self.trace.append(dict(actor=actor, action=action, targetWriter=self.target,
                               pending=self.pending, owners=self.owners.copy()))

    def until(self, actor, action=None):
        while self.next[actor] is not None:
            next_step = self.next[actor]
            assert self.advance(actor), (actor, next_step)
            if next_step == action:
                return
        assert action is None

    def finish(self):
        while True:
            progressed = [self.advance(actor) for actor in self.actors]
            if not any(progressed):
                break
        blocked = {actor: action for actor, action in self.next.items() if action is not None}
        if not blocked:
            assert self.owners == {'S': (None, 0), 'I': (None, 0)}
            assert self.consumes == 1
        return dict(blocked=blocked, broadcasts=self.broadcasts, consumed=self.consumes,
                    targetWriter=self.target, pending=self.pending, events=self.trace)


def explore(case, envelope):
    model = Model(envelope)
    if case == 'B1-local-first':
        model.until('local')
    elif case == 'B2-remote-first':
        model.until('remote')
    elif case == 'B3-cross':
        model.until('local', 'precheck')
        model.until('remote', 'peek')
        model.advance('local')
        model.advance('remote')
    elif case == 'B3-remote-wins-after-read':
        model.until('local', 'precheck')
        model.until('remote')
    else:
        model.until('local', 'write pending')
        model.advance('local')  # local provider is inside S
        model.advance('remote')
    return model.finish()


def main():
    cases = {
        'B1-local-first': (['local'], ['local']),
        'B2-remote-first': (['remote'], ['remote']),
        'B3-cross': ([], ['remote', 'local']),
        'B3-remote-wins-after-read': (['remote', 'local'], ['remote', 'local']),
        'B4-receiver-waits-on-local': (['local'], ['local']),
    }
    output = {'scope': 'symbolic control only', 'runs': []}
    for case, expected in cases.items():
        for envelope in (False, True):
            result = explore(case, envelope)
            assert result['broadcasts'] == expected[envelope]
            assert bool(result['blocked']) == (case == 'B3-cross' and not envelope)
            output['runs'].append(dict(case=case, envelope=envelope, **result))
    output['outsideModel'] = ['B5 real reentry', 'B6 native cancellation or close']
    print(json.dumps(output, indent=2))


if __name__ == '__main__':
    main()
