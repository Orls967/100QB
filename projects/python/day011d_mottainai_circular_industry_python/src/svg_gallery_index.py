"""Static HTML gallery builder and broken-link / XML auditor for Mottainai SVGs."""

from __future__ import annotations

import html
import os
import re
from typing import Dict, List, Sequence
import xml.etree.ElementTree as ET

from config import MAX_SVG_BYTES


def verify_gallery_links(out_dir: str, gallery_rel: str = "mottainai_gallery.html") -> Dict[str, object]:
    """Parse gallery HTML hrefs and verify every linked SVG exists and is valid XML <=15 KB."""
    gal_path = os.path.join(out_dir, gallery_rel)
    if not os.path.isfile(gal_path):
        return {"ok": False, "links_checked": 0, "broken": 1, "invalid_xml": 0}

    with open(gal_path, "r", encoding="utf-8") as f:
        content = f.read()

    hrefs = re.findall(r'href="([^"]+\.svg)"', content)
    broken = 0
    invalid_xml = 0
    oversized = 0
    for rel in hrefs:
        target = os.path.join(out_dir, rel)
        if not os.path.isfile(target):
            broken += 1
            continue
        if os.path.getsize(target) > MAX_SVG_BYTES:
            oversized += 1
        try:
            ET.parse(target)
        except ET.ParseError:
            invalid_xml += 1

    return {
        "ok": broken == 0 and invalid_xml == 0 and oversized == 0 and len(hrefs) > 0,
        "links_checked": len(hrefs),
        "broken": broken,
        "invalid_xml": invalid_xml,
        "oversized": oversized,
    }
