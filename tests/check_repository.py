from pathlib import Path
import json
import re


ROOT = Path(__file__).resolve().parents[1]
SELF = Path(__file__).resolve()


def check_required_files() -> None:
    required = [
        "README.md",
        "LICENSE",
        "THIRD_PARTY.md",
        "CMakeLists.txt",
        "docs/technical_report.md",
        "docs/images/original_corner_detection.png",
        "examples/results/reference_metrics.json",
        ".github/workflows/ci.yml",
    ]
    missing = [path for path in required if not (ROOT / path).is_file()]
    if missing:
        raise AssertionError(f"missing required files: {missing}")


def check_forbidden_files() -> None:
    forbidden = {
        ".pdf", ".docx", ".exe", ".pdb", ".obj", ".ilk", ".idb", ".tlog", ".user", ".props"
    }
    bad = [path.relative_to(ROOT) for path in ROOT.rglob("*") if path.is_file() and path.suffix.lower() in forbidden]
    if bad:
        raise AssertionError(f"forbidden publication files: {bad}")
    large = [path.relative_to(ROOT) for path in ROOT.rglob("*") if path.is_file() and path.stat().st_size > 5 * 1024 * 1024]
    if large:
        raise AssertionError(f"unexpected large files: {large}")


def check_privacy_text() -> None:
    forbidden = [
        "林" + "佳钰",
        "233" + "5052103",
        "2108512062" + "@qq.com",
        "jerry" + "lin",
        "jerry" + "fin",
        "ai" + "jer",
        "D:" + "\\Program Files",
        "C:" + "\\Users\\",
    ]
    text_suffixes = {".md", ".txt", ".json", ".yml", ".yaml", ".py", ".cpp", ".hpp", ""}
    for path in ROOT.rglob("*"):
        if not path.is_file() or path.resolve() == SELF or path.suffix.lower() not in text_suffixes:
            continue
        text = path.read_text(encoding="utf-8", errors="ignore").lower()
        for fragment in forbidden:
            if fragment.lower() in text:
                raise AssertionError(f"privacy fragment in {path.relative_to(ROOT)}")


def check_markdown_links() -> None:
    pattern = re.compile(r"!?\[[^\]]*\]\(([^)]+)\)")
    for document in ROOT.rglob("*.md"):
        text = document.read_text(encoding="utf-8")
        for target in pattern.findall(text):
            if target.startswith(("http://", "https://", "#")):
                continue
            path = (document.parent / target.split("#", 1)[0]).resolve()
            if not path.exists():
                raise AssertionError(f"broken link in {document.relative_to(ROOT)}: {target}")


def check_reference_claims() -> None:
    metrics = json.loads((ROOT / "examples/results/reference_metrics.json").read_text(encoding="utf-8"))
    readme = (ROOT / "README.md").read_text(encoding="utf-8")
    assert metrics["valid_view_count"] == 7
    assert metrics["image_size"] == [640, 480]
    assert "Python OpenCV 4.12 参考脚本" in readme
    assert "不代表本机已经完成 C++ 编译" in readme


def main() -> None:
    check_required_files()
    check_forbidden_files()
    check_privacy_text()
    check_markdown_links()
    check_reference_claims()
    print("repository contract: OK")


if __name__ == "__main__":
    main()
