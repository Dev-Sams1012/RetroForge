"""Exercita 'metadados --renomear' contra um servidor local no lugar do Hasheous."""

import hashlib
import json
import os
import pathlib
import subprocess
import sys
import tempfile
import threading
from http.server import BaseHTTPRequestHandler, HTTPServer

CONHECIDO = hashlib.sha1(b"conhecido").hexdigest()


class Falso(BaseHTTPRequestHandler):
    def do_POST(self):
        pedido = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        achou = pedido["sha1"] == CONHECIDO
        self.send_response(200 if achou else 404)
        self.end_headers()
        if achou:
            corpo = {"name": "Jogo", "signature": {"rom": {"name": "../Jogo (USA).sfc"}}}
            self.wfile.write(json.dumps(corpo).encode())

    def log_message(self, *_):
        pass


servidor = HTTPServer(("127.0.0.1", 0), Falso)
threading.Thread(target=servidor.serve_forever, daemon=True).start()

with tempfile.TemporaryDirectory() as pasta:
    raiz = pathlib.Path(pasta) / "jogos"
    raiz.mkdir()
    (raiz / "a.sfc").write_bytes(b"conhecido")
    (raiz / "b.sfc").write_bytes(b"hack")
    ambiente = dict(os.environ, RETROFORGE_API=f"http://127.0.0.1:{servidor.server_port}",
                    no_proxy="127.0.0.1", NO_PROXY="127.0.0.1")
    saida = subprocess.run([sys.argv[1], "metadados", str(raiz), "--renomear"],
                           env=ambiente, capture_output=True, text=True)
    nomes = sorted(p.name for p in raiz.iterdir())
    assert saida.returncode == 0, saida.stdout + saida.stderr
    assert nomes == ["Jogo (USA).sfc", "b.sfc"], (nomes, saida.stdout)
    assert "desconhecido" in saida.stdout
servidor.shutdown()
