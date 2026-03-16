Import("env")
import subprocess
import os
import glob

patches_dir = os.path.join(env.subst("$PROJECT_DIR"), "patches")
lib_dir = os.path.join(env.subst("$PROJECT_DIR"), ".pio", "libdeps", env.subst("$PIOENV"))

for patch_file in sorted(glob.glob(os.path.join(patches_dir, "*.patch"))):
    result = subprocess.run(
        ["patch", "--forward", "--strip=1", "--directory", lib_dir, "--input", patch_file],
        capture_output=True, text=True
    )
    if result.returncode == 0:
        print(f"Applied patch: {os.path.basename(patch_file)}")
    else:
        # Exit code 1 with "already applied" means patch was already applied — not an error
        if "already applied" in result.stdout or "Reversed" in result.stdout:
            print(f"Patch already applied: {os.path.basename(patch_file)}")
        else:
            print(f"Failed to apply patch {os.path.basename(patch_file)}: {result.stdout}")
