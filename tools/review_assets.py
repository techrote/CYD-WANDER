"""Check the owner's offline review entry point and its linked local media."""
from __future__ import annotations

from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit


class _Links(HTMLParser):
    def __init__(self):
        super().__init__()
        self.links: list[tuple[str, str, str]] = []

    def handle_starttag(self, tag, attrs):
        for key, value in attrs:
            if key in ("href", "src") and value:
                self.links.append((tag, key, value))


def verify_review_assets(root: Path) -> dict:
    """Follow local HTML links, reject missing assets and remote dependencies.

    Ordinary external hyperlinks can be read later; embedded resources must be
    local. Markdown documents are checked for presence, not interpreted here.
    The game shell and its actual playback remain separate browser witnesses.
    """
    root = root.resolve()
    pending = [root / "001REVIEW.html"]
    pages: set[Path] = set()
    assets: set[str] = set()
    videos: set[str] = set()
    while pending:
        page = pending.pop()
        if page in pages:
            continue
        if not page.is_file():
            raise ValueError("Missing offline review asset: " + str(page.relative_to(root)))
        pages.add(page)
        if len(pages) > 32:
            raise ValueError("Unexpected offline review page count")
        parser = _Links()
        parser.feed(page.read_text(encoding="utf-8"))
        for tag, attribute, value in parser.links:
            url = urlsplit(value)
            if url.scheme or url.netloc:
                if tag == "a" and attribute == "href" and url.scheme in ("https", "http"):
                    continue
                raise ValueError("Offline review has a remote or unsupported dependency: " + value)
            if not url.path:
                continue
            relative = unquote(url.path)
            if "\\" in relative or ":" in relative or relative.startswith("/"):
                raise ValueError("Unsafe offline review path: " + value)
            target = (page.parent / relative).resolve()
            if not target.is_relative_to(root):
                raise ValueError("Offline review link leaves its package: " + value)
            name = target.relative_to(root).as_posix()
            if not target.is_file():
                raise ValueError("Missing offline review asset: " + name)
            assets.add(name)
            if tag in ("video", "source") and attribute == "src":
                videos.add(name)
            if target.suffix.lower() in (".html", ".htm"):
                pending.append(target)
    return {"pages": sorted(path.relative_to(root).as_posix() for path in pages),
            "local_assets": sorted(assets), "videos": sorted(videos),
            "all_referenced_files_present": True, "embedded_remote_dependencies": False}
