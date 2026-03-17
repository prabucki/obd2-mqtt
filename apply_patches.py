Import("env")
import subprocess
import os
import glob


def _extract_patch_targets(patch_file_path):
    targets = []
    with open(patch_file_path, "r", encoding="utf-8") as patch_file:
        for line in patch_file:
            if line.startswith("+++ ") or line.startswith("--- "):
                path = line.split(maxsplit=1)[1].strip()
                if path == "/dev/null":
                    continue
                if path.startswith("a/") or path.startswith("b/"):
                    path = path[2:]
                if path and path not in targets:
                    targets.append(path)
    return targets


def _find_patch_directory(base_lib_dir, patch_file_path):
    targets = _extract_patch_targets(patch_file_path)
    if not targets:
        return base_lib_dir

    candidates = [base_lib_dir]
    for entry in os.scandir(base_lib_dir):
        if entry.is_dir():
            candidates.append(entry.path)

    best_dir = base_lib_dir
    best_score = 0

    for candidate in candidates:
        score = sum(1 for rel_path in targets if os.path.exists(os.path.join(candidate, rel_path)))
        if score > best_score:
            best_dir = candidate
            best_score = score

    return best_dir

patches_dir = os.path.join(env.subst("$PROJECT_DIR"), "patches")
lib_dir = os.path.join(env.subst("$PROJECT_DIR"), ".pio", "libdeps", env.subst("$PIOENV"))

for patch_file in sorted(glob.glob(os.path.join(patches_dir, "*.patch"))):
    patch_dir = _find_patch_directory(lib_dir, patch_file)

    apply_cmd = ["patch", "--batch", "--forward", "--strip=1", "--directory", patch_dir, "--input", patch_file]

    can_apply = subprocess.run(
        apply_cmd + ["--dry-run"],
        capture_output=True, text=True
    )

    if can_apply.returncode == 0:
        result = subprocess.run(apply_cmd, capture_output=True, text=True)
        if result.returncode == 0:
            print(f"Applied patch: {os.path.basename(patch_file)} (in {os.path.basename(patch_dir)})")
        else:
            output = f"{result.stdout}\n{result.stderr}"
            print(f"Failed to apply patch {os.path.basename(patch_file)} in {patch_dir}: {output}")
        continue

    already_applied = subprocess.run(
        apply_cmd + ["--dry-run", "--reverse"],
        capture_output=True, text=True
    )
    if already_applied.returncode == 0:
        print(f"Patch already applied: {os.path.basename(patch_file)} (in {os.path.basename(patch_dir)})")
    else:
        output = f"{can_apply.stdout}\n{can_apply.stderr}"
        print(f"Failed to apply patch {os.path.basename(patch_file)} in {patch_dir}: {output}")
