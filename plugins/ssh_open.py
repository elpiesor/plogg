"""Open and update remote files through the user's OpenSSH configuration."""
import hashlib
import json
import os
import subprocess
import re
import shlex
import sys
from urllib.parse import unquote, urlsplit

PLUGIN_TYPE = "open"
PLUGIN_SAVE = "patch"
PLUGIN_NAME = "Open via SSH…"


# The remote helper receives only the byte patch and a fingerprint of the
# downloaded snapshot. Never truncate the target while the network is active.
REMOTE_SAVE = r"""
import hashlib, json, os, stat, sys, tempfile

request = json.load(sys.stdin)
path = os.path.realpath(sys.argv[1])
start = int(request["offset"])
end = start + request["length"]
replacement = bytes.fromhex(request["after"])
with open(path, "r+b") as src:
    info = os.fstat(src.fileno())
    if not stat.S_ISREG(info.st_mode) or info.st_nlink != 1 or info.st_uid != os.geteuid():
        sys.exit("Expected a regular file owned by the SSH user with no hard links.")
    if not 0 <= start <= end <= info.st_size:
        sys.exit("Remote file size changed.")
    digest = hashlib.sha256()
    temp = tempfile.NamedTemporaryFile(dir=os.path.dirname(path), delete=False)
    try:
        with temp:
            def consume(limit, copy):
                while src.tell() < limit:
                    chunk = src.read(min(limit - src.tell(), 1024 * 1024))
                    if not chunk:
                        sys.exit("Remote file truncated.")
                    digest.update(chunk)
                    if copy:
                        temp.write(chunk)

            consume(start, True)
            consume(end, False)
            temp.write(replacement)
            consume(info.st_size, True)
            if digest.hexdigest() != request["digest"]:
                sys.exit("Remote file changed. Download it again.")
            temp.flush()
            os.fchown(temp.fileno(), -1, info.st_gid)
            os.fchmod(temp.fileno(), info.st_mode & 0o777)
            os.fsync(temp.fileno())
        current = os.stat(path)
        if not os.path.samestat(info, current) or current.st_ctime_ns != info.st_ctime_ns:
            sys.exit("Remote file changed while saving.")
        os.replace(temp.name, path)
    finally:
        if os.path.exists(temp.name):
            os.unlink(temp.name)
print("saved")
"""


def arguments(url, save=False):
    address = urlsplit(url)
    host = address.hostname or ""
    user = unquote(address.username or "")
    path = unquote(address.path)
    if (address.scheme != "ssh" or address.password is not None or address.query
            or address.fragment or not re.fullmatch(r"[a-zA-Z0-9_:][a-zA-Z0-9_.:-]*", host)
            or (user and not re.fullmatch(r"[a-zA-Z0-9_][a-zA-Z0-9_.-]*", user))
            or not path.startswith("/") or path.endswith("/") or "\0" in path):
        raise ValueError("Use ssh://[user@]host[:port]/absolute/path without a password")
    args = ["ssh", "-T", "-n", "-oBatchMode=yes", "-oStrictHostKeyChecking=yes",
            "-oConnectTimeout=15", "-oClearAllForwardings=yes", "-oForwardAgent=no"]
    if address.port:
        args += ["-p", str(address.port)]
    if user:
        args += ["-l", user]
    if save:
        args.remove("-n")
        command = "python3 -c " + shlex.quote(REMOTE_SAVE) + " " + shlex.quote(path)
        return args + ["--", host, command]
    return args + ["--", host, "cat " + shlex.quote(path)]


if __name__ == "__main__":
    try:
        if sys.argv[2:3] == ["--save"]:
            request = json.load(sys.stdin)
            digest = hashlib.sha256()
            with open(sys.argv[3], "rb") as source:
                for block in iter(lambda: source.read(1024 * 1024), b""):
                    digest.update(block)
            request["digest"] = digest.hexdigest()
            result = subprocess.run(arguments(sys.argv[1], save=True),
                                    input=json.dumps(request).encode())
            sys.exit(result.returncode)
        os.execvp("ssh", arguments(sys.argv[1]))
    except (OSError, ValueError) as error:
        sys.exit(str(error))
