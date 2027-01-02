"""Serve one signed RG DS Plus test update on a paired LAN for up to an hour."""
import argparse
import base64
import datetime as dt
import hashlib
import http.server
import io
import ipaddress
import json
import os
from pathlib import Path
import re
import secrets
import ssl
import tarfile
import tempfile
import time

from cryptography import x509
from cryptography.hazmat.primitives import hashes, serialization as enc
from cryptography.hazmat.primitives.asymmetric import ec, ed25519

from package import VERSION_PATTERN

PUBLIC = Path(__file__).resolve().parents[2]/"system/rootfs/etc/banana/folio.pub"
SUMS = "SHA256SUMS-rgds-plus.txt"
LAN = tuple(map(ipaddress.IPv4Network, ("10.0.0.0/8", "172.16.0.0/12", "192.168.0.0/16", "127.0.0.1/32")))


def read_package(path, public):
    """Freeze the exact signed bytes. The device also verifies before download completion and install."""
    if not path.is_file() or path.is_symlink() or path.stat().st_size > 290 << 20:
        raise ValueError("Expected a signed RG DS Plus update file")
    blob = path.read_bytes()
    checksum = hashlib.sha256(blob).hexdigest()
    if path.with_name(SUMS).read_text().split() != [checksum, path.name]:
        raise ValueError("Expected the matching single-package checksum")
    with tarfile.open(fileobj=io.BytesIO(blob), mode="r:") as archive:
        files = archive.getmembers()
        if ([f.name for f in files] != ["board", "VERSION", "boot-confirm", "rk3568-anbernic-rg-ds-plus.dtb",
                                       "Image", "rootfs.squashfs", "sha256sums", "folio.sig"]
                or any(not f.isreg() or f.issparse() for f in files) or files[-1].size != 64):
            raise ValueError("Expected a signed Folio package")
        key = enc.load_pem_public_key(public.read_bytes())
        if not isinstance(key, ed25519.Ed25519PublicKey):
            raise ValueError("Invalid Folio public key")
        key.verify(archive.extractfile(files[-1]).read(),
                   hashlib.sha256(memoryview(blob)[:files[-1].offset]).digest())
        version = archive.extractfile("VERSION").read().decode("ascii").strip()
        if (archive.extractfile("board").read().strip() != b"rgds-plus"
                or archive.extractfile("boot-confirm").read().strip() != b"1"
                or not VERSION_PATTERN.fullmatch(version)
                or path.name != f"banana-rgds-plus-{version}.update.tar"):
            raise ValueError("Incorrect board, version, filename or boot guard")
    return version, blob, checksum


class Handler(http.server.BaseHTTPRequestHandler):
    def log_message(self, *args):
        pass  # never log pairing information

    def handle(self):
        try:
            super().handle()
        except (ConnectionError, ssl.SSLError, TimeoutError):
            # A failed pin check closes TLS before the first HTTP request.
            pass

    def do_GET(self):
        if not secrets.compare_digest(self.headers.get("Authorization", "").encode("latin1"), self.server.auth):
            return self.send_error(401)
        body = self.server.files.get(self.path)
        if body is None:
            return self.send_error(404)
        start = 0
        if "Range" in self.headers:
            match = re.fullmatch(r"bytes=([0-9]{1,10})-", self.headers["Range"])
            if not match or int(match[1]) >= len(body):
                return self.send_error(416)
            start = int(match[1])
            self.send_response(206)
            self.send_header("Content-Range", f"bytes {start}-{len(body)-1}/{len(body)}")
        else:
            self.send_response(200)
        self.send_header("Accept-Ranges", "bytes")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(body)-start))
        self.end_headers()
        # SocketWriter uses sendall. Its timeout applies to the whole write,
        # even while a slow handheld keeps receiving data. Bound each write
        # so a healthy transfer can take longer than the socket timeout.
        data = memoryview(body)
        block = 64 * 1024
        for pos in range(start, len(data), block):
            self.wfile.write(data[pos:pos + block])


class Server(http.server.ThreadingHTTPServer):
    def get_request(self):
        sock, addr = super().get_request()
        sock.settimeout(15)
        return self.tls.wrap_socket(sock, server_side=True, do_handshake_on_connect=False), addr


def paired_server(ip, port, package, public=PUBLIC):
    address = ipaddress.IPv4Address(ip)
    if not any(address in net for net in LAN):
        raise ValueError("Choose this computer's private Wi-Fi IPv4 address")
    version, blob, checksum = read_package(package, public)
    key = ec.generate_private_key(ec.SECP256R1())
    now = dt.datetime.now(dt.timezone.utc)
    name = x509.Name([x509.NameAttribute(x509.NameOID.COMMON_NAME, "Folio DS private OTA")])
    cert = (x509.CertificateBuilder().subject_name(name).issuer_name(name)
            .public_key(key.public_key()).serial_number(x509.random_serial_number())
            .not_valid_before(now-dt.timedelta(minutes=5)).not_valid_after(now+dt.timedelta(hours=2))
            .add_extension(x509.SubjectAlternativeName([x509.IPAddress(address)]), critical=False)
            .sign(key, hashes.SHA256()).public_bytes(enc.Encoding.PEM))
    pin = base64.b64encode(hashlib.sha256(key.public_key().public_bytes(
        enc.Encoding.DER, enc.PublicFormat.SubjectPublicKeyInfo)).digest()).decode()
    tls = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
    tls.minimum_version = ssl.TLSVersion.TLSv1_2
    with tempfile.TemporaryDirectory() as tmp:
        pem = Path(tmp)/"server.pem"
        pem.write_bytes(cert + key.private_bytes(enc.Encoding.PEM, enc.PrivateFormat.PKCS8, enc.NoEncryption()))
        tls.load_cert_chain(str(pem))
    server = Server((str(address), port), Handler)
    server.tls = tls
    session = secrets.token_hex(16)
    token = secrets.token_hex(32)
    server.auth = ("Bearer " + token).encode()
    endpoint = f"{address}:{server.server_port}/{session}"
    pair = f"{endpoint}\n{token}\n{pin}\n".encode() + cert
    tag = "v" + version
    assets = {package.name: blob, SUMS: f"{checksum}  {package.name}\n".encode()}
    feed = [{"tag_name": tag, "draft": False, "prerelease": True,
             "body": "Private Folio DS test for RG DS Plus.",
             "assets": [{"size": len(data), "browser_download_url": f"https://{endpoint}/{tag}/{file}"}
                        for file, data in assets.items()]}]
    server.files = {f"/{session}/{tag}/{file}": data for file, data in assets.items()}
    server.files[f"/{session}/releases"] = json.dumps(feed).encode()
    return server, pair


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("package", type=Path)
    parser.add_argument("--bind", required=True, help="Computer's LAN IPv4 address")
    parser.add_argument("--port", type=int, default=8443)
    parser.add_argument("--pair-dir", type=Path, required=True, help="Private directory outside any repository")
    args = parser.parse_args()
    if not 1024 <= args.port <= 65535:
        parser.error("Choose a port between 1024 and 65535")
    path = args.pair_dir.resolve()/"folio-lan.txt"
    if not path.parent.is_dir():
        parser.error("Create an empty private pairing directory first")
    if Path(__file__).resolve().parents[2] in path.parents:
        parser.error("Keep pairing files outside the source tree")
    server, pair = paired_server(args.bind, args.port, args.package)
    with server:
        with os.fdopen(os.open(path, os.O_CREAT | os.O_WRONLY | os.O_EXCL, 0o600), "wb") as file:
            file.write(pair)
        try:
            print(f"Copy {path} to TF1 banana/updates over SFTP. Keep it private.", flush=True)
            print("Session ends in one hour or on Ctrl+C.", flush=True)
            server.timeout = 1
            end = time.monotonic()+3600
            while time.monotonic() < end:
                server.handle_request()
        except KeyboardInterrupt:
            pass
        finally:
            if path.is_file() and path.read_bytes() == pair:
                path.unlink()


if __name__ == "__main__":
    main()
