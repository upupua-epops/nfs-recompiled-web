"""Validate runtime port overrides and retain the compiled diagnostics mode."""

import json
from pathlib import Path
import sys

from production_settings import settings

file, profile, packaged = sys.argv[1:]
if profile not in ('production', 'preview'):
    raise SystemExit('NFS_DOCKER_PROFILE must be production or preview.')
diagnostics = json.loads(Path(packaged).read_text())['diagnostics']
print(json.dumps(settings(Path(file), profile, diagnostics)))
