"""Align and sign an APK using the JSON APK_RELEASE_SIGNING Actions secret."""

import base64
import binascii
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    try:
        signing = json.loads(os.environ["APK_RELEASE_SIGNING"])
        fields = ("keystore_base64", "keystore_password", "key_alias", "key_password")
        if not isinstance(signing, dict) or any(
            not isinstance(signing.get(field), str) or not signing[field] for field in fields
        ):
            raise ValueError()
        keystore_data = base64.b64decode(signing["keystore_base64"], validate=True)
        if not keystore_data:
            raise ValueError()
    except (KeyError, ValueError, binascii.Error):
        raise SystemExit("APK_RELEASE_SIGNING must be valid signing JSON; see .github/RELEASING.md") from None

    # GitHub masks the whole JSON secret, so also mask its individual values.
    if os.environ.get("GITHUB_ACTIONS") == "true":
        for field in fields:
            value = signing[field].replace("%", "%25").replace("\r", "%0D").replace("\n", "%0A")
            print(f"::add-mask::{value}", flush=True)

    source, destination = map(Path, sys.argv[1:])
    destination.parent.mkdir(parents=True, exist_ok=True)
    build_tools = Path(os.environ["ANDROID_SDK_ROOT"]) / "build-tools/36.0.0"
    environment = dict(os.environ)
    environment.pop("APK_RELEASE_SIGNING", None)
    environment["APK_KEYSTORE_PASSWORD"] = signing["keystore_password"]
    environment["APK_KEY_PASSWORD"] = signing["key_password"]
    with tempfile.TemporaryDirectory(prefix="apk-signing-", dir=os.environ.get("RUNNER_TEMP")) as directory:
        keystore = Path(directory) / "release.keystore"
        keystore.write_bytes(keystore_data)
        keystore.chmod(0o600)
        aligned = Path(directory) / "aligned.apk"
        subprocess.run([str(build_tools / "zipalign"), "-P", "16", "-f", "4", str(source), str(aligned)], check=True)
        subprocess.run([
            str(build_tools / "apksigner"), "sign", "--ks", str(keystore),
            "--ks-key-alias", signing["key_alias"], "--ks-pass", "env:APK_KEYSTORE_PASSWORD",
            "--key-pass", "env:APK_KEY_PASSWORD", "--debuggable-apk-permitted", "false",
            "--v4-signing-enabled", "false", "--out", str(destination), str(aligned),
        ], env=environment, check=True)
    subprocess.run([str(build_tools / "apksigner"), "verify", str(destination)], check=True)
    subprocess.run([str(build_tools / "zipalign"), "-c", "-P", "16", "4", str(destination)], check=True)


if __name__ == "__main__":
    main()
