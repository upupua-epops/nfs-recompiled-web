"""Build entrypoint failures must precede generation, downloads or SDK setup."""
from pathlib import Path
import os
import shutil
import subprocess
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[1]

class BuildEntrypoint(unittest.TestCase):
    def prepare(self):
        tmp = tempfile.TemporaryDirectory(prefix='nfs build preflight ')
        self.addCleanup(tmp.cleanup)
        root = Path(tmp.name)
        shutil.copy2(ROOT / 'build.sh', root / 'build.sh')
        return root

    def test_help_needs_no_inputs_or_sdk(self):
        root = self.prepare()
        result = subprocess.run(['/bin/bash', str(root / 'build.sh'), '--help'], capture_output=True, text=True)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn('inputs/NFS3.iso', result.stdout)
        self.assertFalse((root / 'local').exists())

    def test_missing_originals_does_not_prepare_work(self):
        root = self.prepare()
        result = subprocess.run(['/bin/bash', str(root / 'build.sh')], capture_output=True, text=True)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('Missing inputs/NFS3.iso', result.stderr)
        self.assertFalse((root / 'build').exists())

    def test_unusable_git_fails_before_sdk_or_private_preparation(self):
        root = self.prepare()
        (root / 'inputs').mkdir()
        for name in ('NFS3.iso', 'nfs3_modern_patch_v1.6.1.7z'):
            (root / 'inputs' / name).touch()
        tools = root / 'tools'
        tools.mkdir()
        for name in ('git', 'curl', 'cmake', 'ninja'):
            tool = tools / name
            tool.write_text('#!/bin/sh\nexit ' + ('69' if name == 'git' else '0') + '\n')
            tool.chmod(0o755)
        result = subprocess.run(['/bin/bash', str(root / 'build.sh')], capture_output=True, text=True,
                                env={**os.environ, 'PATH': str(tools) + ':/usr/bin:/bin'})
        self.assertNotEqual(result.returncode, 0)
        self.assertIn('Git cannot read this checkout', result.stderr)
        self.assertFalse((root / 'local').exists())
        self.assertFalse((root / 'build').exists())

if __name__ == '__main__':
    unittest.main()
