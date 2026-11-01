from pathlib import Path
import subprocess


def main():
    downloads = Path.home() / "Downloads"
    entries = []
    for path in downloads.iterdir():
        try:
            entries.append((not path.is_dir(), path.stat().st_mtime_ns, path.name, path))
        except FileNotFoundError:
            continue

    subprocess.run(
        ["ya", "emit", "sort", "mtime", "--reverse=no", "--dir-first=yes"],
        check=True,
    )
    if entries:
        # Reveal tracks this file while Yazi loads the directory listing.
        newest = max(entries)[3]
        subprocess.run(["ya", "emit", "reveal", str(newest)], check=True)
    else:
        subprocess.run(["ya", "emit", "cd", str(downloads)], check=True)


if __name__ == "__main__":
    main()
