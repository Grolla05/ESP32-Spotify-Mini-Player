"""Testes do tools/spotify_auth.py — sem rede: HTTP do Spotify é mockado."""
import base64
import io
import json
import threading
import urllib.error
import urllib.parse
import urllib.request

import pytest

import spotify_auth as sa


class FakeResp(io.BytesIO):
    def __enter__(self):
        return self

    def __exit__(self, *a):
        self.close()


def fake_opener(payload, capture=None):
    def opener(req, timeout=None):
        if capture is not None:
            capture["req"] = req
            capture["timeout"] = timeout
        return FakeResp(json.dumps(payload).encode())
    return opener


# ---------- credenciais ----------
def test_credenciais_do_ambiente():
    assert sa.read_credentials({"SPOTIFY_CLIENT_ID": " id ", "SPOTIFY_CLIENT_SECRET": "sec"}) == ("id", "sec")


@pytest.mark.parametrize("env,falta", [
    ({}, "SPOTIFY_CLIENT_ID, SPOTIFY_CLIENT_SECRET"),
    ({"SPOTIFY_CLIENT_ID": "x"}, "SPOTIFY_CLIENT_SECRET"),
    ({"SPOTIFY_CLIENT_ID": "", "SPOTIFY_CLIENT_SECRET": "y"}, "SPOTIFY_CLIENT_ID"),
])
def test_credenciais_faltando(env, falta):
    with pytest.raises(sa.AuthError, match=falta):
        sa.read_credentials(env)


def test_sem_credencial_no_codigo():
    """Client ID/Secret do Spotify são 32 caracteres hex: nenhum pode estar no fonte."""
    import re
    fonte = open(sa.__file__, encoding="utf-8").read()
    assert not re.search(r"\b[0-9a-f]{32}\b", fonte)


# ---------- URL de autorização ----------
def test_url_de_autorizacao():
    url = sa.build_authorize_url("meu_id", "st4te")
    p = urllib.parse.urlparse(url)
    q = urllib.parse.parse_qs(p.query)
    assert f"{p.scheme}://{p.netloc}{p.path}" == "https://accounts.spotify.com/authorize"
    assert q["client_id"] == ["meu_id"]
    assert q["response_type"] == ["code"]
    assert q["redirect_uri"] == ["http://127.0.0.1:8888/callback"]
    assert q["scope"] == ["user-read-currently-playing user-read-playback-state"]
    assert q["state"] == ["st4te"]


def test_redirect_usa_127_e_nao_localhost():
    assert "localhost" not in sa.REDIRECT_URI
    assert sa.REDIRECT_URI == "http://127.0.0.1:8888/callback"


# ---------- callback ----------
def test_callback_ok():
    assert sa.parse_callback("/callback?code=ABC&state=s1", "s1") == "ABC"


def test_callback_state_errado():
    with pytest.raises(sa.AuthError, match="state"):
        sa.parse_callback("/callback?code=ABC&state=outro", "s1")


def test_callback_negado():
    with pytest.raises(sa.AuthError, match="access_denied"):
        sa.parse_callback("/callback?error=access_denied&state=s1", "s1")


def test_callback_sem_code_e_caminho_errado():
    with pytest.raises(sa.AuthError, match="code"):
        sa.parse_callback("/callback?state=s1", "s1")
    with pytest.raises(sa.AuthError, match="Caminho"):
        sa.parse_callback("/favicon.ico", "s1")


# ---------- troca do code ----------
def test_basic_auth():
    h = sa.basic_auth_header("abc", "xyz")
    assert h == "Basic " + base64.b64encode(b"abc:xyz").decode()


def test_troca_code_monta_requisicao_certa():
    cap = {}
    tokens = sa.exchange_code("CODE1", "id", "sec", opener=fake_opener(
        {"access_token": "a", "refresh_token": "AQrefresh", "expires_in": 3600}, cap))
    assert tokens["refresh_token"] == "AQrefresh"
    req = cap["req"]
    assert req.full_url == "https://accounts.spotify.com/api/token"
    assert req.get_method() == "POST"
    assert req.get_header("Authorization") == sa.basic_auth_header("id", "sec")
    assert req.get_header("Content-type") == "application/x-www-form-urlencoded"
    corpo = urllib.parse.parse_qs(req.data.decode())
    assert corpo == {"grant_type": ["authorization_code"], "code": ["CODE1"],
                     "redirect_uri": ["http://127.0.0.1:8888/callback"]}
    assert cap["timeout"] == 15


def test_troca_sem_refresh_token():
    with pytest.raises(sa.AuthError, match="refresh_token"):
        sa.exchange_code("c", "id", "sec", opener=fake_opener({"access_token": "a"}))


def test_troca_http_400_mostra_descricao():
    def opener(req, timeout=None):
        raise urllib.error.HTTPError(sa.TOKEN_URL, 400, "Bad Request", {},
                                     io.BytesIO(b'{"error":"invalid_grant","error_description":"Invalid authorization code"}'))
    with pytest.raises(sa.AuthError, match="HTTP 400.*Invalid authorization code"):
        sa.exchange_code("c", "id", "sec", opener=opener)


def test_troca_sem_rede():
    def opener(req, timeout=None):
        raise urllib.error.URLError("getaddrinfo failed")
    with pytest.raises(sa.AuthError, match="Sem conex"):
        sa.exchange_code("c", "id", "sec", opener=opener)


# ---------- servidor local de callback (real, porta efêmera) ----------
def _get(url):
    try:
        with urllib.request.urlopen(url, timeout=5) as r:
            return r.status, r.read().decode()
    except urllib.error.HTTPError as e:
        return e.code, e.read().decode()


def _rodar(server, timeout=5):
    res = {}

    def alvo():
        try:
            res["code"] = sa.wait_for_code(server, timeout)
        except sa.AuthError as e:
            res["erro"] = str(e)
    t = threading.Thread(target=alvo)
    t.start()
    return t, res


def test_servidor_recebe_code():
    srv = sa.make_server("s1", port=0)
    porta = srv.server_address[1]
    t, res = _rodar(srv)
    assert _get(f"http://127.0.0.1:{porta}/favicon.ico")[0] == 404   # ignora e continua
    status, html = _get(f"http://127.0.0.1:{porta}/callback?code=XYZ&state=s1")
    t.join(5)
    srv.server_close()
    assert status == 200 and "Pronto" in html
    assert res == {"code": "XYZ"}


def test_servidor_state_errado():
    srv = sa.make_server("s1", port=0)
    porta = srv.server_address[1]
    t, res = _rodar(srv)
    status, _ = _get(f"http://127.0.0.1:{porta}/callback?code=XYZ&state=mal")
    t.join(5)
    srv.server_close()
    assert status == 400
    assert "state" in res["erro"]


def test_servidor_timeout():
    srv = sa.make_server("s1", port=0)
    with pytest.raises(sa.AuthError, match="Tempo esgotado"):
        sa.wait_for_code(srv, timeout_s=0.5)
    srv.server_close()


# ---------- main ponta a ponta ----------
def test_main_fluxo_completo(monkeypatch, capsys):
    monkeypatch.setenv("SPOTIFY_CLIENT_ID", "id")
    monkeypatch.setenv("SPOTIFY_CLIENT_SECRET", "sec")
    real_make = sa.make_server
    monkeypatch.setattr(sa, "make_server", lambda st: real_make(st, port=0))

    def navegador(url):
        q = urllib.parse.parse_qs(urllib.parse.urlparse(url).query)
        srv_port = navegador.port
        threading.Thread(target=_get, args=(
            f"http://127.0.0.1:{srv_port}/callback?code=C0DE&state={q['state'][0]}",)).start()

    orig_wait = sa.wait_for_code

    def wait_spy(server, timeout_s=300):
        navegador.port = server.server_address[1]
        navegador(navegador.url)
        return orig_wait(server, timeout_s)
    monkeypatch.setattr(sa, "wait_for_code", wait_spy)

    def abrir(url):
        navegador.url = url
    rc = sa.main(["--timeout", "5"], opener=fake_opener(
        {"access_token": "a", "refresh_token": "AQfinal", "scope": " ".join(sa.SCOPES)}),
        open_browser=abrir)
    out = capsys.readouterr().out
    assert rc == 0
    assert "AQfinal" in out


def test_main_sem_credenciais(monkeypatch, capsys):
    monkeypatch.delenv("SPOTIFY_CLIENT_ID", raising=False)
    monkeypatch.delenv("SPOTIFY_CLIENT_SECRET", raising=False)
    assert sa.main(["--no-browser"]) == 1
    assert "SPOTIFY_CLIENT_ID" in capsys.readouterr().err
