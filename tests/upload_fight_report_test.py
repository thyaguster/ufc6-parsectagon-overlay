import json
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from threading import Thread
import unittest
from unittest import mock

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
import lobby_account
import upload_fight_report
from upload_fight_report import USER_AGENT, endpoint, send_report


class Handler(BaseHTTPRequestHandler):
    captures = []

    def do_POST(self):
        assert self.path == '/api/bridge/game-capture'
        assert self.headers['Authorization'] == 'Bearer ptg_ovl_' + 'x' * 24
        body = json.loads(self.rfile.read(int(self.headers['Content-Length'])))
        self.captures.append(body['capture'])
        answer = json.dumps({'captureId': body['capture']['id'], 'matchId': 'test-match'}).encode()
        self.send_response(201)
        self.send_header('Content-Type', 'application/json')
        self.send_header('Content-Length', str(len(answer)))
        self.end_headers()
        self.wfile.write(answer)

    def log_message(self, *_args):
        pass


class UploadTest(unittest.TestCase):
    def test_result_then_complete_and_idempotence(self):
        Handler.captures = []
        server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
        worker = Thread(target=server.serve_forever, daemon=True)
        worker.start()
        try:
            with TemporaryDirectory() as folder:
                directory = Path(folder)
                fight_id = '8a3ab990-e0eb-4e2b-bddb-7e28430bfdf0'
                token = 'ptg_ovl_' + 'x' * 24
                url = f'http://127.0.0.1:{server.server_port}'
                for stage, name in [('result', 'fight-result.json'), ('complete', 'fight-complete.json')]:
                    report = directory / name
                    report.write_text(json.dumps({'schema': 1, 'id': fight_id,
                                                  'reportStage': stage, 'result': {'winnerCorner': 'red'},
                                                  'overlayChanges': {'noDamage': True}}))
                    self.assertEqual(send_report(report, url, token)['matchId'], 'test-match')
                    send_report(report, url, token)
                self.assertEqual([x['reportStage'] for x in Handler.captures], ['result', 'complete'])
                self.assertTrue(all(x['overlayChanges'] == {'noDamage': True} for x in Handler.captures))
                self.assertIn('overlayChanges', report.read_text())
        finally:
            server.shutdown()
            worker.join()
            server.server_close()

    def test_key_needs_https_except_on_this_pc(self):
        for url in ('https://parsectagon.cc', 'https://parsectagon.cc/', 'http://localhost:3000',
                    'http://127.0.0.1:3000', 'http://[::1]:3000'):
            self.assertTrue(endpoint(url).endswith('/api/bridge/game-capture'))
        for url in ('http://parsectagon.cc', 'http://192.168.1.5:3000', 'http://127.0.0.1.example.com',
                    'http://localhost.example.com', 'ftp://parsectagon.cc', 'https://user:x@parsectagon.cc'):
            with self.assertRaises(ValueError):
                endpoint(url)

    def test_redirect_never_forwards_key(self):
        seen = []

        class Other(BaseHTTPRequestHandler):
            def do_GET(self):
                seen.append(self.headers.get('Authorization'))
                self.send_response(200)
                self.end_headers()

            def log_message(self, *_args):
                pass

        other = ThreadingHTTPServer(('127.0.0.1', 0), Other)

        class Redirect(Other):
            def do_POST(self):
                self.rfile.read(int(self.headers['Content-Length']))
                self.send_response(302)
                self.send_header('Location', f'http://127.0.0.1:{other.server_port}/')
                self.end_headers()

        first = ThreadingHTTPServer(('127.0.0.1', 0), Redirect)
        for server in (other, first):
            Thread(target=server.serve_forever, daemon=True).start()
        try:
            with TemporaryDirectory() as folder:
                report = Path(folder) / 'fight-result.json'
                report.write_text(json.dumps({'schema': 1, 'id': 'x', 'result': {}}))
                with self.assertRaises(RuntimeError):
                    send_report(report, f'http://127.0.0.1:{first.server_port}', 'ptg_ovl_' + 'x' * 24)
            self.assertEqual(seen, [])
        finally:
            for server in (other, first):
                server.shutdown()
                server.server_close()

    def test_user_agent_matches_release(self):
        header = (Path(__file__).resolve().parents[1] / 'src' / 'overlay_version.h').read_text(encoding='utf-8')
        version = re.search(r'UFC6_OVERLAY_VERSION "([0-9]+[.][0-9]+[.][0-9]+)"', header).group(1)
        self.assertEqual(USER_AGENT, 'Parsectagon-UFC6-Overlay/' + version)
        with TemporaryDirectory() as bundle, mock.patch.object(sys, '_MEIPASS', bundle, create=True):
            self.assertEqual(upload_fight_report.overlay_version(), 'unknown')
            (Path(bundle) / 'overlay_version.h').write_text('#define UFC6_OVERLAY_VERSION "1.2.3"')
            self.assertEqual(upload_fight_report.overlay_version(), '1.2.3')
        self.assertIs(lobby_account.USER_AGENT, upload_fight_report.USER_AGENT)


if __name__ == '__main__':
    unittest.main()
