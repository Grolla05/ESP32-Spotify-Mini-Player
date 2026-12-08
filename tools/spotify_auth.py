#!/usr/bin/env python3
"""Gera o refresh_token do Spotify para o ESP32 Spotify Mini-Player.

Fluxo OAuth2 Authorization Code, feito UMA vez no PC:
  1. abre o navegador na tela de login/consentimento do Spotify;
  2. um servidor local em http://127.0.0.1:8888/callback recebe o ?code=...;
  3. troca o code por tokens em https://accounts.spotify.com/api/token;
  4. imprime o refresh_token para colar em sketch_spotify_mini_player/secrets.h.

Credenciais vêm de variáveis de ambiente (nunca do código):
  SPOTIFY_CLIENT_ID e SPOTIFY_CLIENT_SECRET

Uso (PowerShell):
  $env:SPOTIFY_CLIENT_ID="..."; $env:SPOTIFY_CLIENT_SECRET="..."
  python tools/spotify_auth.py

Só usa a biblioteca padrão do Python 3.8+.
"""
from __future__ import annotations

import argparse
import base64
import json
import os
import secrets
import sys
import urllib.error
import urllib.parse
import urllib.request
import webbrowser
from http.server import BaseHTTPRequestHandler, HTTPServer
from typing import Callable, Optional

AUTHORIZE_URL = "https://accounts.spotify.com/authorize"
TOKEN_URL = "https://accounts.spotify.com/api/token"
REDIRECT_HOST = "127.0.0.1"   # o Spotify não aceita mais "localhost"
REDIRECT_PORT = 8888
REDIRECT_PATH = "/callback"
REDIRECT_URI = f"http://{REDIRECT_HOST}:{REDIRECT_PORT}{REDIRECT_PATH}"
SCOPES = ("user-read-currently-playing", "user-read-playback-state")


class AuthError(Exception):
    """Erro de autorização com mensagem amigável para o usuário."""


def read_credentials(env: Optional[dict] = None) -> tuple[str, str]:
    """Lê Client ID/Secret das variáveis de ambiente."""
    env = os.environ if env is None else env
    client_id = (env.get("SPOTIFY_CLIENT_ID") or "").strip()
    client_secret = (env.get("SPOTIFY_CLIENT_SECRET") or "").strip()
    faltando = [n for n, v in (("SPOTIFY_CLIENT_ID", client_id),
                               ("SPOTIFY_CLIENT_SECRET", client_secret)) if not v]
    if faltando:
        raise AuthError("Defina as variáveis de ambiente: " + ", ".join(faltando)
                        + " (Spotify Developer Dashboard > seu app > Settings).")
    return client_id, client_secret


def build_authorize_url(client_id: str, state: str, redirect_uri: str = REDIRECT_URI,
                        scopes: tuple = SCOPES) -> str:
    """Monta a URL da tela de consentimento."""
    query = urllib.parse.urlencode({
        "client_id": client_id,
        "response_type": "code",
        "redirect_uri": redirect_uri,
        "scope": " ".join(scopes),
        "state": state,
        "show_dialog": "true",
    })
    return f"{AUTHORIZE_URL}?{query}"


def parse_callback(path: str, expected_state: str) -> str:
    """Extrai o `code` do caminho do callback, validando `state` (anti-CSRF)."""
    parsed = urllib.parse.urlparse(path)
    if parsed.path != REDIRECT_PATH:
        raise AuthError(f"Caminho inesperado: {parsed.path}")
    params = urllib.parse.parse_qs(parsed.query)
    if "error" in params:
        raise AuthError("Autorização negada pelo Spotify: " + params["error"][0])
    state = params.get("state", [""])[0]
    if not secrets.compare_digest(state, expected_state):
        raise AuthError("Parâmetro state não confere (possível CSRF). Rode o script de novo.")
    code = params.get("code", [""])[0]
    if not code:
        raise AuthError("Callback sem o parâmetro code.")
    return code


def basic_auth_header(client_id: str, client_secret: str) -> str:
    raw = f"{client_id}:{client_secret}".encode("utf-8")
    return "Basic " + base64.b64encode(raw).decode("ascii")


def exchange_code(code: str, client_id: str, client_secret: str,
                  redirect_uri: str = REDIRECT_URI,
                  opener: Callable = urllib.request.urlopen) -> dict:
    """Troca o authorization code por access_token + refresh_token."""
    body = urllib.parse.urlencode({
        "grant_type": "authorization_code",
        "code": code,
        "redirect_uri": redirect_uri,
    }).encode("ascii")
    req = urllib.request.Request(TOKEN_URL, data=body, method="POST", headers={
        "Authorization": basic_auth_header(client_id, client_secret),
        "Content-Type": "application/x-www-form-urlencoded",
    })
    try:
        with opener(req, timeout=15) as resp:
            data = json.loads(resp.read().decode("utf-8"))
    except urllib.error.HTTPError as e:
        try:
            detalhe = json.loads(e.read().decode("utf-8"))
            msg = detalhe.get("error_description") or detalhe.get("error") or str(e)
        except (ValueError, AttributeError):
            msg = str(e)
        raise AuthError(f"Spotify recusou a troca do code (HTTP {e.code}): {msg}") from e
    except urllib.error.URLError as e:
        raise AuthError(f"Sem conexão com accounts.spotify.com: {e.reason}") from e
    if not data.get("refresh_token"):
        raise AuthError("Resposta sem refresh_token: " + json.dumps(data)[:200])
    return data


class _CallbackHandler(BaseHTTPRequestHandler):
    def do_GET(self):  # noqa: N802 (nome exigido pelo http.server)
        srv = self.server
        try:
            srv.code = parse_callback(self.path, srv.expected_state)
            status, msg = 200, "Pronto! Pode fechar esta aba e voltar ao terminal."
        except AuthError as e:
            if urllib.parse.urlparse(self.path).path != REDIRECT_PATH:
                self.send_response(404)
                self.end_headers()
                return
            srv.error = str(e)
            status, msg = 400, f"Erro: {e}"
        page = f"<html><meta charset='utf-8'><body><h2>{msg}</h2></body></html>"
        self.send_response(status)
        self.send_header("Content-Type", "text/html; charset=utf-8")
        self.end_headers()
        self.wfile.write(page.encode("utf-8"))

    def log_message(self, *args):  # silencia o log padrão
        pass


def make_server(expected_state: str, host: str = REDIRECT_HOST,
                port: int = REDIRECT_PORT) -> HTTPServer:
    server = HTTPServer((host, port), _CallbackHandler)
    server.expected_state = expected_state
    server.code = None
    server.error = None
    return server


def wait_for_code(server: HTTPServer, timeout_s: float = 300) -> str:
    """Atende requisições até chegar o callback (ou estourar o tempo)."""
    server.timeout = 1
    import time
    limite = time.monotonic() + timeout_s
    while server.code is None and server.error is None:
        if time.monotonic() > limite:
            raise AuthError("Tempo esgotado esperando o login no navegador.")
        server.handle_request()
    if server.error:
        raise AuthError(server.error)
    return server.code


def main(argv: Optional[list] = None, opener: Callable = urllib.request.urlopen,
         open_browser: Callable = webbrowser.open) -> int:
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument("--no-browser", action="store_true",
                    help="não abre o navegador; só imprime a URL")
    ap.add_argument("--timeout", type=float, default=300, help="segundos de espera (padrão 300)")
    args = ap.parse_args(argv)
    try:
        client_id, client_secret = read_credentials()
        state = secrets.token_urlsafe(16)
        url = build_authorize_url(client_id, state)
        server = make_server(state)
        try:
            print("1) Confira no Dashboard do app o Redirect URI exato:", REDIRECT_URI)
            print("2) Faça login e autorize nesta URL:\n  ", url)
            if not args.no_browser:
                open_browser(url)
            code = wait_for_code(server, args.timeout)
        finally:
            server.server_close()
        tokens = exchange_code(code, client_id, client_secret, opener=opener)
    except AuthError as e:
        print("ERRO:", e, file=sys.stderr)
        return 1
    print("\nRefresh token (cole em secrets.h como SPOTIFY_REFRESH_TOKEN):\n")
    print(tokens["refresh_token"])
    print("\nEscopos concedidos:", tokens.get("scope", "?"))
    return 0


if __name__ == "__main__":
    sys.exit(main())
