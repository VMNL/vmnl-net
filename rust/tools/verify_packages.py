"""Build the published archives outside the checkout, without uploading them.

Use a local dependency patch only for the unpublished sys crate. This also avoids
Cargo 1.93.1's temporary-registry checksum error during workspace verification.
"""

import json
import os
from pathlib import Path
import subprocess
import tarfile
import tempfile


def run(*args, **kwargs):
    subprocess.run(args, check=True, **kwargs)


root = Path(__file__).resolve().parents[2]
run("cargo", "package", "--workspace", "--allow-dirty", "--no-verify", "--locked", cwd=root)
metadata = json.loads(subprocess.check_output(
    ["cargo", "metadata", "--format-version=1", "--no-deps"], cwd=root, text=True
))
packages = Path(metadata["target_directory"]) / "package"
with tempfile.TemporaryDirectory(prefix="vmnl-rust-packages-") as temporary:
    directory = Path(temporary)
    for name in ("vmnl-net-sys", "vmnl-net"):
        archive_path = packages / f"{name}-0.3.0.crate"
        with tarfile.open(archive_path) as archive:
            # Cargo-created archives contain ordinary relative source paths.
            for member in archive.getmembers():
                destination = (directory / member.name).resolve()
                if not destination.is_relative_to(directory.resolve()):
                    raise RuntimeError(f"unsafe archive path: {member.name}")
                if member.issym() or member.islnk():
                    raise RuntimeError(f"unexpected archive link: {member.name}")
            archive.extractall(directory)
    native = directory / "vmnl-net-sys-0.3.0"
    wrapper = directory / "vmnl-net-0.3.0"
    environment = os.environ.copy()
    environment["CARGO_TARGET_DIR"] = str(directory / "target")
    patch = "patch.crates-io.vmnl-net-sys.path=" + json.dumps(str(native))
    run("cargo", "test", "--manifest-path", str(native / "Cargo.toml"), "--offline", env=environment, cwd=directory)
    run("cargo", "test", "--manifest-path", str(wrapper / "Cargo.toml"), "--offline", "--config", patch, env=environment, cwd=directory)
print("Both archives compile and pass tests independently of the checkout.")
