"""Em um terminal: confirmar; cancelar a conversao #1 mantem a #2; o log registra as duas."""

import os
import pathlib
import pty
import sys
import tempfile
import time

with tempfile.TemporaryDirectory() as pasta:
    raiz = pathlib.Path(pasta)
    (raiz / "bin").mkdir()
    falso = raiz / "bin" / "maxcso"
    falso.write_text('#!/bin/sh\ncase "$1" in *lento*) exec sleep 30;; esac\ncp "$1" "$3"\n')
    falso.chmod(0o755)
    jogos = raiz / "jogos"
    jogos.mkdir()
    for nome in ("a-lento.iso", "b-rapido.iso"):
        (jogos / nome).write_bytes(b"UMD_DATA.BIN")

    pid, terminal = pty.fork()
    if pid == 0:
        os.environ["PATH"] = f"{raiz / 'bin'}:{os.environ['PATH']}"
        os.execv(sys.argv[1], [sys.argv[1], "compress", str(jogos), "-j", "2",
                               "--cpu-limit", "0", "--log", str(raiz / "log.txt")])

    saida = b""
    enviado = False
    confirmado = False
    inicio = time.time()
    while True:
        try:
            trecho = os.read(terminal, 4096)
        except OSError:
            break
        if not trecho:
            break
        saida += trecho
        if not confirmado and b"[y/N]" in saida:
            os.write(terminal, b"y\n")
            confirmado = True
        if not enviado and b"Ctrl+C" in saida:
            time.sleep(0.3)
            os.write(terminal, b"1\n")
            enviado = True
    _, estado = os.waitpid(pid, 0)

    assert time.time() - inicio < 15, saida
    assert os.waitstatus_to_exitcode(estado) == 0, saida
    assert sorted(p.name for p in jogos.iterdir()) == [
        "a-lento.iso", "b-rapido.cso", "b-rapido.iso"], saida

    # Responder "n" nao converte nada.
    (jogos / "b-rapido.cso").unlink()
    pid, terminal = pty.fork()
    if pid == 0:
        os.environ["PATH"] = f"{raiz / 'bin'}:{os.environ['PATH']}"
        os.execv(sys.argv[1], [sys.argv[1], "compress", str(jogos)])
    saida = b""
    respondido = False
    while True:
        try:
            trecho = os.read(terminal, 4096)
        except OSError:
            break
        if not trecho:
            break
        saida += trecho
        if not respondido and b"[y/N]" in saida:
            os.write(terminal, b"n\n")
            respondido = True
    os.waitpid(pid, 0)
    assert b"Aborted" in saida, saida
    assert not (jogos / "b-rapido.cso").exists(), saida
    registro = (raiz / "log.txt").read_text()
    assert "cancelled" in registro and "ok" in registro, registro
