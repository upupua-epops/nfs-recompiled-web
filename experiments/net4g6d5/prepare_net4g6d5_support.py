from pathlib import Path
import importlib.util
from modern_inputs import fingerprint, require_ignored_destination

root = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('s2_baseline', root/'scripts/prepare-net4s2-profile.py')
baseline = importlib.util.module_from_spec(spec)
spec.loader.exec_module(baseline)
