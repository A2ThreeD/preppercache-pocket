#!/usr/bin/env python3
# PrepperCache Pocket
# Copyright (c) 2026 Aaron Morris / A2ThreeD.
# SPDX-License-Identifier: MIT

"""Stage the pinned CrossPoint source and apply the PrepperCache overlay."""

import argparse
import shutil
import struct
import subprocess
import tarfile
import tempfile
from pathlib import Path
from urllib.request import urlopen

PROJECT = Path(__file__).resolve().parents[1]
CROSSPOINT = "a3178331d6291e5c8828518f70378235997ce425"
FREEINK = "995d9bd523b9c45b18710bca17a3158ce724a7f4"
VERSION = "0.1.5-dev"
PRODUCT = "PrepperCache Pocket"
BRAND = PROJECT / "assets/branding"


def replace(path, original, replacement):
    contents = path.read_text(encoding="utf-8")
    if contents.count(original) != 1:
        raise ValueError(f"Unexpected upstream contents in {path}")
    path.write_text(contents.replace(original, replacement, 1), encoding="utf-8")


def write_sleep_logo(destination):
    bmp = (BRAND / "sleep.bmp").read_bytes()
    pixels = struct.unpack_from("<I", bmp, 10)[0]
    width, height, planes, depth, compression = struct.unpack_from("<iiHHI", bmp, 18)
    if bmp[:2] != b"BM" or (width, height, planes, depth, compression) != (480, 800, 1, 24, 0):
        raise ValueError("Expected a 480 × 800 uncompressed 24-bit sleep logo BMP")
    stride = (width * 3 + 3) & ~3
    if pixels < 54 or len(bmp) < pixels + stride * height:
        raise ValueError("Sleep logo BMP is truncated")

    runs = []
    for y in range(height):
        start = pixels + (height - 1 - y) * stride
        row = bmp[start:start + width * 3]
        begin = None
        for x in range(width + 1):
            rgb = row[x * 3:x * 3 + 3]
            if rgb == b"\0\0\0":
                if begin is None:
                    begin = x
            else:
                if rgb not in (b"\xff\xff\xff", b""):
                    raise ValueError("Sleep logo BMP must contain only black and white pixels")
                if begin is not None:
                    runs.append((begin, y, x - begin))
                    begin = None
    if not runs:
        raise ValueError("Sleep logo BMP is blank")

    contents = """/*
 * PrepperCache Pocket
 * Copyright (c) 2026 Aaron Morris / A2ThreeD.
 * SPDX-License-Identifier: MIT
 * Generated from assets/branding/sleep.bmp.
 */

#pragma once
#include <cstdint>

namespace preppercache::sleep_logo {
struct Run {
  uint16_t x, y, width;
};
inline constexpr int width = 480;
inline constexpr int height = 800;
"""
    contents += f"inline constexpr int bottom = {runs[-1][1] + 1};\ninline constexpr Run ink[] = {{\n"
    contents += "".join(f"    {{{x}, {y}, {length}}},\n" for x, y, length in runs)
    destination.write_text(contents + "};\n}  // namespace preppercache::sleep_logo\n", encoding="utf-8")


def apply_branding(stage):
    activities = stage / "src/activities"
    write_sleep_logo(activities / "preppercache/SleepLogo.generated.h")
    brand_include = '''#if defined(PREPPERCACHE_POCKET)
#include "activities/preppercache/SleepBranding.h"
#else
#include "images/Logo120.h"
#endif'''
    sleep = activities / "boot_sleep/SleepActivity.cpp"
    replace(sleep, '#include "images/Logo120.h"', brand_include)
    replace(sleep, """  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();

  renderer.clearScreen();
  renderer.drawImage(Logo120, (pageWidth - 120) / 2, (pageHeight - 120) / 2, 120, 120);
  renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2 + 70, tr(STR_CROSSPOINT), true, EpdFontFamily::BOLD);
  renderer.drawCenteredText(SMALL_FONT_ID, pageHeight / 2 + 95, tr(STR_SLEEPING));
""", """#if defined(PREPPERCACHE_POCKET)
  preppercache::drawSleepBranding(renderer);
#else
  const auto pageWidth = renderer.getScreenWidth();
  const auto pageHeight = renderer.getScreenHeight();

  renderer.clearScreen();
  renderer.drawImage(Logo120, (pageWidth - 120) / 2, (pageHeight - 120) / 2, 120, 120);
  renderer.drawCenteredText(UI_10_FONT_ID, pageHeight / 2 + 70, tr(STR_CROSSPOINT), true, EpdFontFamily::BOLD);
  renderer.drawCenteredText(SMALL_FONT_ID, pageHeight / 2 + 95, tr(STR_SLEEPING));
#endif
""")

    boot = activities / "boot_sleep/BootActivity.cpp"
    replace(boot, '#include "images/Logo120.h"', brand_include)
    replace(boot, "  const auto pageWidth = renderer.getScreenWidth();", """#if defined(PREPPERCACHE_POCKET)
  preppercache::drawBootBranding(renderer, tr(STR_BOOTING), CROSSPOINT_VERSION);
#else
  const auto pageWidth = renderer.getScreenWidth();""")
    replace(boot, "  renderer.displayBuffer();", "#endif\n  renderer.displayBuffer();")

    web = stage / "src/network/html"
    shutil.copyfile(BRAND / "preppercache-pocket-mark.svg", web / "assets/crosspoint-icon.svg")
    for page in ("Home", "Files", "Settings", "Fonts", "Plugins"):
        path = web / f"{page}Page.html"
        html = path.read_text(encoding="utf-8")
        path.write_text(html.replace("CrossPoint Reader", PRODUCT), encoding="utf-8")
    replace(web / "RunnerPage.html", "CrossPoint Plugin Runner", f"{PRODUCT} Plugin Runner")
    upstream_wordmark = 'CrossPoint <span class="brand-reader">Reader</span>'
    pocket_wordmark = 'PrepperCache <span class="brand-reader">Pocket</span>'
    replace(web / "shared/Header.html.inc", upstream_wordmark, pocket_wordmark)
    footer = web / "shared/Footer.html.inc"
    replace(footer, upstream_wordmark, pocket_wordmark)
    replace(footer, "E-reader software built in the open. Get it for Xteink X3 and X4, reTerminal Sticky, M5Paper, LilyGo T5, and more.",
            "An offline disaster reference library for the XTEINK X4 Classic.")
    replace(footer, '<span class="footer-label">Project</span>', '<span class="footer-label">Upstream CrossPoint</span>')
    replace(footer, "CrossPoint Reader is open-source under the MIT license.",
            "PrepperCache Pocket is built on CrossPoint Reader.")


def apply_overlay(stage):
    activities = stage / "src/activities"
    shutil.copytree(PROJECT / "firmware/src", stage / "src", dirs_exist_ok=True)
    apply_branding(stage)
    manager = activities / "ActivityManager.cpp"
    include = '#include "reader/ReaderActivity.h"'
    replace(manager, include, '#if defined(PREPPERCACHE_POCKET)\n'
            '#include "preppercache/PrepperCacheActivity.h"\n#endif\n' + include)
    home = "  replaceActivity(std::make_unique<HomeActivity>(renderer, mappedInput, initialMenuItem, cleanInitialRefresh));"
    replace(manager, home, """#if defined(PREPPERCACHE_POCKET)
  if (auto home = preppercache::makeHome(renderer, mappedInput, cleanInitialRefresh)) {
    replaceActivity(std::move(home));
    return;
  }
#endif
""" + home)
    replace(activities / "ActivityManager.h",
            "  void goHome(HomeMenuItem initialMenuItem = HomeMenuItem::NONE, bool cleanInitialRefresh = false);",
            """#if defined(PREPPERCACHE_POCKET)
  bool returnToPrepperCacheUtilities();
#endif
  void goHome(HomeMenuItem initialMenuItem = HomeMenuItem::NONE, bool cleanInitialRefresh = false);""")
    replace(manager, "void ActivityManager::goHome(HomeMenuItem initialMenuItem, bool cleanInitialRefresh) {",
            """#if defined(PREPPERCACHE_POCKET)
bool ActivityManager::returnToPrepperCacheUtilities() {
  if (stackActivities.empty() || stackActivities.back()->name != "PrepperCacheUtilities") return false;
  popActivity();
  return true;
}
#endif

void ActivityManager::goHome(HomeMenuItem initialMenuItem, bool cleanInitialRefresh) {""")
    replace(activities / "Activity.cpp",
            "void Activity::onGoHome(HomeMenuItem item) { activityManager.goHome(item); }",
            """void Activity::onGoHome(HomeMenuItem item) {
#if defined(PREPPERCACHE_POCKET)
  if (item == HomeMenuItem::NONE && activityManager.returnToPrepperCacheUtilities()) return;
#endif
  activityManager.goHome(item);
}""")
    reader = activities / "reader/ReaderActivity.h"
    replace(reader, "  bool handleBackNavigation();", """#if defined(PREPPERCACHE_POCKET)
  bool returnToParent = false;
#endif
  bool handleBackNavigation();""")
    replace(reader, "  ~ReaderActivity() override = default;", """  ~ReaderActivity() override = default;
#if defined(PREPPERCACHE_POCKET)
  void returnToParentOnBack() { returnToParent = true; }
#endif""")
    replace(activities / "reader/ReaderActivity.cpp", "bool ReaderActivity::handleBackNavigation() {",
            """bool ReaderActivity::handleBackNavigation() {
#if defined(PREPPERCACHE_POCKET)
  if (returnToParent && mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    finish();
    return true;
  }
#endif""")
    with (stage / "platformio.ini").open("a", encoding="utf-8") as conf:
        conf.write(f"""
; PrepperCache Pocket
; Copyright (c) 2026 Aaron Morris / A2ThreeD.
; SPDX-License-Identifier: MIT
[env:preppercache_x4c]
extends = env:x4c
build_src_filter =
  +<*>
build_flags =
  ${{env:x4c.build_flags}}
  -DPREPPERCACHE_POCKET=1
  -DCROSSPOINT_VERSION=\\"{VERSION}-preppercache-pocket\\"
""")


def stage_sources(crosspoint, destination, sdk_tar):
    if destination.exists():
        raise ValueError(f"Choose a new staging directory: {destination}")
    destination.parent.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=destination.parent) as temp:
        temp = Path(temp)
        source = temp / "source"
        source.mkdir()
        archive = temp / "crosspoint.tar"
        subprocess.run(["git", "-C", str(crosspoint), "archive", "-o", str(archive), CROSSPOINT], check=True)
        with tarfile.open(archive) as bundle:
            bundle.extractall(source, filter="data")
        sdk = source / "freeink-sdk"
        sdk.mkdir(exist_ok=True)
        if sdk_tar is None:
            sdk_tar = temp / "sdk.tar.gz"
            url = f"https://codeload.github.com/Free-Ink/freeink-sdk/tar.gz/{FREEINK}"
            with urlopen(url, timeout=60) as download, sdk_tar.open("wb") as output:
                shutil.copyfileobj(download, output)
        with tarfile.open(sdk_tar) as bundle:
            for member in bundle:
                archive_root, separator, name = member.name.partition("/")
                if archive_root != f"freeink-sdk-{FREEINK}":
                    raise ValueError(f"Expected the FreeInk codeload archive for {FREEINK}")
                if separator and name:
                    member.name = name
                    bundle.extract(member, sdk, filter="data")
        apply_overlay(source)
        source.rename(destination)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("crosspoint", type=Path, help="local CrossPoint clone containing the pinned commit")
    parser.add_argument("destination", type=Path, help="new staging directory")
    parser.add_argument("--sdk-tar", type=Path, help="local codeload archive for the pinned SDK")
    args = parser.parse_args()
    stage_sources(args.crosspoint.resolve(), args.destination.resolve(), args.sdk_tar)
    print(args.destination.resolve())


if __name__ == "__main__":
    main()
