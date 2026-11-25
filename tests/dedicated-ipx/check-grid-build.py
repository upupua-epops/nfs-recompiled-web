"""Check the packaged experimental binaries and the pinned EA grid boundaries."""

import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import runpy
import struct


CHECKOUT = Path(__file__).resolve().parents[2]
PROJECT = Path(os.environ.get("NET_IPX_PROJECT_INPUTS", CHECKOUT)).resolve()
GEN = PROJECT / "build/glide3-graphics-defaults-profile-v1"
DATA = PROJECT / "local/web-data-glide3-five-fog-v1"


def digest(path):
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest()


def viv_file(path, wanted):
    with path.open("rb") as stream:
        magic, total, count, end = struct.unpack(">4s3I", stream.read(16))
        assert magic == b"BIGF" and total == path.stat().st_size and 16 <= end <= total
        header = stream.read(end-16)
        cursor = 0
        for _ in range(count):
            offset, size = struct.unpack_from(">2I", header, cursor)
            nul = header.index(0, cursor+8)
            name = header[cursor+8:nul]
            cursor = nul+1
            assert offset >= end and offset + size <= total
            if name == wanted:
                stream.seek(offset)
                return stream.read(size)
    raise ValueError((path,wanted))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", nargs="?", default="grid2")
    parser.add_argument("--host", default=None)
    args = parser.parse_args()
    host_suffix = args.host or args.build
    if not all(re.fullmatch(r"[a-z0-9-]+", suffix) for suffix in (args.build, host_suffix)):
        parser.error("expected a safe build suffix")
    host = CHECKOUT / f"build/ipx17b-host-{host_suffix}"
    client = CHECKOUT / f"build/ipx17b-client-{args.build}"
    read_pe = runpy.run_path(str(CHECKOUT / "experiments/netipx1/server-1b/build_simhts_probe.py"))["pe_reader"](
        DATA / "nfs3.exe")
    sites = {7: [0x42ba00, 0x42ba51, 0x42bc1c, 0x42bc22, 0x42bc34, 0x42bdf8, 0x42be18],
             10: [0x4396b8, 0x4396be, 0x4399ab, 0x4399b0, 0x4399ba, 0x4399d6,
                  0x439a5d, 0x439a69, 0x43a126, 0x43a130],
             21: [0x473b8a, 0x473bc4, 0x4749c9, 0x4749d2, 0x4749d9, 0x474bf7],
             25: [0x49ad1c, 0x49ad66, 0x49ad69, 0x49ad6e],
             26: [0x4a3798, 0x4a37de], 30: [0x4c58cc, 0x4c5f18, 0x4c5f66, 0x4c60a2]}
    for unit, addresses in sites.items():
        text = (GEN / f"nfs3hp.{unit}.cpp").read_text()
        for address in addresses:
            encoding, = set(re.findall(rf"^    // {address:08x}  ([a-f0-9]+) +", text, re.M))
            assert read_pe(address,len(encoding)//2).hex() == encoding, hex(address)
            print(f"PE {address:#x} {encoding}")

    host_grid = (host / "nfs3hp.7.cpp").read_text()
    client_grid = (client / "net-ipx2/nfs3hp.7.cpp").read_text()
    hooks = re.compile(r"^    .*ipx18a::.*$",re.M)
    assert hooks.findall(host_grid) == hooks.findall(client_grid)
    assert len(hooks.findall(host_grid)) == 7
    print("Shared translated grid hooks match across HOST and Safari")
    host_registry = (host / "nfs3hp.cpp").read_text()
    for entry in ("439990", "439a50"):
        assert f'registerMethod(0x00{entry},' in host_registry
    print("The HOST registers both native vehicle catalog lookups")

    begin, order, end = 0x6fd39c, 0x6fdbec, 0x6fdc2c
    assert order + 16 * 4 == end
    assert end - begin == 2192
    print(f"Native type-5 config carries the 16 grid words at byte {order - begin} .. {end - begin - 1}")
    expected_assets = {"corv": False, "elni": False, "lcop": True, "vcop": True, "peln": True}
    for model, police in expected_assets.items():
        fedata = viv_file(DATA / "gamedata/carmodel" / model / "car.viv", b"fedata.eng")
        bit = struct.unpack_from("<H",fedata,0x10)[0]
        assert bool(bit) == police, (model,bit)
        print(f"Native FEDATA role input {model} police={int(police)}")

    manifest = json.loads((client / "build-info.json").read_text())
    assert manifest["storage"] == "temporary-MEMFS-only" and manifest["storageRoot"] is None
    for name, pin in manifest["artifacts"].items():
        assert digest(client/name) == pin["sha256"]
    for name in ("simhts_probe.js","simhts_probe.wasm"):
        print(f"{digest(host/name)}  {name}")
    print(f"Manifest and hashes verified for {manifest['id']}")


if __name__ == "__main__":
    main()
