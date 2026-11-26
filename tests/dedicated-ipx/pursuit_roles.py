from collections import Counter

def role_of(config, world):
    # EA sub_428700 sets +0x200 bits 0x10 for traffic and 0x20 for police.
    assert bool(config & 4) == bool(world & 0x10), (config, world)
    assert bool(config & 8) == bool(world & 0x20), (config, world)
    kind = config & 0xf
    assert kind in (1, 2, 4, 8, 9), (config, world)
    return {1:"human-runner", 2:"ai-runner", 4:"traffic", 8:"ai-police", 9:"human-interceptor"}[kind]

def verify_roles(vehicles, expected, interceptor_machines):
    roles = {row: role_of(config, world)
             for row, (_, config, world) in vehicles.items()}
    assert Counter(roles.values()) == Counter({
        "human-runner": expected[0], "human-interceptor": expected[1],
        "ai-runner": expected[2], "ai-police": expected[3], "traffic": 40,
    }), roles
    assert {row+1 for row, role in roles.items() if role=="human-interceptor"} == interceptor_machines
    return roles
