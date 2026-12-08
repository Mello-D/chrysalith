#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The installer's firmware picker: the test packages in build/devbench-fw/ (tools/bench/devbench_pkgs.sh: release
builds, NAME.fwsc, its label in NAME.txt, its resource region in NAME-res.bin) copied into the site's firmware/ and
offered in a list above Install, the release first. Run after base/tools/make_site.py (tools/refresh.sh does);
nothing there, nothing changed. The page is fm1-base's web/installer.html as make_site wrote it: this edits the
output, not base/.

  tools/site_extras.py SITE_DIR [PKG_DIR]      (PKG_DIR default build/devbench-fw)"""
import json
import shutil
import sys
from pathlib import Path

GO = '<p><button type="button" id="go"'
CLICK = '$("go").addEventListener("click", () => run(image, meta.product, false));'

PICK_HTML = """<p class="opt"><label for="fwpick">Firmware to install:</label><br>
  <select id="fwpick" style="font: inherit; max-width: 100%"></select></p>
  """

PICK_JS = """
/* the firmware picker (tools/site_extras.py): test builds beside the release, each with its own resource region */
{
  const PICKS = %s;
  const rel = { label: `{{NAME}} ${meta.version} (release)`, pkg: meta.pkg, res: meta.res };
  const all = [rel, ...PICKS];
  const sel = $("fwpick");
  all.forEach((p, i) => { const o = document.createElement("option"); o.value = i; o.textContent = p.label; sel.append(o); });
  sel.addEventListener("change", async () => {
    const p = all[+sel.value];
    $("go").disabled = true; image = null; res = null;
    meta.pkg = p.pkg; meta.res = p.res;
    try {
      const r = await fetch(p.pkg);
      if (!r.ok) throw new Error(`${p.pkg}: HTTP ${r.status}`);
      const pkg = new Uint8Array(await r.arrayBuffer());
      if (productOf(pkg) !== meta.product) { sayK("badpkg"); return; }
      const img = logicalImage(pkg);
      try { checkUfw(img); } catch (_) { sayK("badpkg"); return; }
      image = img;
      say(p.label);
      $("go").disabled = false;
    } catch (e) { sayK("loadfail", e.message); return; }
    try {
      if (!p.res) return;
      const r = await fetch(p.res);
      if (!r.ok) return;
      const raw = new Uint8Array(await r.arrayBuffer());
      resPayload(raw);
      res = raw;
    } catch (_) { /* resload after the install */ }
  });
}
"""


def main(site, pkgs="build/devbench-fw"):
    site, pkgs = Path(site), Path(pkgs)
    found = sorted(pkgs.glob("*.fwsc"), key=lambda p: p.stat().st_mtime) if pkgs.is_dir() else []   # (the order they were built in)
    if not found:
        return
    page = site / "install" / "index.html"
    html = page.read_text(encoding="utf-8")
    if 'id="fwpick"' in html:
        raise SystemExit(f"{page}: already has the picker (make the site again first)")
    for mark in (GO, CLICK):
        if html.count(mark) != 1:
            raise SystemExit(f"{page}: {mark!r} not found once: web/installer.html changed")
    picks = []
    for p in found:
        shutil.copy(p, site / "firmware" / p.name)
        res = p.with_name(p.stem + "-res.bin")
        if res.exists():
            shutil.copy(res, site / "firmware" / res.name)
        label = p.with_suffix(".txt")
        picks.append({"label": label.read_text(encoding="utf-8").strip() if label.exists() else p.stem,
                      "pkg": "../firmware/" + p.name,
                      "res": "../firmware/" + res.name if res.exists() else None})
    name = html.split("<title>Install · ", 1)[1].split("</title>", 1)[0]
    js = (PICK_JS % json.dumps(picks)).replace("{{NAME}}", name)
    html = html.replace(GO, PICK_HTML + GO).replace(CLICK, CLICK + js)
    page.write_text(html, encoding="utf-8")
    print(f"site_extras: the installer's picker: {', '.join(p.stem for p in found)}")


if __name__ == "__main__":
    if len(sys.argv) not in (2, 3):
        sys.exit(__doc__)
    main(*sys.argv[1:])
