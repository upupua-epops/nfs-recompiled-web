import hashlib
import http.client
import importlib.util
import json
from functools import partial
from pathlib import Path
from tempfile import TemporaryDirectory
from threading import Thread
import unittest


spec = importlib.util.spec_from_file_location(
    'serve_web', Path(__file__).resolve().parents[1] / 'scripts' / 'serve-web.py')
serve_web = importlib.util.module_from_spec(spec)
spec.loader.exec_module(serve_web)


class MainRouteTest(unittest.TestCase):
    def setUp(self):
        temporary = TemporaryDirectory()
        self.addCleanup(temporary.cleanup)
        folder = Path(temporary.name)
        self.legacy = folder / 'legacy'
        self.current = folder / 'fullhd'
        self.legacy.mkdir()
        self.current.mkdir()
        (self.legacy / 'nfs3hp.html').write_bytes(b'legacy page')
        (self.legacy / 'nfs3hp.js').write_bytes(b'legacy js')
        (self.current / 'CMakeCache.txt').write_bytes(b'unpublished')
        self.build_id = 'nfs3-glide3-fullhd-ipx-main-20261121T230000Z'
        self.prefix = f'/glide3-main/{self.build_id}/'
        artifacts = {}
        for name in serve_web.MAIN_FILES[:-1]:
            data = ('main ' + name).encode()
            (self.current / name).write_bytes(data)
            artifacts[name] = {'size': len(data), 'sha256': hashlib.sha256(data).hexdigest()}
        self.manifest = {
            'id': self.build_id,
            'configuration': {'variant': 'modern', 'profile': 'glide3-fullhd-ipx-main',
                              'persistentStorageEnabled': True},
            'storage': 'isolated-IDBFS-glide3', 'storageRoot': '/nfs3-glide3-user',
            'netIpx1': {'nativeProvider': 'IPX', 'defaultProvider': 'IPX', 'tcpInMenu': False,
                        'url': 'ws://127.0.0.1:8016/netipx1/ipx2'},
            'artifacts': artifacts,
        }
        self.write_manifest()

    def write_manifest(self):
        (self.current / 'build-info.json').write_text(json.dumps(self.manifest))

    def start(self, active):
        main = serve_web.verify_main_build(self.current, self.legacy) if active else None
        handler = partial(serve_web.Handler, directory=self.legacy, build_id='legacy', main_build=main)
        server = serve_web.ThreadingHTTPServer(('127.0.0.1', 0), handler)
        worker = Thread(target=server.serve_forever, kwargs={'poll_interval': 0.01})
        worker.start()
        self.addCleanup(server.server_close)
        self.addCleanup(worker.join)
        self.addCleanup(server.shutdown)
        self.port = server.server_port

    def request(self, target, method='GET'):
        connection = http.client.HTTPConnection('127.0.0.1', self.port, timeout=5)
        try:
            connection.request(method, target)
            response = connection.getresponse()
            return response.status, dict(response.getheaders()), response.read()
        finally:
            connection.close()

    def test_active_main_version_assets_and_glide2_alias(self):
        self.start(active=True)
        for method in ('GET', 'HEAD'):
            status, headers, body = self.request('/nfs3hp.html?inputAudit=1', method)
            self.assertEqual((status, body), (307, b''))
            self.assertEqual(headers['Location'], self.prefix + 'nfs3hp.html?inputAudit=1')
            self.assertEqual(headers['Cache-Control'], 'no-store')
        for name in serve_web.MAIN_FILES:
            with self.subTest(name=name):
                status, headers, body = self.request(self.prefix + name)
                self.assertEqual((status, body), (200, (self.current / name).read_bytes()))
                self.assertEqual(headers['X-NFS-Build-ID'], self.build_id)
                self.assertEqual(headers['Cross-Origin-Opener-Policy'], 'same-origin')
                self.assertEqual(headers['Cross-Origin-Embedder-Policy'], 'require-corp')
        for path in ('CMakeCache.txt', '../nfs3hp.html', '%2e%2e/nfs3hp.html', ''):
            self.assertEqual(self.request(self.prefix + path)[0], 404)
        self.assertEqual(self.request('/nfs3hp.html?profile=glide2')[2], b'legacy page')
        self.assertEqual(self.request('/nfs3hp.js')[2], b'legacy js')

    def test_start_without_main_reverts_entry_to_legacy(self):
        self.start(active=False)
        status, headers, body = self.request('/nfs3hp.html')
        self.assertEqual((status, headers['X-NFS-Build-ID'], body), (200, 'legacy', b'legacy page'))
        self.assertEqual(self.request(self.prefix + 'nfs3hp.html')[0], 404)

    def test_manifest_requires_unified_persistent_profile_and_intact_assets(self):
        self.assertEqual(serve_web.verify_main_build(self.current, self.legacy),
                         (self.current, self.build_id))
        with self.assertRaisesRegex(ValueError, 'must be separate'):
            serve_web.verify_main_build(self.current, self.current)
        original = self.manifest['storage']
        self.manifest['storage'] = 'temporary-MEMFS-only'
        self.write_manifest()
        with self.assertRaisesRegex(ValueError, 'Expected the persistent'):
            serve_web.verify_main_build(self.current, self.legacy)
        self.manifest['storage'] = original
        self.write_manifest()
        (self.current / 'nfs3hp.js').write_bytes(b'changed js')
        with self.assertRaisesRegex(ValueError, 'artifact mismatch'):
            serve_web.verify_main_build(self.current, self.legacy)


if __name__ == '__main__':
    unittest.main()
